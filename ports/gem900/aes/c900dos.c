/*
 * c900dos.c - the AES's DOS calls (GEMDOS.C's dos_*) on Coherent.
 *
 * FreeGEM reaches DOS through int 21h (GEMDOSIF.AS); here each call is
 * done with Coherent's own system calls instead, and GEMDOS.C is left
 * out of the C900 build.
 *
 * GEM's file names are DOS paths: an optional drive letter, then names
 * separated by backslashes. All drives are the one tree under C9ROOT,
 * and GEM's names are kept in upper case on the disk, as DOS shows them.
 *
 * Programs: there is no loader for DOS programs. The applications are
 * linked into the AES (see c9_apps[]), and dos_exec() calls the one
 * whose name matches, in this process. The file must still exist (it
 * can be empty), because the shell looks for it before it runs it.
 *
 * Part of the GEM AES port to the Commodore 900. GPL-2.0, as FreeGEM.
 */

#include "aes.h"
#include <sys/stat.h>

#define C9ROOT		"/gem"
#define C9PATH		128

EXTERN BYTE	*malloc();
EXTERN		free();
EXTERN WORD	open(), creat(), close(), read(), write(), unlink(), link();
EXTERN WORD	chdir(), stat();
EXTERN LONG	lseek();
EXTERN		exit();
EXTERN WORD	c9_apps();
EXTERN LONG	c9_now();

GLOBAL UWORD	DOS_AX;
GLOBAL UWORD	DOS_ERR;

MLOCAL BYTE	*c9_dta;			/* the DTA set by dos_sdta */
MLOCAL BYTE	c9_cwd[C9PATH] = "";		/* DOS form, no drive, no \ */
MLOCAL WORD	c9_drv = 2;			/* C: */

/* search state for dos_snext */
MLOCAL WORD	c9_sfd = -1;
MLOCAL BYTE	c9_sdir[C9PATH];		/* Coherent directory path */
MLOCAL BYTE	c9_spat[16];			/* upper-case pattern */
MLOCAL WORD	c9_sattr;

/* ------------------------------------------------------------ paths */

/* DOS path to Coherent path */
	MLOCAL VOID
c9_path(dos, out)
	BYTE		*dos, *out;
{
	BYTE		*o;

	if (dos[0] && dos[1] == ':')
	  dos += 2;
	o = out;
	if (*dos == '\\' || *dos == '/')
	{
	  movs(sizeof(C9ROOT) - 1, C9ROOT, o);
	  o += sizeof(C9ROOT) - 1;
	}
	for (; *dos && o < out + C9PATH - 1; dos++)
	  *o++ = (*dos == '\\') ? '/' : *dos;
	*o = 0;
}

/* 1 if name matches the DOS wildcard pattern (both upper case) */
	MLOCAL WORD
c9_match(pat, name)
	BYTE		*pat, *name;
{
	if (*pat == 0)
	  return(*name == 0);
	if (*pat == '*')
	{
	  /* "*.*" also matches names without a dot */
	  if (pat[1] == '.' && pat[2] == '*' && pat[3] == 0)
	    return(TRUE);
	  for (;;)
	  {
	    if (c9_match(pat + 1, name))
	      return(TRUE);
	    if (*name == 0)
	      return(FALSE);
	    name++;
	  }
	}
	if (*name == 0)
	  return(FALSE);
	if (*pat != '?' && *pat != *name)
	  return(FALSE);
	return(c9_match(pat + 1, name + 1));
}

	MLOCAL VOID
c9_put32(p, v)
	BYTE		*p;
	LONG		v;
{
	/* DOS keeps the size little-endian in the DTA */
	p[0] = v;
	p[1] = v >> 8;
	p[2] = v >> 16;
	p[3] = v >> 24;
}

/* fill the DTA for one name in the search directory; FALSE to skip it */
	MLOCAL WORD
c9_fill(name)
	BYTE		*name;
{
	BYTE		full[C9PATH + 16];
	struct stat	st;
	WORD		n, isdir;

	n = strlen(c9_sdir);
	movs(n, c9_sdir, full);
	full[n] = '/';
	strcpy(name, &full[n + 1]);
	if (stat(full, &st) < 0)
	  return(FALSE);
	isdir = (st.st_mode & S_IFMT) == S_IFDIR;
	if (isdir && !(c9_sattr & F_SUBDIR))
	  return(FALSE);
	if (!c9_dta)
	  return(TRUE);
	bfill(30, 0, c9_dta);
	c9_dta[21] = isdir ? F_SUBDIR : 0;
	c9_put32(&c9_dta[26], isdir ? 0L : (LONG)st.st_size);
	n = 0;
	while (name[n] && n < 12)
	{
	  c9_dta[30 + n] = name[n];
	  n++;
	}
	c9_dta[30 + n] = 0;
	return(TRUE);
}

/* ------------------------------------------------------------ calls */

	VOID
dos_chdir(pdrvpath)
	LPBYTE		pdrvpath;
{
	BYTE		path[C9PATH];
	BYTE		*p;

	c9_path(pdrvpath, path);
	DOS_ERR = (chdir(path) < 0);
	if (DOS_ERR)
	  return;
	/* keep the DOS form for dos_gdir */
	p = pdrvpath;
	if (p[0] && p[1] == ':')
	  p += 2;
	if (*p == '\\')
	  strcpy(p + 1, c9_cwd);
	else if (*p)
	{
	  if (c9_cwd[0])
	    strcpy("\\", c9_cwd + strlen(c9_cwd));
	  strcpy(p, c9_cwd + strlen(c9_cwd));
	}
}

	WORD
dos_gdir(drive, pdrvpath)
	WORD		drive;
	LPBYTE		pdrvpath;
{
	strcpy(c9_cwd, pdrvpath);
	DOS_ERR = FALSE;
	return(TRUE);
}

	WORD
dos_gdrv()
{
	return(c9_drv);
}

/* returns the number of drives */
	WORD
dos_sdrv(newdrv)
	WORD		newdrv;
{
	c9_drv = newdrv;
	return(3);
}

	VOID
dos_term()
{
	exit(0);
}

	VOID
dos_sdta(ldta)
	LPVOID		ldta;
{
	c9_dta = (BYTE *)ldta;
}

	LPVOID
dos_gdta()
{
	return((LPVOID)c9_dta);
}

	WORD
dos_gpsp()
{
	return(0);
}

	WORD
dos_spsp(newpsp)
	WORD		newpsp;
{
	return(0);
}

	WORD
dos_snext()
{
	BYTE		ent[16];
	BYTE		name[16];
	WORD		i;

	DOS_ERR = TRUE;
	if (c9_sfd < 0)
	  return(FALSE);
	while (read(c9_sfd, ent, 16) == 16)
	{
	  if (ent[0] == 0 && ent[1] == 0)
	    continue;			/* free slot */
	  for (i = 0; i < 14 && ent[2 + i]; i++)
	    name[i] = ent[2 + i];
	  name[i] = 0;
	  if (name[0] == '.' && (name[1] == 0 || (name[1] == '.' && name[2] == 0)))
	    continue;
	  if (!c9_match(c9_spat, name))
	    continue;
	  if (!c9_fill(name))
	    continue;
	  DOS_ERR = FALSE;
	  return(TRUE);
	}
	close(c9_sfd);
	c9_sfd = -1;
	return(FALSE);
}

	WORD
dos_sfirst(pspec, attr)
	LPBYTE		pspec;
	WORD		attr;
{
	BYTE		path[C9PATH];
	WORD		i, slash;

	c9_path(pspec, path);
	slash = -1;
	for (i = 0; path[i]; i++)
	  if (path[i] == '/')
	    slash = i;
	if (slash < 0)
	{
	  strcpy(".", c9_sdir);
	  movs(15, path, c9_spat);
	  c9_spat[15] = 0;
	}
	else
	{
	  movs(slash, path, c9_sdir);
	  c9_sdir[slash] = 0;
	  if (slash == 0)
	    strcpy("/", c9_sdir);
	  movs(15, &path[slash + 1], c9_spat);
	  c9_spat[15] = 0;
	}
	for (i = 0; c9_spat[i]; i++)
	  c9_spat[i] = toupper(c9_spat[i]);
	c9_sattr = attr;
	if (c9_sfd >= 0)
	  close(c9_sfd);
	c9_sfd = open(c9_sdir, 0);
	return(dos_snext());
}

	WORD
dos_create(pname, attr)
	LPBYTE		pname;
	WORD		attr;
{
	BYTE		path[C9PATH];
	WORD		fd;

	c9_path(pname, path);
	fd = creat(path, 0644);
	DOS_ERR = (fd < 0);
	return(DOS_ERR ? 5 : fd);
}

	WORD
dos_open(pname, access)
	LPBYTE		pname;
	WORD		access;
{
	BYTE		path[C9PATH];
	WORD		fd;

	c9_path(pname, path);
	fd = open(path, access & 3);
	DOS_ERR = (fd < 0);
	return(DOS_ERR ? 2 : fd);
}

	WORD
dos_close(handle)
	WORD		handle;
{
	DOS_ERR = (close(handle) < 0);
	return(!DOS_ERR);
}

	WORD
dos_delete(ppath)
	LPBYTE		ppath;
{
	BYTE		path[C9PATH];

	c9_path(ppath, path);
	DOS_ERR = (unlink(path) < 0);
	return(!DOS_ERR);
}

	WORD
dos_read(handle, cnt, pbuffer)
	WORD		handle;
	WORD		cnt;
	LPVOID		pbuffer;
{
	WORD		n;

	n = read(handle, pbuffer, cnt);
	DOS_ERR = (n < 0);
	return(DOS_ERR ? 0 : n);
}

	WORD
dos_write(handle, cnt, pbuffer)
	WORD		handle;
	WORD		cnt;
	LPVOID		pbuffer;
{
	WORD		n;

	n = write(handle, pbuffer, cnt);
	DOS_ERR = (n < 0);
	return(DOS_ERR ? 0 : n);
}

	LONG
dos_lseek(handle, smode, sofst)
	WORD		handle;
	WORD		smode;
	LONG		sofst;
{
	LONG		r;

	r = lseek(handle, sofst, smode);
	DOS_ERR = (r < 0L);
	return(DOS_ERR ? 0L : r);
}

/* run a linked-in application by the name of its file */
	VOID
dos_exec(pcspec, segenv, pcmdln, pfcb1, pfcb2)
	LPBYTE		pcspec;
	WORD		segenv;
	LPBYTE		pcmdln;
	LPVOID		pfcb1;
	LPVOID		pfcb2;
{
	BYTE		*p, *name;

	name = pcspec;
	for (p = pcspec; *p; p++)
	  if (*p == '\\' || *p == ':' || *p == '/')
	    name = p + 1;
	DOS_ERR = (c9_apps(name, pcmdln) < 0);
	DOS_AX = 0;
}

	WORD
dos_wait()
{
	return(DOS_AX);
}

	LPVOID
dos_alloc(nbytes)
	LONG		nbytes;
{
	BYTE		*p;

	/* Coherent's malloc takes an unsigned int */
	if (nbytes <= 0L || nbytes > 65000L)
	{
	  DOS_ERR = TRUE;
	  return((LPVOID)0);
	}
	p = malloc((UWORD)nbytes);
	DOS_ERR = (p == (BYTE *)0);
	return((LPVOID)p);
}

	LONG
dos_avail()
{
	return(0x40000L);
}

	WORD
dos_free(maddr)
	LPVOID		maddr;
{
	if (maddr)
	  free(maddr);
	DOS_ERR = FALSE;
	return(0);
}

	WORD
dos_rename(poname, pnname)
	LPBYTE		poname;
	LPBYTE		pnname;
{
	BYTE		po[C9PATH], pn[C9PATH];

	c9_path(poname, po);
	c9_path(pnname, pn);
	DOS_ERR = (link(po, pn) < 0 || unlink(po) < 0);
	return(DOS_ERR ? 5 : 0);
}

/* seconds and hundredths, as DOS function 2Ch gives them in DX */
	WORD
dos_getticks()
{
	LONG		ms;

	ms = c9_now();
	return( (WORD)( ((ms / 1000L) % 60L) << 8 | ((ms % 1000L) / 10L) ) );
}

/* there is no DOS program loader */
	WORD
pgmld(handle, pname, pldaddr, paccroom)
	WORD		handle;
	BYTE		*pname;
	LPBYTE		*pldaddr;
	WORD		*paccroom;
{
	return(-1);
}

	VOID
gotopgm()
{
}

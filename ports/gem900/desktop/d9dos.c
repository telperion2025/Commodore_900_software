/*
 * d9dos.c - [C900] the Desktop's DOS calls (the Pacific C kit's
 * PPDGDOS.H dos_*) on Coherent 0.7.3.
 *
 * d9desk.h turns each dos_xxx call into d9_xxx, casting the counts and
 * offsets that DOS takes as longs (a K&R call passes an int as 2 bytes).
 * The AES has dos_* calls of its own (aes/c900dos.c); these are the
 * Desktop's, with the Desktop's arguments and a DTA in the C900's byte
 * order.
 *
 * Drives: C: is GEM's own tree, /gem, where the AES keeps GEM.RSC and
 * the Desktop finds DESKTOP.RSC, DESKHI.ICN and DESKTOP.INF; D: is the
 * whole Coherent file system, /. A path with no drive is on the current
 * drive (dos_sdrv); one with no leading backslash is relative to the
 * current directory (dos_chdir), which is Coherent's own.
 *
 * Names keep their case on the disk; wildcards match without regard to
 * case, as on DOS. A name longer than DOS's 12 characters does not fit
 * the DTA, and cut short it could name a different file, so the Desktop
 * does not list it at all.
 *
 * Part of the GEM Desktop port to the Commodore 900. GPL-2.0, as FreeGEM.
 */

#include "ppddesk.h"
#include <sys/stat.h>

#define D9PATH		128

EXTERN BYTE	*malloc();
EXTERN		free();
EXTERN		open(), creat(), close(), read(), write(), unlink(), link();
EXTERN		chdir(), stat(), mknod(), chmod();
EXTERN LONG	lseek();

EXTERN WORD	c9_dosop;		/* the AES's fault report: the last call here */
GLOBAL WORD	d9_ax;			/* DOS_AX: the error code */
GLOBAL WORD	d9_err;			/* DOS_ERR: TRUE after an error */

MLOCAL BYTE	*d9_dta;
MLOCAL WORD	d9_drv = 2;		/* C: */

/* search state for dos_snext. DOS keeps it in the DTA's first 21
 * bytes, so a search inside a search (the Desktop's folder counts walk
 * the tree that way, a DTA to a level) leaves the outer one alone; here
 * the DTA holds a mark and a slot number, the slot the rest */
#define D9NSRCH		8
#define D9MARK		0x39
MLOCAL WORD	d9_sfdv[D9NSRCH] = { -1, -1, -1, -1, -1, -1, -1, -1 };
MLOCAL BYTE	d9_sdirv[D9NSRCH][D9PATH];
MLOCAL BYTE	d9_spatv[D9NSRCH][16];
MLOCAL WORD	d9_sattrv[D9NSRCH];
MLOCAL WORD	d9_sfd = -1;		/* the current slot's, while one runs */
MLOCAL BYTE	*d9_sdir;
MLOCAL BYTE	*d9_spat;
MLOCAL WORD	d9_sattr;
MLOCAL WORD	d9_slot = -1;
MLOCAL BYTE	d9_dtadef[44];		/* until the Desktop sets its own */

/* ------------------------------------------------------------ paths */

MLOCAL BYTE	d9_root[] = "/gem";

/* DOS path to Coherent path */
	MLOCAL VOID
d9_path(dos, out)
	BYTE		*dos, *out;
{
	BYTE		*o, *r;
	WORD		drv;

	drv = d9_drv;
	if (dos[0] && dos[1] == ':')
	{
	  drv = d9_toupper(dos[0]) - 'A';
	  dos += 2;
	}
	o = out;
	if (*dos == '\\' || *dos == '/')
	{
	  if (drv != 3)			/* D: is /, the rest are /gem */
	    for (r = d9_root; *r; )
	      *o++ = *r++;
	  if (dos[1] == 0)
	    *o++ = '/';			/* the root itself */
	}
	for (; *dos && o < out + D9PATH - 1; dos++)
	  *o++ = (*dos == '\\') ? '/' : *dos;
	*o = 0;
	if (o > out + 1 && o[-1] == '/')	/* "C:\FOLDER\" */
	  o[-1] = 0;
}

	MLOCAL WORD
d9_err1(e)
	WORD		e;
{
	d9_err = TRUE;
	d9_ax = e;
	return(FALSE);
}

	MLOCAL WORD
d9_ok()
{
	d9_err = FALSE;
	d9_ax = 0;
	return(TRUE);
}

/* 1 if name matches the DOS wildcard pattern, case aside */
	MLOCAL WORD
d9_match(pat, name)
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
	    if (d9_match(pat + 1, name))
	      return(TRUE);
	    if (*name == 0)
	      return(FALSE);
	    name++;
	  }
	}
	if (*name == 0)
	  return(FALSE);
	if (*pat != '?' && d9_toupper(*pat) != d9_toupper(*name))
	  return(FALSE);
	return(d9_match(pat + 1, name + 1));
}

/* Coherent time (seconds since 1970, GMT) to DOS time and date words */
	MLOCAL VOID
d9_dostime(t, ptime, pdate)
	LONG		t;
	UWORD		*ptime, *pdate;
{
	LONG		days, secs;
	WORD		y, m, ml;
	MLOCAL BYTE	mdays[] = { 31,28,31,30,31,30,31,31,30,31,30,31 };

	if (t < 315532800L)		/* before 1980: DOS's first day */
	  t = 315532800L;
	days = t / 86400L;
	secs = t % 86400L;
	*ptime = ((UWORD)(secs / 3600L) << 11) |
		 ((UWORD)((secs / 60L) % 60L) << 5) |
		 (UWORD)((secs % 60L) / 2L);
	days -= 3652L;			/* 1970..1979 */
	y = 1980;
	for (;;)
	{
	  ml = (y % 4 == 0) ? 366 : 365;
	  if (days < (LONG)ml)
	    break;
	  days -= ml;
	  y++;
	}
	for (m = 0; m < 12; m++)
	{
	  ml = mdays[m] + ((m == 1 && y % 4 == 0) ? 1 : 0);
	  if (days < (LONG)ml)
	    break;
	  days -= ml;
	}
	*pdate = ((UWORD)(y - 1980) << 9) | ((UWORD)(m + 1) << 5) |
		 (UWORD)(days + 1);
}

/* fill the DTA for one name in the search directory; FALSE to skip it */
	MLOCAL WORD
d9_fill(name)
	BYTE		*name;
{
	BYTE		full[D9PATH + 16];
	struct stat	st;
	WORD		n, isdir;
	UWORD		tm, dt;
	BYTE		*d;

	strcpy(full, d9_sdir);
	n = strlen(full);
	if (n == 0 || full[n - 1] != '/')
	  full[n++] = '/';
	strcpy(&full[n], name);
	if (stat(full, &st) < 0)
	  return(FALSE);
	isdir = (st.st_mode & S_IFMT) == S_IFDIR;
	if (isdir && !(d9_sattr & F_SUBDIR))
	  return(FALSE);
	if (!d9_dta)
	  return(TRUE);
	d = d9_dta;
	memset(&d[21], 0, 22);	/* 0..20 hold the search state */
	d[21] = isdir ? F_SUBDIR : 0;
	if (!isdir && !(st.st_mode & 0200))
	  d[21] |= F_RDONLY;
	d9_dostime((LONG)st.st_mtime, &tm, &dt);
	*(UWORD *)&d[22] = tm;
	*(UWORD *)&d[24] = dt;
	*(LONG *)&d[26] = isdir ? 0L : (LONG)st.st_size;
	for (n = 0; name[n] && n < 12; n++)	/* d9_snext: never more */
	  d[30 + n] = name[n];
	d[30 + n] = 0;
	return(TRUE);
}

/* ------------------------------------------------------------ calls */

	WORD
d9_chdir(pdrvpath)
	LPBYTE		pdrvpath;
{
	BYTE		path[D9PATH];

	d9_path(pdrvpath, path);
	if (chdir(path) < 0)
	  return(d9_err1(E_PATHNOTFND));
	return(d9_ok());
}

	WORD
d9_gdrv()
{
	d9_ok();		/* [C900] DOS clears the carry: DOS_ERR is FALSE */
	return(d9_drv);
}

/* returns the number of drives: A: and B: are there, but not ready */
	WORD
d9_sdrv(newdrv)
	WORD		newdrv;
{
	d9_ok();		/* pro_chdir tests DOS_ERR right after this */
	if (newdrv == 2 || newdrv == 3)
	  d9_drv = newdrv;
	return(4);
}

	WORD
d9_sdta(ldta)
	LPVOID		ldta;
{
	d9_ok();
	d9_dta = (BYTE *)ldta;
	return(0);
}

	WORD
d9_snext()
{
	BYTE		ent[16];
	BYTE		name[16];
	WORD		i;

	c9_dosop = 0x200;
	if (!d9_dta)
	  d9_dta = d9_dtadef;
	if ((d9_dta[0] & 0xFF) != D9MARK || d9_dta[1] < 0 || d9_dta[1] >= D9NSRCH)
	  return(d9_err1(E_NOFILES));
	d9_slot = d9_dta[1];
	d9_sfd = d9_sfdv[d9_slot];
	d9_sdir = d9_sdirv[d9_slot];
	d9_spat = d9_spatv[d9_slot];
	d9_sattr = d9_sattrv[d9_slot];
	if (d9_sfd < 0)
	  return(d9_err1(E_NOFILES));
	while (read(d9_sfd, ent, 16) == 16)
	{
	  if (ent[0] == 0 && ent[1] == 0)
	    continue;			/* free slot */
	  for (i = 0; i < 14 && ent[2 + i]; i++)
	    name[i] = ent[2 + i];
	  name[i] = 0;
	  if (i > 12)
	    continue;			/* too long for the DTA: cut short,
					 * it could name another file */
	  if (name[0] == '.' && (name[1] == 0 || (name[1] == '.' && name[2] == 0)))
	    continue;
	  if (!d9_match(d9_spat, name))
	    continue;
	  if (!d9_fill(name))
	    continue;
	  return(d9_ok());
	}
	close(d9_sfd);
	d9_sfd = d9_sfdv[d9_slot] = -1;
	d9_dta[0] = 0;
	return(d9_err1(E_NOFILES));
}

	WORD
d9_sfirst(pspec, attr)
	LPBYTE		pspec;
	WORD		attr;
{
	BYTE		path[D9PATH];
	WORD		i, slash;

	c9_dosop = 0x100;
	d9_path(pspec, path);
	if (!d9_dta)
	  d9_dta = d9_dtadef;
	/* this DTA's slot if it has one, else a free one, else slot 0 */
	if ((d9_dta[0] & 0xFF) == D9MARK && d9_dta[1] >= 0 && d9_dta[1] < D9NSRCH)
	  d9_slot = d9_dta[1];
	else
	{
	  for (d9_slot = 0; d9_slot < D9NSRCH && d9_sfdv[d9_slot] >= 0; d9_slot++)
	    ;
	  if (d9_slot >= D9NSRCH)
	    d9_slot = 0;
	}
	if (d9_sfdv[d9_slot] >= 0)
	  close(d9_sfdv[d9_slot]);
	d9_sfdv[d9_slot] = -1;
	d9_dta[0] = D9MARK;
	d9_dta[1] = d9_slot;
	d9_sdir = d9_sdirv[d9_slot];
	d9_spat = d9_spatv[d9_slot];
	slash = -1;
	for (i = 0; path[i]; i++)
	  if (path[i] == '/')
	    slash = i;
	if (slash < 0)
	{
	  strcpy(d9_sdir, ".");
	  strncpy(d9_spat, path, 15);
	}
	else
	{
	  strncpy(d9_sdir, path, slash);
	  d9_sdir[slash] = 0;
	  if (slash == 0)
	    strcpy(d9_sdir, "/");
	  strncpy(d9_spat, &path[slash + 1], 15);
	}
	d9_spat[15] = 0;
	d9_sattrv[d9_slot] = attr;
	d9_sfdv[d9_slot] = open(d9_sdir, 0);
	if (d9_sfdv[d9_slot] < 0)
	{
	  d9_dta[0] = 0;
	  return(d9_err1(E_PATHNOTFND));
	}
	if (!d9_snext())
	{
	  d9_ax = E_FILENOTFND;
	  return(FALSE);
	}
	return(TRUE);
}

	WORD
d9_open(pname, access)
	LPBYTE		pname;
	WORD		access;
{
	BYTE		path[D9PATH];
	WORD		fd;

	d9_path(pname, path);
	fd = open(path, access & 3);
	if (fd < 0)
	  return(d9_err1(E_FILENOTFND));
	d9_ok();
	return(fd);
}

	WORD
d9_create(pname, attr)
	LPBYTE		pname;
	WORD		attr;
{
	BYTE		path[D9PATH];
	WORD		fd;

	d9_path(pname, path);
	fd = creat(path, (attr & F_RDONLY) ? 0444 : 0644);
	if (fd < 0)
	  return(d9_err1(E_NOACCESS));
	d9_ok();
	return(fd);
}

	WORD
d9_close(handle)
	WORD		handle;
{
	if (close(handle) < 0)
	  return(d9_err1(E_BADHANDLE));
	return(d9_ok());
}

/* Coherent's read and write take an int count: go in pieces */
	ULONG
d9_read(handle, cnt, pbuffer)
	WORD		handle;
	ULONG		cnt;
	LPBYTE		pbuffer;
{
	LONG		done;
	WORD		n, want;

	d9_ok();
	for (done = 0L; done < cnt; done += n)
	{
	  want = (cnt - done > 16384L) ? 16384 : (WORD)(cnt - done);
	  n = read(handle, pbuffer + done, want);
	  if (n < 0)
	  {
	    d9_err1(E_BADHANDLE);
	    break;
	  }
	  if (n == 0)
	    break;
	}
	return(done);
}

	ULONG
d9_write(handle, cnt, pbuffer)
	WORD		handle;
	ULONG		cnt;
	LPBYTE		pbuffer;
{
	LONG		done;
	WORD		n, want;

	d9_ok();
	for (done = 0L; done < cnt; done += n)
	{
	  want = (cnt - done > 16384L) ? 16384 : (WORD)(cnt - done);
	  n = write(handle, pbuffer + done, want);
	  if (n <= 0)
	  {
	    d9_err1(E_NOACCESS);
	    break;
	  }
	}
	return(done);
}

	LONG
d9_lseek(handle, smode, sofst)
	WORD		handle;
	WORD		smode;
	LONG		sofst;
{
	LONG		r;

	r = lseek(handle, sofst, smode);
	if (r < 0L)
	{
	  d9_err1(E_BADHANDLE);
	  return(0L);
	}
	d9_ok();
	return(r);
}

	WORD
d9_delete(ppath)
	LPBYTE		ppath;
{
	BYTE		path[D9PATH];

	d9_path(ppath, path);
	if (unlink(path) < 0)
	  return(d9_err1(E_FILENOTFND));
	return(d9_ok());
}

	WORD
d9_rename(poname, pnname)
	LPBYTE		poname, pnname;
{
	BYTE		po[D9PATH], pn[D9PATH];

	d9_path(poname, po);
	d9_path(pnname, pn);
	if (link(po, pn) < 0)
	  return(d9_err1(E_NOACCESS));
	if (unlink(po) < 0)
	{
	  unlink(pn);			/* not moved: no second name left */
	  return(d9_err1(E_NOACCESS));
	}
	return(d9_ok());
}

/* make the . and .. of a new directory (as /bin/mkdir does); FALSE,
 * with neither left behind, if either link fails */
	MLOCAL WORD
d9_dots(path)
	BYTE		*path;
{
	BYTE		dot[D9PATH + 4], par[D9PATH];
	WORD		n;

	strcpy(dot, path);
	n = strlen(dot);
	strcpy(&dot[n], "/.");
	if (link(path, dot) < 0)
	  return(FALSE);
	strcpy(par, path);
	while (n > 0 && par[n - 1] != '/')
	  n--;
	if (n == 0)
	  strcpy(par, ".");
	else if (n == 1)
	  strcpy(par, "/");
	else
	  par[n - 1] = 0;
	strcat(dot, ".");
	if (link(par, dot) < 0)
	{
	  dot[strlen(dot) - 1] = 0;
	  unlink(dot);
	  return(FALSE);
	}
	return(TRUE);
}

/* Coherent 0.7.3 has no mkdir call: mknod makes the directory, and
 * links make its . and ..; a half-made one is taken away again */
	WORD
d9_mkdir(ppath)
	LPBYTE		ppath;
{
	BYTE		path[D9PATH];

	d9_path(ppath, path);
	if (mknod(path, S_IFDIR | 0755, 0) < 0)
	  return(d9_err1(E_NOACCESS));
	if (!d9_dots(path))
	{
	  unlink(path);
	  return(d9_err1(E_NOACCESS));
	}
	return(d9_ok());
}

/* TRUE if the directory holds nothing but . and .. (Coherent's unlink
 * would take a full one and lose what is in it) */
	MLOCAL WORD
d9_empty(path)
	BYTE		*path;
{
	BYTE		ent[16];
	WORD		fd, ok;

	if ((fd = open(path, 0)) < 0)
	  return(FALSE);
	ok = TRUE;
	while (ok && read(fd, ent, 16) == 16)
	{
	  if (ent[0] == 0 && ent[1] == 0)
	    continue;			/* free slot */
	  if (ent[2] == '.' && (ent[3] == 0 || (ent[3] == '.' && ent[4] == 0)))
	    continue;
	  ok = FALSE;
	}
	close(fd);
	return(ok);
}

/* an empty directory only: unlink its . and .., then itself; if that
 * last unlink fails, . and .. are put back */
	WORD
d9_rmdir(ppath)
	LPBYTE		ppath;
{
	BYTE		path[D9PATH], dot[D9PATH + 4];
	struct stat	st;
	WORD		n;

	d9_path(ppath, path);
	if (stat(path, &st) < 0 || (st.st_mode & S_IFMT) != S_IFDIR)
	  return(d9_err1(E_PATHNOTFND));
	if (!d9_empty(path))
	  return(d9_err1(E_NOACCESS));
	strcpy(dot, path);
	n = strlen(dot);
	strcpy(&dot[n], "/..");
	unlink(dot);
	strcpy(&dot[n], "/.");
	unlink(dot);
	if (unlink(path) < 0)
	{
	  d9_dots(path);
	  return(d9_err1(E_NOACCESS));
	}
	return(d9_ok());
}

/* F_GETMOD returns the attributes; F_SETMOD sets read-only, as chmod */
	WORD
d9_chmod(pname, func, attr)
	LPBYTE		pname;
	WORD		func, attr;
{
	BYTE		path[D9PATH];
	struct stat	st;

	d9_path(pname, path);
	if (stat(path, &st) < 0)
	  return(d9_err1(E_FILENOTFND));
	if (func == F_GETMOD)
	{
	  d9_ok();
	  d9_ax = (st.st_mode & 0200) ? 0 : F_RDONLY;
	  if ((st.st_mode & S_IFMT) == S_IFDIR)
	    d9_ax |= F_SUBDIR;
	  return(d9_ax);
	}
	if (chmod(path, (attr & F_RDONLY) ? (st.st_mode & 0555) :
			(st.st_mode | 0200)) < 0)
	  return(d9_err1(E_NOACCESS));
	return(d9_ok());
}

	WORD
d9_setdt(handle, time, date)
	WORD		handle, time, date;
{
	return(d9_ok());
}

/* dos_space: Coherent has no call for it, so read the superblock */
/* a PDP-11 order long on the disk: high word first, each word low byte first */
	MLOCAL LONG
d9_canl(p)
	BYTE		*p;
{
	return( ((LONG)(p[1] & 0xFF) << 24) | ((LONG)(p[0] & 0xFF) << 16) |
		((LONG)(p[3] & 0xFF) << 8) | (LONG)(p[2] & 0xFF) );
}

	WORD
d9_space(drv, ptotal, pavail)
	WORD		drv;
	LONG		*ptotal, *pavail;
{
	struct stat	st;
	BYTE		ent[16], dev[24], sb[512];
	WORD		fd, i, found;
	LONG		fsize, tfree;

	c9_dosop = 0x400;
	*ptotal = 0L;
	*pavail = 0L;
	/* the drive's root, then the block device that holds it */
	if (drv == 0)
	  drv = d9_drv + 1;
	if (stat(drv == 4 ? "/" : d9_root, &st) < 0)
	  return(d9_ok());
	i = st.st_dev;
	fd = open("/dev", 0);
	if (fd < 0)
	  return(d9_ok());
	found = FALSE;
	while (!found && read(fd, ent, 16) == 16)
	{
	  if (ent[0] == 0 && ent[1] == 0)
	    continue;
	  strcpy(dev, "/dev/");
	  strncpy(&dev[5], &ent[2], 14);
	  dev[19] = 0;
	  if (stat(dev, &st) == 0 && (st.st_mode & S_IFMT) == S_IFBLK &&
	      st.st_rdev == i)
	    found = TRUE;
	}
	close(fd);
	if (!found)
	  return(d9_ok());
	/* its superblock, block 1: on the disk the words are little-endian
	 * and a long is high word first (PDP-11 order); s_fsize is at 2,
	 * s_tfree at 474 (s_free[64], s_inode[100], four flags, s_time) */
	fd = open(dev, 0);
	if (fd < 0)
	  return(d9_ok());
	if (lseek(fd, 512L, 0) != 512L || read(fd, sb, 512) != 512)
	{
	  close(fd);
	  return(d9_ok());
	}
	close(fd);
	fsize = d9_canl(&sb[2]);
	tfree = d9_canl(&sb[474]);
	if (fsize <= 0L || tfree < 0L || tfree > fsize)
	  return(d9_ok());
	*ptotal = fsize * 512L;
	*pavail = tfree * 512L;
	return(d9_ok());
}

/* Coherent's malloc takes an unsigned int, so no block is over 64K */
	LPVOID
d9_alloc(nbytes)
	LONG		nbytes;
{
	BYTE		*p;

	if (nbytes <= 0L || nbytes > 32000L)
	{
	  d9_err1(E_NOMEMORY);
	  return((LPVOID)0);
	}
	p = malloc((UWORD)nbytes);
	if (p == (BYTE *)0)
	  d9_err1(E_NOMEMORY);
	else
	  d9_ok();
	return((LPVOID)p);
}

/* the most one dos_alloc can give: the Desktop sizes its buffers by it */
	LONG
d9_avail()
{
	d9_ok();
	return(32000L);
}

	WORD
d9_free(maddr)
	LPVOID		maddr;
{
	if (maddr)
	  free(maddr);
	return(d9_ok());
}

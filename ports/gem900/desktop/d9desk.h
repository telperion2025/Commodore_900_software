/*
 * d9desk.h - [C900] what the FreeGEM Desktop takes from a PC C library
 * and DOS, for Coherent 0.7.3 cc (K&R, no ANSI headers).
 *
 * The string and memory routines are the Desktop's own (d9lib.c), under
 * d9_ names: the AES linked into the same process has a strcpy and a
 * strcmp of its own with GEM's meanings, and Coherent's libc is older
 * than the ANSI set. The variable-argument calls (sprintf, fun_alert,
 * merge_str) walk their arguments on the stack (D9_VA below).
 *
 * Part of the GEM Desktop port to the Commodore 900. GPL-2.0, as FreeGEM.
 */

#define strcpy		d9_strcpy
#define strcat		d9_strcat
#define strncpy		d9_strncpy
#define strlen		d9_strlen
#define strcmp		d9_strcmp
#define strchr		d9_strchr
#define strrchr		d9_strrchr
#define strstr		d9_strstr
#define strspn		d9_strspn
#define memcpy		d9_memcpy
#define memmove		d9_memmove
#define memset		d9_memset
#define memcmp		d9_memcmp
#define sprintf		d9_sprintf
#define abs		d9_abs
#define toupper		d9_toupper

EXTERN BYTE	*d9_strcpy();
EXTERN BYTE	*d9_strcat();
EXTERN BYTE	*d9_strncpy();
EXTERN WORD	d9_strlen();
EXTERN WORD	d9_strcmp();
EXTERN BYTE	*d9_strchr();
EXTERN BYTE	*d9_strrchr();
EXTERN BYTE	*d9_strstr();
EXTERN WORD	d9_strspn();
EXTERN BYTE	*d9_memcpy();
EXTERN BYTE	*d9_memmove();
EXTERN BYTE	*d9_memset();
EXTERN WORD	d9_memcmp();
EXTERN WORD	d9_sprintf();
EXTERN WORD	d9_abs();
EXTERN WORD	d9_toupper();

/* K&R variable arguments: the address of the last named argument, then
 * step over each one; Coherent cc pushes arguments on the stack, an int
 * as 2 bytes, a long or a pointer as 4. */
typedef BYTE	*va_list;
#define va_start(ap, last)	((ap) = (BYTE *)&(last) + sizeof(last))
#define va_arg(ap, t)		(*(t *)(((ap) += sizeof(t)) - sizeof(t)))
#define va_end(ap)

/* DOS register image: only DOS_AX and DOS_ERR are used (d9dos.c) */
#define DOS_AX		d9_ax
#define DOS_ERR		d9_err
EXTERN WORD	d9_ax;
EXTERN WORD	d9_err;

#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2


/* DOS calls (d9dos.c): the counts and offsets DOS takes as longs are
 * cast here, because a K&R call passes an int as 2 bytes */
#define dos_read(h, n, p)	d9_read(h, (ULONG)(n), (LPBYTE)(p))
#define dos_write(h, n, p)	d9_write(h, (ULONG)(n), (LPBYTE)(p))
#define dos_lseek(h, m, o)	d9_lseek(h, m, (LONG)(o))
#define dos_alloc(n)		d9_alloc((LONG)(n))
#define dos_avail		d9_avail
#define dos_free		d9_free
#define dos_chdir		d9_chdir
#define dos_chmod		d9_chmod
#define dos_close		d9_close
#define dos_create		d9_create
#define dos_delete		d9_delete
#define dos_gdrv		d9_gdrv
#define dos_sdrv		d9_sdrv
#define dos_mkdir		d9_mkdir
#define dos_rmdir		d9_rmdir
#define dos_open		d9_open
#define dos_rename		d9_rename
#define dos_sdta		d9_sdta
#define dos_setdt		d9_setdt
#define dos_sfirst		d9_sfirst
#define dos_snext		d9_snext
#define dos_space		d9_space

EXTERN ULONG	d9_read(), d9_write();
EXTERN LONG	d9_lseek(), d9_avail();
EXTERN LPVOID	d9_alloc();
EXTERN WORD	d9_free(), d9_chdir(), d9_chmod(), d9_close(), d9_create();
EXTERN WORD	d9_delete(), d9_gdrv(), d9_sdrv(), d9_mkdir(), d9_rmdir();
EXTERN WORD	d9_open(), d9_rename(), d9_sdta(), d9_setdt(), d9_sfirst();
EXTERN WORD	d9_snext(), d9_space();

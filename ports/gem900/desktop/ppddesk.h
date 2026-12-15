
#define DEBUG 0

#ifndef __PACIFIC__
#define C900CC 1	/* [C900] Coherent 0.7.3 cc on the Z8001 */
#endif

#ifdef C900CC
/* [C900] No ANSI headers in Coherent 0.7.3: the Desktop's library calls
 * are declared in d9desk.h and the ones libc lacks are in d9lib.c. */
#include "d9names.h"
#else
#include <string.h>	/* strlen, strcpy etc. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <dos.h>
#endif

#ifndef SEEK_SET
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
#endif

#include "ppdgem.h"
#include "rclib.h"
#ifdef C900CC
#include "d9desk.h"
#endif

typedef LPBYTE FAR *LPLSTR;
typedef LPBIT  FAR *LPLBIT;
typedef LPTREE FAR *LPLTREE;
typedef RSHDR  FAR *LPRSHDR;

#define NOTREE ((LPTREE)-1)

#include "deskdefs.h"
#include "deskapp.h"
#include "deskfpd.h"
#include "infodef.h"
#include "deskwin.h"
#include "deskbind.h"
#include "deskprot.h"
#include "deskvars.h"
#include "desktop.h"



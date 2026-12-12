/* Some more types for PPD, to make use of its native support for long 
 * pointers, and to promote type checking
 */

#ifndef C900CC
#define FAR  far
#define NEAR near
#endif

#ifdef C900CC
typedef BYTE   *LPVOID;	/* [C900] Coherent cc has no void pointers */
typedef LPVOID *LPLPTR;
typedef BYTE   *LPBYTE;
typedef WORD   *LPWORD;
typedef LONG   *LPLONG;
typedef UWORD  *LPUWORD;
#else
#ifdef __PACIFIC__
typedef FAR VOID   *LPVOID;
typedef FAR LPVOID *LPLPTR;
typedef FAR BYTE   *LPBYTE;
typedef FAR WORD   *LPWORD;
typedef FAR LONG   *LPLONG;
typedef FAR UWORD  *LPUWORD;
#else
#define LPVOID LONG
#define LPLPTR LONG
#define LPBYTE LONG
#define LPWORD LONG
#define LPLONG LONG
#define LPUWORD LONG
#endif

#endif

#ifdef C900CC
#include "c9mach.h"
#else
#ifdef LARGE_MODEL
#include "lmachine.h"
#else
#include "smachine.h"
#endif
#endif

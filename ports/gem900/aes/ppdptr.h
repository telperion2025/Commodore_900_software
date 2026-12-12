/*
*       PPDPTR.H: True "far pointer" types for Pacific C
*
*       Copyright 1999, John Elliott
*       This software is licenced under the GNU Public License.         
*       Please see LICENSE.TXT for further information.                 
*                                                                       
*/

#ifdef C900CC
#define __PACIFIC_TYPES__
#endif
#ifdef __PACIFIC__
#define __PACIFIC_TYPES__
#endif
#ifdef __PACIFIC_TYPES__
#ifdef C900CC
typedef BYTE      *LPVOID;	/* [C900] Coherent cc has no void pointers */
#else
typedef FAR VOID   *LPVOID;
#endif
typedef FAR LPVOID *LPLPTR;
typedef FAR BYTE   *LPBYTE;
typedef FAR WORD   *LPWORD;
typedef FAR LONG   *LPLONG;
typedef FAR UWORD  *LPUWORD;
typedef FAR ULONG  *LPULONG;
#else
/* [C900] Coherent cpp has no #error: This requires Pacific C! */
#endif


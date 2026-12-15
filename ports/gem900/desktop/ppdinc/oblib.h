/*****************************************************************************/
/*   OBLIB.H Common OBLIB definitions                                        */
/*****************************************************************************/
/*                                                                           */
/*    GEM/3 Programmers Toolkit - Digital Research, Inc.                     */
/*                                                                           */
/*    Author:  Robert Schneider                                              */
/*                                                                           */
/*****************************************************************************/

#ifndef __OBLIB__
#define __OBLIB__

VOID  ob_dostate        ();
VOID  ob_undostate      ();
WORD  ob_isstate        ();
VOID  ob_doflag         ();
VOID  ob_undoflag       ();
WORD  ob_isflag         ();
VOID  ob_xywh           ();
BYTE FAR *ob_get_text   ();
VOID  ob_set_text       ();
VOID  ob_draw_dialog    ();
VOID  ob_undraw_dialog  ();

#endif /* __OBLIB__ */

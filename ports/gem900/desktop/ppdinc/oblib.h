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

VOID  ob_dostate        _();
VOID  ob_undostate      _();
WORD  ob_isstate        _();
VOID  ob_doflag         _();
VOID  ob_undoflag       _();
WORD  ob_isflag         _();
VOID  ob_xywh           _();
BYTE FAR *ob_get_text   _();
VOID  ob_set_text       _();
VOID  ob_draw_dialog    _();
VOID  ob_undraw_dialog  _();

#endif /* __OBLIB__ */

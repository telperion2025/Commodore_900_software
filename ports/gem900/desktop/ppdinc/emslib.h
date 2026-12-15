/*****************************************************************************/
/*   EMSLIB.H  -  Common EMSLIB definitions                                  */
/*****************************************************************************/
/*                                                                           */
/*    GEM/3 Programmers Toolkit - Digital Research, Inc.                     */
/*                                                                           */
/*    Author:  Robert Schneider                                              */
/*                                                                           */
/*****************************************************************************/

#ifndef __EMSLIB__
#define __EMSLIB__

WORD  ems_int           ();
WORD  ems_inst          ();
WORD  ems_errcode       ();
WORD  ems_num_page      ();
WORD  ems_free_page     ();
WORD  ems_frame_seg     ();
WORD  ems_alloc         ();
WORD  ems_map           ();
WORD  ems_free          ();
WORD  ems_version       ();
WORD  ems_save_map      ();
WORD  ems_restore_map   ();

#endif /* __EMSLIB__ */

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

WORD  ems_int           _();
WORD  ems_inst          _();
WORD  ems_errcode       _();
WORD  ems_num_page      _();
WORD  ems_free_page     _();
WORD  ems_frame_seg     _();
WORD  ems_alloc         _();
WORD  ems_map           _();
WORD  ems_free          _();
WORD  ems_version       _();
WORD  ems_save_map      _();
WORD  ems_restore_map   _();

#endif /* __EMSLIB__ */

/* JCE 3-1-1998: The single 'include' file necessary for PPD to compile 
   GEM applications.

   This file contains prototypes for all AES and VDI functions. 
*/

#ifndef __PPDGEM_H__

#define __PPDGEM_H__ 22/8/1999

#include "portab.h"	/* BYTE, WORD, LONG etc. */
#include "machine.h"	/* PPD-specific */
#include "ppddefs.h"
#include "obdefs.h"
#include "ppdgbind.h"
#include "ppdgdos.h"

#include "rclib.h"	/* PTK 3.1 functions */
#include "oblib.h"
#include "xfmlib.h"
#include "emslib.h"

typedef WORD (*AESFUNC)();
typedef WORD (*VDIFUNC)();

/* To make an object user-draw, call this function on it */

VOID ppd_userdef();

/* These functions catch INT 0xEF, allowing your program to provide a
 * substitute AES or VDI. 
 */

VOID ppd_hookon();
VOID ppd_hookoff();

/* When you have a substitute AES/VDI installed, call this function to set
 * the value it would return in AX.
 */

VOID ppd_setresult();

/* These two functions allow GEM calls from your program to be diverted to
 * other places than INT 0xEF. 
 */

AESFUNC divert_aes();
VDIFUNC divert_vdi();

WORD GEMAIN();
WORD gem();
WORD vdi();
WORD gemcheck();
WORD aescheck();

/* Prototypes for the AES functions */

WORD appl_init   ();	/* Pass in a NULL if you don't need the XBUF */
WORD appl_exit   ();
WORD appl_write  ();
WORD appl_read   ();
WORD appl_find   ();
WORD appl_tplay  ();
WORD appl_trecord();
WORD appl_bvset  ();
VOID appl_yield  ();
WORD appl_xbvget  ();
WORD appl_xbvset  ();

UWORD evnt_keybd();
WORD  evnt_button();
WORD  evnt_mouse();
WORD  evnt_mesag();
WORD  evnt_timer();
WORD  evnt_multi();
WORD evnt_dclick();
WORD evnt_event();	/* Alternative to evnt_multi */
					
WORD menu_bar();
WORD menu_icheck();
WORD menu_ienable();
WORD menu_tnormal();
WORD menu_text();
WORD menu_register();
WORD menu_unregister();

WORD objc_add();
WORD objc_delete();
WORD objc_draw();
WORD objc_find();
WORD objc_order();
WORD objc_offset();
WORD objc_edit();
WORD objc_change();
					
WORD form_do();
WORD form_exdo(); /* Implemented in the library */
WORD form_dial();
WORD form_alert();
WORD form_error();
WORD form_center();
WORD form_keybd();
WORD form_button();

WORD graf_rubbox();
WORD graf_dragbox();
WORD graf_mbox();
WORD graf_watchbox();
WORD graf_slidebox();
WORD graf_handle();
WORD graf_mouse();
VOID graf_mkstate();
/* Obsolete, for compatibility only */
WORD graf_growbox();
WORD graf_shrinkbox();

WORD scrp_read();
WORD scrp_write();
WORD scrp_clear();

WORD fsel_input();
WORD fsel_exinput();

WORD  wind_create();
WORD  wind_open  ();
WORD  wind_close ();
WORD  wind_delete();
WORD  wind_get();
WORD  wind_set();
WORD  wind_find();
WORD  wind_update();
WORD  wind_calc();
					

WORD  rsrc_load();
WORD  rsrc_free();
WORD  rsrc_gaddr();
WORD  rsrc_saddr();
WORD  rsrc_obfix();

WORD shel_read();
WORD shel_write();
WORD shel_find();
WORD shel_envrn();
WORD shel_rdef();
WORD shel_wdef();

WORD xgrf_stepcalc();
WORD xgrf_2box();

/* JCE 7-1-1998 ViewMax "set colours" call */

WORD xgrf_colour();
#define xgrf_color xgrf_colour

/* JCE 16-5-1999 ViewMAX "set desktop image" call */

WORD xgrf_dtimage();

WORD menu_click();	/* GEM/3 only */

/* JCE 24-7-1999 FreeGEM "property" calls */

WORD prop_get();
WORD prop_put();
WORD prop_del();
WORD prop_gui_get();
WORD prop_gui_set();

/* JCE 8-8-1999 "Get info" call */

WORD xapp_getinfo();

#define appl_getinfo xapp_getinfo	/* for Atari compatibility */

/* JCE 4-12-1999 "Get/set shell" calls */

WORD xshl_getshell();
WORD xshl_setshell();


/* Prototypes for the VDI functions */

WORD vro_cpyfm();
WORD vr_trnfm();

WORD v_opnwk();
WORD v_clswk();
WORD v_clrwk();
WORD v_updwk();
WORD vq_chcells();
WORD v_exit_cur();
WORD v_enter_cur();
WORD v_curup();
WORD v_curdown();
WORD v_curright();
WORD v_curleft();
WORD v_curhome();
WORD v_eeos();
WORD v_eeol();
WORD vs_curaddress();
WORD v_curtext();
WORD v_rvon();
WORD v_rvoff();
WORD vq_curaddress();
WORD vq_tabstatus();
WORD v_hardcopy();
WORD v_dspcur();
WORD v_rmcur();
WORD v_form_adv();
WORD v_output_window();
WORD v_clear_disp_list();
WORD v_bit_image();
WORD vq_scan();
WORD v_alpha_text();
WORD vs_palette();
WORD v_sound();
WORD vs_mute();
WORD vsp_film();
BOOLEAN vqp_filmname();
WORD vsc_expose();
WORD v_meta_extents();
WORD v_write_meta();
WORD vm_filename();
WORD vm_pagesize();
WORD vm_coords();
WORD vt_resolution ();
WORD vt_axis ();
WORD vt_origin ();
WORD vq_tdimensions();
WORD vt_alignment();
WORD v_pline();
WORD v_pmarker();
WORD v_gtext();
WORD v_fillarea();
WORD v_cellarray();
WORD v_bar();
WORD v_arc();
WORD v_pieslice();
WORD v_circle();
WORD v_ellipse();
WORD v_ellarc();
WORD v_ellpie();
WORD v_rbox();
WORD v_rfbox();
WORD v_justified();
WORD vqt_justified();
WORD vst_height();
WORD vst_rotation();
WORD vs_color();
WORD vsl_type();
WORD vsl_width();
WORD vsl_color();
WORD vsm_type();
WORD vsm_height();
WORD vsm_color();
WORD vst_font();
WORD vst_color();
WORD vsf_interior();
WORD vsf_style();
WORD vsf_color();
WORD vq_color();
WORD vq_cellarray();
WORD vrq_locator();
WORD vsm_locator();
WORD vrq_valuator();
WORD vsm_valuator();
WORD vrq_choice();
WORD vsm_choice();
WORD vrq_string();
WORD vsm_string();
WORD vswr_mode();
WORD vsin_mode();
WORD vql_attributes();
WORD vqm_attributes();
WORD vqf_attributes();
BOOLEAN vqt_attributes();
WORD vst_alignment();
WORD v_opnvwk();
WORD v_clsvwk();
WORD vq_extnd();
WORD v_contourfill();
WORD vsf_perimeter();
WORD v_get_pixel();
WORD vst_effects();
WORD vst_point();
WORD vsl_ends();
WORD vsc_form();
WORD vsf_udpat();
WORD vsl_udsty();
WORD vr_recfl();
WORD vqin_mode();
WORD vqt_extent();
WORD vqt_width();
WORD vex_timv();
WORD vst_load_fonts();
WORD vst_unload_fonts();
WORD vrt_cpyfm();
WORD v_show_c();
WORD v_hide_c();
WORD vq_mouse();
WORD vex_butv();
WORD vex_motv();
WORD vex_curv();
WORD vq_key_s();
WORD vs_clip();
WORD vqt_name();
WORD vqt_font_info();

/* The following functions are GEM/3 only*/

VOID v_copies();
VOID v_etext();
VOID v_orient();
VOID v_tray();

WORD v_xbit_image();
WORD vst_ex_load_fonts();

/* These appeared in the GEM PTK v3.1 */

VOID v_ps_halftone();
WORD shel_get();
WORD shel_put();
VOID v_setrgbi();
VOID v_topbot();
VOID vs_bkcolor();
VOID v_set_app_buff();
WORD v_bez_on();
WORD v_bez_off();
WORD v_bez_qual();
VOID v_pat_rotate();
VOID vs_grayoverride();
VOID v_bez();
VOID v_bezfill();

GLOBAL VOID fix_icon       ();
GLOBAL VOID trans_gimage   ();


#endif /* ndef __PPDGEM_H__ */

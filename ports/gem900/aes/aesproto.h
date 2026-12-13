/*
*       AESPROTO.H: Prototypes for AES functions, so Pacific C can 
*                  link them correctly
*
*       Copyright 1999, John Elliott
*       This software is licenced under the GNU Public License.         
*       Please see LICENSE.TXT for further information.                 
*                                                                       
*/

#ifndef __AES_H_INCLUDED__
/* [C900] Coherent cpp has no #error: Must include aes.h before aesproto.h */
#endif

#ifndef __AESPROTO_H_INCLUDED__

#define __AESPROTO_H_INCLUDED__ 27-04-1999



/* GEMASM.AS */
EXTERN VOID psetup();
EXTERN VOID usergo();
EXTERN VOID gotopgm();
EXTERN VOID savestat(); 
EXTERN VOID switchto();
EXTERN VOID dsptch();

/* GEMASYNC.C */

EXTERN VOID as_signal();
EXTERN VOID azombie();
EXTERN VOID evinsert();
EXTERN VOID takeoff();
EXTERN EVSPEC mwait();
EXTERN EVSPEC iasync();
EXTERN UWORD apret();
EXTERN EVSPEC acancel();

/* GEMGRAF.C */

EXTERN VOID gsx_setclr();

EXTERN VOID gsx_sclip();
EXTERN VOID gsx_gclip();
EXTERN WORD gsx_chkclip();
EXTERN VOID gsx_pline();
EXTERN VOID gsx_cline();
EXTERN VOID gsx_attr();
EXTERN VOID gsx_bxpts();
EXTERN VOID gsx_box();
EXTERN VOID gsx_xbox();
EXTERN VOID gsx_xcbox();
EXTERN VOID gsx_fix();
EXTERN VOID gsx_blt();
EXTERN VOID bb_screen();
EXTERN VOID gsx_trans();
EXTERN VOID gsx_start();
EXTERN VOID bb_fill();
EXTERN UWORD ch_width();
EXTERN UWORD ch_height();
EXTERN VOID gsx_tcalc();
EXTERN VOID gsx_tblt();
EXTERN VOID gsx_xline();
EXTERN VOID gr_inside();
EXTERN VOID gr_rect();
EXTERN WORD gr_just();
EXTERN VOID gr_gtext();
EXTERN VOID gr_crack();
EXTERN VOID gr_gblt();
EXTERN VOID gr_gicon();
EXTERN VOID gr_box();
EXTERN VOID gr_3dbox();
EXTERN VOID gr_3dpress();
EXTERN VOID inner_dots();
EXTERN VOID grcc_rect();
EXTERN VOID gr_clricon();
EXTERN VOID gr_dtmfdb();

/* GEMFLAG.C */
EXTERN WORD	tchange();
EXTERN VOID unsync();

/* GEMINPUT.C */
EXTERN VOID set_ctrl();
EXTERN WORD kchange();
EXTERN WORD mchange();
EXTERN WORD bchange();
EXTERN VOID b_click();
EXTERN VOID m_forkq();
EXTERN VOID b_delay();
EXTERN VOID post_keybd();

/* GEMINIT.C */

EXTERN VOID ini_dlongs();
#if I8086
	EXTERN WORD sizeglo();
#endif
#if MC68K
	EXTERN LONG size_theglo();
#endif
EXTERN WORD sizeuda();
EXTERN VOID ev_init();
EXTERN PD *iprocess();
EXTERN VOID fs_start();
#if SINGLACC
	EXTERN VOID sndcli();
	EXTERN VOID ldaccs();
#endif

EXTERN VOID sh_addpath();
EXTERN VOID sh_init();
EXTERN VOID gem_main();
EXTERN VOID all_run();
EXTERN VOID sh_desk();
EXTERN WORD hex_dig();
EXTERN VOID scan_2();
EXTERN VOID sh_rdinf();

/* GEMFMALT.C */
EXTERN VOID fm_strbrk();
EXTERN VOID fm_parse();
EXTERN VOID fm_build();
WORD fm_alert();


/* GEMDOS.C */
EXTERN VOID dos_func();
EXTERN VOID dos_chdir();
EXTERN WORD dos_gdir();
EXTERN WORD dos_gdrv();
EXTERN WORD dos_sdrv();
EXTERN VOID dos_term();
EXTERN VOID dos_sdta();
EXTERN LPVOID dos_gdta();
EXTERN WORD dos_gpsp();
EXTERN WORD dos_spsp();
EXTERN WORD dos_sfirst();
EXTERN WORD dos_snext();
EXTERN WORD dos_create();
EXTERN WORD dos_open();
EXTERN WORD dos_close();
EXTERN WORD dos_delete();
EXTERN WORD dos_read();
EXTERN WORD dos_write();
EXTERN LONG dos_lseek();
EXTERN VOID dos_exec();
EXTERN WORD dos_wait();
EXTERN LPVOID dos_alloc();
EXTERN LONG dos_avail();
EXTERN WORD dos_free();
EXTERN WORD dos_rename();
EXTERN WORD dos_getticks();	/* Get seconds & centiseconds from clock */

#if MULTIAPP
	EXTERN WORD dos_stblk();
#endif


/* GEMAPLIB.C */
EXTERN WORD     ap_init();
EXTERN VOID     ap_rdwr();
EXTERN WORD     ap_find();
EXTERN VOID     ap_tplay();
EXTERN WORD     ap_trecd();
EXTERN VOID     ap_exit();
EXTERN WORD		xa_getinfo();

/* GEMEVLIB.C */
EXTERN WORD 	ev_block();
EXTERN UWORD 	ev_button();
EXTERN UWORD 	ev_mouse();
EXTERN VOID     ev_timer();
EXTERN WORD     ev_multi();
EXTERN WORD     ev_dclick();

/* GEMMNLIB.C */
EXTERN UWORD 	do_chg();
EXTERN WORD find_shortcut();
EXTERN VOID	menu_keys();

/* GEMOBJOP.C */

/* Type of routine to pass to everyobj() */
typedef VOID (*EVERYOP)();

EXTERN LPBYTE obaddr();
EXTERN BYTE ob_sst();
EXTERN VOID everyobj();
EXTERN WORD get_par();


/* GEMOBLIB.C */
EXTERN VOID 	ob_draw();
EXTERN WORD		ob_find();
EXTERN VOID		ob_add();
EXTERN VOID		ob_delete();
EXTERN VOID		ob_order();
EXTERN VOID		ob_change();
EXTERN UWORD	ob_fs();
EXTERN VOID		ob_offset();
EXTERN VOID		just_draw();
EXTERN VOID		ob_highlight();

/* XSTATE.C (overflow from GEMOBLIB) */
EXTERN VOID  xstate();
EXTERN VOID  draw_hilite();
EXTERN VOID ystate();

/* GEMOBED.C */
EXTERN VOID ob_getsp();
EXTERN VOID ob_center();
EXTERN WORD scan_to_end();
EXTERN WORD find_pos();
EXTERN VOID pxl_rect();
EXTERN VOID curfld();
EXTERN WORD instr();
EXTERN WORD check();
EXTERN VOID ob_stfn();
EXTERN WORD ob_delit();
EXTERN WORD ob_edit();
EXTERN VOID ob_actxywh();
EXTERN VOID ob_relxywh();

/* GEMFMLIB.C */
EXTERN WORD		fm_show();
EXTERN VOID 	fm_own();
EXTERN WORD		fm_inifld();
EXTERN WORD		fm_keybd();
EXTERN WORD 	fm_button();
EXTERN WORD		fm_do();
EXTERN WORD 	fm_dial();
EXTERN WORD 	fm_show();
EXTERN WORD 	eralert();	
EXTERN WORD		fm_error();
EXTERN WORD 	fm_alert();

/* GEMGRLIB.C */
EXTERN WORD gr_stilldn();
EXTERN VOID gr_setup();
EXTERN VOID gr_clamp();
EXTERN VOID gr_scale();
EXTERN VOID gr_stepcalc();
EXTERN VOID gr_xor();
EXTERN VOID gr_draw();
EXTERN WORD gr_wait();
EXTERN VOID gr_rubwind();
EXTERN VOID gr_rubbox();
EXTERN VOID gr_dragbox();
EXTERN VOID gr_2box();
EXTERN VOID gr_movebox();
#if GROWBOX
	EXTERN VOID gr_growbox();
	EXTERN VOID gr_shrinkbox();
#endif
EXTERN WORD gr_watchbox();
EXTERN WORD gr_slidebox();
EXTERN WORD gr_mkstate();


/* GEMSCLIB.C */
EXTERN WORD sc_clrd();
EXTERN WORD sc_read();
EXTERN WORD sc_write();
EXTERN WORD sc_clear();


/* GEMFSLIB.C */
EXTERN WORD		fs_exinput();

/* GEMWMLIB.C */
VOID w_nilit();
VOID w_obadd();
VOID w_setup();
WORD *w_getxptr();
VOID w_getsize();
VOID w_setsize();
VOID w_adjust();
VOID w_hvassign3d();
VOID w_hvassign();
WORD do_walk();
VOID w_drawdesk();
VOID w_cpwalk();
VOID w_clipdraw();
VOID w_strchg();
VOID w_barcalc();
VOID w_bldbar();
WORD w_top();
VOID w_setactive();
WORD w_bldactive();
VOID ap_sendmsg();
VOID w_redraw();
WORD w_mvfix();
WORD w_move();
VOID w_update();
VOID w_setmen();
VOID w_newmenu();
#if SINGLAPP
	VOID w_menufix();
#endif
#if MULTIAPP
	VOID w_menufix();
#endif
WORD w_clswin();
VOID oldwfix();
VOID newwfix();
WORD w_windfix();
WORD draw_change();
VOID w_owns();
WORD w_union();
VOID wm_start();
WORD wm_create();
VOID wm_opcl();
VOID wm_open();
VOID wm_close();
VOID wm_delete();
VOID wm_get();
WORD wm_gsizes();
VOID wm_mktop();
VOID wm_set();
WORD wm_find();
VOID wm_update();
VOID wm_calc();
WORD change_desktop();



/* GEMRSLIB.C */
EXTERN WORD rs_gaddr();
EXTERN WORD rs_saddr();
EXTERN WORD		rs_load();
EXTERN WORD     rs_free();
EXTERN WORD 	rs_obfix();
EXTERN BYTE *   rs_str();

/* GEMSHLIB.C */
EXTERN WORD 	sh_read();
EXTERN WORD     sh_write();
EXTERN WORD     sh_get();
EXTERN WORD     sh_put();
EXTERN WORD     sh_find();
EXTERN WORD		sh_envrn();
EXTERN VOID     sh_rdef();
EXTERN VOID     sh_wdef();

EXTERN WORD		xs_getshell();
EXTERN WORD		xs_setshell();

/* GSX2.AS */
EXTERN VOID     gsx2();
EXTERN WORD		mul_div();
EXTERN UWORD 	umul_div();
EXTERN VOID		i_ptsin();
EXTERN VOID 	i_intin();
EXTERN VOID 	i_ptsout();
EXTERN VOID 	i_intout();
EXTERN VOID	 	i_ptr();
EXTERN VOID		i_ptr2();

/* Pacific doesn't let you "overload" (WORD, WORD) and (LONG) */

EXTERN VOID		i_lptr1();
EXTERN VOID		i_lptr1l();
EXTERN VOID		m_lptr2();


/* OPTIMIZE.C */
EXTERN WORD		sound();
EXTERN WORD 	bit_num();
EXTERN VOID		rc_constrain();
EXTERN VOID		rc_union();
EXTERN WORD		rc_intersect();
EXTERN WORD 	mid();
EXTERN BYTE		*strscn();
EXTERN BYTE 	*strcat();
EXTERN VOID		fmt_str();
EXTERN VOID		unfmt_str();
EXTERN VOID		fs_sset();
EXTERN VOID		inf_sset();
EXTERN VOID		fs_sget();
EXTERN VOID		inf_sget();
EXTERN VOID		inf_fldset();
EXTERN WORD		inf_gindex();
EXTERN WORD		inf_what();
EXTERN VOID 	merge_str();
EXTERN WORD		wildcmp();
EXTERN VOID		ins_char();
EXTERN BYTE		*op_gname();


/* GEMDOSIF.AS */
EXTERN WORD 	drawrat();
EXTERN VOID 	__DOS();
EXTERN WORD     __EXEC();
EXTERN VOID		cli();	
EXTERN VOID		sti();
EXTERN VOID 	supret();
EXTERN VOID		takeerr();
EXTERN VOID		giveerr();
EXTERN VOID		takecpm();
EXTERN VOID		givecpm();
EXTERN VOID 	retake();
EXTERN VOID	    cpmcod();
EXTERN VOID 	setdsss();
EXTERN UWORD	far_call();
EXTERN LONG	ptol();
EXTERN BYTE	*ltop();
EXTERN WORD		far_bcha();
EXTERN WORD 	far_mcha();
EXTERN VOID		justretf();
EXTERN WORD 	ini_idle();
EXTERN VOID		idle();

/* OPTIMOPT.AS */

EXTERN BYTE toupper();
EXTERN VOID r_get();
EXTERN VOID r_set();
EXTERN WORD rc_equal();
EXTERN VOID rc_copy();
EXTERN UWORD inside();
EXTERN WORD min();
EXTERN WORD max();
EXTERN BYTE toupper();
EXTERN BYTE *scasb();
EXTERN VOID movs();
EXTERN VOID bfill();
EXTERN WORD strlen();
EXTERN WORD strcmp();
EXTERN WORD strchk();
EXTERN BYTE *strcpy();

/* LARGE.AS */

EXTERN LONG HW();
EXTERN UWORD LHIWD();
EXTERN WORD LSTRLEN();
EXTERN LONG LLCS();
EXTERN LONG LLDS();
EXTERN LONG LLSS();
EXTERN WORD LWCOPY();
EXTERN BYTE LBCOPY();
EXTERN WORD LBWMOV();
EXTERN WORD LSTCPY();

/* GEMSTART.AS */

EXTERN WORD pgmld();


/* GEMDISP.C */
EXTERN VOID forkq();
EXTERN VOID disp_act();
EXTERN VOID mwait_act();
EXTERN VOID forker();
EXTERN VOID chkkbd();
EXTERN VOID schedule();


/* GEMPD.C */
EXTERN PD *fpdnm();
EXTERN PD *pstart();
EXTERN PD *pd_index();
EXTERN PD *getpd();
EXTERN VOID p_nameit();
EXTERN VOID insert_process();

/* GEMQUEUE.C */

EXTERN VOID doq();
EXTERN VOID aqueue();


/* GEMWRECT.C */
EXTERN VOID  or_start();
EXTERN ORECT *get_orect();
EXTERN ORECT *mkpiece();
EXTERN ORECT *brkrct();
EXTERN VOID mkrect();
EXTERN VOID newrect();

/* GEMMNLIB.C */
EXTERN VOID rect_change();
EXTERN VOID mn_init();
EXTERN WORD mn_getda();
EXTERN VOID menu_fixup();
EXTERN UWORD do_chg();
EXTERN WORD menu_set();
EXTERN VOID menu_sr();
EXTERN WORD menu_sub();
EXTERN WORD menu_down();
EXTERN WORD mn_do();
EXTERN VOID mn_bar();

#if SINGLAPP
	VOID mn_clsda();
#endif

WORD mn_register();
VOID mn_unregister();
#if MULTIAPP
	WORD mn_ppdtoid();
#endif

/* GEMCTRL.C */

EXTERN VOID ct_msgup();
EXTERN VOID hctl_window();
EXTERN VOID hctl_rect();
EXTERN VOID ct_chgown();
EXTERN VOID ct_mouse();
#if MULTIAPP
	EXTERN VOID hctl_mesag();
#endif
EXTERN VOID ctlmgr();

/* GEMGSXIF.C */

typedef WORD (*MBFUNC)();

EXTERN ULONG gsx_mcalc();
EXTERN VOID gsx_malloc();
EXTERN VOID gsx_mfree();
EXTERN VOID gsx_mret();
EXTERN VOID gsx_ncode();
EXTERN VOID gsx_1code();
EXTERN VOID gsx_init();
EXTERN VOID gsx_exec();
EXTERN VOID gsx_graphic();
EXTERN VOID gsx_wsopen();
EXTERN VOID gsx_wsclose();
EXTERN VOID ratinit();
EXTERN VOID ratexit();
EXTERN VOID bb_set();
EXTERN VOID bb_save();
EXTERN VOID bb_restore();
EXTERN VOID gsx_setmb();
EXTERN VOID gsx_resetmb();
EXTERN WORD gsx_tick();
EXTERN VOID gsx_mfset();
EXTERN VOID gsx_mxmy();
EXTERN WORD gsx_button();
EXTERN WORD gsx_kstate();
EXTERN VOID gsx_moff();
EXTERN VOID gsx_mon();
EXTERN WORD gsx_char();
EXTERN ULONG gsx_gbufflen();
EXTERN VOID v_opnwk();
EXTERN VOID v_pline();
EXTERN VOID vst_clip();
EXTERN VOID vst_height();
EXTERN VOID vr_recfl();
EXTERN VOID vro_cpyfm();
EXTERN VOID vrt_cpyfm();
EXTERN VOID vrn_trnfm();
EXTERN VOID vsl_width();

#define vsf_interior( x )	gsx_1code(S_FILL_STYLE, x)
#define vsl_type( x )		gsx_1code(S_LINE_TYPE, x)
#define vsf_style( x )		gsx_1code(S_FILL_INDEX, x)
#define vsf_color( x )		gsx_1code(S_FILL_COLOR, x)
#define vsl_udsty( x )		gsx_1code(ST_UD_LINE_STYLE, x)


/* GEMCICON.C */
VOID	render_bmp();
VOID	render_ico();

/* GEMPROP.C */
WORD prop_get();
WORD prop_put();
WORD prop_gui_set();
WORD prop_gui_get();


#if DEBUG

	EXTERN VOID TRACE();	/* Output $-terminated string */
	EXTERN VOID ophex();	/* Output hex integer */
	EXTERN BYTE TRCHAR();	/* Output character */
	EXTERN BYTE TRKEY();	/* Get keypress */
	EXTERN VOID border();	/* Set border */

#endif /* DEBUG */

#if EMSDESK

/* GEMEMSIF.AS */
VOID	EMS_Free();
BYTE	EMS_Map();
WORD	EMS_Alloc();
BYTE	EMS_Init();
WORD	EMS_Check();
WORD	EMS_Avail();

/* "Special" ob_spec which puts the desktop image in EMS
 *
 * We can't use FFFFFFFFL because an ob_spec of 0xFFFFFFFFL is
 * exactly equivalent to setting the HIDDEN flag on an object.
 */ 
#define DTMFDB_EMS_SPEC	0xFFFFFFFEL

#endif

/*

GEMSUPER.C
GEMGSXIF.C
GEMDOS.C
MULL.C
UNTITLED.C
DEBUG.C
GEMBASE.C
*/
#endif /* ndef __AESPROTO_H_INCLUDED__ */




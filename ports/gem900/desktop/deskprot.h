
/* deskapp.c */
ANODE *app_afind();
EXTERN VOID	app_tran();
EXTERN WORD app_save();
BYTE *save_str();
VOID app_detect();
WORD app_getfh();
BYTE *app_parse();
BYTE *scan_2();
BYTE *save_2();
VOID strlcpy();
VOID strlcat();
VOID lstlcpy();

/* desktop.c */
WORD hndl_msg();
WORD hndl_kbd();
WORD hndl_button();
VOID wind_setl();
VOID cnx_put();

ANODE *i_find();
WORD hndl_menu();
WORD act_chkobj();
VOID r_set();
VOID r_get();
WNODE *win_ith();
VOID men_list();

/* deskdir.c */
VOID show_hide();

WORD d_doop();

/* deskgraf.c */

WORD gsx_sclip();
VOID gsx_gclip();
VOID gsx_xline();
VOID gsx_pline();
VOID gsx_attr();
VOID gsx_fix();
VOID gsx_blt();
VOID bb_screen();
VOID gsx_trans();
VOID gsx_start();
VOID gsx_tblt();
VOID bb_fill();

/* deskapp.c */
BYTE get_defdrv();
BYTE app_blddesk();
ANODE *app_alloc();
void   app_free();
BYTE *scan_str();
WORD app_start();

/* desk1.c */
WORD true_closewnd();
WORD fun_close();
VOID show_dial();
VOID snap_disk();
WORD desk1_drag();


/* deskact.c */
WORD act_chg();
VOID act_bsclick();
WORD act_bdown();
VOID act_allchg();

/* deskdir.c */
VOID add_fname();
VOID del_fname();
WORD d_errmsg();
WORD par_chk();
WORD dir_op();
BYTE *scan_slsh();

/* deskdraw.c */
VOID draw_fld();


/* deskfpd.c */
VOID fn_init();
VOID pn_init();
VOID fpd_start();
WORD fpd_bldspec();
VOID fpd_parse();
FNODE *fpd_ofind();
BYTE  *fpd_elist();
VOID fn_free();
VOID fl_free();
FNODE *fn_alloc();
PNODE *pn_alloc();
VOID pn_free();
VOID pn_close();
PNODE *pn_open();
WORD pn_fcomp();
WORD pn_comp();
FNODE *pn_sort();
WORD pn_folder();
WORD pn_desktop();
WORD pn_active();

/* deskfun.c */
WORD fun_alert();
VOID fun_msg();
VOID fun_rebld();
WORD fun_mkdir();
WORD fun_op();
WORD fun_wdst();
WORD fun_disk();
VOID fun_drag();
VOID fun_del();
WORD cmp_names();


/* deskgsx.c */
VOID gsx_vopen();
VOID gsx_vclose();

/* deskif.c */
VOID gsx_moff();
VOID gsx_mon();

/* deskinf.c */
WORD inf_show();
WORD inf_file();
WORD inf_folder();
WORD inf_disk();
WORD dr_code();
WORD inf_pref();
WORD opn_appl();


/* deskins.c */
WORD is_installed();
WORD ins_disk();
VOID ob_relxywh();
VOID ob_actxywh();
WORD ins_app();
VOID ins_posdisk();

/* deskobj.c */
VOID obj_init();
VOID obj_wfree();
WORD obj_walloc();
WORD obj_ialloc();

/* deskpro.c */

VOID pro_chcalc();
WORD pro_chdir();
WORD pro_cmd();
WORD pro_run();
WORD pro_exec();
WORD pro_exit();

/* deskrsrc.c */
VOID rsrc_init();
BYTE *ini_str();

/* desksupp.c */
LPICON get_spec();
VOID do_wopen();
WORD do_diropen();
WORD do_info();
WORD alert_s();
WORD menu_item_to_alert_s();

VOID desk_clear();
VOID desk_verify();
WORD do_wredraw();
VOID get_xywh();
LPICON get_spec();
VOID do_xyfix();
VOID do_wopen();
VOID do_wfull();
WORD do_aopen();
WORD do_dopen();
VOID do_fopen();
WORD do_open();
WORD do_info();
VOID romerr();
VOID do_format();
VOID do_chkall();

/* desktype.c */
WORD do_type();

/* deskwin.c */
LPBYTE win_iname();
VOID win_sname();
VOID win_bldview();
WORD do_wredraw();
WORD create_window();


VOID win_view();
VOID win_start();
VOID win_free();
WNODE *win_alloc();
WNODE *win_find();
VOID win_top();
WNODE *win_ontop();
WORD win_cnt();
WNODE *win_ith();
VOID win_ocalc();
VOID win_icalc();
VOID win_blt();
/*VOID win_slide(WORD wh, WORD sl_value); // DESKTOP v1.2 has 2 sliders... */
VOID win_slide(WORD wh, WORD sl_value, WORD vertical);
VOID win_arrow();
VOID win_srtall();
VOID win_bdall();
VOID win_shwall();
WORD win_isel();
LPBYTE win_iname();
VOID win_sname();
VOID win_sinfo();

/* optimize.c */

/* use v_sound() WORD sound(WORD isfreq, WORD freq, WORD dura); */
WORD bit_num();
VOID rc_union    ();
VOID rc_constrain();
WORD rc_intersect();
WORD mid();
BYTE *strscn();
VOID fmt_str();
VOID unfmt_str();
VOID fs_sset();
VOID inf_sset();
VOID fs_sget();
VOID inf_sget();
VOID inf_fldset();
WORD inf_gindex();
WORD inf_what();
VOID merge_v();
VOID merge_str();
WORD wildcmp();
VOID ins_char();

/* optimopt.a86 */
UWORD inside();

WORD wmax();
WORD wmin();

/* deskosif.a86 */
VOID takedos();
VOID takekey();
VOID takevid();

VOID givedos();
VOID givekey();
VOID givevid();

WORD desk_sound();

char   *scasb();
VOID dos_label();
WORD dos_dtype();
BOOLEAN cd_isdrvcd ();
#if DEBUG
WORD form_valert();
WORD dbg();
VOID crashdump();
VOID debugbreak();
#endif




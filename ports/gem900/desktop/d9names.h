/*
 * d9names.h - [C900] the Desktop's external names that the AES also
 * uses. The Desktop is linked into the AES process (segld), where one
 * name is one symbol, so the Desktop's own get a dk_ prefix.
 * Made by listing the symbols both define (host nm over both trees);
 * remake it when either side gains a global.
 *
 * Part of the GEM Desktop port to the Commodore 900. GPL-2.0, as FreeGEM.
 */

#define LSTCPY          dk_LSTCPY
#define bb_fill         dk_bb_fill
#define bb_screen       dk_bb_screen
#define bit_num         dk_bit_num
#define fmt_str         dk_fmt_str
#define fs_sget         dk_fs_sget
#define fs_sset         dk_fs_sset
#define gl_dst          dk_gl_dst
#define gl_fis          dk_gl_fis
#define gl_font         dk_gl_font
#define gl_handle       dk_gl_handle
#define gl_hbox         dk_gl_hbox
#define gl_hchar        dk_gl_hchar
#define gl_hclip        dk_gl_hclip
#define gl_height       dk_gl_height
#define gl_hptschar     dk_gl_hptschar
#define gl_hschar       dk_gl_hschar
#define gl_lcolor       dk_gl_lcolor
#define gl_mode         dk_gl_mode
#define gl_ncols        dk_gl_ncols
#define gl_nplanes      dk_gl_nplanes
#define gl_nrows        dk_gl_nrows
#define gl_patt         dk_gl_patt
#define gl_rcenter      dk_gl_rcenter
#define gl_rfull        dk_gl_rfull
#define gl_rmenu        dk_gl_rmenu
#define gl_rscreen      dk_gl_rscreen
#define gl_rzero        dk_gl_rzero
#define gl_src          dk_gl_src
#define gl_tcolor       dk_gl_tcolor
#define gl_wbox         dk_gl_wbox
#define gl_wchar        dk_gl_wchar
#define gl_wclip        dk_gl_wclip
#define gl_width        dk_gl_width
#define gl_wptschar     dk_gl_wptschar
#define gl_wschar       dk_gl_wschar
#define gl_xclip        dk_gl_xclip
#define gl_yclip        dk_gl_yclip
#define global          dk_global
#define gsx_attr        dk_gsx_attr
#define gsx_blt         dk_gsx_blt
#define gsx_fix         dk_gsx_fix
#define gsx_gclip       dk_gsx_gclip
#define gsx_moff        dk_gsx_moff
#define gsx_mon         dk_gsx_mon
#define gsx_sclip       dk_gsx_sclip
#define gsx_start       dk_gsx_start
#define gsx_tblt        dk_gsx_tblt
#define gsx_trans       dk_gsx_trans
#define gsx_xline       dk_gsx_xline
#define hex_dig         dk_hex_dig
#define inf_fldset      dk_inf_fldset
#define inf_gindex      dk_inf_gindex
#define inf_sget        dk_inf_sget
#define inf_sset        dk_inf_sset
#define inf_what        dk_inf_what
#define ins_char        dk_ins_char
#define inside          dk_inside
#define merge_str       dk_merge_str
#define mid             dk_mid
#define ob_actxywh      dk_ob_actxywh
#define ob_relxywh      dk_ob_relxywh
#define r_get           dk_r_get
#define r_set           dk_r_set
#define rc_constrain    dk_rc_constrain
#define rc_union        dk_rc_union
#define scan_2          dk_scan_2
#define scasb           dk_scasb
#define strscn          dk_strscn
#define unfmt_str       dk_unfmt_str
#define wildcmp         dk_wildcmp
#define v_pline         dk_v_pline
#define vr_recfl        dk_vr_recfl
#define vro_cpyfm       dk_vro_cpyfm
#define vrt_cpyfm       dk_vrt_cpyfm
#define vsl_width       dk_vsl_width
#define vst_height      dk_vst_height

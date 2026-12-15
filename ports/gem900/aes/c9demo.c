/*
 * c9demo.c - the first GEM application on the C900: a menu bar, an
 * alert, and a Quit item. It stands in for the Desktop (the shell runs
 * it as DESKTOP.APP) until the Desktop itself is ported.
 *
 * It calls the AES the way any GEM program does, through a parameter
 * block (control, global, int_in, int_out, addr_in, addr_out). On a PC
 * the block's address goes to the AES with int 0EFh; here the program
 * is linked into the AES process, so it calls super() directly.
 *
 * The menu tree is built in C, in character units, and rsrc_obfix
 * turns it into pixels, as with a tree from a resource file.
 *
 * Part of the GEM AES port to the Commodore 900. GPL-2.0, as FreeGEM.
 */

#ifndef __PACIFIC__
#define C900CC 1
#endif
#include "portab.h"
#include "machine.h"
#include "obdefs.h"

EXTERN VOID	super();
EXTERN LONG	ptol();

/* ------------------------------------------------------- bindings */

MLOCAL WORD	c_control[5];
MLOCAL WORD	c_global[15];
MLOCAL WORD	c_intin[16];
MLOCAL WORD	c_intout[7];
MLOCAL BYTE	*c_addrin[3];
MLOCAL BYTE	*c_addrout[1];
MLOCAL BYTE	*c_pb[6];

	MLOCAL WORD
c_aes(op, nin, nout, nain)
	WORD		op, nin, nout, nain;
{
	c_control[0] = op;
	c_control[1] = nin;
	c_control[2] = nout;
	c_control[3] = nain;
	c_control[4] = 0;
	c_pb[0] = (BYTE *)c_control;
	c_pb[1] = (BYTE *)c_global;
	c_pb[2] = (BYTE *)c_intin;
	c_pb[3] = (BYTE *)c_intout;
	c_pb[4] = (BYTE *)c_addrin;
	c_pb[5] = (BYTE *)c_addrout;
	super(c_pb);
	return(c_intout[0]);
}

	MLOCAL WORD
c9d_appl_init()
{
	c_addrin[0] = (BYTE *)0;
	return( c_aes(10, 0, 1, 0) );
}

	MLOCAL WORD
c9d_appl_exit()
{
	return( c_aes(19, 0, 1, 0) );
}

	MLOCAL WORD
c9d_evnt_mesag(buf)
	WORD		*buf;
{
	c_addrin[0] = (BYTE *)buf;
	return( c_aes(23, 0, 1, 1) );
}

	MLOCAL WORD
c9d_menu_bar(tree, show)
	OBJECT		*tree;
	WORD		show;
{
	c_intin[0] = show;
	c_addrin[0] = (BYTE *)tree;
	return( c_aes(30, 1, 1, 1) );
}

	MLOCAL WORD
c9d_menu_tnormal(tree, title, normal)
	OBJECT		*tree;
	WORD		title, normal;
{
	c_intin[0] = title;
	c_intin[1] = normal;
	c_addrin[0] = (BYTE *)tree;
	return( c_aes(33, 2, 1, 1) );
}

	MLOCAL WORD
c9d_form_alert(button, str)
	WORD		button;
	BYTE		*str;
{
	c_intin[0] = button;
	c_addrin[0] = str;
	return( c_aes(52, 1, 1, 1) );
}

	MLOCAL WORD
c9d_graf_mouse(form)
	WORD		form;
{
	c_intin[0] = form;
	c_addrin[0] = (BYTE *)0;
	return( c_aes(78, 1, 1, 1) );
}

	MLOCAL WORD
c9d_rsrc_obfix(tree, obj)
	OBJECT		*tree;
	WORD		obj;
{
	c_intin[0] = obj;
	c_addrin[0] = (BYTE *)tree;
	return( c_aes(114, 1, 1, 1) );
}

/* ----------------------------------------------------------- menu */

#define T_DESK		3
#define T_FILE		4
#define I_ABOUT		7
#define I_QUIT		16
#define NOBJ		17

MLOCAL OBJECT	menu[NOBJ];

MLOCAL BYTE	s_desk[] = " Desk ";
MLOCAL BYTE	s_file[] = " File ";
MLOCAL BYTE	s_about[] = "  About GEM on the C900... ";
MLOCAL BYTE	s_line[] = "---------------------------";
MLOCAL BYTE	s_acc[] = "  Desk Accessory  ";
MLOCAL BYTE	s_quit[] = "  Quit  ";

MLOCAL BYTE	a_hello[] =
  "[1][GEM 3.0 AES|on the Commodore 900|under Coherent 0.7.3][  OK  ]";
MLOCAL BYTE	a_about[] =
  "[1][FreeGEM AES 3.0, GPL|Ported to the Z8001 with|Coherent's own cc][  OK  ]";

	MLOCAL VOID
ob(i, next, head, tail, type, flags, state, spec, x, y, w, h)
	WORD		i, next, head, tail, type, flags, state;
	LONG		spec;
	WORD		x, y, w, h;
{
	menu[i].ob_next = next;
	menu[i].ob_head = head;
	menu[i].ob_tail = tail;
	menu[i].ob_type = type;
	menu[i].ob_flags = flags;
	menu[i].ob_state = state;
	menu[i].ob_spec = spec;
	menu[i].ob_x = x;
	menu[i].ob_y = y;
	menu[i].ob_width = w;
	menu[i].ob_height = h;
}

/* positions in characters; a high byte adds pixels, as RCS writes them */
	MLOCAL VOID
mkmenu()
{
	WORD		i;

	ob(0, -1, 1, 5, G_IBOX, NONE, NORMAL, 0L, 0, 0, 128, 50);
	ob(1, 5, 2, 2, G_BOX, NONE, NORMAL, 0x1100L, 0, 0, 128, 0x0201);
	ob(2, 1, 3, 4, G_IBOX, NONE, NORMAL, 0L, 2, 0, 12, 0x0301);
	ob(3, 4, -1, -1, G_TITLE, NONE, NORMAL, ptol(s_desk), 0, 0, 6, 0x0301);
	ob(4, 2, -1, -1, G_TITLE, NONE, NORMAL, ptol(s_file), 6, 0, 6, 0x0301);
	ob(5, 0, 6, 15, G_IBOX, NONE, NORMAL, 0L, 0, 0x0301, 128, 19);
	ob(6, 15, 7, 14, G_BOX, NONE, NORMAL, 0x00FF1100L, 2, 0, 27, 8);
	ob(7, 8, -1, -1, G_STRING, NONE, NORMAL, ptol(s_about), 0, 0, 27, 1);
	ob(8, 9, -1, -1, G_STRING, NONE, DISABLED, ptol(s_line), 0, 1, 27, 1);
	for (i = 9; i <= 14; i++)
	  ob(i, i == 14 ? 6 : i + 1, -1, -1, G_STRING, NONE, NORMAL,
	     ptol(s_acc), 0, i - 7, 27, 1);
	ob(15, 5, 16, 16, G_BOX, NONE, NORMAL, 0x00FF1100L, 8, 0, 8, 1);
	ob(16, 15, -1, -1, G_STRING, LASTOB, NORMAL, ptol(s_quit), 0, 0, 8, 1);
	for (i = 0; i < NOBJ; i++)
	  c9d_rsrc_obfix(menu, i);
}

	WORD
c9_demo()
{
	WORD		msg[8];
	WORD		done;

	c9d_appl_init();
	c9d_graf_mouse(0);			/* ARROW */
	mkmenu();
	c9d_menu_bar(menu, 1);
	c9d_form_alert(1, a_hello);
	for (done = FALSE; !done; )
	{
	  c9d_evnt_mesag(msg);
	  if (msg[0] != 10)		/* MN_SELECTED */
	    continue;
	  if (msg[4] == I_QUIT)
	    done = TRUE;
	  else if (msg[4] == I_ABOUT)
	    c9d_form_alert(1, a_about);
	  c9d_menu_tnormal(menu, msg[3], 1);
	}
	c9d_menu_bar(menu, 0);
	c9d_appl_exit();
	return(0);
}

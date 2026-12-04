/* @(#)fm_xutil.c 1.17 93/06/28 SMI	 */

/*
 *	(c) Copyright 1989 Sun Microsystems, Inc. Sun design patents 
 *	pending in the U.S. and foreign countries. See LEGAL NOTICE 
 *	file for terms of the license.
 */

#include <xview_private/fm_impl.h>
#include <X11/Xatom.h>

/*
 * This call should be replaced by XSetWMhints when the X/NeWS server adds
 * the message field to the XWMHints.
 */
Xv_private void
frame_setwmhints(display, w, wmhints)
    Display        *display;
    XID             w;
    XWMHints       *wmhints;
{
    unsigned long hints_property[9];

    hints_property[0] = (unsigned long) wmhints->flags;
    hints_property[1] = (unsigned long) wmhints->input;
    hints_property[2] = (unsigned long) wmhints->initial_state;
    hints_property[3] = wmhints->icon_pixmap;
    hints_property[4] = wmhints->icon_window;
    hints_property[5] = (unsigned long) wmhints->icon_x;
    hints_property[6] = (unsigned long) wmhints->icon_y;
    hints_property[7] = wmhints->icon_mask;
    hints_property[8] = wmhints->window_group;

    XChangeProperty(display, w, XA_WM_HINTS, XA_WM_HINTS, 32,
		    PropModeReplace, (unsigned char *) hints_property, 9);
}

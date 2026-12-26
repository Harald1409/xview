/*
 * K&R style XView program: sets attributes and compares what comes back.
 * Compiled twice, with the attribute lists ended by 0 and by NULL.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/textsw.h>
#include <xview/svrimage.h>

#ifndef END
#define END 0
#endif

Frame frame;
Panel panel;
Panel_item text, slider, list, choice;
Textsw textsw;
int bad;

check_int(name, got, want) char *name; int got, want;
{
    printf("%-12s got %d, want %d\n", name, got, want);
    if (got != want) bad++;
}

check_str(name, got, want) char *name, *got, *want;
{
    printf("%-12s got \"%s\", want \"%s\"\n", name, got ? got : "(null)", want);
    if (!got || strcmp(got, want)) bad++;
}

/* An icon is an array of shorts, the leftmost dot is the highest bit. */
unsigned short dots[4] = { 0x8000, 0x0001, 0x00ff, 0x1234 };

check_image()
{
    Display *dpy = (Display *) xv_get(frame, XV_DISPLAY);
    Server_image image;
    XImage *xi;
    int x, y, row;

    image = xv_create(XV_NULL, SERVER_IMAGE, XV_WIDTH, 16, XV_HEIGHT, 4,
	SERVER_IMAGE_DEPTH, 1, SERVER_IMAGE_BITS, dots, END);
    xi = XGetImage(dpy, (Pixmap) xv_get(image, XV_XID), 0, 0, 16, 4, 1, XYPixmap);
    for (y = 0; y < 4; y++) {
	for (row = 0, x = 0; x < 16; x++)
	    row = row << 1 | (XGetPixel(xi, x, y) & 1);
	check_int("image row", row, (int) dots[y]);
    }
}

Notify_value finish(client, which) Notify_client client; int which;
{
    char buf[200];

    check_str("label", (char *) xv_get(frame, FRAME_LABEL), "values");
    check_str("footer", (char *) xv_get(frame, FRAME_LEFT_FOOTER), "left foot");
    check_str("text", (char *) xv_get(text, PANEL_VALUE), "hello 1991");
    check_int("slider min", (int) xv_get(slider, PANEL_MIN_VALUE), -50);
    check_int("slider", (int) xv_get(slider, PANEL_VALUE), -17);
    check_int("choice", (int) xv_get(choice, PANEL_VALUE), 2);
    check_int("list rows", (int) xv_get(list, PANEL_LIST_NROWS), 4);
    check_str("list row 2", (char *) xv_get(list, PANEL_LIST_STRING, 2), "gamma");
    check_int("selected", (int) xv_get(list, PANEL_LIST_SELECTED, 1), 1);
    check_int("length", (int) xv_get(textsw, TEXTSW_LENGTH), 40);
    memset(buf, 0, sizeof buf);
    xv_get(textsw, TEXTSW_CONTENTS, 0, buf, 40);
    check_str("contents", buf, "The quick brown fox\njumps over the dog.\n");
    check_image();
    printf("%d wrong\n", bad);
    exit(bad ? 1 : 0);
}

main(argc, argv) int argc; char **argv;
{
    struct itimerval t;

    xv_init(XV_INIT_ARGC_PTR_ARGV, &argc, argv, END);
    frame = xv_create(XV_NULL, FRAME, FRAME_LABEL, "values",
	XV_WIDTH, 520, XV_HEIGHT, 430, FRAME_SHOW_FOOTER, TRUE,
	FRAME_LEFT_FOOTER, "left foot", END);
    panel = xv_create(frame, PANEL, XV_HEIGHT, 250,
	PANEL_LAYOUT, PANEL_VERTICAL, END);
    text = xv_create(panel, PANEL_TEXT, PANEL_LABEL_STRING, "Name:",
	PANEL_VALUE_DISPLAY_LENGTH, 20, PANEL_VALUE, "hello 1991", END);
    slider = xv_create(panel, PANEL_SLIDER, PANEL_LABEL_STRING, "Level:",
	PANEL_MIN_VALUE, -50, PANEL_MAX_VALUE, 50, PANEL_VALUE, -17,
	PANEL_SLIDER_WIDTH, 150, END);
    choice = xv_create(panel, PANEL_CHOICE, PANEL_LABEL_STRING, "Colour:",
	PANEL_CHOICE_STRINGS, "red", "green", "blue", END,
	PANEL_VALUE, 2, END);
    list = xv_create(panel, PANEL_LIST, PANEL_LIST_DISPLAY_ROWS, 3,
	PANEL_LIST_WIDTH, 120,
	PANEL_LIST_STRINGS, "alpha", "beta", "gamma", "delta", END,
	PANEL_LIST_SELECT, 1, TRUE, END);
    textsw = xv_create(frame, TEXTSW, WIN_BELOW, panel, XV_X, 0, END);
    textsw_insert(textsw, "The quick brown fox\njumps over the dog.\n", 40);
    memset(&t, 0, sizeof t);
    t.it_value.tv_sec = 2;
    notify_set_itimer_func(frame, finish, ITIMER_REAL, &t, NULL);
    xv_main_loop(frame);
    return 2;
}

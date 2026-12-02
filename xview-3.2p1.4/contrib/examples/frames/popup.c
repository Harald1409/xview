/*
 * popup.c -- popup a frame and allow the user to interact with
 * the new popup frame.
 */
#include <xview/xview.h>
#include <xview/panel.h>

Frame frame;     /* top level application base-frame */
Frame subframe;  /* subframe (FRAME_CMD) is a child of frame */

int main(int argc, char *argv[])
{
    Panel panel;
    int show_cmd_frame(Panel_item item, Event *event);
    int pushed(Panel_item item, Event *event);

    xv_init(XV_INIT_ARGC_PTR_ARGV, &argc, argv, NULL);

    /* Create base frame */
    frame = (Frame)xv_create((Xv_opaque)NULL, FRAME,
        FRAME_LABEL, argv[0],
        NULL);

    /* Install a panel and a panel button */
    panel = (Panel)xv_create(frame, PANEL, NULL);
    (void) xv_create(panel, PANEL_BUTTON,
        PANEL_LABEL_STRING, "Hello",
        PANEL_NOTIFY_PROC,  show_cmd_frame,
        NULL);

    /* Create the command frame -- not displayed until XV_SHOW is set */
    subframe = (Frame)xv_create(frame, FRAME_CMD,
        FRAME_LABEL,         "Popup",
        NULL);

    /* Command frames have panels already created by default -- get it */
    panel = (Panel)xv_get(subframe, FRAME_CMD_PANEL);
    (void) xv_create(panel, PANEL_BUTTON,
        PANEL_LABEL_STRING,  "Push Me",
        PANEL_NOTIFY_PROC,   pushed,
        NULL);

    xv_main_loop(frame);
    return 0;
}

/* Called when base frame's button is pushed -- show/raise subframe */
int show_cmd_frame(Panel_item item, Event *event)
{
    xv_set(subframe, XV_SHOW, TRUE, NULL);
    return XV_OK;
}

/* Called when command frame's button is pushed */
int pushed(Panel_item item, Event *event)
{
    printf("Hello world.\n");

    /* Check to see if the pushpin is in -- if not, close frame */
/*    if ((int)xv_get(subframe, FRAME_CMD_PUSHPIN_IN) == FALSE) */
    if ((int)xv_get(subframe, FRAME_CMD_PIN_STATE) == FRAME_CMD_PIN_OUT)
        xv_set(subframe, XV_SHOW, FALSE, NULL);
    return XV_OK;
}

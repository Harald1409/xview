#include <xview/xview.h>

int main(void)
{
    Frame frame;
    frame = (Frame)xv_create((Xv_opaque)NULL, FRAME, NULL);
    xv_main_loop(frame);
    return 0;
}

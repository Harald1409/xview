/*
 * lateflush.c - make a rare moment certain: XFlush() reads the events that
 * arrive while it writes. Here it always waits for them. A program that then
 * waits on the connection, without a look at Xlib's queue, misses a click.
 * Loaded with LD_PRELOAD by the test "clicks".
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <unistd.h>
#include <X11/Xlib.h>

int XFlush(Display *dpy)
{
    int (*flush)(Display *) = (int (*)(Display *))dlsym(RTLD_NEXT, "XFlush");
    int r = flush(dpy);

    usleep(30000);
    XEventsQueued(dpy, QueuedAfterReading);
    return r;
}

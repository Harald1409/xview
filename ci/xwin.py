#!/usr/bin/python3
"""xwin.py find       print the id of the program window that is on the screen
xwin.py close ID   ask that window to close, like the window manager does"""
import ctypes
import re
import subprocess
import sys


def output(*cmd):
    return subprocess.run(cmd, capture_output=True, text=True).stdout


def find():
    tree = output('xwininfo', '-root', '-tree')
    for wid in dict.fromkeys(re.findall(r'^\s+(0x[0-9a-f]+)', tree, re.M)):
        prop = output('xprop', '-id', wid, 'WM_STATE', 'WM_CLASS')
        # olvwm has windows of its own: the virtual desktop
        if 'window state: Normal' in prop and not re.search('virtual|vdm|olvwm', prop, re.I):
            print(int(wid, 16))
            return


class ClientMessage(ctypes.Structure):
    _fields_ = [('type', ctypes.c_int), ('serial', ctypes.c_ulong),
                ('send_event', ctypes.c_int), ('display', ctypes.c_void_p),
                ('window', ctypes.c_ulong), ('message_type', ctypes.c_ulong),
                ('format', ctypes.c_int), ('data', ctypes.c_long * 5),
                ('pad', ctypes.c_long * 24)]


def close(wid):
    x = ctypes.CDLL('libX11.so.6')
    x.XOpenDisplay.restype = ctypes.c_void_p
    x.XInternAtom.restype = ctypes.c_ulong
    x.XInternAtom.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int]
    x.XSendEvent.argtypes = [ctypes.c_void_p, ctypes.c_ulong, ctypes.c_int,
                             ctypes.c_long, ctypes.c_void_p]
    x.XSync.argtypes = [ctypes.c_void_p, ctypes.c_int]
    d = x.XOpenDisplay(None)
    e = ClientMessage(type=33, window=wid, format=32)
    e.message_type = x.XInternAtom(d, b'WM_PROTOCOLS', 0)
    e.data[0] = x.XInternAtom(d, b'WM_DELETE_WINDOW', 0)
    x.XSendEvent(d, wid, 0, 0, ctypes.byref(e))
    x.XSync(d, 0)


if sys.argv[1] == 'find':
    find()
else:
    close(int(sys.argv[2]))

#!/bin/bash
# Test what ci/build.sh built, on virtual X servers:
#  - values that a program sets come back unchanged
#  - the programs start, take input and close, under olwm and olvwm
#  - a click that arrives while a program writes is not lost
#  - no example program crashes
# The programs look for their files in /usr/openwin, which becomes a link to
# the installed tree. It must not exist already.
CI=$(cd "$(dirname "$0")" && pwd); OUT=$(dirname "$CI")/ci-out; LOG=$OUT/logs
ulimit -n 1024
export OPENWINHOME=/usr/openwin HELPPATH=/usr/openwin/lib/help LC_ALL=C.UTF-8
export PATH=/usr/openwin/bin:$PATH LD_LIBRARY_PATH=/usr/openwin/lib SHELL=/bin/bash

# start an X server and a window manager: session DISPLAY-NUMBER WM LOG-NAME
session() {
    export DISPLAY=:$1
    Xvfb $DISPLAY -noreset -screen 0 1100x800x24 -nolisten tcp > "$LOG/$3-xvfb.txt" 2>&1 & XPID=$!
    for i in $(seq 50); do xdpyinfo > /dev/null 2>&1 && break; sleep .2; done
    $2 > "$LOG/$3-wm.txt" 2>&1 & WPID=$!
    sleep 1.5
}
end_session() {
    kill $WPID 2>/dev/null; finish $WPID
    kill $XPID 2>/dev/null; wait $XPID 2>/dev/null
}

# wait for the window of PID and print its id
window() {
    for i in $(seq ${2:-60}); do
        w=$(timeout 5 python3 -I "$CI/xwin.py" find)
        [ -n "$w" ] && { echo $w; return; }
        kill -0 $1 2>/dev/null || return
        sleep .2
    done
}

# wait up to 8 seconds for PID to end and set RC
finish() {
    for i in $(seq 40); do kill -0 $1 2>/dev/null || break; sleep .2; done
    if kill -0 $1 2>/dev/null; then kill -KILL $1; wait $1 2>/dev/null; RC=hangs
    else wait $1 2>/dev/null; RC=$?; fi
}

test_values() {     # NAME END
    if ! gcc -g -std=gnu89 -fcommon -w -DEND=$2 -I/usr/openwin/include -I/usr/include/tirpc \
        "$CI/values.c" -o "$OUT/values-$1" -L/usr/openwin/lib -lxview -lolgx -lX11 \
        > "$LOG/values-$1.txt" 2>&1; then echo "FAIL values $1: does not compile"; return; fi
    session $3 olwm values-$1
    timeout 30 "$OUT/values-$1" >> "$LOG/values-$1.txt" 2>&1; r=$?
    [ $r = 0 ] && echo "ok values, lists ended by $2" || echo "FAIL values, lists ended by $2: rc=$r"
    end_session
}

test_program() {    # DISPLAY-NUMBER WM PROGRAM
    n=$2-$3; session $1 $2 $n
    $3 > "$LOG/$n.txt" 2>&1 & P=$!
    w=$(window $P)
    if [ -z "$w" ]; then echo "FAIL $n: no window"; kill -KILL $P 2>/dev/null; end_session; return; fi
    sleep 1
    timeout 5 xdotool mousemove --window $w 120 90 click 1
    timeout 10 xdotool type --delay 20 'ls /usr; hello'
    timeout 5 xdotool key Return key BackSpace
    timeout 5 xdotool mousedown 3 sleep .4 mousemove_relative 20 40 sleep .2 mouseup 3
    sleep .5
    if ! kill -0 $P 2>/dev/null; then finish $P; echo "FAIL $n: ended while in use, rc=$RC"
    else
        timeout 5 python3 -I "$CI/xwin.py" close $w; finish $P
        # textedit asks before it throws the typed text away
        if [ $3 = textedit ] && [ $RC = hangs ]; then echo "ok $n"
        elif [ "$RC" = 0 ]; then echo "ok $n"
        else echo "FAIL $n: rc=$RC after closing the window"; fi
    fi
    kill -0 $WPID 2>/dev/null || echo "FAIL $n: $2 died"
    end_session
}

# A click that stays unnoticed freezes the pointer: XView grabs the select button.
# Not with textedit: its caret blinks and wakes it up.
test_clicks() {     # DISPLAY-NUMBER
    if ! gcc -shared -fPIC "$CI/lateflush.c" -o "$OUT/lateflush.so" -ldl > "$LOG/clicks.txt" 2>&1
    then echo "FAIL clicks: does not compile"; return; fi
    session $1 olwm clicks
    LD_PRELOAD=$OUT/lateflush.so "$OUT/examples/canvas_event" >> "$LOG/clicks.txt" 2>&1 & P=$!
    w=$(window $P); r=ok
    [ -n "$w" ] || r="FAIL clicks: no window"
    sleep 1
    for i in $(seq 25); do
        [ "$r" = ok ] || break
        timeout 5 xdotool mousemove --window $w $((40+i*7)) $((30+i%6*20)) click 1
        timeout 5 xdotool mousemove 1090 $((700+i)) sleep .3
        timeout 5 xdotool getmouselocation | grep -q '^x:1090 ' || r="FAIL clicks: the pointer is frozen after click $i"
    done
    kill -0 $P 2>/dev/null || r="FAIL clicks: canvas_event ended"
    [ "$r" = ok ] && echo "ok clicks" || echo "$r"
    kill $P 2>/dev/null; finish $P; end_session
}

test_example() {    # DISPLAY-NUMBER PROGRAM
    session $1 olwm ex-$2
    cd "$OUT/exdata"; A=
    case $2 in bitmap|image) A=arrow.bm;; ntfy_pipe) A=cat;; esac
    "$OUT/examples/$2" $A > "$LOG/ex-$2.txt" 2>&1 < /dev/null & P=$!
    w=$(window $P 15)
    [ -n "$w" ] && { sleep .4; timeout 5 xdotool mousemove --window $w 40 40 click 1 sleep .2; }
    kill $P 2>/dev/null; finish $P
    case $RC in     # 132 to 139: illegal instruction, abort, bus error, segmentation fault
        132|134|135|136|139) echo "FAIL example $2: crash, rc=$RC";;
        *) echo "ok example $2 (rc=$RC${w:+, window})";;
    esac
    end_session
}

case $1 in
    values)  test_values "$2" "$3" "$4"; exit;;
    program) test_program "$2" "$3" "$4"; exit;;
    clicks)  test_clicks "$2"; exit;;
    example) test_example "$2" "$3"; exit;;
esac

[ -s "$OUT/root/usr/openwin/lib/libxview.so" ] || { echo "run ci/build.sh first"; exit 1; }
if [ ! /usr/openwin -ef "$OUT/root/usr/openwin" ]; then
    [ -e /usr/openwin ] && { echo "/usr/openwin exists already"; exit 1; }
    ln -sfn "$OUT/root/usr/openwin" /usr/openwin || exit 1
fi

n=20
{
    echo values zero 0 11; echo values null NULL 12; echo clicks 13
    for wm in olwm olvwm; do for p in textedit cmdtool shelltool props clock; do
        n=$((n+1)); echo program $n $wm $p; done; done
    for p in $(ls "$OUT/examples"); do n=$((n+1)); echo example $n $p; done
} > "$OUT/tests"
xargs -L1 -P"$(nproc)" timeout -k 5 120 "$CI/test.sh" < "$OUT/tests" 2>/dev/null | tee "$LOG/results.txt" | grep -v '^ok example'

ok=$(grep -c '^ok' "$LOG/results.txt"); all=$(wc -l < "$OUT/tests")
windows=$(grep -c 'window)' "$LOG/results.txt")
echo "$ok of $all tests passed on $(uname -m) (examples: $(grep -c '^ok example' "$LOG/results.txt"), with a window: $windows)"
# a few examples have no window or are slow to show it, but not many
[ "$windows" -ge 80 ] || { echo "FAIL: too few examples opened a window"; exit 1; }
[ "$ok" = "$all" ] && ! grep -q '^FAIL' "$LOG/results.txt"

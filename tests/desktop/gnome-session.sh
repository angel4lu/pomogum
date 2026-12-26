#!/bin/bash
# Runs a command inside a separate, invisible GNOME session, so the real desktop is never touched.
#   gnome-session.sh SCALE command [arguments]      for example: gnome-session.sh 1.5 bash check.sh
# Inside, $BUNNY_HOME is an empty folder for the test, `shell_eval CODE` runs code in GNOME Shell, and `set_scale SCALE` changes the scale.
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
if [ "${1:-}" != --inside ]; then
    command -v gnome-shell >/dev/null && command -v dbus-run-session >/dev/null || { echo "gnome-shell is not installed: skipped"; exit 77; }
    BUNNY_HOME=$(mktemp -d); export BUNNY_HOME
    # desktop helpers can outlive the session: stop everything that was started with this folder, and nothing else
    clean() {
        local p
        for p in $(grep -lsz "^BUNNY_HOME=$BUNNY_HOME$" /proc/[0-9]*/environ); do p=${p#/proc/}; kill "${p%/environ}" 2>/dev/null; done
        sleep .2
        rm -rf "$BUNNY_HOME"
    }
    trap clean EXIT
    mkdir -p "$BUNNY_HOME"/{config,data,cache,state}; mkdir -m 700 "$BUNNY_HOME/run"
    env -u DISPLAY -u WAYLAND_DISPLAY -u XAUTHORITY \
        XDG_CONFIG_HOME="$BUNNY_HOME/config" XDG_DATA_HOME="$BUNNY_HOME/data" XDG_CACHE_HOME="$BUNNY_HOME/cache" \
        XDG_STATE_HOME="$BUNNY_HOME/state" XDG_RUNTIME_DIR="$BUNNY_HOME/run" GSETTINGS_BACKEND=keyfile \
        timeout "${BUNNY_TIMEOUT:-55}" dbus-run-session bash "$0" --inside "$@" 2>"$BUNNY_HOME/errors"
    exit $?
fi
shift; SCALE=$1; shift
shell_eval() { gdbus call --session --dest org.gnome.Shell --object-path /org/gnome/Shell --method org.gnome.Shell.Eval "$1"; }
export -f shell_eval
set_scale() {
python3 - "$1" <<'P'
import sys
from gi.repository import Gio, GLib
bus = Gio.bus_get_sync(Gio.BusType.SESSION)
def call(method, args=None):
    return bus.call_sync('org.gnome.Mutter.DisplayConfig', '/org/gnome/Mutter/DisplayConfig', 'org.gnome.Mutter.DisplayConfig', method, args, None, 0, -1, None).unpack()
serial, monitors, _, _ = call('GetCurrentState')
mode = monitors[0][1][0]
scale = min(mode[5], key=lambda s: abs(s - float(sys.argv[1])))
call('ApplyMonitorsConfig', GLib.Variant('(uua(iiduba(ssa{sv}))a{sv})', (serial, 1, [(0, 0, scale, 0, True, [(monitors[0][0][0], mode[0], {})])], {})))
P
}
export -f set_scale
gsettings set org.gnome.mutter experimental-features "['scale-monitor-framebuffer','xwayland-native-scaling']"
gsettings set org.gnome.desktop.background picture-uri ''
gsettings set org.gnome.desktop.background primary-color '#dcd8df'
gsettings set org.gnome.desktop.background color-shading-type solid
gsettings set org.gnome.shell welcome-dialog-last-shown-version 999
gnome-shell --headless --unsafe-mode --virtual-monitor 3456x2160 --wayland-display bunny-test >"$BUNNY_HOME/shell.log" 2>&1 &
SHELL_PID=$!
for _ in $(seq 60); do shell_eval 1 2>/dev/null | grep -q true && break; sleep .25; done
export WAYLAND_DISPLAY=bunny-test
DISPLAY=$(grep -oE 'X11 display[^:]*:[0-9]+' "$BUNNY_HOME/shell.log" | grep -oE ':[0-9]+' | tail -1); export DISPLAY
XAUTHORITY=$(ls "$XDG_RUNTIME_DIR"/.mutter-Xwaylandauth* 2>/dev/null | head -1); export XAUTHORITY
set_scale "$SCALE"
shell_eval 'Main.overview.hide(); 1' >/dev/null; sleep 1
"$@"; RESULT=$?
kill $SHELL_PID; wait $SHELL_PID 2>/dev/null
exit $RESULT

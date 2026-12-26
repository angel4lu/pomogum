#!/bin/bash
# Checks the real window inside gnome-session.sh:  gnome-session.sh 1.5 bash window-check.sh PROGRAM [top]
APP=$1
cat > "$BUNNY_HOME/behind.py" <<'P'
# a full-screen window that writes a line for each click it gets
import gi
gi.require_version('Gtk', '4.0')
from gi.repository import Gtk
def start(app):
    window = Gtk.ApplicationWindow(application=app, title='Behind', maximized=True)
    click = Gtk.GestureClick()
    click.connect('pressed', lambda *_: print('click', flush=True))
    window.add_controller(click)
    window.present()
app = Gtk.Application(application_id='test.behind')
app.connect('activate', start)
app.run()
P
FAILED=0
check() { if [ "$2" = "$3" ]; then echo "ok    $1"; else echo "FAIL  $1: expected $3, got $2"; FAILED=1; fi; }
value() { shell_eval "$1" | sed -E "s/^\(true, '\"?(.*[^\"])\"?'\)$/\1/"; }
rect() { value '(r=>[r.x,r.y,r.width,r.height].join(" "))(global.bunny().get_buffer_rect())'; }
button() { shell_eval "global.mouse.notify_button(global.get_current_time()*1000,1,$1)" >/dev/null; }
point() { shell_eval "(()=>{const r=global.bunny().get_buffer_rect(),c=r.width/118;global.mouse.notify_absolute_motion(global.get_current_time()*1000,r.x+c*$1,r.y+c*$2)})()" >/dev/null; sleep .1; }
click() { point "$1" "$2"; button 1; sleep .05; button 0; sleep .3; }
clicks() { grep -c click "$BUNNY_HOME/behind.log"; }
top() { value 'global.display.sort_windows_by_stacking(global.get_window_actors().map(a=>a.meta_window)).at(-1).title'; }

python3 "$BUNNY_HOME/behind.py" >"$BUNNY_HOME/behind.log" 2>&1 & BEHIND=$!
for _ in $(seq 30); do value 'global.display.focus_window?.title' | grep -q Behind && break; sleep .2; done
mkdir -p "$XDG_CONFIG_HOME/pomodoro-bunny"
printf '[General]\nposition=@Point(600 300)\n' > "$XDG_CONFIG_HOME/pomodoro-bunny/settings.ini"
"$APP" & BUNNY=$!
shell_eval 'global.bunny=()=>global.get_window_actors().map(a=>a.meta_window).find(w=>/bunny/i.test(w.title));global.mouse=imports.gi.Clutter.get_default_backend().get_default_seat().create_virtual_device(0);1' >/dev/null
for _ in $(seq 30); do value 'global.bunny()?.title' | grep -q Bunny && break; sleep .2; done
sleep .5

beside() { # clicks beside the ears must reach the window behind, clicks on the bunny must not
    local a b c
    a=$(clicks); click 3 18; click 115 40; b=$(clicks); click 48 100; c=$(clicks)
    check "$1: clicks beside the bunny pass through" $((b - a)) 2
    check "$1: a click on the bunny does not" $((c - b)) 0
    check "$1: on top" "$(top)" "Pomodoro Bunny"
}
if [ "$2" = top ]; then
# up against the panel: the head reaches it, not the empty part above
drag() { point 48 100; button 1; for _ in $(seq 12); do shell_eval "(()=>{const [x,y]=global.get_pointer();global.mouse.notify_absolute_motion(global.get_current_time()*1000,x,y+($1))})()" >/dev/null; sleep .05; done; button 0; sleep .8; }
PANEL=$(value 'global.bunny().get_work_area_current_monitor().y')
drag -60
read -r _ Y4 W4 _ <<<"$(rect)"
check "it can be dragged up until the head touches the panel" $((Y4 + 14 * W4 / 118)) "$PANEL"
kill $BUNNY; wait $BUNNY 2>/dev/null
"$APP" & BUNNY=$!; sleep 1.5
check "and it opens there again" "$(rect | cut -d' ' -f2)" "$Y4"
beside "at the top"
kill $BUNNY $BEHIND
exit $FAILED
fi

check "does not take the keyboard" "$(value 'global.display.focus_window?.title')" Behind
read -r X Y W H <<<"$(rect)"
echo "      place and size: $X $Y $W $H"
beside closed
shell_eval '(()=>{global.bunny().get_buffer_rect();return 1})()' >/dev/null
point 48 100; button 1
for _ in 1 2 3 4 5 6; do shell_eval '(()=>{const [x,y]=global.get_pointer();global.mouse.notify_absolute_motion(global.get_current_time()*1000,x+40,y+10)})()' >/dev/null; sleep .05; done
button 0; sleep .8
read -r X2 Y2 _ _ <<<"$(rect)"
check "dragging moves it" "$([ $((X2 - X)) -ge 150 ] && [ $((Y2 - Y)) -ge 30 ] && echo yes)" yes
grep -q '^position=' "$XDG_CONFIG_HOME/pomodoro-bunny/settings.ini"; check "the place is remembered" $? 0
click 86 90; sleep .4
read -r X3 Y3 _ H3 <<<"$(rect)"
check "the tummy opens" "$([ "$H3" -gt "$H" ] && echo yes)" yes
check "opening does not move it" "$X3 $Y3" "$X2 $Y2"
beside open
"$APP"; check "a second start only shows the first" "$(value 'global.get_window_actors().filter(a=>/bunny/i.test(a.meta_window.title)).length')" 1
kill $BUNNY; wait $BUNNY 2>/dev/null
"$APP" & BUNNY=$!; sleep 1.5
check "it opens where it was, with the list open" "$(rect | cut -d' ' -f1,2,4)" "$X2 $Y2 $H3"
kill $BUNNY $BEHIND
exit $FAILED

#!/bin/bash
# Checks the real window inside gnome-session.sh:  gnome-session.sh 1.5 bash window-check.sh PROGRAM [top|panel]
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
printf '[General]\nposition=@Point(600 300)\nsize=%s\n' "$([ "$2" ] && echo 100 || echo 150)" > "$XDG_CONFIG_HOME/pomodoro-bunny/settings.ini"
if [ "$2" = panel ]; then  # the shortcuts need the app to be installed, and the icon needs Ubuntu's extension
    [ -d /usr/share/gnome-shell/extensions/ubuntu-appindicators@ubuntu.com ] || exit 77
    gsettings set org.gnome.shell enabled-extensions "['ubuntu-appindicators@ubuntu.com']"
    mkdir -p "$XDG_DATA_HOME/applications"
    sed "s|^Exec=.*|Exec=$APP|" "$(dirname "$0")/../../assets/io.github.pomodoro_bunny.PomodoroBunny.desktop" > "$XDG_DATA_HOME/applications/io.github.pomodoro_bunny.PomodoroBunny.desktop"
fi
"$APP" & BUNNY=$!
shell_eval 'global.bunny=()=>global.get_window_actors().map(a=>a.meta_window).find(w=>/^Pomodoro Bunny$/.test(w.title));global.mouse=imports.gi.Clutter.get_default_backend().get_default_seat().create_virtual_device(0);1' >/dev/null
for _ in $(seq 30); do value 'global.bunny()?.title' | grep -q Bunny && break; sleep .2; done
sleep .5

beside() { # clicks beside the ears must reach the window behind, clicks on the bunny must not
    local a b c
    a=$(clicks); click 3 18; click 115 40; b=$(clicks); click 48 100; c=$(clicks)
    check "$1: clicks beside the bunny pass through" $((b - a)) 2
    check "$1: a click on the bunny does not" $((c - b)) 0
    check "$1: on top" "$(top)" "Pomodoro Bunny"
}
if [ "$2" = panel ]; then
shown() { value 'global.bunny()&&!global.bunny().minimized?"shown":"hidden"'; }
shell_eval 'global.keys=imports.gi.Clutter.get_default_backend().get_default_seat().create_virtual_device(1);global.press=(...k)=>{const t=()=>global.get_current_time()*1000;k.forEach(c=>global.keys.notify_key(t(),c,1));k.reverse().forEach(c=>global.keys.notify_key(t(),c,0))};1' >/dev/null
keys() { shell_eval "global.press($1)" >/dev/null; sleep .8; }
item() { gdbus call --session --dest org.kde.StatusNotifierWatcher --object-path /StatusNotifierWatcher --method org.freedesktop.DBus.Properties.Get org.kde.StatusNotifierWatcher RegisteredStatusNotifierItems | grep -oE ':[0-9.]+' | head -1; }
menu() { gdbus call --session --dest "$ITEM" --object-path /MenuBar --method com.canonical.dbusmenu."$@"; }
words() { menu GetLayout 0 1 '["label"]' | grep -oE "'label': <'[^']*'" | sed "s/.*<'//; s/'//" | paste -sd'|'; }
choose() { # an entry of the panel menu
    local id; id=$(menu GetLayout 0 1 '["label"]' | grep -oE "\([0-9]+, \{[^}]*'label': <'$1'" | grep -oE '[0-9]+' | head -1)
    menu Event "$id" clicked '<int32 0>' 0 >/dev/null; sleep .8
}
state() { sed -E 's/.*"state": ?"([a-z]*)".*/\1/' <(tr -d '\n' < "$XDG_STATE_HOME/pomodoro-bunny/timer.json"); }
sleep 1.5
for _ in $(seq 20); do value 'global.display.focus_window?.title' | grep -q Shortcut && break; sleep .3; done
[ "$BUNNY_SHOT" ] && eval "$BUNNY_SHOT"
# the button Add, in the desktop's window about the shortcuts
shell_eval '(()=>{const r=global.display.focus_window.get_frame_rect();global.mouse.notify_absolute_motion(global.get_current_time()*1000,r.x+r.width-34,r.y+21)})()' >/dev/null; sleep .3
button 1; sleep .05; button 0; sleep 1
shell_eval 'global.get_window_actors().map(a=>a.meta_window).find(w=>w.title=="Behind").activate(global.get_current_time());1' >/dev/null; sleep .4
ITEM=$(item); PLACE=$(rect)
check "the menu" "$(words)" "Focus, 25:00|Hide bunny|Start|Quit"
keys 29,56,48; check "Ctrl+Alt+B in another app hides the bunny" "$(shown)" hidden
keys 29,56,25; check "Ctrl+Alt+P starts, also while it is hidden" "$(state) $(shown)" "running hidden"
check "the menu follows" "$(words | cut -d'|' -f2-)" "Show bunny|Pause|Quit"
choose "Pause"; check "the menu pauses at once" "$(state)" paused
choose "Show bunny"; check "the menu shows it again, where it was" "$(shown) $(rect)" "shown $PLACE"
gdbus call --session --dest "$ITEM" --object-path /StatusNotifierItem --method org.kde.StatusNotifierItem.Activate 0 0 >/dev/null; sleep .8
check "a double click hides it" "$(shown)" hidden
keys 29,56,48; check "Ctrl+Alt+B shows it, where it was" "$(shown) $(rect)" "shown $PLACE"
keys 29,56,48; choose Quit; check "Quit shows the bunny, to ask first" "$(shown) $(kill -0 $BUNNY && echo runs)" "shown runs"
[ "$BUNNY_SHOT" ] && { point 3 -20; shell_eval 'Main.panel.statusArea[Object.keys(Main.panel.statusArea).find(k=>/appindicator/.test(k))].menu.open();1' >/dev/null; sleep 1.5; eval "$BUNNY_SHOT"; }
kill $BUNNY; wait $BUNNY 2>/dev/null
touch "$BUNNY_HOME/log.md"; printf 'logOn=true\nlogFile=%s\n' "$BUNNY_HOME/log.md" >> "$XDG_CONFIG_HOME/pomodoro-bunny/settings.ini"
NOW=$(date +%s%3N)
printf '{"state":"asking","type":"focus","name":"","minutes":25,"endsAt":0,"remaining":0,"startedAt":%s,"endedAt":%s,"focusDone":1,"gum":true}' $((NOW - 1500000)) "$NOW" > "$XDG_STATE_HOME/pomodoro-bunny/timer.json"
"$APP" & BUNNY=$!; sleep 2.5
check "the desktop does not ask about the shortcuts again" "$(value 'global.get_window_actors().some(a=>/Shortcut/.test(a.meta_window.title))')" false
keys 29,56,48; check "the shortcuts work after a restart" "$(shown)" hidden
keys 29,56,25; check "with an open log question, Ctrl+Alt+P shows the bunny and starts nothing" "$(shown) $(state)" "shown asking"
kill $BUNNY $BEHIND
exit $FAILED
fi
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
check "150% would not fit, so it opens at 125%" "$W" $((118 * 8 * 10 / 16))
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
"$APP"; check "a second start only shows the first" "$(value 'global.get_window_actors().filter(a=>/^Pomodoro Bunny$/.test(a.meta_window.title)).length')" 1
kill $BUNNY; wait $BUNNY 2>/dev/null
"$APP" & BUNNY=$!; sleep 1.5
check "it opens where it was, as large as it was, with the list open" "$(rect)" "$X2 $Y2 $W $H3"
full() { shell_eval "(()=>{const w=global.get_window_actors().map(a=>a.meta_window).find(w=>w.title=='Behind');w.activate(global.get_current_time());w.$1();return 1})()" >/dev/null; sleep .8; }
full make_fullscreen; check "a fullscreen window covers it" "$(top)" Behind
full unmake_fullscreen; check "afterwards it is on top again" "$(top)" "Pomodoro Bunny"
set_scale 1; sleep 1.5
check "150% fits when the desktop's scale changes" "$(rect | cut -d' ' -f3)" $((118 * 6))
kill $BUNNY $BEHIND
exit $FAILED

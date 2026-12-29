#!/bin/bash
# Checks the real window inside gnome-session.sh:  gnome-session.sh 1.5 bash window-check.sh PROGRAM [top|panel|sizes]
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
drag() { point 48 100; button 1; for _ in $(seq 12); do shell_eval "(()=>{const [x,y]=global.get_pointer();global.mouse.notify_absolute_motion(global.get_current_time()*1000,x,y+($1))})()" >/dev/null; sleep .05; done; button 0; sleep .8; }
clicks() { grep -c click "$BUNNY_HOME/behind.log"; }
# without the invisible helper windows
top() { value 'global.display.sort_windows_by_stacking(global.get_window_actors().map(a=>a.meta_window)).filter(w=>!/watch/.test(w.title)).at(-1).title'; }

python3 "$BUNNY_HOME/behind.py" >"$BUNNY_HOME/behind.log" 2>&1 & BEHIND=$!
for _ in $(seq 30); do value 'global.display.focus_window?.title' | grep -q Behind && break; sleep .2; done
mkdir -p "$XDG_CONFIG_HOME/pomogum"
printf '[General]\nposition=@Point(600 300)\nsize=%s\n' "$([ "$2" ] && echo 100 || echo 150)" > "$XDG_CONFIG_HOME/pomogum/settings.ini"
if [ "$2" = panel ]; then  # the icon needs Ubuntu's extension
    [ -d /usr/share/gnome-shell/extensions/ubuntu-appindicators@ubuntu.com ] || exit 77
    gsettings set org.gnome.shell enabled-extensions "['ubuntu-appindicators@ubuntu.com']"
fi
"$APP" & BUNNY=$!
shell_eval 'global.bunny=()=>global.get_window_actors().map(a=>a.meta_window).find(w=>/^Pomogum$/.test(w.title));global.mouse=imports.gi.Clutter.get_default_backend().get_default_seat().create_virtual_device(0);1' >/dev/null
for _ in $(seq 30); do value 'global.bunny()?.title' | grep -q Pomogum && break; sleep .2; done
sleep .5

beside() { # clicks beside the ears must reach the window behind, clicks on the bunny must not
    local a b c
    a=$(clicks); click 3 18; click 115 40; b=$(clicks); click 48 100; c=$(clicks)
    check "$1: clicks beside the bunny pass through" $((b - a)) 2
    check "$1: a click on the bunny does not" $((c - b)) 0
    check "$1: on top" "$(top)" "Pomogum"
}
if [ "$2" = panel ]; then
shown() { value 'global.bunny()&&!global.bunny().minimized?"shown":"hidden"'; }
item() { gdbus call --session --dest org.kde.StatusNotifierWatcher --object-path /StatusNotifierWatcher --method org.freedesktop.DBus.Properties.Get org.kde.StatusNotifierWatcher RegisteredStatusNotifierItems | grep -oE ':[0-9.]+' | head -1; }
menu() { gdbus call --session --dest "$ITEM" --object-path /MenuBar --method com.canonical.dbusmenu."$@"; }
words() { menu GetLayout 0 1 '["label"]' | grep -oE "'label': <'[^']*'" | sed "s/.*<'//; s/'//" | paste -sd'|'; }
choose() { # an entry of the panel menu
    local id; id=$(menu GetLayout 0 1 '["label"]' | grep -oE "\([0-9]+, \{[^}]*'label': <'$1'" | grep -oE '[0-9]+' | head -1)
    menu Event "$id" clicked '<int32 0>' 0 >/dev/null; sleep .8
}
state() { sed -E 's/.*"state": ?"([a-z]*)".*/\1/' <(tr -d '\n' < "$XDG_STATE_HOME/pomogum/timer.json"); }
sleep 1.5
shell_eval 'global.get_window_actors().map(a=>a.meta_window).find(w=>w.title=="Behind").activate(global.get_current_time());1' >/dev/null; sleep .4
ITEM=$(item); PLACE=$(rect)
check "the menu" "$(words)" "Focus, 25:00|Hide bunny|Start|Quit"
choose "Hide bunny"; check "the menu hides the bunny" "$(shown)" hidden
choose Start; check "the menu starts, also while it is hidden" "$(state) $(shown)" "running hidden"
check "the menu follows" "$(words | cut -d'|' -f2-)" "Show bunny|Pause|Quit"
choose Pause; check "the menu pauses at once" "$(state)" paused
check "and says so, with the time" "$(words | grep -cE '^Focus, 2[45]:[0-9]{2}, paused\|')" 1
choose "Show bunny"; check "the menu shows it again, where it was" "$(shown) $(rect)" "shown $PLACE"
TOP=$(value 'global.bunny().get_work_area_current_monitor().y')
drag -60; read -r _ Y5 W5 _ <<<"$(rect)"
check "and it can still be dragged up until the head touches the panel" $((Y5 + 14 * W5 / 118)) "$TOP"
PLACE=$(rect)
activate() { gdbus call --session --dest "$ITEM" --object-path /StatusNotifierItem --method org.kde.StatusNotifierItem.Activate 0 0 >/dev/null; sleep .8; }
activate; check "a double click hides it" "$(shown)" hidden
activate; check "and shows it again, where it was" "$(shown) $(rect)" "shown $PLACE"
activate; choose Quit; check "Quit shows the bunny, to ask first" "$(shown) $(kill -0 $BUNNY && echo runs)" "shown runs"
[ "$BUNNY_SHOT" ] && { point 3 -20; shell_eval 'Main.panel.statusArea[Object.keys(Main.panel.statusArea).find(k=>/appindicator/.test(k))].menu.open();1' >/dev/null; sleep 1.5; eval "$BUNNY_SHOT"; }
kill $BUNNY; wait $BUNNY 2>/dev/null
touch "$BUNNY_HOME/log.md"; printf 'logOn=true\nlogFile=%s\n' "$BUNNY_HOME/log.md" >> "$XDG_CONFIG_HOME/pomogum/settings.ini"
NOW=$(date +%s%3N)
printf '{"state":"asking","type":"focus","name":"","minutes":25,"endsAt":0,"remaining":0,"startedAt":%s,"endedAt":%s,"focusDone":1,"gum":true}' $((NOW - 1500000)) "$NOW" > "$XDG_STATE_HOME/pomogum/timer.json"
"$APP" & BUNNY=$!; sleep 2.5
ITEM=$(item)
check "with an open log question, the menu says so and can't start" "$(words)" "Log this session?|Hide bunny|Start|Quit"
activate; choose Start; check "nothing starts" "$(state)" asking
kill $BUNNY $BEHIND
exit $FAILED
fi
if [ "$2" = sizes ]; then  # changing the size quickly in the settings: never cut off, never moved
click 26 90
SMALL=''; LARGE=''
for _ in $(seq 12); do
    click 86 142; sleep .15; LARGE+="$(rect)"$'\n'
    click 64 142; sleep .15; SMALL+="$(rect)"$'\n'
done
check "always the same place and height at the larger size" "$(sort -u <<<"$LARGE" | grep -c .)" 1
check "always the same place and height at the smaller size" "$(sort -u <<<"$SMALL" | grep -c .)" 1
read -r X1 Y1 W1 H1 <<<"$LARGE"; read -r X2 Y2 W2 H2 <<<"$SMALL"
echo "      larger: $X1 $Y1 $W1 $H1, smaller: $X2 $Y2 $W2 $H2"
OFF=$(((H1 * 118 + W1 / 2) / W1 - (H2 * 118 + W2 / 2) / W2))
check "the two sizes differ, with the same proportions" "$([ "$W1" -gt "$W2" ] && [ "${OFF#-}" -le 1 ] && echo yes)" yes
kill $BUNNY $BEHIND
exit $FAILED
fi
if [ "$2" = top ]; then
# up against the panel: the head reaches it, not the empty part above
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
check "150% would not fit, so it opens at the largest size that does" "$W" $((118 * 9 / 2))
beside closed
shell_eval '(()=>{global.bunny().get_buffer_rect();return 1})()' >/dev/null
point 48 100; button 1
for _ in 1 2 3 4 5 6; do shell_eval '(()=>{const [x,y]=global.get_pointer();global.mouse.notify_absolute_motion(global.get_current_time()*1000,x+40,y+10)})()' >/dev/null; sleep .05; done
button 0; sleep .8
read -r X2 Y2 _ _ <<<"$(rect)"
check "dragging moves it" "$([ $((X2 - X)) -ge 150 ] && [ $((Y2 - Y)) -ge 30 ] && echo yes)" yes
grep -q '^position=' "$XDG_CONFIG_HOME/pomogum/settings.ini"; check "the place is remembered" $? 0
click 86 90; sleep .4
read -r X3 Y3 _ H3 <<<"$(rect)"
check "the tummy opens" "$([ "$H3" -gt "$H" ] && echo yes)" yes
check "opening does not move it" "$X3 $Y3" "$X2 $Y2"
beside open
"$APP"; check "a second start only shows the first" "$(value 'global.get_window_actors().filter(a=>/^Pomogum$/.test(a.meta_window.title)).length')" 1
kill $BUNNY; wait $BUNNY 2>/dev/null
"$APP" & BUNNY=$!; sleep 1.5
check "it opens where it was, as large as it was, with the list open" "$(rect)" "$X2 $Y2 $W $H3"
full() { shell_eval "(()=>{const w=global.get_window_actors().map(a=>a.meta_window).find(w=>w.title=='Behind');w.activate(global.get_current_time());w.$1();return 1})()" >/dev/null; sleep .8; }
settled() { # what is on top, and whether the bunny asks for it; a covered window may answer a second late
    for _ in $(seq 15); do [ "$(top) $(above)" = "$1" ] && break; sleep .2; done
    echo "$(top) $(above)"
}
above() { value 'global.bunny().is_above()?"yes":"no"'; }
check "it asks to stay on top" "$(above)" yes
full make_fullscreen; check "a fullscreen window covers it" "$(settled "Behind no")" "Behind no"
full unmake_fullscreen; check "afterwards it is on top again" "$(settled "Pomogum yes")" "Pomogum yes"
kill $BUNNY; wait $BUNNY 2>/dev/null
full make_fullscreen; "$APP" & BUNNY=$!; sleep 1.5
check "it also stays behind when it starts during a fullscreen app" "$(settled "Behind no")" "Behind no"
full unmake_fullscreen; check "and comes to the top afterwards" "$(settled "Pomogum yes")" "Pomogum yes"
set_scale 1; sleep 1.5
check "150% fits when the desktop's scale changes" "$(rect | cut -d' ' -f3)" $((118 * 6))
kill $BUNNY $BEHIND
exit $FAILED

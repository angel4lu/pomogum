#!/bin/bash
# Records one short session of the app as numbered pictures. It runs inside tests/desktop/gnome-session.sh.
#   record.sh APP LOOK FOLDER      LOOK is light or dark
# The desktop behind the app is plain green, so that pictures.py can make it see-through.
APP=$1; LOOK=$2; OUT=$3
HERE=$(cd "$(dirname "$0")" && pwd)
PROFILE=$BUNNY_HOME/profile
mkdir -p "$PROFILE" "$OUT"; rm -f "$OUT"/*.png
gsettings set org.gnome.desktop.background primary-color '#00ff00'
printf '[General]\nposition=@Point(100 60)\nsize=100\nlook=%s\nlistOpen=false\nsounds=false\n' "$LOOK" > "$PROFILE/settings.ini"
export QT_LINUX_ACCESSIBILITY_ALWAYS_ON=1
"$APP" --test-profile "$PROFILE" --minutes-as-seconds & APP_PID=$!
sleep 1.8
shot() {
    gdbus call --session --dest org.gnome.Shell --object-path /org/gnome/Shell/Screenshot \
        --method org.gnome.Shell.Screenshot.ScreenshotArea 60 30 580 580 false "$OUT/$1.png" >/dev/null
}
START=$(date +%s%3N)
( sleep 1; python3 "$HERE/press-start.py" ) &
while :; do
    NOW=$(( $(date +%s%3N) - START ))
    [ "$NOW" -gt 31000 ] && break
    shot "$(printf %06d "$NOW")"     # the name is the time in milliseconds
done
kill $APP_PID

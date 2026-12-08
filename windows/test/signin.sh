#!/bin/bash
# Signs in with EmberTest.exe against fakeauth.py, once for every possible answer. Needs the Wine env.sh, uses a hidden X screen.
#   windows/test/signin.sh <folder for screenshots> ["answers"]
H="$(cd "$(dirname "$0")/../.." && pwd)"; C="${WINEPREFIX%/*}"; E="$WINEPREFIX/drive_c/users/$USER/AppData/Roaming/Ember"; mkdir -p "$C/t"; cp "$H/build/win/EmberTest.exe" "$C/t/"; cd "$C/t"
click() { xdotool mousemove $1 $2; sleep 0.3; xdotool mousedown 1; sleep 0.15; xdotool mouseup 1; sleep 0.3; }
for m in ${2:-owned notowned unapproved noxbox declined broken offline}; do
    rm -f "$E/account.cfg" "$E/launcher.log"; echo $m > mode; SP=
    [ $m = offline ] || { LD_LIBRARY_PATH= /usr/bin/python3 -I "$H/windows/test/fakeauth.py" 8123 mode > auth-$m.log 2>&1 & SP=$!; }
    wine EmberTest.exe --portable > wine.log 2>&1 &
    for i in $(seq 100); do grep -q graphics "$E/launcher.log" 2>/dev/null && break; sleep 0.2; done; sleep 5
    click 298 418; sleep 1; [ $m = owned ] && import -window root "$1/acc-out.png"
    click 1240 298; sleep 2.5; [ $m = owned ] && import -window root "$1/acc-code.png"
    sleep 5; import -window root "$1/acc-$m.png"
    [ $m = notowned ] && { click 1225 433; sleep 1; import -window root "$1/acc-notowned-install.png"; }
    echo "== $m: $(grep sign-in "$E/launcher.log") | saved: $(tr '\n' ' ' < "$E/account.cfg" 2>/dev/null)"
    wineserver -k; [ -n "$SP" ] && kill $SP; sleep 1
done

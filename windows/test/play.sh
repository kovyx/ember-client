#!/bin/bash
# The whole way on a hidden X screen: setup, PLAY in the installed launcher, Ember in the stand-in game, uninstall.
#   windows/test/play.sh <folder for screenshots> [11|12]        (run windows/test/run.sh once before: it builds the stand-in game)
H="$(cd "$(dirname "$0")/../.." && pwd)"; C="${WINEPREFIX%/*}"; U="$WINEPREFIX/drive_c/users/$USER"; E="$U/AppData/Roaming/Ember"; P="$U/AppData/Local/Programs/Ember"; A=${2:-12}
click() { xdotool mousemove $1 $2; sleep 0.3; xdotool mousedown 1; sleep 0.15; xdotool mouseup 1; sleep 0.3; }
wineserver -k; rm -f "$E"/*.log "$E/account.cfg"; mkdir -p "$C/t"; cp "$H/build/win/EmberSetup.exe" "$C/t/"; cd "$C/t"
export EMBER_DEV=1 EMBER_TEST_GAME="$(winepath -w "$C/game/Minecraft.Windows.exe")" EMBER_TEST_ARGS="$A 25"
wine EmberSetup.exe --install; echo "setup exit $?"; ls "$P" "$U/Desktop"
wine "$P/Ember Launcher.exe" > wine.log 2>&1 &
for i in $(seq 100); do grep -q graphics "$E/launcher.log" 2>/dev/null && break; sleep 0.2; done; sleep 5; import -window root "$1/play-home.png"
click 607 472; for i in $(seq 100); do grep -q "first frame" "$E/client.log" 2>/dev/null && break; sleep 0.2; done; sleep 2; import -window root "$1/play-game.png"
echo "titles: $(for w in $(xdotool search --onlyvisible --name .); do xdotool getwindowname $w; done | tr '\n' ';')"
sleep 28; import -window root "$1/play-after.png"; echo "== launcher.log"; cat "$E/launcher.log"; echo "== client.log"; cat "$E/client.log"; grep -a "title\|done\|device" "$C/game/game.log"
wineserver -k; sleep 1; echo "== uninstall"; wine "$P/Ember Launcher.exe" --uninstall > /dev/null 2>&1 & sleep 6; import -window root "$1/un1.png"; xdotool key Return 2>/dev/null; sleep 8; import -window root "$1/un2.png"; xdotool key Return; sleep 2
ls "$P" "$U/Desktop" "$U/AppData/Roaming/Microsoft/Windows/Start Menu/Programs" 2>&1; ls "$E"; wineserver -k

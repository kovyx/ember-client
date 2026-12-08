#!/bin/bash
# Loads Ember into the stand-in game under Wine on a hidden X screen (never your desktop).
#   . env.sh of the Wine folder first, then:  windows/test/run.sh <11|12> <seconds> <script> [play]
# Script lines: "dev <command>" (see dev_poll in src/main.c), "x <xdotool arguments>", "sleep <s>", "snap <file.png>"
H="$(cd "$(dirname "$0")/../.." && pwd)"; G="${WINEPREFIX%/*}/game"; W="${CROSS:-x86_64-w64-mingw32-}gcc"; mkdir -p "$G"
( unset LD_LIBRARY_PATH; cd "$H/windows/test"; PATH=/usr/bin:$PATH
  $W -O2 -w -mwindows -static -o "$G/Minecraft.Windows.exe" fakegame.c -ld3d11 -ld3d12 -ldxgi -ldxguid -luuid
  $W -O2 -w -shared -static -o "$G/GameInputRedist.dll" fakeinput.c; $W -O2 -w -municode -static -o "$G/inject.exe" inject.c )
cp "$H/build/win/EmberClient.dll" "$G/"; cd "$G"; E="$WINEPREFIX/drive_c/users/$USER/AppData/Roaming/Ember"; rm -f "$E/client.log" "$E/dev_cmd" game.log
EMBER_DEV=1 timeout $(($2 + 25)) wine Minecraft.Windows.exe $1 $2 $4 > wine.log 2>&1 & GP=$!
for i in $(seq 100); do grep -q running game.log 2>/dev/null && break; sleep 0.2; done
wine inject.exe Minecraft.Windows.exe "$(winepath -w "$G/EmberClient.dll")"
for i in $(seq 100); do grep -q "first frame" "$E/client.log" 2>/dev/null && break; sleep 0.2; done
while read -r c a; do case "$c" in
    dev) while [ -f "$E/dev_cmd" ] && kill -0 $GP 2>/dev/null; do sleep 0.1; done; echo "$a" > "$E/.c" && mv "$E/.c" "$E/dev_cmd";;
    x) xdotool $a;; sleep) sleep "$a";; mark) echo "--- $a" >> game.log;; snap) import -window root "$a";; esac; done < "$3"
wait $GP; echo "game exit $?"; echo "== client.log"; cat "$E/client.log"; echo "== game.log"; cat game.log; tail -3 wine.log

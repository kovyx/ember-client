#!/bin/sh
# Builds Ember for Windows (64-bit) with mingw-w64 (x86_64-w64-mingw32-gcc). Results: build/win/
set -e
cd "$(dirname "$0")/.."
CC="${CROSS:-x86_64-w64-mingw32-}gcc"
mkdir -p build/win
[ -f src/font_atlas.h ] || python3 tools/gen_font.py
F="-O2 -std=gnu11 -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0A00 -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers -Wno-cast-function-type -Wno-format-truncation -Wno-unknown-pragmas"
for f in gl_d3d sys_win client_win; do $CC $F -c -o build/win/$f.o src/win/$f.c; done
$CC $F -fno-builtin-printf -fvisibility=hidden -c -o build/win/ember.o src/ember.c
$CC -shared -s -static -o build/win/EmberClient.dll build/win/ember.o build/win/client_win.o build/win/gl_d3d.o build/win/sys_win.o \
    -Wl,--exclude-all-symbols -luser32 -lgdi32 -lole32 -lshell32 -ladvapi32 -lpsapi -liphlpapi -ldxguid -luuid
echo "built build/win/EmberClient.dll"

# the launcher / setup: one .exe with the client inside
[ -f build/win/ember.ico ] || python3 windows/icon.py build/win/ember.ico
${CROSS:-x86_64-w64-mingw32-}windres -I . -O coff -o build/win/res.o windows/ember.rc
$CC $F -c -o build/win/win_sys.o launcher/win_sys.c
# EMBER_MS_CLIENT_ID: your own Microsoft app ID. EMBER_TEST_AUTH: only for windows/test
launcher() {  # <output> <extra flags>
    out=$1; shift
    (cd launcher && $CC $F -Wno-unused -Wno-misleading-indentation -Wno-sign-compare "$@" -c -o ../build/win/launcher.o launcher_win.c)
    $CC -s -static -mwindows -o "$out" build/win/launcher.o build/win/win_sys.o build/win/gl_d3d.o build/win/sys_win.o build/win/res.o \
        -luser32 -lgdi32 -lole32 -lshell32 -ladvapi32 -lpsapi -liphlpapi -ld3d11 -ldxgi -lwinhttp -ldxguid -luuid -lpthread
    echo "built $out"
}
launcher build/win/EmberSetup.exe -DEMBER_MS_CLIENT_ID="\"${EMBER_MS_CLIENT_ID:-}\""
if [ -n "$EMBER_TEST_AUTH" ]; then launcher build/win/EmberTest.exe -DEMBER_MS_CLIENT_ID='"test-app"' -DEMBER_TEST_AUTH="\"$EMBER_TEST_AUTH\""; fi

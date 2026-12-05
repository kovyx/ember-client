#!/bin/sh
# Build Ember Client (build/libember_client.so). "./build.sh install" also copies it into the launcher's mods folder.
set -e
cd "$(dirname "$0")"
[ -f src/font_atlas.h ] || python3 tools/gen_font.py
sh stubs/gen.sh
mkdir -p build
gcc -O2 -g -std=gnu11 -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers \
    -fPIC -shared -nostdlib -fno-stack-protector -fno-builtin -fno-math-errno -fvisibility=hidden \
    -fno-asynchronous-unwind-tables -fno-exceptions -Wl,-z,defs -Wl,--no-undefined -Wl,--hash-style=both \
    -Wl,-soname,libember_client.so \
    -o build/libember_client.so src/ember.c \
    stubs/libmcpelauncher_gamewindow.so stubs/libEGL.so stubs/liblog.so stubs/libc.so -lgcc
cp build/libember_client.so build/libember_client.debug.so
strip --strip-unneeded build/libember_client.so 2>/dev/null || true
# ./build.sh install: copy the mod into every Minecraft Bedrock Launcher data folder found (Flatpak, AppImage, native)
if [ "$1" = "install" ]; then
    found=0
    for dir in "$HOME/.var/app/io.mrarm.mcpelauncher/data/mcpelauncher" "${XDG_DATA_HOME:-$HOME/.local/share}/mcpelauncher"; do
        [ -d "$dir" ] || continue
        found=1; mkdir -p "$dir/mods"
        # copy then rename: overwriting the file a running game has loaded would crash it
        cp build/libember_client.so "$dir/mods/.ember.tmp" && mv -f "$dir/mods/.ember.tmp" "$dir/mods/libember_client.so"
        echo "installed -> $dir/mods/libember_client.so"
    done
    [ "$found" = 1 ] || { echo "no Minecraft Bedrock Launcher data folder found; start the launcher once first"; exit 1; }
fi

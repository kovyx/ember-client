#!/bin/sh
# Ember Client installer for the Minecraft Bedrock Launcher (mcpelauncher) on Linux.
# Copies libember_client.so into the launcher's mods folder (Flatpak, AppImage and native installs).
set -e
cd "$(dirname "$0")"
SO=libember_client.so
[ -f "$SO" ] || { echo "error: $SO not found next to this script"; exit 1; }
case "$(uname -m)" in x86_64|amd64) ;; *) echo "error: Ember Client is built for x86_64 only (this machine is $(uname -m))"; exit 1 ;; esac

found=0
for dir in "$HOME/.var/app/io.mrarm.mcpelauncher/data/mcpelauncher" "${XDG_DATA_HOME:-$HOME/.local/share}/mcpelauncher"; do
    [ -d "$dir" ] || continue
    found=1
    mkdir -p "$dir/mods"
    # copy then rename, so a running game never sees a half-written file
    cp "$SO" "$dir/mods/.ember.tmp" && mv -f "$dir/mods/.ember.tmp" "$dir/mods/$SO"
    echo "installed -> $dir/mods/$SO"
done
if [ "$found" = 0 ]; then
    echo "error: no Minecraft Bedrock Launcher data folder found."
    echo "Install the launcher (https://mcpelauncher.readthedocs.io), start Minecraft once, then run this again."
    exit 1
fi
echo
echo "Done. Start Minecraft from the launcher and press Right Shift to open Ember."
echo "If Minecraft is running, restart it to load Ember."

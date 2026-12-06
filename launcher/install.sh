#!/bin/sh
# Ember Launcher installer: puts the app in ~/.local and adds it to your application menu. No sudo needed.
set -e
cd "$(dirname "$0")"
BIN="$HOME/.local/bin"; APPS="${XDG_DATA_HOME:-$HOME/.local/share}/applications"; ICONS="${XDG_DATA_HOME:-$HOME/.local/share}/icons/hicolor/256x256/apps"
[ -f ember-launcher ] || { echo "error: ember-launcher not found next to this script"; exit 1; }
case "$(uname -m)" in x86_64|amd64) ;; *) echo "error: Ember Launcher is built for x86_64 only"; exit 1 ;; esac
mkdir -p "$BIN" "$APPS" "$ICONS"
cp ember-launcher "$BIN/.ember-launcher.tmp" && chmod 755 "$BIN/.ember-launcher.tmp" && mv -f "$BIN/.ember-launcher.tmp" "$BIN/ember-launcher"
cp ember-launcher.png "$ICONS/ember-launcher.png"
cat > "$APPS/ember-launcher.desktop" <<DESKTOP
[Desktop Entry]
Type=Application
Name=Ember Launcher
GenericName=Minecraft Launcher
Comment=Play Minecraft Bedrock with Ember Client
Exec=$BIN/ember-launcher
Icon=ember-launcher
Terminal=false
Categories=Game;
Keywords=minecraft;bedrock;ember;client;mcpelauncher;
StartupWMClass=ember-launcher
Actions=Play;

[Desktop Action Play]
Name=Play Minecraft
Exec=$BIN/ember-launcher --play
DESKTOP
command -v update-desktop-database >/dev/null 2>&1 && update-desktop-database "$APPS" >/dev/null 2>&1 || true
command -v gtk-update-icon-cache >/dev/null 2>&1 && gtk-update-icon-cache -q -t "${XDG_DATA_HOME:-$HOME/.local/share}/icons/hicolor" >/dev/null 2>&1 || true
echo "Ember Launcher installed. Open it from your application menu (search \"Ember\") or run: ember-launcher"
if [ ! -d "$HOME/.var/app/io.mrarm.mcpelauncher" ] && [ ! -d "${XDG_DATA_HOME:-$HOME/.local/share}/mcpelauncher" ]; then
    echo "Note: you also need the Minecraft Bedrock Launcher with Minecraft downloaded once: https://mcpelauncher.readthedocs.io"
fi

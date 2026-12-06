#!/bin/sh
# Removes Ember Launcher (the client and your Minecraft stay installed).
D="${XDG_DATA_HOME:-$HOME/.local/share}"
rm -f "$HOME/.local/bin/ember-launcher" "$D/applications/ember-launcher.desktop" "$D/icons/hicolor/256x256/apps/ember-launcher.png"
command -v update-desktop-database >/dev/null 2>&1 && update-desktop-database "$D/applications" >/dev/null 2>&1 || true
echo "Ember Launcher removed. Settings are in ~/.config/ember-launcher (delete it to reset)."

#!/bin/sh
# Removes Ember Client and puts back every game/launcher setting it changed.
# Close Minecraft first. Your Ember settings (the ember/ folder) are kept unless you pass --all.
for dir in "$HOME/.var/app/io.mrarm.mcpelauncher/data/mcpelauncher" "${XDG_DATA_HOME:-$HOME/.local/share}/mcpelauncher"; do
    [ -d "$dir" ] || continue
    rm -f "$dir/mods/libember_client.so" && echo "removed $dir/mods/libember_client.so"
    E="$dir/ember"
    # FPS Unlock: the launcher's own VSync setting
    if [ -f "$E/launcher_vsync_was_on" ]; then
        sed -i 's/^vsync=false$/vsync=true/' "$dir/mcpelauncher-client-settings.txt" 2>/dev/null && echo "restored launcher VSync"
        rm -f "$E/launcher_vsync_was_on"
    fi
    # Graphics Boost: the original game settings it replaced
    O="$dir/games/com.mojang/minecraftpe/options.txt"
    if [ -f "$E/options_backup.txt" ] && [ -f "$O" ]; then
        while IFS= read -r line; do
            key=${line%%:*}; val=${line#*:}
            [ -n "$key" ] || continue
            if [ -n "$val" ]; then sed -i "s|^$key:.*|$key:$val|" "$O"; else sed -i "/^$key:/d" "$O"; fi
        done < "$E/options_backup.txt"
        rm -f "$E/options_backup.txt"; echo "restored game graphics settings"
    fi
    # Clear Water & Lava / Hurt Color: the generated resource pack
    rm -rf "$dir/games/com.mojang/resource_packs/ember_tweaks" && echo "removed the Ember Tweaks resource pack"
    [ "$1" = "--all" ] && rm -rf "$E" && echo "removed Ember settings ($E)"
done
echo "Ember Client uninstalled."

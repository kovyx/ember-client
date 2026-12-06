Ember Client 2.0 for Minecraft Bedrock on Linux
================================================
A HUD, visuals and performance client for Minecraft Bedrock on Linux (mcpelauncher).
63 modules: FPS/CPS/keystrokes HUD, crosshair, zoom, screen shaders, timers, system stats,
screenshots, an FPS unlock and game graphics boost, themes, a drag-and-drop HUD editor and profiles.

REQUIREMENTS
- Linux on x86_64 (64-bit Intel/AMD)
- Minecraft Bedrock Launcher (mcpelauncher): Flatpak, AppImage or native install,
  with a Minecraft version you own installed and started at least once.

INSTALL
1. Close Minecraft.
2. Extract this archive, open a terminal in the extracted folder and run:
       sh install.sh
3. Start Minecraft from the launcher. Press Right Shift to open the Ember menu.

Manual install: copy libember_client.so into the launcher's "mods" folder:
- Flatpak:          ~/.var/app/io.mrarm.mcpelauncher/data/mcpelauncher/mods/
- AppImage/native:  ~/.local/share/mcpelauncher/mods/

UPDATE
Run install.sh from the new version, then restart Minecraft. Your settings are kept.

UNINSTALL
Close Minecraft and run:   sh uninstall.sh
It removes Ember and puts back every game and launcher setting Ember changed
(launcher VSync, graphics settings, the Ember Tweaks resource pack). Add --all to also delete
your Ember settings.

GOOD TO KNOW
- Ember only draws on top of the game and reads public system info (CPU, network, battery).
  It has no cheats and does not change gameplay, but some servers ban any third-party client. Use it at your own risk.
- Settings live in the "ember" folder next to "mods".
- Optimization modules (FPS Unlock, Graphics Boost, GL Threading, Skip GL Error Checks) change settings that
  apply the next time Minecraft starts. All are off by default and are undone when turned off.
  On slower PCs VSync (FPS Unlock off) usually looks smoother than an unlocked frame rate.
- Clear Water & Lava and Hurt Color build a resource pack called "Ember Tweaks". After turning one on and
  restarting, activate the pack once in Minecraft: Settings > Global Resources.
- Not affiliated with Mojang or Microsoft. Minecraft is a trademark of Mojang Studios.

Ember Client is open source under the MIT license (LICENSE).
Source code and updates: https://github.com/kovyx/ember-client
Third-party licenses: see THIRD_PARTY_LICENSES.txt

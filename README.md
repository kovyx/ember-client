<p align="center"><img src="docs/img/shot-modules.png" alt="Ember Client menu open over Minecraft Bedrock" width="760"></p>

<h1 align="center">Ember Client</h1>

<p align="center"><b>A HUD, visuals and performance client for Minecraft Bedrock on Linux, with 63 modules.</b><br>
63 modules, a drag-and-drop HUD editor, a theme studio and profiles, for the
<a href="https://mcpelauncher.readthedocs.io/">Minecraft Bedrock Launcher</a> (mcpelauncher).</p>

<p align="center">
<a href="https://github.com/kovyx/ember-client/releases/latest/download/ember-client-2.0-linux-x86_64.zip"><b>Download for Linux (.zip)</b></a> ·
<a href="#windows-beta">Windows (beta)</a> ·
<a href="https://kovyx.github.io/ember-client/">Website</a> ·
<a href="#install">Install guide</a> ·
<a href="#build-from-source">Build from source</a>
</p>

---

## Features
- **HUD:** FPS (with 1% lows and color coding), CPS, keystrokes, clock, timers, Pomodoro, key history, input stats,
  sticky notes and more, all movable and restylable in the HUD editor.
- **Render:** custom crosshairs, zoom, fullbright, motion blur and a set of screen shaders: color filters, sharpen,
  CRT scanlines, film grain, color-blind assist, night light, Deepfry and an Analog Horror VHS mode.
- **Game tweaks:** Clear Water & Lava and custom Hurt Color through a resource pack generated from your own game files.
- **System:** CPU/GPU/RAM, temperatures, network, battery and the game's own process stats.
- **Utility:** PNG screenshots (F2), FPS limiter, break reminders, alarms and alerts.
- **Optimization:** FPS Unlock, Graphics Boost, Mesa GL threading. Off by default and fully undone when turned off.
- **Customization:** 12 theme presets plus your own, 29 color slots, fonts, animations, profiles with backups,
  keybinds for every module, and a search box that finds any setting.

No cheats: Ember only draws on top of the game and reads public system info.

## Screenshots
| HUD editor | Theme Studio | Module settings |
|---|---|---|
| <img src="docs/img/shot-editor.png" alt="HUD editor with the FPS box selected and its properties panel" width="300"> | <img src="docs/img/shot-themes.png" alt="Theme Studio with twelve preset themes" width="300"> | <img src="docs/img/shot-crosshair.png" alt="Crosshair settings: style, size, gap, color and outline" width="300"> |

## Ember Launcher

![Ember Launcher](docs/img/launcher-play.png)

A desktop app that starts Minecraft with Ember in one click. It uses the Minecraft Bedrock Launcher and the copy of Minecraft you already own: nothing is bought or downloaded twice, and your sign-in stays with the official launcher.

- One-click Play with your version and Ember profile
- Install, update and uninstall Ember Client from the app
- 12 themes (including Sync with Ember), custom accent, 6 animated backgrounds, floating embers, glow and parallax
- 6 animation styles, speed control, 5 page transitions, hover and press effects, roundness, interface scale, compact sidebar

**Install** (no sudo; adds Ember Launcher to your application menu):

```sh
cd "$(mktemp -d)" && curl -fsSL https://github.com/kovyx/ember-client/releases/latest/download/ember-launcher-linux-x86_64.tar.gz | tar xz && sh ember-launcher/install.sh
```

Then open **Ember Launcher** from your application menu. You need the [Minecraft Bedrock Launcher](https://mcpelauncher.readthedocs.io/) with a Minecraft version downloaded once. To remove it, run the same command with `uninstall.sh` instead of `install.sh`.

Build it yourself: `sh launcher/build.sh` (only needs gcc; X11 and EGL are loaded at runtime).

## Windows (beta)

**[Download EmberSetup.exe](https://github.com/kovyx/ember-client/releases/download/windows-beta-1/EmberSetup.exe)** for Windows 10 or 11 (64-bit) and Minecraft for Windows 1.21.120 or newer. It contains the client and Ember Launcher.

**This is an early test version.** It has only been tested under Wine with a stand-in for the game, not with the real Minecraft, so it may not load or may crash. Try it in a single-player world first and [report problems](https://github.com/kovyx/ember-client/issues).

1. Install Minecraft from the Microsoft Store and start it once. You need to own it.
2. Run `EmberSetup.exe`. It isn't signed, so Windows or an antivirus may warn about it.
3. Press **Play** in Ember Launcher, then **Right Shift** in game.

Not in the beta yet: Microsoft sign-in in the launcher, and 6 modules that only work on Linux. Uninstall it in Windows Settings under Apps. Building and tests: [windows/README.md](windows/README.md).

SHA-256: `53bce2e90580fc7c0396a3dee0d87c5b21b1e8fbc73eacd592825e9a876d4a0d`

## Install
**You need:** Linux on x86_64, and the [Minecraft Bedrock Launcher](https://mcpelauncher.readthedocs.io/)
(Flatpak, AppImage or native) with your own copy of Minecraft installed and started once.

1. Close Minecraft.
2. Paste this into a terminal. It downloads the latest version and runs the installer, from any folder:
   ```sh
   cd "$(mktemp -d)" && curl -fsSL https://github.com/kovyx/ember-client/releases/latest/download/ember-client-2.0-linux-x86_64.tar.gz | tar xz && sh ember-client-2.0/install.sh
   ```
   Or with the zip: download **[ember-client-2.0-linux-x86_64.zip](https://github.com/kovyx/ember-client/releases/latest/download/ember-client-2.0-linux-x86_64.zip)**, then
   ```sh
   cd ~/Downloads
   unzip -o ember-client-2.0-linux-x86_64.zip
   sh ember-client-2.0/install.sh
   ```
3. Start Minecraft from the launcher and press **Right Shift**.

**Manual install:** copy `libember_client.so` into the launcher's `mods` folder:
`~/.var/app/io.mrarm.mcpelauncher/data/mcpelauncher/mods/` (Flatpak) or `~/.local/share/mcpelauncher/mods/` (AppImage/native).

**Update:** run the new version's `install.sh` and restart Minecraft. Your settings are kept.

**Uninstall:** close Minecraft and run `sh uninstall.sh` from the extracted folder, or `cd "$(mktemp -d)" && curl -fsSL https://github.com/kovyx/ember-client/releases/latest/download/ember-client-2.0-linux-x86_64.tar.gz | tar xz && sh ember-client-2.0/uninstall.sh`. It removes Ember and restores every game and launcher setting
Ember changed. Add `--all` to also delete your Ember settings.

## Using Ember
- **Right Shift** opens the menu (change it in Settings > General or Keybinds). **Esc** goes back or closes it.
- Click a module card to toggle it. Click `•••` or right-click a card to open its settings.
- The sidebar links to the **Settings Center**: Overview, General, Appearance, Themes, GUI Customization,
  HUD Customization, Fonts, Colors, Animations, Effects, Module Settings, Keybinds, Profiles, Performance,
  Notifications, Accessibility and Advanced.
- The search box searches every setting in the Settings Center. On the module grid it filters modules and
  links to matching settings.
- Every setting row has:
  - a description and a tooltip;
  - a star to pin it to Overview > Favorites;
  - a **reset** link when it differs from its default.
- Slider values can be clicked to type an exact number.
- Settings that depend on another setting are greyed out until that setting allows them.
- Changes autosave after a short delay. The footer shows *Unsaved changes* or *Saved*.


## Theme Studio (Settings > Themes and Colors)
- **Presets:** Ember Default, AMOLED Black, Midnight Blue, Crimson, Purple Neon, Emerald, Arctic, Sunset,
  Cyberpunk, Monochrome, Retro, plus Custom. Click one to preview it, then press **Apply** or **Cancel**.
- **Colors:** 29 editable color slots (backgrounds, buttons, accents, text, borders, toggles, sliders, tooltips,
  search, notifications and the HUD), plus a 2–4 stop gradient with a direction and a flow speed.
- **Color picker:** saturation/value square, hue, alpha, hex and RGBA inputs, presets, recent colors,
  favorite colors and an eyedropper that samples the game screen.
- **Saved themes:** live in `ember/themes/`. You can preview, rename, duplicate, export, delete and import them.

Theme file format:

    { "ember_theme": "2.0", "name": "My theme",
      "settings": { "Main background": "#FF111318", "Primary accent": "#FFFF6A2B", ...,
                    "Gradient stops": 3, "Gradient direction": 0, "Gradient animation": 2 } }

Any color slot name from the Colors page can be used as a key. Missing keys keep their current value.

## HUD editor
- **Mouse:** drag an element to move it. Scroll over it, or drag its corner handle, to resize it. Right-click it to open its properties.
- **Keyboard:**
  - Arrow keys nudge the selected element 1 px (10 px with Shift).
  - **Delete** hides it.
  - **Ctrl+D** duplicates it.
  - **Ctrl+Z / Ctrl+Y** undo and redo.
  - **Tab** shows or hides the panel.
- **Snapping:** to screen edges, the screen center, other elements' edges and centers, and the grid. Guide lines show what it snapped to.
- **Panel:**
  - **Layers** shows the stacking order. Each element has a visibility toggle and a lock. You can move elements forward or backward, duplicate, reset and delete them.
  - **Properties** has numeric X/Y and every setting of the selected element.
- **Layouts:** save, load, export and import them under Settings > HUD Customization (`ember/layouts/`).
- **Element appearance:**
  - Colors (theme or custom), background opacity, border, radius, padding, font and size, shadow and opacity.
  - Anchor X/Y: the edge that stays put when the element grows.
  - Text alignment and minimum width.

## Fonts
The built-in font is Inter. Ember also finds `.ttf`/`.otf` files in `ember/fonts/` and in the system font folders.
The menu and the HUD each have their own font, and every HUD element can override the HUD font.

Text options are bold, italic, letter spacing, line spacing, shadow, outline and size. Fonts that fail to load
fall back to Inter and show an error notification.

## Profiles
A profile stores:
- modules and their settings;
- HUD layout and looks;
- theme, fonts, animations and GUI customization;
- keybinds.

Profile actions are create, duplicate, rename, delete, load, **preview** (Apply/Cancel), export to
`~/ember_profile_<name>.json` and import. The profile switcher is in the top bar of the menu, and each profile can
have its own switch key.

Backups of every profile are made on startup into `ember/backups/` (rotating slots). You can restore them from
Settings > Advanced. A damaged profile is restored from the newest backup automatically. Advanced also has
**Export everything** and **Import everything** (`~/ember_export/`) and **Reset everything**.

## All 63 modules
Modules are grouped into five categories in the sidebar.

**HUD**
- Watermark, Module List, FPS (interval, min/max, 1% low, color coding), CPS (graph, limiter), Keystrokes (WASD/arrows,
  counters), Clock (date formats, time zone), Session Timer, Custom Text ×4, Info Screen (F3)
- Stopwatch and Countdown Timer: start/pause and reset keys; the timer can alert when it ends and repeat.
- Pomodoro: focus, break and long-break phases with alerts.
- Key History: the keys and mouse buttons you just pressed, with repeats merged.
- Mouse Stats (speed, distance, scrolls, peak) and Input Stats (actions per minute, key/click totals, most used key).
- AFK Timer (with an alert), Click Counter (with a reset key), Play Goal (a session-length progress bar).
- Event Countdown (time left until a time of day), Calendar, Sticky Note (4 lines), Mouse Visualizer, Ticker (scrolling text).

**System**
- System Stats (CPU/GPU/RAM, graphs), Frame Graph, Battery.
- Network: download/upload from `/proc/net/dev`, plus Wi-Fi signal.
- Temperatures: CPU/GPU from hwmon, with a too-hot alert.
- System Info: CPU model, GPU, kernel, uptime, load and resolution.
- Process Monitor: the game's own CPU, memory and threads.

**Utility**
- Screenshot: F2 saves a PNG, with or without the HUD, to `ember/screenshots/` or `~/Pictures/Ember`.
- FPS Limiter: a separate, lower cap in menus.
- Break Reminder, Hourly Chime, Low FPS Alert, Alarm and Battery Alert.

Alerts show a notification even when other notifications are off, and they can also show a large banner.

**Render**
- Crosshair (6 styles), Zoom, Fullbright, Color Filter, Motion Blur, Vignette.
- Sharpen, Chromatic Aberration, Pixelate, Film Grain and CRT Scanlines.
- Color Blind Assist: correct or simulate protanopia, deuteranopia or tritanopia.
- Night Light: can run on a schedule.
- Screen Filter: grayscale, sepia, invert, night vision, handheld green, thermal, posterize, vaporwave, noir and cartoon.
- Analog Horror (PatarHD-style): a creepy VHS tape look with tracking wobble, static, scanlines, random glitch
  bursts, washed-out/red/night-vision/blue tints and a PLAY/REC/date-stamp overlay.
- Deepfry: blown-out colors, crunchy contrast, an orange tint and JPEG-style blocks.
- Clear Water & Lava and Hurt Color: built into a resource pack, "Ember Tweaks", that Ember writes to
  `games/com.mojang/resource_packs/ember_tweaks/` at every start, from the installed game's own vanilla fog and
  player render-controller files. Clear Water & Lava raises the underwater and in-lava view distance and removes
  the fog that fades in under water. Hurt Color sets `is_hurt_color` for players. Turn the pack on once in the
  game under Settings > Global Resources. With both modules off the pack is left empty. Changes apply after a
  restart, and servers with their own packs can override them.
- Cinematic Bars, Builder Grid and Screen Tint.

**Optimization** (off by default; numbers measured at the main menu on a Ryzen 3 3020e / Radeon Vega 3, stock = 58 FPS)
- FPS Unlock: turns off the launcher's own VSync (`mcpelauncher-client-settings.txt`), which is what caps the game
  at 60 FPS, and also sets swap interval 0 and `vblank_mode=0`. 104 FPS alone. Your original setting is restored
  when the module is turned off. Applies from the next start; the screen may tear.
- GL Threading: Mesa `mesa_glthread`, driver work on its own thread. About +10% on top of FPS Unlock.
- Skip GL Error Checks: Mesa `MESA_NO_ERROR`. About +4%.
- Graphics Boost: writes faster values into the game's `options.txt` before the game reads it (render distance,
  only ever lowered; no anti-aliasing; fast leaves; no smooth lighting; simple sky; no in-game VSync; no file
  watcher; multithreaded renderer). The originals are kept in `ember/options_backup.txt` and put back when the
  module or an option is turned off. These settings matter in worlds, not in the menu.
- Smooth Frames: paces frames to a fixed interval with its own timer. It measures very evenly inside the game,
  but its timer is not locked to the monitor, so on a 60 Hz screen frames can be shown twice and it can look
  like 30 FPS. In real play on a Ryzen 3020e it looked worse than VSync; use VSync (FPS Unlock off) instead.
All together: 111 FPS at the menu (+91%). Driver options and Graphics Boost apply after restarting Minecraft.

All shader effects run in one combined pass, and only when at least one of them is on.

Every module has a **toggle key** with **Toggle** or **Hold** mode. Extra keys, such as stopwatch start or the
screenshot key, appear on the Keybinds page with conflict checking.


## Files
Ember keeps everything in an `ember/` folder next to the launcher's `mods/` folder:
- `index.cfg`: profile names, the active profile and profile keys.
- `profile_N.cfg`: one profile, as `module:Setting name=value` lines.
- `global.cfg`: favorites, recent settings, recent colors, favorite colors and recent themes.
- `themes/`, `layouts/`, `fonts/`, `backups/` and `screenshots/`.

## Build from source
**Needs:** `gcc` (x86_64), `binutils`, `sh`, and Python 3 with Pillow only if you regenerate the font atlas.
Ember is built with `-nostdlib` against small stub libraries generated by `stubs/gen.sh`, because the launcher loads
Ember with its own Android-style linker.

```sh
git clone https://github.com/kovyx/ember-client.git
cd ember-client
./build.sh            # builds build/libember_client.so
./build.sh install    # builds and copies it into every launcher data folder it finds
tools/package.sh 2.0  # makes the release .zip and .tar.gz in release/dist/
```

`./build.sh install` replaces the client with a rename, so a running game keeps the copy it loaded. Restart the game to load
the new build.

**Layout:** a unity build. `src/ember.c` includes, in order: `base.c` (libc and launcher declarations, helpers),
`text.c` (fonts), `settings.c` (every module and setting), `config.c` (profiles and files), `input.c`, `state.c`,
`render.c` (GLES renderer and shaders), `hud.c`, `extra.c` (newer modules), `opt.c` (optimization), `packs.c`
(resource pack tweaks), `widgets.c`, `pages.c` (Settings Center), `gui.c` (menu), `editor.c` (HUD editor) and `main.c`.

**Testing:** `EMBER_OPEN=settings:<page>`, `module:<index>`, `editor`, `picker`, `search:<text>` or `dropdown` opens that
screen on start. `EMBER_DEBUG=1` logs input. `EMBER_DEV=1` makes Ember read commands such as `open`, `click x y`,
`key code`, `type text`, `shot file.ppm` and `bench seconds` from `ember/dev_cmd` (`tools/run_dev.sh` and
`tools/shot.sh` use it).

## Limits
Coordinates, armor and item HUDs, totem counters, chunk borders, block outline colors, low fire, reach/combo, potion counters, freelook, hitboxes, custom FOV and
inventory or chat tweaks all need the game's internals, which this launcher's API doesn't expose.
Hive stats would need a Hive API key, which the API now requires. Notification sounds aren't supported because Ember has no access to an audio API.

## Contributing
Issues and pull requests are welcome. Keep it plain C with no new dependencies, and only add features that really work
through the launcher's API.

## License
Ember Client is open source under the [MIT license](LICENSE). It bundles the Inter typeface (SIL Open Font License 1.1)
and stb_truetype (public domain / MIT); see [THIRD_PARTY_LICENSES.txt](THIRD_PARTY_LICENSES.txt).

Not affiliated with Mojang or Microsoft. Minecraft is a trademark of Mojang Studios.

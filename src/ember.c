/*
 * Ember Client - a PvP / HUD client mod for the Minecraft Bedrock Launcher (mcpelauncher, Linux).
 * Loaded by the launcher from data/mcpelauncher/mods/. Everything is drawn by us with OpenGL right before the
 * game presents a frame, and input comes from the launcher's window callbacks.
 *
 * Unity build: the parts below are plain C files included in order (they share static state).
 */
#include "base.c"      /* libc/launcher imports, helpers, colors, GL loader, vertex batch, shapes */
#include "text.c"      /* runtime fonts (stb_truetype) and text rendering */
#include "settings.c"  /* modules, settings, settings pages, themes, animation presets */
#include "config.c"    /* profiles, backups, JSON import/export, themes/layouts on disk */
#include "input.c"     /* window-thread input callbacks */
#include "state.c"     /* UI state, notifications, clipping, editor history */
#include "render.c"    /* GL setup, post processing, blur, system stats */
#include "hud.c"       /* HUD elements */
#include "extra.c"
#include "opt.c"
#include "packs.c"     /* clear water/lava and hurt color through a generated resource pack */       /* FPS unlock, Mesa driver options, game graphics boost */     /* timers, input stats, system monitors, alerts, screenshots, FPS limiter, screen effects */
#include "widgets.c"   /* widgets, setting rows, popups, color picker */
#include "pages.c"     /* Settings Center pages */
#include "gui.c"       /* the main menu window */
#include "editor.c"    /* HUD layout editor */
#include "main.c"      /* per-frame logic and entry points */
#ifdef EMBER_ANDROID
#include "android/plat_android.c"  /* LeviLauncher entry points, hooks, input callbacks */
#endif
#ifdef _WIN32
#include "win/client_api.c"        /* what win/client_win.c (hooks, window, GameInput) calls */
#endif

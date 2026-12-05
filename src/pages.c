/* ================================================================ Settings Center pages */
enum { SP_OVERVIEW, SP_GENERAL, SP_APPEAR, SP_THEMES, SP_GUI, SP_HUD, SP_FONTS, SP_COLORS, SP_ANIM, SP_EFFECTS, SP_MODULES, SP_KEYS,
       SP_PROFILES, SP_PERF, SP_NOTIF, SP_ACCESS, SP_ADV, SP_COUNT };
static const char *const sp_names[SP_COUNT] = {"Overview", "General", "Appearance", "Themes", "GUI Customization", "HUD Customization",
    "Fonts", "Colors", "Animations", "Effects", "Module Settings", "Keybinds", "Profiles", "Performance", "Notifications", "Accessibility", "Advanced"};
static const char *const sp_desc[SP_COUNT] = {"Quick settings, favorites and recent changes", "Keys, behaviour and saving", "Scale, opacity and shadows",
    "Theme Studio: presets and your saved themes", "Sizes and spacing of the menu", "HUD behaviour, the layout editor and saved layouts",
    "Font Studio: typefaces and text styling", "Every color in Ember, plus the gradient", "Animation Studio: motion everywhere", "Blur, glow and depth",
    "Every module and its settings", "Every key binding in one place", "Profiles keep everything: modules, looks, theme, fonts, keys",
    "Keep Ember light", "Pop-up messages", "Readability and comfort", "Backups, recovery and resets"};
static const int sp_module[SP_COUNT] = {-1, M_GENERAL, M_APPEAR, -1, M_GUI, M_HUDG, M_FONTS, M_THEME, M_ANIM, M_EFFECTS, -1, -1, -1, M_PERF, M_NOTIF, M_ACCESS, M_ADV};

static void section(float x, float *y, float w, const char *title) {
    float s = ui.s;
    *y += 8 * s;
    text_ns(x + 2 * s, *y, title, 15 * s, C_TEXT);
    float hw = text_w(title, 15 * s);
    rect(x + hw + 14 * s, *y + 10 * s, w - hw - 16 * s, 1, C_LINE);
    *y += 32 * s;
}
/* a hint line; wraps onto a second line when it doesn't fit the content area */
static void note(float x, float *y, const char *t) {
    float ts = 12 * ui.s, maxw = clip_on ? clip_x + clip_w - x - 16 * ui.s : SW - x;
    if (text_w(t, ts) <= maxw) { text_ns(x, *y, t, ts, C_SUB); *y += 22 * ui.s; return; }
    /* split at the last space that fits */
    char a[200]; s_cpy(a, t, sizeof a); int cut = 0;
    for (int i = 0; a[i]; i++) if (a[i] == ' ') { char c = a[i]; a[i] = 0; if (text_w(a, ts) <= maxw) cut = i; a[i] = c; }
    if (!cut) { char f[200]; text_fit(f, sizeof f, t, ts, maxw); text_ns(x, *y, f, ts, C_SUB); *y += 22 * ui.s; return; }
    a[cut] = 0;
    char f[200]; text_fit(f, sizeof f, a + cut + 1, ts, maxw);
    text_ns(x, *y, a, ts, C_SUB); text_ns(x, *y + 17 * ui.s, f, ts, C_SUB); *y += 39 * ui.s;
}
/* row of buttons from the right edge; returns index pressed or -1 */
static int button_row(float right, float y, float h, const char *const *labels, int n, const int *kinds) {
    float x = right; int hit = -1;
    for (int i = n - 1; i >= 0; i--) {
        float bw = button_w(labels[i], 0.82f); x -= bw;
        if (button(x, y, bw, h, labels[i], 0.82f, kinds ? kinds[i] : 0)) hit = i;
        x -= 6 * ui.s;
    }
    return hit;
}

/* ---------------------------------------------------------------- theme preview */
static Setting theme_backup[MAXS]; static int theme_previewing;
static void theme_preview_begin(void) { if (!theme_previewing) { for (int i = 0; i < MAXS; i++) theme_backup[i] = mods[M_THEME].s[i]; theme_previewing = 1; } }
static void theme_preview_apply(void) {
    theme_previewing = 0;
    const char *n = mods[M_THEME].s[th_name].str;
    push_recent_theme(n); global_save();
    char b[80]; snprintf(b, sizeof b, "Theme %s applied", n); notify(NT_THEME, b);
    mark_dirty();
}
static void theme_preview_cancel(void) { for (int i = 0; i < MAXS; i++) mods[M_THEME].s[i] = theme_backup[i]; theme_previewing = 0; }
static col_t pv_cols[12][6]; static int pv_ok;
static void preset_previews(void) {
    if (pv_ok) return;
    static Setting bk[MAXS];
    for (int i = 0; i < MAXS; i++) bk[i] = mods[M_THEME].s[i];
    for (int p = 0; p < 11; p++) {
        theme_apply_preset(p);
        col_t c[6] = {THEME(TH_BG), THEME(TH_SIDE), THEME(TH_CARD), THEME(TH_ACC), THEME(TH_ACC2), THEME(TH_TEXT)};
        for (int k = 0; k < 6; k++) pv_cols[p][k] = c[k];
        for (int i = 0; i < MAXS; i++) mods[M_THEME].s[i] = bk[i];
    }
    pv_ok = 1;
}
static void theme_card(float x, float y, float w, float h, const col_t *c, const char *name, int sel) {
    float s = ui.s;
    int hov = in_rect(x, y, w, h);
    rrect(x - 2 * s, y - 2 * s, w + 4 * s, h + 4 * s, cr(0.6f) + 2 * s, sel ? ACC : hov ? lerpc(TC(TH_BORDER), C_TEXT, 0.3f) : TC(TH_BORDER));
    rrect(x, y, w, h, cr(0.6f), c[0]);
    float ph = h - 24 * s;
    rrect(x + 6 * s, y + 6 * s, w * 0.22f, ph - 6 * s, 4 * s, c[1]);
    float cx = x + w * 0.22f + 12 * s, cw = w - (cx - x) - 6 * s;
    rrect(cx, y + 6 * s, cw, ph * 0.42f, 4 * s, c[2]);
    rrect(cx, y + 6 * s + ph * 0.48f, cw, ph * 0.42f - 6 * s, 4 * s, c[2]);
    grad_h(cx + 6 * s, y + 6 * s + ph * 0.18f, cw * 0.55f, 3 * s, c[3], c[4]);
    rect(cx + 6 * s, y + 6 * s + ph * 0.66f, cw * 0.4f, 2 * s, alpha(c[5], 0.6f));
    text_raw(x + 8 * s, y + h - 19 * s, name, 11 * s, c[5], 0, 0);
}

/* ---------------------------------------------------------------- saved files (themes / layouts) */
typedef struct { const char *dir; char names[32][40]; int n, stale, renaming; char buf[40]; } FileList;
static FileList fl_themes = {.stale = 1, .renaming = -1}, fl_layouts = {.stale = 1, .renaming = -1};
static char cf_name[40];
static float file_list(FileList *fl, int theme, float x, float y, float w) {
    float s = ui.s, rh = 44 * s, yy = y;
    fl->dir = theme ? theme_dir : layout_dir;
    if (fl->stale) { fl->n = list_dir(fl->dir, ".json", fl->names, 32); fl->stale = 0; }
    if (!fl->n) { text_ns(x + 4 * s, yy + 6 * s, theme ? "No saved themes yet. Save the current colors below." : "No saved layouts yet. Save the current layout below.", 12 * s, C_DIM); return 30 * s; }
    for (int i = 0; i < fl->n; i++) {
        float bh = rh - 6 * s, cy = yy + bh / 2;
        rrect(x, yy, w, bh, cr(0.55f), C_CARD);
        char p[520]; snprintf(p, sizeof p, "%s/%s.json", fl->dir, fl->names[i]);
        if (fl->renaming == i) {
            int done = text_field(x + 10 * s, cy - 14 * s, 200 * s, 28 * s, fl->buf, 40, "Name", 10 * s);
            if (done || edit_buf != fl->buf) {
                char np[520]; named_path(fl->dir, fl->buf, np, sizeof np);
                if (fl->buf[0] && !s_eq(fl->buf, fl->names[i]) && rename(p, np) != 0) notify(NT_ERROR, "Could not rename the file");
                fl->renaming = -1; fl->stale = 1;
            }
        } else text_ns(x + 14 * s, tcy(yy, bh, 14 * s), fl->names[i], 14 * s, C_TEXT);
        static const char *const lt[] = {"Preview", "Rename", "Duplicate", "Export", "Delete"};
        static const char *const ll[] = {"Load", "Rename", "Duplicate", "Export", "Delete"};
        static const int kinds[] = {1, 0, 0, 0, 2};
        int a = button_row(x + w - 8 * s, cy - 13 * s, 26 * s, theme ? lt : ll, 5, kinds);
        char m[200];
        if (a == 0) {
            if (theme) { theme_preview_begin(); if (load_theme_file(p)) s_cpy(mods[M_THEME].s[th_name].str, fl->names[i], 48); else notify(NT_ERROR, "That theme file could not be read"); }
            else { hist_push(); if (load_layout_file(p)) { snprintf(m, sizeof m, "Layout %s loaded", fl->names[i]); notify(NT_PROFILE, m); mark_dirty(); } else notify(NT_ERROR, "That layout file could not be read"); }
        }
        if (a == 1) { fl->renaming = i; s_cpy(fl->buf, fl->names[i], 40); edit_buf = fl->buf; edit_cap = 40; }
        if (a == 2) { char np[520], nm[40]; snprintf(nm, sizeof nm, "%.30s copy", fl->names[i]); named_path(fl->dir, nm, np, sizeof np); copy_file(p, np); fl->stale = 1; }
        if (a == 3) {
            char fn[96], hp[480]; snprintf(fn, sizeof fn, "ember_%s_%s.json", theme ? "theme" : "layout", fl->names[i]);
            for (char *c = fn; *c; c++) if (*c == ' ') *c = '_';
            home_path(fn, hp, sizeof hp);
            if (copy_file(p, hp)) snprintf(m, sizeof m, "Exported to ~/%s", fn); else snprintf(m, sizeof m, "Could not write ~/%s", fn);
            notify(NT_IO, m);
        }
        if (a == 4) { s_cpy(cf_name, fl->names[i], 40); snprintf(m, sizeof m, "Delete %s \"%s\"?", theme ? "theme" : "layout", fl->names[i]); ask_confirm(theme ? CF_DEL_THEME : CF_DEL_LAYOUT, 0, m, "Delete"); }
        yy += rh;
    }
    return yy - y;
}

/* ---------------------------------------------------------------- pages */
static char new_theme_name[40], import_theme_file[64] = "ember_theme.json", new_layout_name[40], import_layout_file[64] = "ember_layout.json";
static float page_themes(float x, float y, float w) {
    float s = ui.s, yy = y;
    preset_previews();
    section(x, &yy, w, "Presets");
    int cols = w > 520 * s ? 4 : 3; float g = 12 * s, cw = (w - g * (cols - 1)) / cols, chh = cw * 0.62f;
    for (int p = 0; p < 12; p++) {
        float cx = x + (p % cols) * (cw + g), cy = yy + (p / cols) * (chh + g);
        col_t cur[6] = {THEME(TH_BG), THEME(TH_SIDE), THEME(TH_CARD), THEME(TH_ACC), THEME(TH_ACC2), THEME(TH_TEXT)};
        theme_card(cx, cy, cw, chh, p == 11 ? cur : pv_cols[p], theme_names[p], s_eq(mods[M_THEME].s[th_name].str, theme_names[p]));
        if (in_rect(cx, cy, cw, chh) && mpress && p != 11) { theme_preview_begin(); theme_apply_preset(p); }
        if (in_rect(cx, cy, cw, chh)) tooltip_candidate(theme_names + p, p == 11 ? "Your current colors. Edit them on the Colors page" : "Click to preview, then Apply or Cancel at the top");
    }
    yy += ((12 + cols - 1) / cols) * (chh + g);
    if (nrecent_themes) {
        text_ns(x, yy + 4 * s, "Recently used:", 12 * s, C_SUB);
        float cx = x + text_w("Recently used:", 12 * s) + 10 * s;
        for (int i = 0; i < nrecent_themes; i++) {
            float bw = button_w(recent_themes[i], 0.82f);
            if (cx + bw > x + w) break;
            if (button(cx, yy, bw, 24 * s, recent_themes[i], 0.82f, 0)) {
                theme_preview_begin();
                int found = 0;
                for (int p = 0; p < 11; p++) if (s_eq(theme_names[p], recent_themes[i])) { theme_apply_preset(p); found = 1; }
                if (!found) { char pth[520]; named_path(theme_dir, recent_themes[i], pth, sizeof pth); if (load_theme_file(pth)) s_cpy(mods[M_THEME].s[th_name].str, recent_themes[i], 48); }
            }
            cx += bw + 6 * s;
        }
        yy += 34 * s;
    }
    section(x, &yy, w, "Your themes");
    yy += file_list(&fl_themes, 1, x, yy, w);
    yy += 8 * s;
    int go = text_field(x, yy, w - 210 * s, 32 * s, new_theme_name, 32, "Theme name", 10 * s);
    if (button(x + w - 200 * s, yy, 200 * s, 32 * s, "Save current colors", 1, 1) || go) {
        const char *nm = new_theme_name[0] ? new_theme_name : "My theme";
        if (save_theme(nm)) { char m[80]; snprintf(m, sizeof m, "Saved theme %s", nm); notify(NT_THEME, m); push_recent_theme(nm); global_save(); fl_themes.stale = 1; new_theme_name[0] = 0; mark_dirty(); }
        else notify(NT_ERROR, "Could not save the theme");
    }
    yy += 44 * s;
    text_ns(x, yy, "Import a theme .json from your home folder", 12 * s, C_SUB); yy += 22 * s;
    go = text_field(x, yy, w - 130 * s, 32 * s, import_theme_file, 64, "file.json", 10 * s);
    if (button(x + w - 120 * s, yy, 120 * s, 32 * s, "Import", 1, 0) || go) {
        char p[480]; home_path(import_theme_file, p, sizeof p);
        theme_preview_begin();
        if (load_theme_file(p)) {
            const char *nm = mods[M_THEME].s[th_name].str;
            char d[520]; named_path(theme_dir, nm, d, sizeof d); copy_file(p, d); fl_themes.stale = 1;
            char m[96]; snprintf(m, sizeof m, "Imported theme %s - Apply to keep it", nm); notify(NT_IO, m);
        } else { theme_preview_cancel(); char m[120]; snprintf(m, sizeof m, "Could not read a theme from ~/%.60s", import_theme_file); notify(NT_ERROR, m); }
    }
    yy += 46 * s;
    note(x, &yy, "Theme files are JSON: { \"ember_theme\": \"2.0\", \"name\": ..., \"settings\": { \"Main background\": \"#AARRGGBB\", ... } }");
    return yy - y;
}
static float page_colors(float x, float y, float w) {
    float s = ui.s, yy = y;
    text_ns(x, yy, "Gradient preview", 12 * s, C_SUB); yy += 20 * s;
    rrect(x, yy, w, 34 * s, cr(0.5f), TC(TH_BG2));
    flush(); float cx0 = clip_x, cy0 = clip_y, cw0 = clip_w, ch0 = clip_h;
    set_clip(maxf(x + 3 * s, cx0), maxf(yy + 3 * s, cy0), w - 6 * s, minf(28 * s, maxf(0, cy0 + ch0 - yy - 3 * s)));
    grad_rect(x + 3 * s, yy + 3 * s, w - 6 * s, 28 * s);
    set_clip(cx0, cy0, cw0, ch0);
    yy += 44 * s;
    note(x, &yy, "Editing any color switches the theme to Custom. Save it on the Themes page to keep it.");
    yy += settings_list(M_THEME, x, yy, w);
    return yy - y;
}
static float page_fonts(float x, float y, float w) {
    float s = ui.s, yy = y;
    float ph = 112 * s;
    rrect(x, yy, w, ph, cr(0.6f), TC(TH_BG2));
    text_ns(x + 16 * s, yy + 12 * s, "Menu text - The quick brown fox jumps over the lazy dog", 15 * s, C_TEXT);
    text_ns(x + 16 * s, yy + 36 * s, "0123456789  !?#%&  ABCDEFGHIJKLMNOPQRSTUVWXYZ", 12 * s, C_SUB);
    hud_text_style(-1);
    ts_hud.shadow = 1;
    rrect(x + 14 * s, yy + 60 * s, 250 * s, 38 * s, 6 * s, THEME(TH_HUD_BG));
    text(x + 26 * s, yy + 69 * s, "HUD text  FPS 144  CPS 9", 16 * s, THEME(TH_HUD_TEXT));
    tst = &ts_gui;
    yy += ph + 10 * s;
    if (!fonts_scanned) fonts_scan();
    char b[200], bf[200]; snprintf(b, sizeof b, "%d fonts found. Add your own .ttf/.otf files to: %.120s", nfont_files, fonts_dir);
    text_fit(bf, sizeof bf, b, 11.5f * s, w - 124 * s);
    text_ns(x, yy, bf, 11.5f * s, C_SUB);
    static char fonts_tip[200]; s_cpy(fonts_tip, b, sizeof fonts_tip);
    if (in_rect(x, yy - 4 * s, w - 124 * s, 18 * s)) tooltip_candidate(&nfont_files, fonts_tip);
    if (button(x + w - 110 * s, yy - 6 * s, 110 * s, 26 * s, "Rescan fonts", 0.85f, 0)) { fonts_scan(); nfont_failed = 0; snprintf(b, sizeof b, "Found %d fonts", nfont_files); notify(NT_INFO, b); }
    yy += 28 * s;
    if (nfont_failed) { snprintf(b, sizeof b, "Could not load: %s%s", font_failed[0], nfont_failed > 1 ? " and others (Inter is used instead)" : " (Inter is used instead)"); text_ns(x, yy, b, 11.5f * s, bad_col()); yy += 22 * s; }
    yy += settings_list(M_FONTS, x, yy, w);
    return yy - y;
}
static float page_hud(float x, float y, float w) {
    float s = ui.s, yy = y;
    if (button(x, yy, 180 * s, 34 * s, "Open HUD editor", 1, 1)) { edit_mode = 1; gui_open = 0; t_edit = 0; hpos = hcount = 0; popup = POP_NONE; }
    text_ns(x + 194 * s, tcy(yy, 34 * s, 12 * s), "Drag, resize, align, layer, lock and hide HUD elements", 12 * s, C_SUB);
    yy += 46 * s;
    yy += settings_list(M_HUDG, x, yy, w);
    section(x, &yy, w, "Saved layouts");
    yy += file_list(&fl_layouts, 0, x, yy, w);
    yy += 8 * s;
    int go = text_field(x, yy, w - 210 * s, 32 * s, new_layout_name, 32, "Layout name", 10 * s);
    if (button(x + w - 200 * s, yy, 200 * s, 32 * s, "Save current layout", 1, 1) || go) {
        const char *nm = new_layout_name[0] ? new_layout_name : "My layout";
        if (save_layout(nm)) { char m[80]; snprintf(m, sizeof m, "Saved layout %s", nm); notify(NT_SAVE, m); fl_layouts.stale = 1; new_layout_name[0] = 0; }
        else notify(NT_ERROR, "Could not save the layout");
    }
    yy += 44 * s;
    text_ns(x, yy, "Import a layout .json from your home folder", 12 * s, C_SUB); yy += 22 * s;
    go = text_field(x, yy, w - 130 * s, 32 * s, import_layout_file, 64, "file.json", 10 * s);
    if (button(x + w - 120 * s, yy, 120 * s, 32 * s, "Import", 1, 0) || go) {
        char p[480]; home_path(import_layout_file, p, sizeof p);
        hist_push();
        if (load_layout_file(p)) {
            char nm[40]; s_cpy(nm, imported_name[0] ? imported_name : "Imported layout", 40);
            save_layout(nm); fl_layouts.stale = 1; mark_dirty();
            char m[96]; snprintf(m, sizeof m, "Imported and applied layout %s", nm); notify(NT_IO, m);
        } else { char m[120]; snprintf(m, sizeof m, "Could not read a layout from ~/%.60s", import_layout_file); notify(NT_ERROR, m); }
    }
    yy += 44 * s;
    return yy - y;
}
static float page_overview(float x, float y, float w) {
    float s = ui.s, yy = y;
    section(x, &yy, w, "Quick theme");
    preset_previews();
    float d = minf(30 * s, (w - 11 * 8 * s) / 12);
    for (int p = 0; p < 11; p++) {
        float cx = x + p * (d + 8 * s);
        int hov = in_rect(cx, yy, d, d);
        circle(cx + d / 2, yy + d / 2, d / 2 + (hov ? 2 * s : 0), pv_cols[p][0] | 0xFF000000);
        circle(cx + d / 2, yy + d / 2, d / 3, pv_cols[p][3]);
        if (s_eq(mods[M_THEME].s[th_name].str, theme_names[p])) ring(cx + d / 2, yy + d / 2, d / 2 + 3 * s, 1.5f * s, ACC);
        if (hov) tooltip_candidate(theme_names + p, theme_names[p]);
        if (hov && mpress) { theme_apply_preset(p); theme_preview_apply(); }
    }
    yy += d + 12 * s;
    section(x, &yy, w, "Quick settings");
    static const struct { int m; const char *n; } quick[] = {{M_APPEAR, "Menu scale"}, {M_APPEAR, "Global HUD scale"}, {M_ANIM, "Preset"},
        {M_FONTS, "GUI font"}, {M_FONTS, "HUD font"}, {M_EFFECTS, "Background blur"}, {M_NOTIF, "Position"}, {M_ACCESS, "Reduced motion"}};
    Ref refs[16]; int n = 0;
    for (unsigned i = 0; i < sizeof quick / sizeof *quick; i++) { int k = setting_index(quick[i].m, quick[i].n); refs[n].m = (short)quick[i].m; refs[n].i = (short)k; n++; }
    yy += settings_refs(refs, n, x, yy, w, 1);
    section(x, &yy, w, "Favorites");
    n = 0;
    static Ref favs[64];
    for (int m = 0; m < M_COUNT && n < 64; m++) for (int i = 0; i < mods[m].ns && n < 64; i++) if (mods[m].s[i].fav) { favs[n].m = (short)m; favs[n].i = (short)i; n++; }
    if (n) yy += settings_refs(favs, n, x, yy, w, 1); else note(x, &yy, "Hover any setting and click the star to pin it here.");
    section(x, &yy, w, "Recently changed");
    if (nrecent_set) yy += settings_refs(recent_set, nrecent_set, x, yy, w, 1); else note(x, &yy, "Settings you change show up here.");
    return yy - y;
}
static void open_module_page(int m);
static float page_modules(float x, float y, float w) {
    float s = ui.s, yy = y, rh = 44 * s;
    for (int m = M_FIRSTMOD; m < M_COUNT; m++) {
        Module *md = &mods[m];
        if (md->extra && !md->on) continue;
        float bh = rh - 6 * s, cy = yy + bh / 2;
        int hov = in_rect(x, yy, w, bh);
        rrect(x, yy, w, bh, cr(0.55f), hov ? C_CARD_H : C_CARD);
        text_ns(x + 14 * s, tcy(yy, bh, 14 * s), md->name, 14 * s, C_TEXT);
        text_ns(x + 180 * s, tcy(yy, bh, 12 * s), md->desc, 12 * s, C_SUB);
        md->t_on = approach(md->t_on, md->on, dt, 14);
        float tx = x + w - 14 * s - tog_w();
        toggle_switch(tx, cy - tog_h() / 2, md->t_on);
        if (in_rect(tx, cy - tog_h() / 2, tog_w(), tog_h()) && mpress) { set_on(m, !md->on); mpress = 0; }
        if (button(tx - 92 * s, cy - 13 * s, 82 * s, 26 * s, "Settings", 0.85f, 0)) open_module_page(m);
        yy += rh;
    }
    return yy - y;
}
/* keybinds */
typedef struct { Setting *s; Setting *mode; int m, i; const char *owner, *label; } KB;
static int kb_list(KB *out, int max) {
    int n = 0;
    for (int i = G_MENUKEY; i <= G_PREVKEY && n < max; i++) { KB k = {&mods[M_GENERAL].s[i], 0, M_GENERAL, i, "Menu", mods[M_GENERAL].s[i].name}; out[n++] = k; }
    for (int p = 0; p < nprof && n < max; p++) { KB k = {&prof_keys[p], 0, -2, p, "Profile", prof_names[p]}; out[n++] = k; }
    for (int m = M_FIRSTMOD; m < M_COUNT && n < max; m++) {
        Module *md = &mods[m];
        if (md->extra && !md->on) continue;
        for (int i = 0; i < md->ns && n < max; i++) {
            Setting *st = &md->s[i];
            if (st->type != ST_KEY) continue;
            Setting *mode = s_eq(st->name, "Toggle key") && i + 1 < md->ns && s_eq(md->s[i + 1].name, "Key mode") ? &md->s[i + 1] : 0;
            KB k = {st, mode, m, i, md->name, st->name}; out[n++] = k;
        }
    }
    return n;
}
static int ci_has(const char *h, const char *n) {
    if (!n[0]) return 1;
    for (int i = 0; h[i]; i++) {
        int j = 0;
        while (n[j]) { char a = h[i + j], b = n[j]; if (a >= 'A' && a <= 'Z') a += 32; if (b >= 'A' && b <= 'Z') b += 32; if (a != b) break; j++; }
        if (!n[j]) return 1;
    }
    return 0;
}
static float page_keys(float x, float y, float w) {
    float s = ui.s, yy = y, rh = 44 * s;
    static KB kb[96]; int n = kb_list(kb, 96), conflicts = 0;
    note(x, &yy, "Click a key box and press a key. Esc or the x button clears it. Hold mode keeps a module on only while the key is held.");
    const char *group = 0;
    for (int k = 0; k < n; k++) {
        KB *b = &kb[k];
        char full[96]; snprintf(full, sizeof full, "%s %s", b->owner, b->label);
        if (!ci_has(full, set_search)) continue;
        const char *g = b->m == M_GENERAL ? "Menu & actions" : b->m == -2 ? "Profile switching" : "Modules";
        if (g != group) { group = g; section(x, &yy, w, g); }
        float bh = rh - 6 * s, cy = yy + bh / 2;
        rrect(x, yy, w, bh, cr(0.55f), in_rect(x, yy, w, bh) ? C_CARD_H : C_CARD);
        if (b->m == M_GENERAL || b->m == -2) text_ns(x + 14 * s, tcy(yy, bh, 14 * s), b->label, 14 * s, C_TEXT);
        else { float ow = text_w(b->owner, 14 * s); text_ns(x + 14 * s, tcy(yy, bh, 14 * s), b->owner, 14 * s, C_TEXT); text_ns(x + 22 * s + ow, tcy(yy, bh, 12 * s), b->m == -2 ? "" : b->label, 12 * s, C_SUB); }
        /* conflicts */
        int v = (int)b->s->v; const char *other = 0;
        if (v > 0) for (int j = 0; j < n; j++) if (j != k && (int)kb[j].s->v == v) { other = kb[j].m == M_GENERAL || kb[j].m == -2 ? kb[j].label : kb[j].owner; break; }
        float rx = x + w - 12 * s;
        if (b->s->v > 0) { if (button(rx - 26 * s, cy - 13 * s, 26 * s, 26 * s, "x", 0.9f, 3)) { b->s->v = 0; if (b->m == -2) index_save(); else touch(b->m, b->i); } }
        rx -= 32 * s;
        const char *kn = capturing == b->s ? "Press a key..." : key_name(v);
        float kw = maxf(text_w(kn, 13 * s) + 24 * s, 96 * s);
        int kh = in_rect(rx - kw, cy - 14 * s, kw, 28 * s);
        rrect_border(rx - kw, cy - 14 * s, kw, 28 * s, 7 * s, 1.2f * s, capturing == b->s ? ACC : other ? bad_col() : kh ? lerpc(TC(TH_BORDER), C_TEXT, 0.25f) : TC(TH_BORDER), TC(TH_BTN));
        text_ns(rx - kw + (kw - text_w(kn, 13 * s)) / 2, tcy(cy - 14 * s, 28 * s, 13 * s), kn, 13 * s, capturing == b->s ? ACC : C_TEXT);
        if (kh && mpress) { capturing = b->s; cap_m = b->m; cap_i = b->i; a_capture = 1; }
        rx -= kw + 8 * s;
        if (b->mode) {
            const char *mo = key_modes[(int)(b->mode->v + 0.5f)];
            float mw = 78 * s; int mh = in_rect(rx - mw, cy - 14 * s, mw, 28 * s);
            rrect_border(rx - mw, cy - 14 * s, mw, 28 * s, 7 * s, 1, mh ? lerpc(TC(TH_BORDER), C_TEXT, 0.25f) : TC(TH_BORDER), TC(TH_BG2));
            text_ns(rx - mw + (mw - text_w(mo, 12 * s)) / 2, tcy(cy - 14 * s, 28 * s, 12 * s), mo, 12 * s, C_TEXT);
            if (mh) tooltip_candidate(b->mode, "Toggle or Hold - click to switch");
            if (mh && mpress) { b->mode->v = b->mode->v > 0.5f ? 0 : 1; touch(b->m, b->i + 1); }
            rx -= mw + 8 * s;
        }
        if (other) { conflicts++; char cm[64]; snprintf(cm, sizeof cm, "Also used by %s", other); text_ns(rx - text_w(cm, 11 * s), tcy(yy, bh, 11 * s), cm, 11 * s, bad_col()); }
        yy += rh;
    }
    yy += 6 * s;
    if (button(x, yy, 160 * s, 32 * s, "Reset all keybinds", 1, 0)) ask_confirm(CF_RESET_KEYS, 0, "Reset every keybind to its default?", "Reset");
    if (conflicts) { char cm[64]; snprintf(cm, sizeof cm, "%d conflicting binding%s", conflicts, conflicts == 1 ? "" : "s"); text_ns(x + 172 * s, tcy(yy, 32 * s, 12 * s), cm, 12 * s, bad_col()); }
    yy += 44 * s;
    return yy - y;
}
static int preview_prev = -1;
static char prof_new[24], prof_import[64] = "ember_import.json", prof_rename[24];
static int renaming = -1;
static float page_profiles(float x, float y, float w) {
    float s = ui.s, yy = y, rh = 46 * s;
    for (int i = 0; i < nprof; i++) {
        int act = i == active_prof;
        float bh = rh - 6 * s, cy = yy + bh / 2;
        rrect_border(x, yy, w, bh, cr(0.6f), 1.2f * s, act ? alpha(ACC, 0.8f) : TC(TH_BORDER), act ? lerpc(C_CARD, ACC, 0.05f) : C_CARD);
        circle(x + 18 * s, cy, 4 * s, act ? ACC : C_DIM);
        if (renaming == i) {
            int done = text_field(x + 32 * s, cy - 14 * s, 170 * s, 28 * s, prof_rename, 24, "Profile name", 10 * s);
            if (done || edit_buf != prof_rename) { if (prof_rename[0]) s_cpy(prof_names[i], prof_rename, 24); renaming = -1; index_save(); }
        } else {
            char nm[24]; text_fit(nm, 24, prof_names[i], 15 * s, 150 * s);
            text_ns(x + 32 * s, tcy(yy, bh, 15 * s), nm, 15 * s, C_TEXT);
            if (act) { float tw = text_w(nm, 15 * s); rrect(x + 40 * s + tw, cy - 9 * s, 52 * s, 18 * s, 9 * s, alpha(ACC, 0.2f)); text_ns(x + 49 * s + tw, tcy(cy - 9 * s, 18 * s, 10 * s), "ACTIVE", 10 * s, ACC); }
        }
        static const char *const la[] = {"Rename", "Duplicate", "Export", "Delete"};
        static const char *const lo[] = {"Load", "Preview", "Rename", "Duplicate", "Export", "Delete"};
        static const int ka[] = {0, 0, 0, 2}, ko[] = {1, 0, 0, 0, 0, 2};
        int a = act ? button_row(x + w - 8 * s, cy - 13 * s, 26 * s, la, 4, ka) : button_row(x + w - 8 * s, cy - 13 * s, 26 * s, lo, 6, ko);
        if (a >= 0 && act) a += 2;
        char m[200];
        if (a == 0) switch_profile(i);
        if (a == 1) { cfg_save(); preview_prev = active_prof; load_profile(i); snprintf(m, sizeof m, "Previewing %s - nothing is saved until you apply", prof_names[i]); notify(NT_PROFILE, m); }
        if (a == 2) { renaming = i; s_cpy(prof_rename, prof_names[i], 24); edit_buf = prof_rename; edit_cap = 24; }
        if (a == 3) { if (duplicate_profile(i) >= 0) { snprintf(m, sizeof m, "Duplicated %s", prof_names[i]); notify(NT_PROFILE, m); } }
        if (a == 4) {
            if (i != active_prof) { cfg_save(); load_profile(i); }
            char fn[64], p[480], c[24]; s_cpy(c, prof_names[i], 24);
            for (char *q2 = c; *q2; q2++) if (*q2 == ' ' || *q2 == '/') *q2 = '_';
            snprintf(fn, sizeof fn, "ember_profile_%s.json", c); home_path(fn, p, sizeof p);
            if (export_json(p, prof_names[i], 0)) snprintf(m, sizeof m, "Exported to ~/%s", fn); else snprintf(m, sizeof m, "Could not write %.150s", p);
            notify(NT_IO, m);
            if (i != active_prof) { int cur = active_prof; load_profile(cur); }
        }
        if (a == 5) { snprintf(m, sizeof m, "Delete profile \"%s\"?", prof_names[i]); ask_confirm(CF_DEL_PROFILE, i, m, "Delete"); }
        yy += rh;
    }
    yy += 8 * s;
    text_ns(x, yy, "New profile (starts as a copy of your current setup)", 12 * s, C_SUB); yy += 22 * s;
    int go = text_field(x, yy, w - 130 * s, 32 * s, prof_new, 24, "Profile name", 10 * s);
    if (button(x + w - 120 * s, yy, 120 * s, 32 * s, "Create", 1, 1) || go) {
        if (new_profile(prof_new) >= 0) { char m[64]; snprintf(m, sizeof m, "Created profile %s", prof_names[active_prof]); notify(NT_PROFILE, m); prof_new[0] = 0; }
    }
    yy += 44 * s;
    text_ns(x, yy, "Import a profile .json from your home folder", 12 * s, C_SUB); yy += 22 * s;
    go = text_field(x, yy, w - 130 * s, 32 * s, prof_import, 64, "file.json", 10 * s);
    if (button(x + w - 120 * s, yy, 120 * s, 32 * s, "Import", 1, 0) || go) {
        char p[480]; home_path(prof_import, p, sizeof p);
        char m[200]; if (import_profile_json(p)) { snprintf(m, sizeof m, "Imported as profile %s", prof_names[active_prof]); notify(NT_IO, m); }
        else { snprintf(m, sizeof m, "Could not read a profile from ~/%.60s", prof_import); notify(NT_ERROR, m); }
    }
    yy += 44 * s;
    if (button(x, yy, 150 * s, 32 * s, "Save now", 1, 0)) { cfg_save(); notify_c(NT_INFO, "Profile saved", ACC); }
    note(x + 162 * s, &yy, "Profiles are also saved automatically (see General).");
    yy += 14 * s;
    return yy - y;
}
static float page_adv(float x, float y, float w) {
    float s = ui.s, yy = y;
    yy += settings_list(M_ADV, x, yy, w);
    section(x, &yy, w, "Backups");
    int any = 0;
    for (int slot = 1; slot <= 10; slot++) {
        char d[64]; int cnt; backup_info(slot, d, sizeof d, &cnt);
        if (!d[0]) continue;
        any = 1;
        float bh = 38 * s;
        rrect(x, yy, w, bh, cr(0.5f), C_CARD);
        char b[120]; snprintf(b, sizeof b, "%s   -   %d profile%s%s", d, cnt, cnt == 1 ? "" : "s", slot == backup_slot ? "   (newest)" : "");
        text_ns(x + 14 * s, tcy(yy, bh, 13 * s), b, 13 * s, C_TEXT);
        if (button(x + w - 98 * s, yy + 6 * s, 90 * s, bh - 12 * s, "Restore", 0.85f, 0)) { char m[120]; snprintf(m, sizeof m, "Restore the backup from %s? Current profiles are replaced.", d); ask_confirm(CF_RESTORE, slot, m, "Restore"); }
        yy += bh + 6 * s;
    }
    if (!any) note(x, &yy, "No backups yet.");
    if (button(x, yy + 4 * s, 150 * s, 32 * s, "Back up now", 1, 0)) { cfg_save(); make_backup(); notify(NT_SAVE, "Backup created"); }
    yy += 46 * s;
    section(x, &yy, w, "Everything");
    if (button(x, yy, 170 * s, 32 * s, "Export everything", 1, 0)) {
        char where[480], m[200]; int n = export_all(where, sizeof where);
        snprintf(m, sizeof m, "Exported %d profiles + themes + layouts to %.120s", n, where); notify(NT_IO, m);
    }
    if (button(x + 180 * s, yy, 170 * s, 32 * s, "Import everything", 1, 0)) {
        int n = import_all(); char m[120];
        if (n) { snprintf(m, sizeof m, "Imported %d files from ~/ember_export", n); notify(NT_IO, m); fl_themes.stale = fl_layouts.stale = 1; }
        else notify(NT_ERROR, "Nothing to import in ~/ember_export");
    }
    if (button(x + w - 170 * s, yy, 170 * s, 32 * s, "Reset everything", 1, 2)) ask_confirm(CF_RESET_ALL, 0, "Reset every module and setting in this profile?", "Reset");
    yy += 44 * s;
    char b[560]; snprintf(b, sizeof b, "Config folder: %.200s", prof_dir); note(x, &yy, b);
    return yy - y;
}
static float page_perf(float x, float y, float w) {
    float s = ui.s, yy = y;
    char b[160];
    snprintf(b, sizeof b, "Ember overlay: %.2f ms per frame   -   game: %d FPS%s", overlay_avg, (int)(fps_val + 0.5f), effects_reduced ? "   -   effects reduced" : "");
    rrect(x, yy, w, 40 * s, cr(0.5f), TC(TH_BG2));
    text_ns(x + 14 * s, tcy(yy, 40 * s, 13 * s), b, 13 * s, C_TEXT);
    yy += 52 * s;
    yy += settings_list(M_PERF, x, yy, w);
    return yy - y;
}
/* global search over every setting of every module and page */
static float page_search(float x, float y, float w) {
    float s = ui.s, yy = y;
    static Ref res[80]; int n = 0;
    for (int m = 0; m < M_COUNT && n < 80; m++) {
        if (mods[m].extra && !mods[m].on) continue;
        for (int i = 0; i < mods[m].ns && n < 80; i++) {
            Setting *st = &mods[m].s[i];
            if (st->type == ST_HEADER || st->hidden) continue;
            if (ci_has(st->name, set_search) || (st->desc && ci_has(st->desc, set_search)) || ci_has(mods[m].name, set_search)) { res[n].m = (short)m; res[n].i = (short)i; n++; }
        }
    }
    char b[64]; snprintf(b, sizeof b, "%d%s result%s", n, n == 80 ? "+" : "", n == 1 ? "" : "s"); note(x, &yy, b);
    yy += settings_refs(res, n, x, yy, w, 1);
    if (!n) text_ns(x, yy + 10 * s, "No settings match. Try fewer letters.", 14 * s, C_DIM);
    return yy - y + 40 * s;
}
static int open_t_reset;
static float draw_settings_page(int p, float x, float y, float w) {
    float s = ui.s, h = 0;
    if (set_search[0] && p != SP_KEYS) return page_search(x, y, w);
    switch (p) {
    case SP_OVERVIEW: h = page_overview(x, y, w); break;
    case SP_THEMES: h = page_themes(x, y, w); break;
    case SP_COLORS: h = page_colors(x, y, w); break;
    case SP_FONTS: h = page_fonts(x, y, w); break;
    case SP_HUD: h = page_hud(x, y, w); break;
    case SP_MODULES: h = page_modules(x, y, w); break;
    case SP_KEYS: h = page_keys(x, y, w); break;
    case SP_PROFILES: h = page_profiles(x, y, w); break;
    case SP_ADV: h = page_adv(x, y, w); break;
    case SP_PERF: h = page_perf(x, y, w); break;
    case SP_ANIM:
        if (button(x, y, 200 * s, 32 * s, "Replay menu animation", 1, 0)) open_t_reset = 1;
        h = 44 * s + settings_list(M_ANIM, x, y + 44 * s, w); break;
    case SP_NOTIF:
        if (button(x, y, 200 * s, 32 * s, "Send test notification", 1, 0)) notify_c(NT_INFO, "This is how notifications look", ACC);
        h = 44 * s + settings_list(M_NOTIF, x, y + 44 * s, w); break;
    default: if (sp_module[p] >= 0) h = settings_list(sp_module[p], x, y, w);
    }
    if (sp_module[p] >= 0) {
        char b[64]; snprintf(b, sizeof b, "Reset %s", sp_names[p]);
        if (button(x, y + h + 8 * s, button_w(b, 0.9f), 32 * s, b, 0.9f, 0)) { char m[96]; snprintf(m, sizeof m, "Reset every setting on the %s page?", sp_names[p]); ask_confirm(CF_RESET_PAGE, sp_module[p], m, "Reset"); }
        h += 52 * s;
    }
    return h;
}
static void do_confirmed(int action, int arg) {
    char p[520];
    switch (action) {
    case CF_DEL_PROFILE: delete_profile(arg); notify(NT_PROFILE, "Profile deleted"); break;
    case CF_DEL_THEME: named_path(theme_dir, cf_name, p, sizeof p); remove(p); fl_themes.stale = 1; notify(NT_THEME, "Theme deleted"); break;
    case CF_DEL_LAYOUT: named_path(layout_dir, cf_name, p, sizeof p); remove(p); fl_layouts.stale = 1; notify(NT_INFO, "Layout deleted"); break;
    case CF_RESET_ALL: for (int m = 0; m < M_COUNT; m++) module_defaults(&mods[m]); sync_anims(); mark_dirty(); notify(NT_INFO, "Everything was reset to defaults"); break;
    case CF_RESTORE: if (restore_backup(arg)) notify(NT_PROFILE, "Backup restored"); else notify(NT_ERROR, "That backup could not be read"); break;
    case CF_RESET_PAGE: reset_module(arg); notify(NT_INFO, "Page reset to defaults"); break;
    case CF_RESET_KEYS: {
        static KB kb[96]; int n = kb_list(kb, 96);
        for (int k = 0; k < n; k++) { kb[k].s->v = kb[k].s->def; if (kb[k].mode) kb[k].mode->v = 0; }
        index_save(); mark_dirty(); notify(NT_INFO, "Keybinds reset");
    } break;
    }
}

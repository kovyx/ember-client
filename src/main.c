/* ================================================================ per-frame logic */
static void touch(int m, int i) {
    mark_dirty();
    if (m >= 0) push_recent_setting(m, i);
    if (m == M_ANIM) { if (i == AN_PRESET) anim_apply_preset(SI(M_ANIM, AN_PRESET)); else if (i != AN_HUD && i != AN_WM) mods[M_ANIM].s[AN_PRESET].v = 9; }
    if (m == M_THEME && i != th_name && !theme_previewing && !s_eq(mods[M_THEME].s[th_name].str, "Custom")) s_cpy(mods[M_THEME].s[th_name].str, "Custom", 48);
    if (m == -2) index_save();
}
static void open_gui(void) {
    gui_open = 1; gui_t = SI(M_ANIM, AN_OPEN) == 5 ? 1 : 0; gui_open_t = t_now; grid_open_t = t_now;
    if (!SB(M_GENERAL, G_REMEMBER)) { view = VIEW_MODULES; page = -1; cat = CAT_ALL; }
    if (locked() || cursor_virtual) { mx = SW / 2; my = SH / 2; }
}
static void close_gui(void) {
    num_commit();
    if (popup == POP_PICKER) close_picker();
    gui_open = 0; edit_mode = 0; capturing = 0; a_capture = 0; edit_buf = 0; dragging_slider = 0; drag_mod = -1; popup = POP_NONE; renaming = -1;
    eyedrop = 0;
    if (theme_previewing) theme_preview_cancel();
    if (preview_prev >= 0) { load_profile(preview_prev); preview_prev = -1; index_save(); notify(NT_PROFILE, "Profile preview cancelled"); }
    if (SB(M_GENERAL, G_AUTOSAVE)) cfg_save();
}
static char key_char(int k, int shift) {
    if (k >= 'A' && k <= 'Z') return (char)(shift ? k : k + 32);
    if (k >= '0' && k <= '9') { if (shift) { static const char sh[] = ")!@#$%^&*("; return sh[k - '0']; } return (char)k; }
    if (k == 32) return ' ';
    if (k == 189) return shift ? '_' : '-';
    if (k == 190) return shift ? '>' : '.';
    if (k == 191) return shift ? '?' : '/';
    if (k == 188) return shift ? '<' : ',';
    if (k == 187) return shift ? '+' : '=';
    if (k == 186) return shift ? ':' : ';';
    if (k == 222) return shift ? '"' : '\'';
    if (k == 219) return shift ? '{' : '[';
    if (k == 221) return shift ? '}' : ']';
    if (k >= 0x60 && k <= 0x69) return (char)('0' + k - 0x60);
    return 0;
}
static int profile_switch_key(int k) {
    for (int p = 0; p < nprof; p++) if ((int)prof_keys[p].v == k) { switch_profile(p); return 1; }
    if (k == SI(M_GENERAL, G_NEXTKEY)) { switch_profile((active_prof + 1) % nprof); return 1; }
    if (k == SI(M_GENERAL, G_PREVKEY)) { switch_profile((active_prof + nprof - 1) % nprof); return 1; }
    return 0;
}
static void process_input(void) {
    mpress = mrelease = rpress = 0; wheel = 0; nkp = nkr = 0; enter_pressed = 0;
    Ev e;
    while (pop_ev(&e)) {
        switch (e.type) {
        case EV_TOGGLE_GUI:
            if (eyedrop) { eyedrop = 0; break; }
            if (gui_open || edit_mode) close_gui(); else open_gui();
            break;
        case EV_OPEN_SETTINGS: open_gui(); goto_settings(SP_OVERVIEW); break;
        case EV_OPEN_EDITOR: edit_mode = 1; t_edit = 0; hpos = hcount = 0; if (locked() || cursor_virtual) { mx = SW / 2; my = SH / 2; } break;
        case EV_MOVE_REL: cursor_virtual = 1; mx = clampf(mx + e.x, 0, SW - 1); my = clampf(my + e.y, 0, SH - 1); break;
        case EV_MOVE_ABS: cursor_virtual = 0; mx = e.x; my = e.y; break;
        case EV_BTN:
            if (e.a == 1) { if (e.b == 0) { mdown = 1; mpress = 1; } else { mdown = 0; mrelease = 1; } }
            if (e.a == 2) { if (e.b == 0) { rpress = 1; rdown = 1; } else rdown = 0; }
            if (!cursor_virtual && e.b == 0 && !locked()) { mx = e.x; my = e.y; }
            break;
        case EV_SCROLL: wheel += e.y; break;
        case EV_ZOOMSCROLL: zoom_extra = clampf(zoom_extra * (e.y > 0 ? 1.15f : 1 / 1.15f), 0.25f, 4); break;
        case EV_CLICK: {
            int b = e.a - 1;
            if (nclick[b] == 64) { for (int i = 1; i < 64; i++) clicks[b][i - 1] = clicks[b][i]; nclick[b]--; }
            clicks[b][nclick[b]++] = e.t;
            key_counts[4 + b]++;
            extra_click(b);
            if (b == 0) click_kick = 1;
        } break;
        case EV_KEY:
            if (e.b == 0 && nkp < 32) key_presses[nkp++] = e.a;
            if (e.b == 2 && nkr < 32) key_releases[nkr++] = e.a;
            if (e.b == 0 && e.a == (int)mods[M_ZOOM].s[0].v) zoom_extra = 1;
            if (e.b == 0 && !gui_open && !edit_mode && locked()) {
                int arrows = SI(M_KEYS, 0) == 1;
                if (e.a == (arrows ? 38 : 'W')) key_counts[0]++; else if (e.a == (arrows ? 37 : 'A')) key_counts[1]++;
                else if (e.a == (arrows ? 40 : 'S')) key_counts[2]++; else if (e.a == (arrows ? 39 : 'D')) key_counts[3]++;
                else if (e.a == 32) key_counts[6]++;
            }
            break;
        }
    }
    if (!(gui_open || edit_mode || eyedrop)) mdown = rdown = 0;
    int shift = keydown[16] || keydown[16 | 256], ctrl = keydown[17] || keydown[17 | 256];
    if (num_target && edit_buf != num_buf) num_commit();
    for (int i = 0; i < nkp; i++) {
        int k = key_presses[i];
        if (capturing) {
            capturing->v = (k == 27) ? 0 : (float)k; capturing = 0; a_capture = 0;
            touch(cap_m, cap_i);
            key_presses[i] = 0;
            continue;
        }
        if (gui_open || edit_mode) {
            if (edit_buf) {
                int n = s_len(edit_buf);
                if (k == 27) { if (edit_buf == num_buf) num_target = 0; edit_buf = 0; }
                else if (k == 13) { enter_pressed = 1; if (edit_buf == num_buf) { num_commit(); edit_buf = 0; enter_pressed = 0; } }
                else if (k == 8) { if (n) edit_buf[n - 1] = 0; }
                else if (ctrl && k == 'A') edit_buf[0] = 0;
                else { char c = key_char(k, shift); if (c && n < edit_cap - 1) { edit_buf[n] = c; edit_buf[n + 1] = 0; if (edit_buf == search) scroll_t = 0; } }
                key_presses[i] = 0;
                continue;
            }
            if (k == 27) {
                if (eyedrop) eyedrop = 0;
                else if (popup == POP_PICKER) close_picker();
                else if (popup) popup = POP_NONE;
                else if (edit_mode) { edit_mode = 0; gui_open = 1; gui_t = 1; cfg_save(); }
                else if (view == VIEW_SETTINGS && set_search[0]) set_search[0] = 0;
                else if (view == VIEW_MODULES && page >= 0) { page = -1; t_page = 0; grid_open_t = t_now; }
                else close_gui();
            }
            if (edit_mode && ctrl && k == 'Z') undo();
            if (edit_mode && ctrl && k == 'Y') redo();
            continue;
        }
        if (k == 112 && SB(M_HUDG, H_F1)) hud_hidden_f1 = !hud_hidden_f1;
        if (extra_key(k)) continue;
        if (k > 0 && profile_switch_key(k)) continue;
        for (int m = M_FIRSTMOD; m < M_COUNT; m++) {
            Module *md = &mods[m];
            if (!md->toggleable) continue;
            Setting *st = find_setting(md, "Toggle key"), *mode = find_setting(md, "Key mode");
            if (!st || st->v <= 0 || (int)st->v != k) continue;
            if (mode && mode->v > 0.5f) { if (!md->held) { md->held = 1; set_on(m, 1); } }
            else set_on(m, !md->on);
        }
    }
    /* hold-mode keys turn the module off again on release */
    for (int i = 0; i < nkr; i++)
        for (int m = M_FIRSTMOD; m < M_COUNT; m++) {
            Module *md = &mods[m];
            if (!md->held) continue;
            Setting *st = find_setting(md, "Toggle key");
            if (st && (int)st->v == key_releases[i]) { md->held = 0; set_on(m, 0); }
        }
}
static void style_gui_text(void) {
    ts_gui.f = font_get(mods[M_FONTS].s[F_GUIFONT].str);
    ts_gui.size_mul = SV(M_ACCESS, X_TEXTSIZE);
    ts_gui.bold = SB(M_FONTS, F_GUIBOLD); ts_gui.italic = SB(M_FONTS, F_GUIITAL); ts_gui.spacing = SV(M_FONTS, F_GUISP);
    ts_gui.shadow = SB(M_FONTS, F_GUISHADOW); ts_gui.shadow_a = 0.5f; ts_gui.outline = 0;
    tst = &ts_gui;
}
static void update(void) {
    theme_refresh();
    style_gui_text();
    dbg = SB(M_ADV, V_DEBUG);
    a_guikey = SI(M_GENERAL, G_MENUKEY) ? SI(M_GENERAL, G_MENUKEY) : K_RSHIFT;
    a_setkey = SI(M_GENERAL, G_SETKEY); a_editkey = SI(M_GENERAL, G_EDITKEY);
    a_zoomkey = mods[M_ZOOM].on ? SI(M_ZOOM, 0) : 0;
    a_zoomscroll = SB(M_ZOOM, 4);
    a_cpscap = mods[M_CPS].on && SB(M_CPS, 5) ? SI(M_CPS, 6) : 0;
    a_gui = gui_open || edit_mode || eyedrop;
    float dur = 0.22f / anim_speed();
    if (reduced_motion()) dur = 0.12f;
    gui_t = clampf(gui_t + (gui_open ? dt : -dt) / dur, 0, 1);
    if (SI(M_ANIM, gui_open ? AN_OPEN : AN_CLOSE) == 5 && !reduced_motion()) gui_t = gui_open ? 1 : 0;
    t_edit = approach(t_edit, edit_mode ? 1 : 0, dt, 12);
    chroma_t = SB(M_PERF, P_ANIMCOL) ? (float)(t_now - t_start) : 0;
    click_kick = approach(click_kick, 0, dt, 12);
    int anim = SB(M_ANIM, AN_HUD) && !reduced_motion();
    for (int m = 0; m < M_COUNT; m++) mods[m].t_list = anim ? approach(mods[m].t_list, mods[m].on, dt, 10) : mods[m].on;
    int zk = SI(M_ZOOM, 0);
    int zooming = mods[M_ZOOM].on && zk > 0 && zk < 512 && keydown[zk] && !a_gui && locked();
    float tgt = zooming ? clampf(SV(M_ZOOM, 1) * zoom_extra, 1.2f, 40) : 1;
    zoom_cur = SB(M_ZOOM, 2) ? approach(zoom_cur, tgt, dt, SV(M_ZOOM, 3)) : tgt;
    if (absf(zoom_cur - tgt) < 0.002f) zoom_cur = tgt;
    /* frame statistics */
    fps_count++;
    float inst = dt > 0 ? 1 / dt : 0;
    if (inst > 0) { fps_lo = minf(fps_lo, inst); fps_hi = maxf(fps_hi, inst); }
    ft_hist[ft_pos] = dt * 1000; ft_pos = (ft_pos + 1) % 240;
    if (t_now - fps_t >= 0.5) {
        fps_t = t_now;
        ft_min = 1e9f; ft_max = 0; ft_avg = 0;
        float worst[3] = {0, 0, 0};
        for (int i = 0; i < 120; i++) {
            float v = ft_hist[(ft_pos - 1 - i + 240) % 240]; ft_min = minf(ft_min, v); ft_max = maxf(ft_max, v); ft_avg += v;
            if (v > worst[0]) { worst[2] = worst[1]; worst[1] = worst[0]; worst[0] = v; } else if (v > worst[1]) { worst[2] = worst[1]; worst[1] = v; } else if (v > worst[2]) worst[2] = v;
        }
        ft_avg /= 120;
        fps_val = ft_avg > 0 ? 1000 / ft_avg : 0;
        float w = (worst[0] + worst[1] + worst[2]) / 3; fps_1low = w > 0 ? 1000 / w : 0;
    }
    if (t_now - cps_hist_t > 0.1) { cps_hist[cps_hpos] = (float)cps(0); cps_hpos = (cps_hpos + 1) % 50; cps_hist_t = t_now; }
    int want_stats = mods[M_STATS].on || mods[M_BATTERY].on || mods[M_INFO].on || mods[M_BATALERT].on;
    float iv = maxf(SV(M_PERF, P_STATS), mods[M_STATS].on ? minf(SV(M_STATS, 5), SV(M_PERF, P_STATS)) : 0);
    if (want_stats && t_now - stat_t > iv) { stat_t = t_now; sample_stats(); }
    extra_update();
    /* effects can switch themselves off while the game is struggling */
    float af = SV(M_PERF, P_AUTOFPS);
    effects_reduced = SB(M_PERF, P_REDUCE) || (af > 0 && fps_val > 0 && fps_val < af);
    /* autosave (never while previewing) */
    if (dirty && SB(M_GENERAL, G_AUTOSAVE) && preview_prev < 0 && !theme_previewing && t_now - dirty_t > SV(M_GENERAL, G_AUTODELAY)) {
        cfg_save(); global_save();
        if (SB(M_NOTIF, N_EV_SAVE)) notify(NT_SAVE, "Settings saved");
    }
}

/* popups (color picker, dropdowns, confirm) work the same in the menu and the HUD editor */
static int pp_press, pp_rpress, pp_inside; static float pp_wheel;
static void popups_begin(void) {
    pp_press = mpress; pp_rpress = rpress; pp_wheel = wheel; pp_inside = pop_inside();
    tip_cand = 0;
    if (popup && popup != POP_CONFIRM && (mpress || rpress) && !pp_inside && !(popup == POP_PICKER && pk_drag)) {
        if (popup == POP_PICKER) close_picker(); else popup = POP_NONE;
        pp_press = pp_rpress = 0; mpress = rpress = 0;
    }
    if (popup) { input_block = 1; mpress = rpress = 0; wheel = 0; }
}
static void popups_end(void) {
    input_block = 0;
    float sx = xf_s, sdx = xf_dx, sdy = xf_dy; xf_s = 1; xf_dx = xf_dy = 0;
    if (popup) {
        mpress = pp_inside || popup == POP_CONFIRM ? pp_press : 0; rpress = pp_inside ? pp_rpress : 0; wheel = pp_inside ? pp_wheel : 0;
        if (popup == POP_PICKER && picker) draw_picker();
        else if (popup == POP_DROPDOWN) draw_dropdown();
        else if (popup == POP_CONFIRM) draw_confirm();
        else popup = POP_NONE;
    }
    if (popup) tip_cand = 0;   /* no tooltips while a popup is open */
    draw_tooltip();
    xf_s = sx; xf_dx = sdx; xf_dy = sdy;
}
static void draw_cursor(void) {
    float s = clampf(SH / 900.f, 0.8f, 2) * SV(M_ACCESS, X_CURSOR), x = roundf_(mx), y = roundf_(my);
    int st = SI(M_APPEAR, A_CURSOR);
    if (eyedrop) {
        circle(x, y, 22 * s, 0xE0000000); circle(x, y, 19 * s, eyedrop_col | 0xFF000000); ring(x, y, 20 * s, 2 * s, 0xFFFFFFFF);
        rect(x - 1, y - 30 * s, 2, 6 * s, 0xFFFFFFFF); rect(x - 1, y + 24 * s, 2, 6 * s, 0xFFFFFFFF);
        return;
    }
    if (st == 1) { circle(x, y, 4.5f * s, 0xE0000000); circle(x, y, 3 * s, ACC); return; }
    if (st == 2) { ring(x, y, 7 * s, 3.4f * s, 0xC0000000); ring(x, y, 7 * s, 1.6f * s, ACC); circle(x, y, 1.4f * s, 0xFFFFFFFF); return; }
    for (int pass = 0; pass < 2; pass++)
        for (int r = 0; r < 15; r++) {
            float w = r < 11 ? r * 0.72f : (15 - r) * 0.5f;
            if (pass == 0) rect(x - s, y + (r - 0.5f) * s, (w + 2) * s, 2 * s, 0xE0000000);
            else rect(x, y + r * s, maxf(1, w) * s, s, r == 0 ? ACC : lerpc(0xFFFFFFFF, ACC, r / 15.f * 0.4f));
        }
}
static void draw_toasts(void) {
    float s = clampf(SH / 900.f, 0.7f, 2), dur = SV(M_NOTIF, N_DUR);
    int pos = SI(M_NOTIF, N_POS), anim = reduced_motion() ? 1 : SI(M_NOTIF, N_ANIM);
    int top = pos == 2 || pos == 3 || pos == 4, right = pos == 0 || pos == 2, center = pos == 4 || pos == 5;
    float y = top ? 20 * s : SH - 20 * s;
    col_t bg = SB(M_NOTIF, N_THEME) ? TC(TH_NOTIF_BG) : SC(M_NOTIF, N_BG), tc = SB(M_NOTIF, N_THEME) ? C_TEXT : SC(M_NOTIF, N_TEXT);
    for (int i = ntoast - 1; i >= 0; i--) {
        Toast *t = &toasts[i];
        double age = t_now - t->t;
        t->a = approach(t->a, age < dur ? 1 : 0, dt, 10);
        float ea = ease(t->a);
        float ts = 13 * s, dot = SB(M_NOTIF, N_DOT) ? 24 * s : 12 * s, w = text_w(t->msg, ts) + dot + 12 * s, h = 34 * s;
        float x = center ? (SW - w) / 2 : right ? SW - 20 * s - w : 20 * s;
        float k = 1;
        if (anim == 0) x += (1 - ea) * (w + 30 * s) * (center ? 0 : right ? 1 : -1);
        if (anim == 0 && center) y += 0;
        if (top) y += 0; else y -= h * ea;
        float sa = g_alpha; g_alpha *= ea * SV(M_NOTIF, N_OPACITY);
        if (anim == 2) { k = 0.8f + 0.2f * ease_curve(2, t->a); xf_cx = x + w / 2; xf_cy = y + h / 2; xf_s = k; }
        shadow(x, y, w, h, 9 * s, 8 * s, 0x70000000);
        rrect(x, y, w, h, 9 * s, bg);
        if (SB(M_NOTIF, N_DOT)) circle(x + 14 * s, y + h / 2, 4 * s, t->col);
        text_ns(x + dot, tcy(y, h, ts), t->msg, ts, tc);
        xf_s = 1;
        g_alpha = sa;
        if (top) y += (h + 8 * s) * ea; else y -= 8 * s * ea;
    }
    while (ntoast && t_now - toasts[0].t > dur + 0.8 && toasts[0].a < 0.02f) { for (int i = 1; i < ntoast; i++) toasts[i - 1] = toasts[i]; ntoast--; }
}

static char test_open[32];
static void apply_test_open(void) {
    if (!test_open[0]) return;
    const char *c = s_find(test_open, ":"); int arg = c ? (int)parse_f(c + 1) : 0;
    open_gui(); gui_t = 1;
    if (s_starts(test_open, "settings")) goto_settings(arg);
    else if (s_starts(test_open, "module")) open_module_page(arg);
    else if (s_starts(test_open, "editor")) { gui_open = 0; gui_t = 0; edit_mode = 1; t_edit = 1; sel_mod = arg ? arg : M_FPS; }
    else if (s_starts(test_open, "picker")) { open_module_page(M_FPS); Setting *st = &STY(M_FPS, SS_TEXT); open_picker(st, M_FPS, mods[M_FPS].style + SS_TEXT, SW * 0.7f, SH * 0.25f); }
    else if (s_starts(test_open, "search")) { goto_settings(0); s_cpy(set_search, c ? c + 1 : "color", 32); }
    else if (s_starts(test_open, "dropdown")) { goto_settings(SP_ANIM); open_dropdown(DD_CHOICE, &mods[M_ANIM].s[AN_OPEN], M_ANIM, AN_OPEN, SW * 0.6f, SH * 0.4f, 180); }
    mx = SW * 0.62f; my = SH * 0.42f;
    test_open[0] = 0;
}

/* ---------------------------------------------------------------- developer test hook (EMBER_DEV=1 only)
 * Commands are read from ember/dev_cmd (one per line, file deleted after reading):
 *   open <spec> | move x y | click x y | rclick x y | scroll dy | key code | type text | shot <file.ppm> | wait */
static int dev_on; static double dev_t; static char dev_shot[300]; static int dev_shot_frames;
static void dev_dump(const char *path) {
    static unsigned char px[1920 * 1200 * 4], row[1920 * 3];
    int w = (int)SW, h = (int)SH; if (w > 1920 || h > 1200) return;
    flush();
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px);
    FILE *f = fopen(path, "wb"); if (!f) return;
    char hd[64]; snprintf(hd, sizeof hd, "P6\n%d %d\n255\n", w, h); fputs(hd, f);
    for (int y = h - 1; y >= 0; y--) { for (int x = 0; x < w; x++) { row[x * 3] = px[(y * w + x) * 4]; row[x * 3 + 1] = px[(y * w + x) * 4 + 1]; row[x * 3 + 2] = px[(y * w + x) * 4 + 2]; } fwrite(row, 1, (size_t)w * 3, f); }
    fclose(f);
}
static void dev_poll(void) {
    if (!dev_on || t_now - dev_t < 0.25) return;
    dev_t = t_now;
    char p[480]; snprintf(p, sizeof p, "%s/dev_cmd", prof_dir);
    FILE *f = fopen(p, "r"); if (!f) return;
    char line[200];
    while (fgets(line, sizeof line, f)) {
        int n = s_len(line); while (n && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
        const char *a = s_find(line, " "); a = a ? a + 1 : "";
        float x = parse_f(a); const char *b2 = s_find(a, " "); float y = b2 ? parse_f(b2 + 1) : 0;
        if (s_starts(line, "open")) s_cpy(test_open, a, sizeof test_open);
        else if (s_starts(line, "move")) { mx = x; my = y; cursor_virtual = 1; }
        else if (s_starts(line, "click")) { mx = x; my = y; cursor_virtual = 1; push_ev(EV_BTN, 1, 0, x, y); push_ev(EV_BTN, 1, 1, x, y); }
        else if (s_starts(line, "rclick")) { mx = x; my = y; push_ev(EV_BTN, 2, 0, x, y); push_ev(EV_BTN, 2, 1, x, y); }
        else if (s_starts(line, "scroll")) push_ev(EV_SCROLL, 0, 0, 0, x);
        else if (s_starts(line, "key")) { push_ev(EV_KEY, (int)x, 0, 0, 0); push_ev(EV_KEY, (int)x, 2, 0, 0); }
        else if (s_starts(line, "type")) for (const char *c = a; *c; c++) { int k = *c >= 'a' && *c <= 'z' ? *c - 32 : *c; push_ev(EV_KEY, k, 0, 0, 0); }
        else if (s_starts(line, "shot")) { s_cpy(dev_shot, a, sizeof dev_shot); dev_shot_frames = 12; }
        else if (s_starts(line, "on ") || s_starts(line, "off ")) { int on = line[1] == 'n'; for (int m = 0; m < M_COUNT; m++) if (s_eq(mods[m].id, a)) set_on(m, on); }
        else if (s_starts(line, "bench")) bench_begin(x > 0 ? x : 10);
        else if (s_starts(line, "alloff")) { for (int m = M_FIRSTMOD; m < M_COUNT; m++) if (mods[m].cat == CAT_RENDER) set_on(m, 0); }
    }
    fclose(f); remove(p);
}
static int fonts_ready;
static void on_swap(void *u, EGLDisplay d, EGLSurface s) {
    (void)u;
    if (gl_failed) return;
    if (!gl_ok) { if (!gl_init()) { gl_failed = 1; LOG("GL init failed, overlay disabled"); return; } gl_ok = 1; }
    if (!fonts_ready) { fonts_init(); fonts_ready = 1; }
    int w = 0, h = 0;
    eglQuerySurface(d, s, EGL_WIDTH, &w); eglQuerySurface(d, s, EGL_HEIGHT, &h);
    if (w <= 0 || h <= 0) return;
    SW = (float)w; SH = (float)h;
    double t0 = now_s();
    t_now = t0; dt = clampf((float)(t_now - t_last), 0, 0.1f); t_last = t_now;
    dev_poll();
    apply_test_open();
    process_input();
    update();
    opt_frame(d);
    opt_update();
    packs_update();
    bench_frame();
    gl_begin();
    post_process();
    extra_render();
    if (shot_req && !SB(M_SHOT, 1)) take_screenshot();
    g_alpha = 1;
    int menu = gui_t > 0.001f || gui_open;
    if (mods[M_CROSS].on && !a_gui) draw_crosshair();
    float hud_fade = hud_hidden_f1 ? 0 : 1;
    if (SB(M_HUDG, H_HIDEMENU) && menu) hud_fade *= 1 - gui_t;
    if (hud_fade > 0.01f || edit_mode) draw_hud(edit_mode ? 1 : hud_fade);
    if (shot_req) take_screenshot();
    if (eyedrop) {
        flush();
        unsigned char px[4] = {0, 0, 0, 0};
        glReadPixels((GLint)mx, (GLint)(SH - 1 - my), 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
        eyedrop_col = 0xFF000000 | ((col_t)px[0] << 16) | ((col_t)px[1] << 8) | px[2];
        if (mpress && picker) { picker_set(eyedrop_col | (picker->c & 0xFF000000) | ((picker->c >> 24) ? 0 : 0xFF000000)); picker->c = hsv(pk_h, pk_s, pk_v, pk_a); touch(pk_m, pk_i); eyedrop = 0; mpress = 0; }
    }
    if (eyedrop) { /* hide the menu so the game can be sampled */ }
    else {
        if (menu && SB(M_EFFECTS, E_BLUR) && !effects_reduced) blur_background(SV(M_EFFECTS, E_BLURSTR), clampf(gui_t * 1.6f, 0, 1));
        if (t_edit > 0.01f || edit_mode) { popups_begin(); draw_editor(); popups_end(); }
        if (menu && !edit_mode) {
            if (open_t_reset) { gui_t = 0; open_t_reset = 0; }
            popups_begin(); draw_gui(); popups_end();
        }
    }
    draw_alert_layer();
    draw_toasts();
    if ((gui_open || edit_mode || eyedrop) && (cursor_virtual || locked())) draw_cursor();
    if (dev_shot_frames && --dev_shot_frames == 0) dev_dump(dev_shot);
    gl_end();
    overlay_ms = (now_s() - t0) * 1000;
    overlay_avg = overlay_avg * 0.95f + (float)overlay_ms * 0.05f;
    if (mods[M_SMOOTH].on) smooth_pace(); else fps_limit();
}

/* ================================================================ entry points */
__attribute__((visibility("default"))) void mod_preinit(void) {}
__attribute__((visibility("default"))) void mod_init(void) {
    modules_init();
    cfg_init();
    opt_init();
    packs_init();    /* before the game loads its resource packs */      /* before the game reads options.txt and creates its GL context */
    t_start = t_last = fps_t = fps_shown_t = now_s();
    fps_lo = 1e9f;
    const char *t = getenv("EMBER_OPEN");
    if (t) s_cpy(test_open, t, sizeof test_open);
    if (getenv("EMBER_DEBUG")) mods[M_ADV].s[V_DEBUG].v = 1;
    dev_on = getenv("EMBER_DEV") != 0;
    game_window_add_window_creation_callback(0, on_window_created);
    game_window_add_swap_buffers_callback(0, on_swap);
    LOG("Ember Client " EMBER_VERSION " loaded, config in %s", prof_dir);
}

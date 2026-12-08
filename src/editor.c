/* ================================================================ HUD editor */
static int ed_panel = 1, ed_tab = 1;   /* tab 0 layers, 1 properties */
static float ed_scroll, ed_scroll_t, ed_px, ed_py;
static float guide_x[4], guide_y[4]; static int nguide_x, nguide_y;
static float ed_num_x, ed_num_y;
static int is_text_slot(int m) { return m >= M_TEXT && m <= M_TEXT4; }
static void ed_duplicate(int m) {
    if (!is_text_slot(m)) { notify(NT_INFO, "Only Custom Text elements can be duplicated (the others are single built-in elements)"); return; }
    for (int k = M_TEXT; k <= M_TEXT4; k++) {
        if (mods[k].on) continue;
        hist_push();
        Module *src = &mods[m], *dst = &mods[k];
        for (int i = 0; i < dst->ns; i++) dst->s[i] = src->s[i];
        dst->on = 1; dst->t_vis = 0;
        hud_set_box_pos(k, minf(src->bx + 20, SW - src->bw), minf(src->by + 20, SH - src->bh));
        dst->bw = src->bw; dst->bh = src->bh;
        dst->z = nhud_order + 1;
        sel_mod = k; mark_dirty();
        notify(NT_INFO, "Element duplicated");
        return;
    }
    notify(NT_INFO, "All 4 Custom Text elements are in use");
}
static void ed_delete(int m) {
    hist_push();
    if (mods[m].extra) { Module *md = &mods[m]; module_defaults(md); md->on = 0; sel_mod = -1; notify(NT_INFO, "Element deleted"); }
    else { mods[m].on = 0; notify(NT_INFO, "Element hidden - show it again from the Layers tab"); }
    mark_dirty();
}
static void ed_layer(int m, int dir) {
    sort_layers();
    int i = 0; while (i < nhud_order && hud_order[i] != m) i++;
    int j = i + dir; if (j < 0 || j >= nhud_order) return;
    hist_push();
    int o = hud_order[j]; int z = mods[m].z; mods[m].z = mods[o].z; mods[o].z = z;
    mark_dirty();
}
static void ed_move(int m, float dx, float dy) {
    Module *md = &mods[m];
    if (md->lock) { notify(NT_INFO, "This element is locked"); return; }
    hud_set_box_pos(m, clampf(md->bx + dx, 0, maxf(0, SW - md->bw)), clampf(md->by + dy, 0, maxf(0, SH - md->bh)));
    mark_dirty();
}
static void icon_eye(float cx, float cy, float s, int on, col_t c) {
    ring(cx, cy, 5 * s, 1.4f * s, c); if (on) circle(cx, cy, 2.2f * s, c); else rect(cx - 6 * s, cy - 0.7f * s, 12 * s, 1.4f * s, c);
}
static void icon_lock(float cx, float cy, float s, int on, col_t c) {
    rrect(cx - 5 * s, cy - 1 * s, 10 * s, 7 * s, 2 * s, c);
    ring(cx + (on ? 0 : 3 * s), cy - 2.5f * s, 3.2f * s, 1.4f * s, c);
}
static float editor_scale(void) { return clampf(SH / 900.f, 0.7f, 2) * TOUCH_UI; }
static void draw_ed_panel(float s) {
    float pw = 320 * s, ph = minf(SH - 120 * s, 560 * s);
    /* sit on the side away from the selected element */
    int left = sel_mod >= 0 && mods[sel_mod].bx + mods[sel_mod].bw * 0.5f > SW * 0.5f;
    float px = left ? 16 * s : SW - pw - 16 * s, py = 70 * s;
    ed_px = approach(ed_px ? ed_px : px, px, dt, 10); ed_py = py;
    px = ed_px;
    shadow(px, py, pw, ph, 12 * s, 16 * s, 0x90000000);
    rrect_border(px, py, pw, ph, 12 * s, 1, TC(TH_BORDER) | 0xFF000000, alpha(TC(TH_PANEL), 0.97f) | 0xF0000000);
    /* tabs */
    const char *tabs[2] = {"Layers", "Properties"};
    for (int t = 0; t < 2; t++) {
        float tx = px + 10 * s + t * ((pw - 20 * s) / 2), tw = (pw - 20 * s) / 2, ty = py + 10 * s, th = 30 * s;
        int hov = in_rect(tx, ty, tw, th);
        if (ed_tab == t) rrect(tx, ty, tw, th, 8 * s, alpha(ACC, 0.18f)); else if (hov) rrect(tx, ty, tw, th, 8 * s, TC(TH_CARD_H));
        text_ns(tx + (tw - text_w(tabs[t], 13 * s)) / 2, tcy(ty, th, 13 * s), tabs[t], 13 * s, ed_tab == t ? ACC : C_SUB);
        if (hov && mpress) { ed_tab = t; ed_scroll = ed_scroll_t = 0; }
    }
    float cy = py + 50 * s, ch = ph - 60 * s, cx = px + 10 * s, cw = pw - 20 * s;
    int over = in_rect(px, cy, pw, ch);
    set_clip(px + 2, cy, pw - 4, ch);
    float y = cy - ed_scroll, y0 = y;
    if (ed_tab == 0) {
        sort_layers();
        text_ns(cx + 4 * s, y, "Top layer first. Eye shows/hides, lock pins it.", 11 * s, C_DIM); y += 20 * s;
        for (int i = nhud_order - 1; i >= 0; i--) {
            int m = hud_order[i]; Module *md = &mods[m];
            if (md->extra && !md->on) continue;
            float rh = 32 * s; int hov = in_rect(cx, y, cw, rh), sel = sel_mod == m;
            rrect(cx, y, cw, rh, 7 * s, sel ? alpha(ACC, 0.18f) : hov ? TC(TH_CARD_H) : TC(TH_CARD));
            int eh = in_rect(cx + 4 * s, y, 26 * s, rh), lh = in_rect(cx + cw - 30 * s, y, 26 * s, rh);
            icon_eye(cx + 17 * s, y + rh / 2, s, md->on, eh ? ACC : md->on ? C_TEXT : C_DIM);
            text_ns(cx + 34 * s, tcy(y, rh, 13 * s), md->name, 13 * s, md->on ? C_TEXT : C_DIM);
            icon_lock(cx + cw - 17 * s, y + rh / 2, s, md->lock, lh ? ACC : md->lock ? ACC : C_DIM);
            if (mpress && eh) { hist_push(); md->on = !md->on; mark_dirty(); }
            else if (mpress && lh) { hist_push(); md->lock = !md->lock; mark_dirty(); }
            else if (mpress && hov) sel_mod = m;
            y += rh + 4 * s;
        }
        if (sel_mod >= 0) {
            y += 6 * s;
            static const char *const l1[] = {"Forward", "Backward", "Duplicate"};
            static const char *const l2[] = {"Reset", "Delete"};
            float bw = (cw - 12 * s) / 3;
            for (int i = 0; i < 3; i++) if (button(cx + i * (bw + 6 * s), y, bw, 28 * s, l1[i], 0.82f, 0)) { if (i == 0) ed_layer(sel_mod, 1); if (i == 1) ed_layer(sel_mod, -1); if (i == 2) ed_duplicate(sel_mod); }
            y += 34 * s; bw = (cw - 6 * s) / 2;
            if (button(cx, y, bw, 28 * s, l2[0], 0.82f, 0)) { hist_push(); Module *md = &mods[sel_mod]; md->x = md->dx; md->y = md->dy; STY(sel_mod, SS_SCALE).v = 1; mark_dirty(); }
            if (button(cx + bw + 6 * s, y, bw, 28 * s, l2[1], 0.82f, 2)) ed_delete(sel_mod);
            y += 34 * s;
        }
    } else if (sel_mod < 0) {
        text_ns(cx + 4 * s, y + 6 * s, "Click an element to see its properties.", 12 * s, C_SUB); y += 30 * s;
    } else {
        Module *md = &mods[sel_mod];
        text_ns(cx + 4 * s, y, md->name, 16 * s, C_TEXT); y += 26 * s;
        /* numeric position: shows the box's top-left corner in pixels */
        ed_num_x = roundf_(md->bx); ed_num_y = roundf_(md->by);
        float ox = ed_num_x, oy = ed_num_y, nb = (cw - 8 * s) / 2;
        num_box(cx, y, nb, 28 * s, "X", &ed_num_x, 0, maxf(0, SW - md->bw), 1, 1);
        num_box(cx + nb + 8 * s, y, nb, 28 * s, "Y", &ed_num_y, 0, maxf(0, SH - md->bh), 1, 1);
        if (ox != ed_num_x || oy != ed_num_y) { hist_push(); hud_set_box_pos(sel_mod, ed_num_x, ed_num_y); }
        y += 34 * s;
        char b[64]; snprintf(b, sizeof b, "Size %d x %d px   -   layer %d", (int)md->bw, (int)md->bh, md->z + 1);
        text_ns(cx + 4 * s, y, b, 11.5f * s, C_SUB); y += 20 * s;
        float bw = (cw - 6 * s) / 2;
        if (button(cx, y, bw, 28 * s, md->lock ? "Unlock" : "Lock position", 0.82f, md->lock ? 1 : 0)) { hist_push(); md->lock = !md->lock; mark_dirty(); }
        if (button(cx + bw + 6 * s, y, bw, 28 * s, "Hide", 0.82f, 0)) { hist_push(); md->on = 0; mark_dirty(); }
        y += 36 * s;
        float sr = ui.rowh; ui.rowh = 40 * s; int sd = (int)mods[M_GENERAL].s[G_DESCS].v; mods[M_GENERAL].s[G_DESCS].v = 0;
        y += settings_list(sel_mod, cx, y, cw);
        ui.rowh = sr; mods[M_GENERAL].s[G_DESCS].v = (float)sd;
    }
    no_clip();
    float content = y - y0;
    scroll_region(&ed_scroll, &ed_scroll_t, content, cx, cy, cw - 6 * s, ch, over);
}
static void draw_editor(void) {
    float s = editor_scale();
    ui_compute(); ui.s = s; ui.rowh = 40 * s; ui.tog = s * SV(M_GUI, U_TOGGLE); ui.sliderh = 4 * s;
    float e = ease(t_edit), sa = g_alpha; g_alpha = e;
    rect(0, 0, SW, SH, alpha(0xFF000000, SV(M_HUDG, H_DIM)));
    float gs = SV(M_HUDG, H_GRID) * s, snapd = SV(M_HUDG, H_SNAP) * s;
    int grid_on = gs > 0 && snapd > 0;
    for (float gx = 0; gx < SW; gx += gs * 4) rect(gx, 0, 1, SH, 0x10FFFFFF);
    for (float gy = 0; gy < SH; gy += gs * 4) rect(0, gy, SW, 1, 0x10FFFFFF);
    rect(SW / 2 - 0.5f, 0, 1, SH, 0x26FFFFFF); rect(0, SH / 2 - 0.5f, SW, 1, 0x26FFFFFF);
    if (SB(M_HUDG, H_GUIDES)) {
        for (int i = 0; i < nguide_x; i++) rect(guide_x[i] - 0.5f, 0, 1.5f, SH, alpha(ACC, 0.9f));
        for (int i = 0; i < nguide_y; i++) rect(0, guide_y[i] - 0.5f, SW, 1.5f, alpha(ACC, 0.9f));
    }
    /* toolbar */
#ifdef EMBER_ANDROID
    const char *hint = "Drag to move - drag the corner to resize - hold for properties";
#else
    const char *hint = "Drag to move - scroll or drag the corner to resize - arrows nudge - right-click for properties";
#endif
    float ts = 11.5f * s, bh = 40 * s;
    static const char *const labels[] = {"Undo", "Redo", "Panel", "Done"};
    float bws = 0; for (int i = 0; i < 4; i++) bws += button_w(labels[i], 0.88f) + 6 * s;
    float bw = minf(SW - 20, text_w(hint, ts) + bws + 40 * s), bx = (SW - bw) / 2, by = 14 * s;
    int over_ui = in_rect(bx, by, bw, bh) || (ed_panel && in_rect(ed_px, ed_py, 320 * s, minf(SH - 120 * s, 560 * s)));
    /* hover / selection on the canvas */
    sort_layers();
    int hovered = -1;
    for (int i = nhud_order - 1; i >= 0 && !over_ui && drag_mod < 0 && !resizing; i--) {
        Module *md = &mods[hud_order[i]];
        if (!md->on) continue;
        if (in_rect(md->bx - 3, md->by - 3, md->bw + 6, md->bh + 6)) { hovered = hud_order[i]; break; }
    }
    for (int i = 0; i < nhud_order; i++) {
        int m = hud_order[i]; Module *md = &mods[m];
        if (!md->on) continue;
        int sel = sel_mod == m, hov = hovered == m;
        col_t c = sel ? ACC : hov ? lerpc(0x99FFFFFF, ACC, 0.6f) : 0x66FFFFFF;
        outline(md->bx - 3, md->by - 3, md->bw + 6, md->bh + 6, sel ? 2 : 1, c);
        if (md->lock) icon_lock(md->bx + md->bw - 4 * s, md->by - 2 * s, s * 0.8f, 1, ACC);
        if (sel || hov) {
            char lb[64]; snprintf(lb, sizeof lb, "%s  %.0f%%", md->name, STY(m, SS_SCALE).v * 100);
            float lt = 11 * s, tw = text_w(lb, lt) + 12 * s;
            float ty = md->by - 3 - 20 * s; if (ty < 0) ty = md->by + md->bh + 5;
            rrect(md->bx - 3, ty, tw, 17 * s, 4 * s, sel ? ACC : 0xE0202329);
            text_ns(md->bx - 3 + 6 * s, tcy(ty, 17 * s, lt), lb, lt, sel ? on_color(ACC) : 0xFFFFFFFF);
        }
        if (sel && !md->lock) {
            float hx = md->bx + md->bw + 3 - 5 * s, hy = md->by + md->bh + 3 - 5 * s;
            rrect(hx, hy, 10 * s, 10 * s, 2 * s, ACC);
            if (!over_ui && in_rect(hx - 3 * s, hy - 3 * s, 16 * s, 16 * s) && mpress) { hist_push(); resizing = 1; resize_start = STY(m, SS_SCALE).v; resize_sx = mx - md->bx; mpress = 0; }
        }
    }
    if (resizing && sel_mod >= 0) {
        Module *md = &mods[sel_mod];
        if (!mdown) resizing = 0;
        else { Setting *sc = &STY(sel_mod, SS_SCALE); float k = maxf(10, mx - md->bx) / maxf(10, resize_sx); sc->v = clampf(roundf_(resize_start * k * 20) / 20, sc->mn, sc->mx); mark_dirty(); }
    }
    if (hovered >= 0) {
        Module *md = &mods[hovered];
        if (mpress) { sel_mod = hovered; if (!md->lock) { hist_push(); drag_mod = hovered; drag_ox = mx - md->bx; drag_oy = my - md->by; } }
        if (rpress) { sel_mod = hovered; ed_tab = 1; ed_panel = 1; ed_scroll = ed_scroll_t = 0; }
        if (wheel != 0 && !md->lock) {
            if (t_now - last_scale_t > 0.6) hist_push();
            last_scale_t = t_now;
            Setting *sc = &STY(hovered, SS_SCALE);
            sc->v = clampf(sc->v + (wheel > 0 ? 0.05f : -0.05f), sc->mn, sc->mx); wheel = 0; mark_dirty();
        }
    } else if (mpress && !over_ui && !resizing) sel_mod = -1;
    nguide_x = nguide_y = 0;
    if (drag_mod >= 0) {
        Module *md = &mods[drag_mod];
        if (!mdown) drag_mod = -1;
        else {
            float nx = mx - drag_ox, ny = my - drag_oy, w = md->bw, h = md->bh;
            /* candidate lines: screen edges/centre and other elements' edges/centres */
            float lx[3 + 3 * M_COUNT], ly[3 + 3 * M_COUNT]; int nl = 0;
            lx[nl] = 0; ly[nl++] = 0; lx[nl] = SW / 2; ly[nl++] = SH / 2; lx[nl] = SW; ly[nl++] = SH;
            if (SB(M_HUDG, H_SNAPEL))
                for (int m = M_FIRSTMOD; m < M_COUNT; m++) {
                    Module *o = &mods[m];
                    if (m == drag_mod || !o->hud || !o->on) continue;
                    lx[nl] = o->bx; ly[nl++] = o->by; lx[nl] = o->bx + o->bw / 2; ly[nl++] = o->by + o->bh / 2; lx[nl] = o->bx + o->bw; ly[nl++] = o->by + o->bh;
                }
            float best = snapd, bxv = nx; int sx = 0;
            for (int i = 0; i < nl; i++) {
                float edges[3] = {nx, nx + w / 2, nx + w};
                for (int k = 0; k < 3; k++) if (absf(edges[k] - lx[i]) < best) { best = absf(edges[k] - lx[i]); bxv = nx + lx[i] - edges[k]; sx = 1; guide_x[0] = lx[i]; }
            }
            float besty = snapd, byv = ny; int sy = 0;
            for (int i = 0; i < nl; i++) {
                float edges[3] = {ny, ny + h / 2, ny + h};
                for (int k = 0; k < 3; k++) if (absf(edges[k] - ly[i]) < besty) { besty = absf(edges[k] - ly[i]); byv = ny + ly[i] - edges[k]; sy = 1; guide_y[0] = ly[i]; }
            }
            if (sx) { nx = bxv; nguide_x = 1; } else if (grid_on) nx = roundf_(nx / gs) * gs;
            if (sy) { ny = byv; nguide_y = 1; } else if (grid_on) ny = roundf_(ny / gs) * gs;
            nx = clampf(nx, 0, maxf(0, SW - w)); ny = clampf(ny, 0, maxf(0, SH - h));
            hud_set_box_pos(drag_mod, nx, ny);
            mark_dirty();
        }
    }
    /* keyboard: arrows nudge, Delete hides, Ctrl+D duplicates, Tab toggles the panel */
    int shift = keydown[16] || keydown[16 | 256], ctrl = keydown[17] || keydown[17 | 256];
    if (!edit_buf && !capturing)
        for (int i = 0; i < nkp; i++) {
            int k = key_presses[i]; float st = shift ? 10 : 1;
            if (sel_mod >= 0) {
                if (k == 37) { if (i == 0 || 1) hist_push(); ed_move(sel_mod, -st, 0); }
                if (k == 39) { hist_push(); ed_move(sel_mod, st, 0); }
                if (k == 38) { hist_push(); ed_move(sel_mod, 0, -st); }
                if (k == 40) { hist_push(); ed_move(sel_mod, 0, st); }
                if (k == 46) ed_delete(sel_mod);
                if (ctrl && k == 'D') ed_duplicate(sel_mod);
            }
            if (k == 9) ed_panel = !ed_panel;
        }
    /* toolbar */
    shadow(bx, by, bw, bh, 10 * s, 12 * s, 0x90000000);
    rrect(bx, by, bw, bh, 10 * s, alpha(TC(TH_PANEL), 0.96f) | 0xF0000000);
    char hfit[160]; text_fit(hfit, sizeof hfit, hint, ts, bw - bws - 30 * s);
    text_ns(bx + 14 * s, tcy(by, bh, ts), hfit, ts, C_TEXT);
    float x = bx + bw - 8 * s, b2 = by + 6 * s, h2 = bh - 12 * s;
    for (int i = 3; i >= 0; i--) {
        float w2 = button_w(labels[i], 0.88f); x -= w2;
        if (button(x, b2, w2, h2, labels[i], 0.88f, i == 3 ? 1 : i == 2 && ed_panel ? 3 : 0)) {
            if (i == 0) undo();
            if (i == 1) redo();
            if (i == 2) ed_panel = !ed_panel;
            if (i == 3) { edit_mode = 0; gui_open = 1; gui_t = 1; cfg_save(); }
        }
        x -= 6 * s;
    }
    if (ed_panel) draw_ed_panel(s);
    g_alpha = sa;
}

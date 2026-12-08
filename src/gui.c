/* ================================================================ click GUI */
static double grid_open_t;
static void close_gui(void);
static int match_search(Module *m) { return ci_has(m->name, search) || ci_has(m->desc, search); }
static void open_module_page(int m) { view = VIEW_MODULES; page = m; sscroll = sscroll_t = 0; t_page = 0; popup = POP_NONE; }
static void goto_settings(int p) { view = VIEW_SETTINGS; set_page = p; sscroll = sscroll_t = 0; t_page = 0; set_search[0] = 0; }
static int count_setting_matches(const char *q) {
    int n = 0;
    for (int m = 0; m < M_COUNT; m++) for (int i = 0; i < mods[m].ns; i++) {
        Setting *st = &mods[m].s[i];
        if (st->type != ST_HEADER && !st->hidden && (ci_has(st->name, q) || (st->desc && ci_has(st->desc, q)))) n++;
    }
    return n;
}
/* scrollbar + wheel for a region; call after drawing its content */
static void scroll_region(float *sc, float *sct, float content, float x, float y, float w, float h, int hovered) {
    float maxs = maxf(0, content - h);
    if (hovered && wheel != 0) { *sct -= wheel * 60 * ui.s; wheel = 0; }
    *sct = clampf(*sct, 0, maxs);
    *sc = reduced_motion() ? *sct : approach(*sc, *sct, dt, 18);
    if (maxs > 0) { float bh = maxf(20 * ui.s, h * h / content), by = y + (h - bh) * (*sc / maxs); rrect(x + w + 6 * ui.s, by, ui.scrollw, bh, ui.scrollw / 2, TC(TH_SCROLL)); }
}
static int side_item(float x, float y, float w, float h, const char *label, int sel, const char *right) {
    float s = ui.s;
    int hov = in_rect(x, y, w, h);
    float a = hover_anim(hash_xy(x, y, label), hov, SI(M_ANIM, AN_BUTTON) == 0);
    if (sel) { rrect(x, y, w, h, cr(0.55f), alpha(ACC, 0.16f)); rrect(x, y + h * 0.25f, 3 * s, h * 0.5f, 1.5f * s, ACC); }
    else if (a > 0.01f) rrect(x, y, w, h, cr(0.55f), alpha(TC(TH_CARD_H), a));
    circle(x + 20 * s, y + h / 2, 3.5f * s, sel ? ACC : C_DIM);
    float ts = minf(14 * s, h * 0.42f);
    char fit[48]; text_fit(fit, 48, label, ts, w - 44 * s - (right ? 50 * s : 0));
    text_ns(x + 34 * s, tcy(y, h, ts), fit, ts, sel ? C_TEXT : lerpc(C_SUB, C_TEXT, a * 0.6f));
    if (right) { char r[24]; text_fit(r, 24, right, 10 * s, 52 * s); text_ns(x + w - 8 * s - text_w(r, 10 * s), tcy(y, h, 10 * s), r, 10 * s, C_DIM); }
    return hov && mpress;
}
static void draw_logo(float lx, float ly) {
    float s = ui.s, fl = reduced_motion() ? 1 : 0.8f + 0.2f * fsin((float)t_now * 2.5f);
    if (SB(M_EFFECTS, E_LOGOGLOW) && !effects_reduced) shadow(lx, ly, 26 * s, 26 * s, 13 * s, 10 * s, alpha(ACC, 0.45f * fl));
    col_t a1 = SB(M_APPEAR, A_GRADS) ? grad_at(0) : ACC, a2 = SB(M_APPEAR, A_GRADS) ? grad_at(1) : ACC2;
    circle(lx + 13 * s, ly + 13 * s, 13 * s, a1);
    circle(lx + 13 * s, ly + 15 * s, 7 * s, a2);
    circle(lx + 13 * s, ly + 17 * s, 3.5f * s, 0xFFFFF4E0);
    if (SB(M_APPEAR, A_GRADS)) text_raw(lx + 36 * s, ly - 2 * s, "Ember", 24 * s, 0xFFFFFFFF, 0, 3);
    else text_raw(lx + 36 * s, ly - 2 * s, "Ember", 24 * s, ACC, ACC2, 1);
    text_ns(lx + 37 * s, ly + 24 * s, "CLIENT  v" EMBER_VERSION, 10 * s, C_DIM);
}
static void sidebar_modules(float X, float Y, float SBW, float H, float ox) {
    float s = ui.s, bx = X + ox + 12 * s, bw = SBW - 24 * s, bh = ui.sideh, cy = Y + 92 * s, gap = 4 * s;
    /* squeeze the list when the window is too short for every item above the Edit HUD button */
    float avail = Y + H - ui.btnh - 26 * s - cy, need = (NCAT + 4) * (bh + gap) + 26 * s;
    float k = need > avail ? clampf(avail / need, 0.6f, 1) : 1; bh *= k; gap *= k;
    for (int c = 0; c < NCAT; c++) {
        if (side_item(bx, cy, bw, bh, cat_names[c], c == cat && page < 0 && view == VIEW_MODULES, 0)) { cat = c; page = -1; scroll_t = 0; t_page = 0; grid_open_t = t_now; }
        cy += bh + gap;
    }
    cy += 8 * s * k;
    text_ns(bx + 10 * s, cy, "SETTINGS", 10 * s, C_DIM); cy += 18 * s * k;
    static const struct { const char *n; int p; } links[] = {{"Settings", SP_OVERVIEW}, {"Theme Studio", SP_THEMES}, {"Keybinds", SP_KEYS}, {"Profiles", SP_PROFILES}};
    for (int i = 0; i < 4; i++) {
        if (links[i].p == SP_KEYS && !KEYS_UI) continue;
        if (side_item(bx, cy, bw, bh, links[i].n, 0, links[i].p == SP_PROFILES ? prof_names[active_prof] : 0)) goto_settings(links[i].p);
        cy += bh + gap;
    }
    if (button(X + ox + 14 * s, Y + H - ui.btnh - 18 * s, SBW - 28 * s, ui.btnh, "Edit HUD layout", 1, 1)) {
        edit_mode = 1; gui_open = 0; t_edit = 0; capturing = 0; a_capture = 0; edit_buf = 0; popup = POP_NONE;
        hpos = hcount = 0;
    }
}
static void sidebar_settings(float X, float Y, float SBW, float H, float ox) {
    float s = ui.s, bx = X + ox + 12 * s, bw = SBW - 24 * s, bh = ui.sideh * 0.82f, top = Y + 84 * s;
    if (side_item(bx, top, bw, bh, "< Back to modules", 0, 0)) { view = VIEW_MODULES; page = -1; t_page = 0; grid_open_t = t_now; set_search[0] = 0; }
    float ly = top + bh + 10 * s, lh = Y + H - 12 * s - ly;
    rect(bx + 8 * s, ly - 5 * s, bw - 16 * s, 1, C_LINE);
    float content = (SP_COUNT - !KEYS_UI) * (bh + 3 * s);
    int hov = in_rect(X, ly, SBW, lh);
    set_clip(X, ly, SBW, lh);
    float cy = ly - side_scroll;
    for (int p = 0; p < SP_COUNT; p++) {
        if (p == SP_KEYS && !KEYS_UI) continue;
        if (side_item(bx, cy, bw, bh, sp_names[p], p == set_page && !set_search[0], 0)) { set_page = p; sscroll = sscroll_t = 0; t_page = 0; set_search[0] = 0; renaming = -1; }
        cy += bh + 3 * s;
    }
    set_clip(X, Y + 76 * s, SBW, H - 76 * s);   /* back to the sidebar clip */
    float maxs = maxf(0, content - lh);
    if (hov && wheel != 0) { side_scroll_t -= wheel * 50 * s; wheel = 0; }
    side_scroll_t = clampf(side_scroll_t, 0, maxs); side_scroll = approach(side_scroll, side_scroll_t, dt, 18);
}
static void draw_module_grid(float MX, float GY, float MW, float GH) {
    float s = ui.s;
    int count = 0; for (int m = M_FIRSTMOD; m < M_COUNT; m++) if ((cat == CAT_ALL || mods[m].cat == cat) && match_search(&mods[m]) && !(mods[m].extra && !mods[m].on)) count++;
    int cols = (int)((MW + ui.gap) / (ui.cardw + ui.gap)); if (cols < 1) cols = 1;
    float gap = ui.gap, cw = (MW - gap * (cols - 1)) / cols, ch = ui.cardh;
    int rows = (count + cols - 1) / cols;
    float extra = 0;
    int nset = search[0] ? count_setting_matches(search) : 0;
    if (nset) extra = 44 * s;
    float content = rows * (ch + gap) - gap + extra;
    int over = in_rect(MX, GY, MW, GH);
    set_clip(MX - 6 * s, GY, MW + 12 * s, GH);
    int i = 0, cardanim = SI(M_ANIM, AN_CARDS), hover_style = SI(M_ANIM, AN_HOVER);
    if (reduced_motion() && cardanim == 0) cardanim = 1;
    for (int m = M_FIRSTMOD; m < M_COUNT; m++) {
        Module *md = &mods[m];
        if (!((cat == CAT_ALL || md->cat == cat) && match_search(md)) || (md->extra && !md->on)) continue;
        float cx = MX + (i % cols) * (cw + gap), cyy = GY + (i / cols) * (ch + gap) - scroll;
        float appear = 1;
        if (cardanim == 0) appear = ease((float)(t_now - grid_open_t) * 5 * anim_speed() - i * 0.12f);
        else if (cardanim == 1) appear = ease((float)(t_now - grid_open_t) * 5 * anim_speed());
        i++;
        if (cyy > GY + GH || cyy + ch < GY) continue;
        float sa = g_alpha; g_alpha *= appear;
        if (cardanim == 0) cyy += (1 - appear) * 14 * s * anim_int();
        int hov = in_rect(cx, cyy, cw, ch);
        md->t_hover = approach(md->t_hover, hov, dt, 14);
        md->t_on = SI(M_ANIM, AN_TOGGLE) == 0 ? approach(md->t_on, md->on, dt, 14) : md->on;
        float hv = md->t_hover;
        if (hover_style == 0) cyy -= 3 * s * hv * anim_int();
        if (SB(M_EFFECTS, E_CARDSHADOW) && !effects_reduced) shadow(cx, cyy + 3 * s, cw, ch, cr(0.7f), 8 * s, 0x50000000);
        if (hover_style == 0 && hv > 0.01f) shadow(cx, cyy + 4 * s, cw, ch, cr(0.7f), 10 * s, alpha(0xFF000000, 0.35f * hv));
        if (hover_style == 1 && hv > 0.01f) shadow(cx, cyy, cw, ch, cr(0.7f), 10 * s, alpha(ACC, 0.35f * hv));
        col_t bg = hover_style == 2 || hover_style == 0 ? lerpc(C_CARD, C_CARD_H, hv) : C_CARD;
        col_t border = lerpc(lerpc(TC(TH_MOD_OFF), lerpc(TC(TH_MOD_OFF), C_TEXT, 0.12f), hover_style != 3 ? hv : 0), alpha(TC(TH_MOD_ON), 0.85f), md->t_on * (md->toggleable ? 1 : 0));
        if (hover_style == 1) border = lerpc(border, ACC, hv * 0.6f);
        float co = SV(M_APPEAR, A_CARDOP), sa2 = g_alpha;
        g_alpha *= co;
        rrect_border(cx, cyy, cw, ch, cr(0.7f), maxf(ui.bt, 0.01f), border, bg);
        g_alpha = sa2;
        if (md->toggleable && md->t_on > 0.01f && SB(M_EFFECTS, E_TINT)) {
            float sa3 = g_alpha; g_alpha *= md->t_on * 0.10f;
            grad_h(cx + 2 * s, cyy + 2 * s, cw - 4 * s, ch * 0.5f, TC(TH_MOD_ON), alpha(TC(TH_MOD_ON), 0));
            g_alpha = sa3;
        }
        char nm[64]; text_fit(nm, sizeof nm, md->name, 15 * s, cw - 28 * s);
        text_ns(cx + 14 * s, cyy + 12 * s, nm, 15 * s, C_TEXT);
        char ds[96]; text_fit(ds, sizeof ds, md->desc, 11 * s, cw - 28 * s);
        text_ns(cx + 14 * s, cyy + 36 * s, ds, 11 * s, C_SUB);
        float by = cyy + ch - 32 * s;
        int ghov = in_rect(cx + 6 * s, by - 4 * s, 34 * s, 30 * s);
        rrect(cx + 8 * s, by, 30 * s, 22 * s, 6 * s, ghov ? TC(TH_BTN_H) : TC(TH_BTN));
        gear(cx + 23 * s, by + 11 * s, s, ghov ? ACC : C_SUB);
        if (ghov) tooltip_candidate(md, "Settings");
        if (md->cat > 0 && md->cat < NCAT) {   /* category tag */
            const char *tg = cat_names[md->cat]; float tw = text_w(tg, 9 * s) + 14 * s;
            rrect(cx + 44 * s, by + 3 * s, tw, 16 * s, 8 * s, TC(TH_BTN)); text_ns(cx + 51 * s, tcy(by + 3 * s, 16 * s, 9 * s), tg, 9 * s, C_SUB);
        }
        float tx = cx + cw - 14 * s - tog_w();
        if (md->toggleable) toggle_switch(tx, by + 11 * s - tog_h() / 2, md->t_on);
        int thov = in_rect(tx - 4 * s, by - 4 * s, tog_w() + 8 * s, 30 * s);
        if (mpress && hov) {
            if (ghov) open_module_page(m);
            else if (thov || SB(M_GENERAL, G_CARDTOG)) set_on(m, !md->on);
            else open_module_page(m);
        }
        if (rpress && hov) open_module_page(m);
        g_alpha = sa;
    }
    if (nset) {
        float by = GY + rows * (ch + gap) - scroll + 4 * s;
        char b[64]; snprintf(b, sizeof b, "%d matching setting%s  >", nset, nset == 1 ? "" : "s");
        if (button(MX, by, button_w(b, 0.95f), 32 * s, b, 0.95f, 0)) { goto_settings(SP_OVERVIEW); s_cpy(set_search, search, 32); }
    }
    no_clip();
    scroll_region(&scroll, &scroll_t, content, MX, GY, MW, GH, over);
    if (count == 0 && !nset) { const char *t = "No modules match your search"; text_ns(MX + (MW - text_w(t, 14 * s)) / 2, GY + 60 * s, t, 14 * s, C_DIM); }
}
static float draw_module_page(float MX, float MY, float MW, float GY, float GH, float off) {
    float s = ui.s; Module *md = &mods[page];
    int bh = in_rect(MX - 4 * s, MY, 40 * s, 34 * s);
    rrect(MX, MY + 2 * s, 32 * s, 30 * s, 8 * s, bh ? TC(TH_BTN_H) : TC(TH_BTN));
    text_ns(MX + 11 * s, tcy(MY + 2 * s, 30 * s, 15 * s), "<", 15 * s, bh ? ACC : C_TEXT);
    if (bh && mpress) { page = -1; capturing = 0; a_capture = 0; popup = POP_NONE; t_page = 0; grid_open_t = t_now; }
    text_ns(MX + 44 * s + off, MY - 1 * s, md->name, 22 * s, C_TEXT);
    text_ns(MX + 45 * s + off, MY + 29 * s, md->desc, 12 * s, C_SUB);
    if (md->toggleable) {
        md->t_on = approach(md->t_on, md->on, dt, 14);
        float tx = MX + MW - tog_w() * 1.3f, ty = MY + 6 * s;
        float ss = ui.tog; ui.tog *= 1.3f; toggle_switch(tx, ty, md->t_on); ui.tog = ss;
        if (in_rect(tx, ty, tog_w() * 1.3f, tog_h() * 1.3f) && mpress) set_on(page, !md->on);
    }
    int over = in_rect(MX, GY, MW, GH);
    set_clip(MX - 4 * s, GY, MW + 8 * s, GH);
    float x = MX + off, y = GY - sscroll;
    float ch = settings_list(page, x, y, MW);
    float bx = x, by = y + ch + 6 * s, bw;
    if (md->hud) {
        bw = button_w("Reset position", 0.9f); if (button(bx, by, bw, 32 * s, "Reset position", 0.9f, 0)) { md->x = md->dx; md->y = md->dy; mark_dirty(); } bx += bw + 8 * s;
        bw = button_w("Edit in HUD editor", 0.9f); if (button(bx, by, bw, 32 * s, "Edit in HUD editor", 0.9f, 0)) { edit_mode = 1; gui_open = 0; t_edit = 0; sel_mod = page; md->on = 1; hpos = hcount = 0; } bx += bw + 8 * s;
    }
    bw = button_w("Reset settings", 0.9f);
    if (button(bx, by, bw, 32 * s, "Reset settings", 0.9f, 0)) { for (int i = 0; i < md->ns; i++) setting_reset(&md->s[i]); mark_dirty(); notify(NT_INFO, "Module settings reset"); }
    ch += 50 * s;
    no_clip();
    scroll_region(&sscroll, &sscroll_t, ch, MX, GY, MW, GH, over);
    return ch;
}
static void draw_gui(void) {
    ui_compute();
    float s = ui.s, W = ui.W, H = ui.H, X = ui.X, Y = ui.Y;
    /* ---- open / close animation */
    int style = gui_open ? SI(M_ANIM, AN_OPEN) : SI(M_ANIM, AN_CLOSE);
    if (reduced_motion()) style = 0;
    int easing = style == 4 ? 2 : SI(M_ANIM, AN_EASE);
    float e = style == 5 ? 1 : ease_curve(gui_open ? easing : 0, gui_t), in = anim_int();
    float a = style == 5 ? (gui_t > 0 ? 1 : 0) : clampf(gui_t * 1.6f, 0, 1);
    float sa = g_alpha; g_alpha = a;
    rect(0, 0, SW, SH, alpha(0xFF05060A, SV(M_APPEAR, A_DIM)));
    xf_cx = SW / 2; xf_cy = SH / 2; xf_s = 1; xf_dx = xf_dy = 0;
    if (style == 1) xf_dy = (1 - e) * 24 * s * in;
    else if (style == 2) xf_dy = -(1 - e) * 24 * s * in;
    else if (style == 3) xf_s = 1 - (1 - e) * 0.08f * in;
    else if (style == 4) xf_s = 1 - (1 - e) * 0.15f * in;
    /* ---- window */
    float shs = effects_reduced ? 0.3f : SV(M_APPEAR, A_SHADOW), shz = effects_reduced ? 10 * s : SV(M_APPEAR, A_SHADOWSZ) * s;
    if (shs > 0) shadow(X, Y, W, H, ui.r, shz, alpha(0xFF000000, shs));
    if (SB(M_EFFECTS, E_GLOW) && !effects_reduced) shadow(X, Y, W, H, ui.r, 34 * s, alpha(ACC, SV(M_EFFECTS, E_GLOWSTR) * (reduced_motion() ? 1 : 0.85f + 0.15f * fsin((float)t_now * 1.6f))));
    float wsa = g_alpha; g_alpha *= SV(M_APPEAR, A_WINOP);
    rrect(X, Y, W, H, ui.r, C_BG);
    g_alpha = wsa;
    float SBW = ui.SBW;
    float ssa = g_alpha; g_alpha *= SV(M_APPEAR, A_SIDEOP);
    rrect(X, Y, SBW + ui.r, H, ui.r, C_SIDE);
    g_alpha = ssa;
    { float k = g_alpha; g_alpha *= SV(M_APPEAR, A_WINOP); rect(X + SBW, Y, ui.r, H, C_BG); g_alpha = k; }
    rect(X + SBW, Y + 14 * s, 1, H - 28 * s, C_LINE);
    draw_logo(X + 22 * s, Y + 24 * s);
    /* ---- sidebar (two modes, animated) */
    float target = view == VIEW_SETTINGS ? 1 : 0;
    int sanim = reduced_motion() ? 1 : SI(M_ANIM, AN_SIDE);
    t_side = sanim == 2 ? target : approach(t_side, target, dt, 12 * anim_speed());
    float ts_ = ease(t_side);
    set_clip(X, Y + 76 * s, SBW, H - 76 * s);
    float k0 = g_alpha;
    if (ts_ < 0.99f) {
        g_alpha = k0 * (sanim == 1 ? 1 - ts_ : 1);
        if (ts_ < 0.5f || sanim == 0) sidebar_modules(X, Y, SBW, H, sanim == 0 ? -ts_ * SBW * in : 0);
    }
    if (ts_ > 0.01f) {
        g_alpha = k0 * (sanim == 1 ? ts_ : 1);
        if (ts_ >= 0.5f || sanim == 0) sidebar_settings(X, Y, SBW, H, sanim == 0 ? (1 - ts_) * SBW * in : 0);
    }
    g_alpha = k0;
    no_clip();
    /* ---- header */
    float MX = X + SBW + ui.pad, MY = Y + 20 * s, MW = W - SBW - ui.pad * 2;
    int pt = reduced_motion() ? 1 : SI(M_ANIM, AN_PAGE);
    t_page = pt == 2 ? 1 : approach(t_page, 1, dt, 12 * anim_speed());
    float pe = ease(t_page), off = pt == 0 ? (1 - pe) * 20 * s * in : 0;
    float pa = pt == 1 ? pe : 1;
    const char *title = view == VIEW_SETTINGS ? (set_search[0] && set_page != SP_KEYS ? "Search" : sp_names[set_page]) : cat_names[cat];
    const char *sub = view == VIEW_SETTINGS ? (set_search[0] && set_page != SP_KEYS ? "Every setting that matches" : sp_desc[set_page]) : 0;
    char cnt[32];
    if (view == VIEW_MODULES) { int c = 0; for (int m = M_FIRSTMOD; m < M_COUNT; m++) if ((cat == CAT_ALL || mods[m].cat == cat) && match_search(&mods[m]) && !(mods[m].extra && !mods[m].on)) c++; snprintf(cnt, sizeof cnt, "%d module%s", c, c == 1 ? "" : "s"); sub = cnt; }
    float sw = 200 * s, sh = ui.searchh, sx = MX + MW - sw, sy = MY + 2 * s;
    float pw = 132 * s, px = sx - pw - 8 * s;
    if (!(view == VIEW_MODULES && page >= 0)) {
        float k = g_alpha; g_alpha *= pa;
        char tfit[48]; text_fit(tfit, 48, title, 22 * s, px - MX - 10 * s);
        text_ns(MX + off, MY, tfit, 22 * s, C_TEXT);
        char sfit[96]; text_fit(sfit, 96, sub, 12 * s, px - MX - 10 * s);
        text_ns(MX + off, MY + 30 * s, sfit, 12 * s, C_DIM);
        g_alpha = k;
        char *sb = view == VIEW_SETTINGS ? set_search : search;
        char before[32]; s_cpy(before, sb, 32);
        text_field(sx, sy, sw, sh, sb, 24, view == VIEW_SETTINGS ? (set_page == SP_KEYS ? "Search keybinds" : "Search all settings") : "Search modules", 30 * s);
        if (!s_eq(before, sb)) { if (view == VIEW_SETTINGS) { sscroll = sscroll_t = 0; } else scroll_t = 0; }
        col_t ic = edit_buf == sb ? ACC : C_DIM;
        circle(sx + 16 * s, sy + sh / 2 - 1 * s, 5 * s, ic);
        circle(sx + 16 * s, sy + sh / 2 - 1 * s, 3.2f * s, TC(TH_SEARCH) | 0xFF000000);
        rect(sx + 19 * s, sy + sh / 2 + 2 * s, 4 * s, 1.6f * s, ic);
        /* profile switcher */
        int phov = in_rect(px, sy, pw, sh);
        rrect_border(px, sy, pw, sh, minf(cr(0.5f), sh / 2), maxf(1, ui.bt), phov ? lerpc(TC(TH_BORDER), C_TEXT, 0.2f) : TC(TH_BORDER), TC(TH_BG2));
        circle(px + 14 * s, sy + sh / 2, 3.5f * s, ACC);
        char pn[24]; text_fit(pn, 24, prof_names[active_prof], 12.5f * s, pw - 46 * s);
        text_ns(px + 24 * s, tcy(sy, sh, 12.5f * s), pn, 12.5f * s, C_TEXT);
        text_ns(px + pw - 16 * s, tcy(sy, sh, 11 * s), "v", 11 * s, C_SUB);
        if (phov) tooltip_candidate(prof_names, "Switch profile");
        if (phov && mpress) open_dropdown(DD_PROFILE, 0, -1, 0, px, sy + sh + 4 * s, pw);
    }
    /* ---- preview banner */
    float GY = MY + 60 * s, GH = Y + H - 16 * s - GY;
    if (theme_previewing || preview_prev >= 0) {
        float bh = 40 * s;
        rrect(MX, GY, MW, bh - 6 * s, cr(0.5f), alpha(ACC, 0.16f));
        char b[96];
        if (theme_previewing) snprintf(b, sizeof b, "Previewing theme %s", mods[M_THEME].s[th_name].str);
        else snprintf(b, sizeof b, "Previewing profile %s", prof_names[active_prof]);
        text_ns(MX + 14 * s, tcy(GY, bh - 6 * s, 13 * s), b, 13 * s, C_TEXT);
        if (button(MX + MW - 86 * s, GY + 4 * s, 80 * s, bh - 14 * s, "Apply", 0.9f, 1)) {
            if (theme_previewing) theme_preview_apply();
            else { int p = active_prof; preview_prev = -1; cfg_save(); char m[64]; snprintf(m, sizeof m, "Switched to profile %s", prof_names[p]); notify(NT_PROFILE, m); }
        }
        if (button(MX + MW - 172 * s, GY + 4 * s, 80 * s, bh - 14 * s, "Cancel", 0.9f, 0)) {
            if (theme_previewing) theme_preview_cancel();
            else { load_profile(preview_prev); preview_prev = -1; index_save(); }
        }
        GY += bh; GH -= bh;
    }
    /* ---- content */
    float k = g_alpha; g_alpha *= pa;
    if (view == VIEW_SETTINGS) {
        int over = in_rect(MX, GY, MW, GH);
        set_clip(MX - 4 * s, GY, MW + 8 * s, GH);
        float ch = draw_settings_page(set_page, MX + off, GY - sscroll, MW);
        no_clip();
        scroll_region(&sscroll, &sscroll_t, ch, MX, GY, MW, GH, over);
    } else if (page >= 0) draw_module_page(MX, MY, MW, GY, GH, off);
    else draw_module_grid(MX + off, GY, MW, GH);
    g_alpha = k;
#ifdef EMBER_ANDROID
    {   /* close button: beside the window, or above it when the screen has no room at the side */
        float b = 40 * s, bx = X + W + 12 * s, by = Y; if (bx + b > SW - 4) { bx = X + W - b; by = maxf(2, Y - b - 8 * s); }
        int hov = in_rect(bx - 6 * s, by - 6 * s, b + 12 * s, b + 12 * s);
        circle(bx + b / 2, by + b / 2, b / 2, hov ? TC(TH_BTN_H) : TC(TH_PANEL));
        for (int i = -5; i <= 5; i++) { circle(bx + b / 2 + i * 1.4f * s, by + b / 2 + i * 1.4f * s, 1.5f * s, C_TEXT); circle(bx + b / 2 + i * 1.4f * s, by + b / 2 - i * 1.4f * s, 1.5f * s, C_TEXT); }
        if (hov && mpress) { mpress = 0; close_gui(); }
    }
#endif
    /* ---- footer: save state + hint */
    {
#ifdef EMBER_ANDROID
        const char *b = "Back or X to close";
#else
        char b[64]; snprintf(b, sizeof b, "%s or Esc to close", key_name(SI(M_GENERAL, G_MENUKEY)));
#endif
        float ts = 11 * s; text_ns(X + W - 16 * s - text_w(b, ts), Y + H + 10 * s, b, ts, 0x99FFFFFF);
        if (SB(M_GENERAL, G_SAVEIND)) {
            float fx = X + 16 * s, fy = Y + H + 10 * s;
            if (preview_prev >= 0) text_ns(fx, fy, "Preview - changes are not saved", ts, 0x99FFFFFF);
            else if (dirty) {
                circle(fx + 4 * s, fy + ts * 0.62f, 3.5f * s, warn_col());
                text_ns(fx + 14 * s, fy, SB(M_GENERAL, G_AUTOSAVE) ? "Unsaved changes" : "Unsaved changes -", ts, 0xCCFFFFFF);
                if (!SB(M_GENERAL, G_AUTOSAVE)) {
                    float lx = fx + 14 * s + text_w("Unsaved changes -", ts) + 6 * s; int lh = in_rect(lx, fy - 2 * s, 60 * s, 18 * s);
                    text_ns(lx, fy, "Save now", ts, lh ? ACC : 0xFFFFFFFF);
                    if (lh && mpress) { cfg_save(); notify_c(NT_INFO, "Profile saved", ACC); }
                }
            } else if (t_now - saved_t < 2.5) {
                float fa = clampf((float)(2.5 - (t_now - saved_t)) * 2, 0, 1), kk = g_alpha; g_alpha *= fa;
                circle(fx + 4 * s, fy + ts * 0.62f, 3.5f * s, good_col());
                text_ns(fx + 14 * s, fy, "Saved", ts, 0xCCFFFFFF);
                g_alpha = kk;
            }
        }
    }
    xf_s = 1; xf_dx = xf_dy = 0;
    g_alpha = sa;
}

/* ================================================================ widgets */
typedef struct { float s, W, H, X, Y, SBW, pad, r, bt, cardw, cardh, gap, searchh, tog, sliderh, btnh, rowh, sideh, scrollw; } UI;
static UI ui;
#ifdef EMBER_ANDROID
#define WHEEL_EDITS 0   /* swiping over a slider scrolls the page, it must not change the value */
#else
#define WHEEL_EDITS 1
#endif
static void ui_compute(void) {
    float s = SV(M_APPEAR, A_MENUSCALE) * minf(1.25f * TOUCH_UI * TOUCH_UI, minf(SW / 880.f, SH / 580.f));
    if (s < 0.45f) s = 0.45f;
    ui.s = s;
    ui.W = minf(SV(M_GUI, U_W) * s, SW - 20); ui.H = minf(SV(M_GUI, U_H) * s, SH - 40);
    ui.X = roundf_((SW - ui.W) / 2); ui.Y = roundf_((SH - ui.H) / 2);
    ui.SBW = SV(M_GUI, U_SIDE) * s; ui.pad = SV(M_GUI, U_PAD) * s; ui.r = SV(M_GUI, U_RADIUS) * s; ui.bt = SV(M_GUI, U_BORDER) * s;
    ui.cardw = SV(M_GUI, U_CARDW) * s; ui.cardh = SV(M_GUI, U_CARDH) * s; ui.gap = SV(M_GUI, U_CARDGAP) * s; ui.searchh = SV(M_GUI, U_SEARCHH) * s;
    ui.tog = SV(M_GUI, U_TOGGLE) * s; ui.sliderh = SV(M_GUI, U_SLIDERH) * s; ui.btnh = SV(M_GUI, U_BTNH) * s; ui.rowh = SV(M_GUI, U_ROWH) * s;
    ui.sideh = SV(M_GUI, U_SIDEITEM) * s; ui.scrollw = SV(M_GUI, U_SCROLLW) * s;
}
static float cr(float k) { return minf(ui.r * k, 40); }   /* corner radius relative to the window radius */

/* small cache so buttons and rows can animate their hover without owning state */
static struct { uint32_t id; float v; double t; } hov_cache[96];
static float hover_anim(uint32_t id, int hov, int smooth) {
    int slot = 0;
    for (int i = 0; i < 96; i++) { if (hov_cache[i].id == id) { slot = i; goto found; } if (hov_cache[i].t < hov_cache[slot].t) slot = i; }
    hov_cache[slot].id = id; hov_cache[slot].v = 0;
found:
    hov_cache[slot].t = t_now;
    hov_cache[slot].v = smooth ? approach(hov_cache[slot].v, hov, dt, 16) : hov;
    return hov_cache[slot].v;
}
static uint32_t hash_xy(float x, float y, const char *s) { uint32_t h = (uint32_t)(int)x * 73856093u ^ (uint32_t)(int)y * 19349663u; while (s && *s) h = h * 31 + (unsigned char)*s++; return h; }

static void touch(int m, int i);
static const char *tip_text; static const void *tip_id, *tip_cand; static double tip_t0;
static void tooltip_candidate(const void *id, const char *t) { if (t && t[0]) { tip_cand = id; tip_text = t; } }

static void toggle_switch(float x, float y, float t) {
    float s = ui.tog, w = 34 * s, h = 18 * s;
    rrect(x, y, w, h, h / 2, lerpc(TC(TH_TOG_OFF), TC(TH_TOG_ON), t));
    float kx = x + h / 2 + (w - h) * ease(t);
    circle(kx, y + h / 2, h / 2 - 2.5f * s, lerpc(0xFFB9BEC7, 0xFFFFFFFF, t));
    if (SB(M_ACCESS, X_ONOFF)) { const char *l = t > 0.5f ? "ON" : "OFF"; float ts = 10 * ui.s; text_ns(x - text_w(l, ts) - 6 * ui.s, tcy(y, h, ts), l, ts, t > 0.5f ? ACC : C_SUB); }
}
static float tog_w(void) { return 34 * ui.tog; }
static float tog_h(void) { return 18 * ui.tog; }
/* kind: 0 normal, 1 primary (accent), 2 danger, 3 subtle (text only) */
static int button(float x, float y, float w, float h, const char *label, float k, int kind) {
    int hov = in_rect(x, y, w, h);
    float a = hover_anim(hash_xy(x, y, label), hov, SI(M_ANIM, AN_BUTTON) == 0);
    col_t bg;
    if (kind == 1) bg = lerpc(ACC, lerpc(ACC, 0xFFFFFFFF, 0.15f), a);
    else if (kind == 2) bg = lerpc(0xFF3A1D21, 0xFF5A2328, a);
    else if (kind == 3) bg = alpha(TC(TH_BTN_H), a);
    else bg = lerpc(TC(TH_BTN), TC(TH_BTN_H), a);
    rrect(x, y, w, h, minf(cr(0.45f), h / 2), bg);
    float ts = 13 * ui.s * k;
    col_t tc = kind == 1 ? on_color(ACC) : kind == 2 ? 0xFFFF8F8F : kind == 3 ? lerpc(C_SUB, C_TEXT, a) : C_TEXT;
    text_ns(x + (w - text_w(label, ts)) / 2, tcy(y, h, ts), label, ts, tc);
    return hov && mpress;
}
static float button_w(const char *label, float k) { return text_w(label, 13 * ui.s * k) + 26 * ui.s * k; }
static void gear(float cx, float cy, float s, col_t c) { for (int i = -1; i <= 1; i++) circle(cx + i * 5 * s, cy, 1.7f * s, c); }
static void swatch(float x, float y, float w, float h, float r, col_t c) {
    if ((c >> 24) < 250) checker(x, y, w, h, maxf(2, h / 3));
    rrect(x, y, w, h, r, c);
}
static void star(float cx, float cy, float r, col_t c) {
    float ts = r * 2.6f; text_raw(cx - text_w("*", ts) / 2, cy - ts * 0.42f, "*", ts, c, 0, 0);
}
/* single-line text field; returns 1 when Enter is pressed in it */
static int text_field(float x, float y, float w, float h, char *buf, int cap, const char *placeholder, float lpad) {
    float s = ui.s;
    int hov = in_rect(x, y, w, h), focus = edit_buf == buf;
    if (mpress) { if (hov) { edit_buf = buf; edit_cap = cap; focus = 1; } else if (focus) { edit_buf = 0; focus = 0; } }
    rrect_border(x, y, w, h, minf(cr(0.5f), h / 2), maxf(1, ui.bt), focus ? ACC : (hov ? lerpc(TC(TH_BORDER), C_TEXT, 0.15f) : TC(TH_BORDER)), TC(TH_SEARCH));
    float ts = 13 * s, tx = x + lpad;
    if (buf[0] || focus) {
        float cx = clip_x, cy = clip_y, cw = clip_w, ch = clip_h; int con = clip_on;
        float l = x + 2, t = y, r = x + w - 2, b = y + h;
        if (con) { l = maxf(l, cx); t = maxf(t, cy); r = minf(r, cx + cw); b = minf(b, cy + ch); }
        set_clip(l, t, maxf(0, r - l), maxf(0, b - t));
        float tw = text_w(buf, ts), off = maxf(0, tw - (w - lpad - 14 * s));
        float ex = text_ns(tx - off, tcy(y, h, ts), buf, ts, C_TEXT);
        if (focus && ((long)(t_now * 2) & 1)) rect(ex + 1, y + h * 0.22f, 1.5f * s, h * 0.56f, ACC);
        if (con) set_clip(cx, cy, cw, ch); else no_clip();
    } else text_ns(tx, tcy(y, h, ts), placeholder, ts, C_DIM);
    int r = focus && enter_pressed; if (r) { enter_pressed = 0; edit_buf = 0; }
    return r;
}
/* numeric entry: click to type a value, Enter applies, scroll steps it */
static char num_buf[24]; static float *num_target; static float num_mn, num_mx, num_mul = 1; static int num_m = -1, num_i;
static void num_commit(void) {
    if (!num_target) return;
    if (num_buf[0]) { *num_target = clampf(parse_f(num_buf) / num_mul, num_mn, num_mx); if (num_m >= 0) touch(num_m, num_i); else mark_dirty(); }
    num_target = 0;
}
static int num_editing(float *v) { return num_target == v && edit_buf == num_buf; }
/* start typing into *v; the user sees and types v * mul (100 for percentages) */
static void num_begin(float *v, float mn, float mx_, int m, int i, float mul) {
    num_commit();
    num_target = v; num_mn = mn; num_mx = mx_; num_m = m; num_i = i; num_mul = mul;
    snprintf(num_buf, sizeof num_buf, "%g", (double)roundf_(*v * mul * 100) / 100); edit_buf = num_buf; edit_cap = sizeof num_buf;
}
/* label + value box used in the color picker and the HUD editor */
static void num_box(float x, float y, float w, float h, const char *label, float *v, float mn, float mx_, float step, float shown_mul) {
    float s = ui.s; int hov = in_rect(x, y, w, h);
    rrect_border(x, y, w, h, 6 * s, 1, num_editing(v) ? ACC : hov ? lerpc(TC(TH_BORDER), C_TEXT, 0.2f) : TC(TH_BORDER), TC(TH_SEARCH));
    float ts = 11 * s;
    text_ns(x + 6 * s, tcy(y, h, ts), label, ts, C_DIM);
    char b[24];
    if (num_editing(v)) snprintf(b, sizeof b, "%s_", num_buf); else snprintf(b, sizeof b, "%g", (double)roundf_(*v * shown_mul));
    text_ns(x + w - 6 * s - text_w(b, 12 * s), tcy(y, h, 12 * s), b, 12 * s, C_TEXT);
    if (hov && mpress) num_begin(v, mn, mx_, -1, 0, shown_mul);
    if (hov && WHEEL_EDITS && wheel != 0 && !num_editing(v)) { *v = clampf(*v + (wheel > 0 ? step : -step), mn, mx_); wheel = 0; mark_dirty(); }
}

/* ---------------------------------------------------------------- popups */
enum { POP_NONE, POP_PICKER, POP_DROPDOWN, POP_CONFIRM };
static int popup; static float pop_x, pop_y, pop_w, pop_h;
static int pop_inside(void) { return popup && pop_w > 0 && mx >= pop_x && my >= pop_y && mx < pop_x + pop_w && my < pop_y + pop_h; }
/* dropdown */
enum { DD_CHOICE, DD_FONT, DD_PROFILE };
static Setting *dd_set; static int dd_m, dd_i, dd_kind; static float dd_ax, dd_ay, dd_aw, dd_scroll;
static void open_dropdown(int kind, Setting *st, int m, int i, float x, float y, float w) {
    popup = POP_DROPDOWN; dd_kind = kind; dd_set = st; dd_m = m; dd_i = i; dd_ax = x; dd_ay = y; dd_aw = w; dd_scroll = 0; pop_w = 0;
    if (kind == DD_FONT && !fonts_scanned) fonts_scan();
}
static void draw_dropdown(void) {
    float s = ui.s, ih = 28 * s;
    int n = dd_kind == DD_CHOICE ? dd_set->nopt : dd_kind == DD_FONT ? nfont_files + 1 : nprof + 1;
    float w = maxf(dd_aw, 200 * s), maxh = minf(SH * 0.6f, 12 * ih), h = minf(n * ih, maxh) + 8 * s;
    float x = clampf(dd_ax + dd_aw - w, 4, SW - w - 4), y = dd_ay;
    if (y + h > SH - 4) y = maxf(4, dd_ay - h - 40 * s);
    pop_x = x; pop_y = y; pop_w = w; pop_h = h;
    shadow(x, y, w, h, 10 * s, 14 * s, alpha(0xFF000000, 0.6f * SV(M_APPEAR, A_SHADOW) + 0.2f));
    rrect_border(x, y, w, h, 10 * s, 1, TC(TH_BORDER) | 0xFF000000, TC(TH_PANEL) | 0xFF000000);
    float content = n * ih, maxs = maxf(0, content - (h - 8 * s));
    if (pop_inside() && wheel != 0) { dd_scroll = clampf(dd_scroll - wheel * 3 * ih, 0, maxs); wheel = 0; }
    set_clip(x, y + 4 * s, w, h - 8 * s);
    for (int k = 0; k < n; k++) {
        float iy = y + 4 * s + k * ih - dd_scroll;
        if (iy + ih < y || iy > y + h) continue;
        const char *label; char lb[64]; int sel = 0;
        if (dd_kind == DD_CHOICE) { label = dd_set->opts[k]; sel = (int)(dd_set->v + 0.5f) == k; }
        else if (dd_kind == DD_FONT) { label = k == 0 ? "Default (Inter)" : font_names[k - 1]; sel = k == 0 ? !dd_set->str[0] : s_eq(dd_set->str, font_names[k - 1]); }
        else { if (k < nprof) { label = prof_names[k]; sel = k == active_prof; } else { s_cpy(lb, "Manage profiles...", 64); label = lb; } }
        int hov = in_rect(x + 4 * s, iy, w - 8 * s, ih);
        if (hov || sel) rrect(x + 4 * s, iy, w - 8 * s, ih, 6 * s, sel ? alpha(ACC, 0.18f) : TC(TH_CARD_H));
        char fit[64]; text_fit(fit, 64, label, 13 * s, w - 40 * s);
        text_ns(x + 14 * s, tcy(iy, ih, 13 * s), fit, 13 * s, sel ? ACC : C_TEXT);
        if (hov && mpress) {
            if (dd_kind == DD_CHOICE) { dd_set->v = (float)k; touch(dd_m, dd_i); }
            else if (dd_kind == DD_FONT) { s_cpy(dd_set->str, k ? font_names[k - 1] : "", 48); touch(dd_m, dd_i); }
            else if (k < nprof) switch_profile(k);
            else { view = VIEW_SETTINGS; set_page = 12; t_page = 0; }
            popup = POP_NONE; mpress = 0;
        }
    }
    no_clip();
    if (maxs > 0) { float th = (h - 8 * s) * (h - 8 * s) / content; rrect(x + w - 5 * s, y + 4 * s + (h - 8 * s - th) * dd_scroll / maxs, 3 * s, th, 1.5f * s, TC(TH_SCROLL)); }
}
/* confirm dialog */
enum { CF_DEL_PROFILE = 1, CF_DEL_THEME, CF_DEL_LAYOUT, CF_RESET_ALL, CF_RESTORE, CF_RESET_PAGE, CF_RESET_KEYS };
static int cf_action, cf_arg; static char cf_msg[120], cf_btn[24];
static void ask_confirm(int action, int arg, const char *msg, const char *btn) {
    if (!SB(M_GENERAL, G_CONFIRM)) { cf_action = action; cf_arg = arg; popup = POP_CONFIRM; pop_w = -1; return; }
    cf_action = action; cf_arg = arg; s_cpy(cf_msg, msg, sizeof cf_msg); s_cpy(cf_btn, btn, sizeof cf_btn); popup = POP_CONFIRM; pop_w = 0;
}
static void do_confirmed(int action, int arg);
static void draw_confirm(void) {
    if (pop_w < 0) { popup = POP_NONE; do_confirmed(cf_action, cf_arg); return; }
    float s = ui.s, w = maxf(320 * s, text_w(cf_msg, 14 * s) + 48 * s), h = 120 * s, x = (SW - w) / 2, y = (SH - h) / 2;
    rect(0, 0, SW, SH, 0x66000000);
    pop_x = x; pop_y = y; pop_w = w; pop_h = h;
    shadow(x, y, w, h, 14 * s, 20 * s, 0xA0000000);
    rrect_border(x, y, w, h, 14 * s, 1, TC(TH_BORDER) | 0xFF000000, TC(TH_PANEL) | 0xFF000000);
    text_ns(x + 24 * s, y + 22 * s, cf_msg, 14 * s, C_TEXT);
    text_ns(x + 24 * s, y + 46 * s, "This can't be undone.", 12 * s, C_SUB);
    float bw = 100 * s, bh = 32 * s, by = y + h - bh - 16 * s;
    if (button(x + w - 24 * s - bw, by, bw, bh, cf_btn, 1, 2)) { popup = POP_NONE; do_confirmed(cf_action, cf_arg); }
    else if (button(x + w - 32 * s - 2 * bw, by, bw, bh, "Cancel", 1, 0)) popup = POP_NONE;
}

/* ---------------------------------------------------------------- color picker */
static Setting *picker; static int pk_m, pk_i; static float pk_h, pk_s, pk_v, pk_a, pk_ax, pk_ay; static int pk_drag;
static char pk_hex[16]; static float pk_r, pk_g, pk_b, pk_al; static int eyedrop; static col_t eyedrop_col;
static void picker_sync_fields(void) {
    col_t c = hsv(pk_h, pk_s, pk_v, pk_a);
    pk_r = (float)((c >> 16) & 255); pk_g = (float)((c >> 8) & 255); pk_b = (float)(c & 255); pk_al = (float)(c >> 24);
    if (edit_buf != pk_hex) snprintf(pk_hex, sizeof pk_hex, "%08X", (unsigned)c);
}
static void picker_set(col_t c) { to_hsv(c, &pk_h, &pk_s, &pk_v, &pk_a); if ((c >> 24) == 0) pk_a = 0; picker_sync_fields(); }
static void open_picker(Setting *st, int m, int i, float x, float y) {
    popup = POP_PICKER; picker = st; pk_m = m; pk_i = i; pk_ax = x; pk_ay = y; pk_drag = 0; pop_w = 0;
    picker_set(st->c);
}
static void close_picker(void) { if (picker) { push_recent_color(picker->c); global_save(); } picker = 0; popup = POP_NONE; }
static void color_row(float x, float y, float w, float d, const col_t *cols, int n, int fav) {
    float s = ui.s;
    for (int i = 0; i < n; i++) {
        float px = x + i * (d + 5 * s); if (px + d > x + w + 1) break;
        swatch(px, y, d, d, d / 2, cols[i]);
        if (in_rect(px, y, d, d)) {
            ring(px + d / 2, y + d / 2, d / 2 + 1.5f * s, 1.2f * s, C_TEXT);
            if (mpress) picker_set(cols[i]);
            if (rpress && fav) { for (int k = i + 1; k < nfav_cols; k++) fav_cols[k - 1] = fav_cols[k]; nfav_cols--; global_save(); return; }
        }
    }
}
static void draw_picker(void) {
    float s = ui.s, w = 272 * s, h = 418 * s;
    float x = clampf(pk_ax - w, 4, SW - w - 4), y = pk_ay;
    if (y + h > SH - 4) y = maxf(4, pk_ay - h - 40 * s);
    pop_x = x; pop_y = y; pop_w = w; pop_h = h;
    shadow(x, y, w, h, 12 * s, 16 * s, alpha(0xFF000000, 0.6f * SV(M_APPEAR, A_SHADOW) + 0.2f));
    rrect_border(x, y, w, h, 12 * s, 1, TC(TH_BORDER) | 0xFF000000, TC(TH_PANEL) | 0xFF000000);
    float p = 12 * s, sx = x + p, sy = y + p, sw = w - 2 * p, sh = 120 * s;
    col_t hue = hsv(pk_h, 1, 1, 1);
    grad_h(sx, sy, sw, sh, 0xFFFFFFFF, hue);
    grad_v(sx, sy, sw, sh, 0x00000000, 0xFF000000);
    float kx = sx + pk_s * sw, ky = sy + (1 - pk_v) * sh;
    ring(kx, ky, 6 * s, 2 * s, 0xFFFFFFFF); ring(kx, ky, 8 * s, 1 * s, 0x80000000);
    float hy = sy + sh + 10 * s, hh = 12 * s;
    for (int i = 0; i < 6; i++) grad_h(sx + sw * i / 6, hy, sw / 6 + 0.5f, hh, hsv(i / 6.f, 1, 1, 1), hsv((i + 1) / 6.f - 0.0001f, 1, 1, 1));
    rect(sx + pk_h * sw - 1.5f * s, hy - 2 * s, 3 * s, hh + 4 * s, 0xFFFFFFFF);
    float ay = hy + hh + 10 * s;
    checker(sx, ay, sw, hh, hh / 2);
    col_t solid = hsv(pk_h, pk_s, pk_v, 1);
    grad_h(sx, ay, sw, hh, alpha(solid, 0), solid);
    rect(sx + pk_a * sw - 1.5f * s, ay - 2 * s, 3 * s, hh + 4 * s, 0xFFFFFFFF);
    /* hex + RGBA */
    float fy = ay + hh + 12 * s, fh = 26 * s;
    if (text_field(sx, fy, 96 * s, fh, pk_hex, 9, "AARRGGBB", 8 * s)) picker_set(parse_hex(pk_hex));
    if (edit_buf == pk_hex && s_len(pk_hex) == 8) { col_t c = parse_hex(pk_hex); if (c != hsv(pk_h, pk_s, pk_v, pk_a)) { to_hsv(c, &pk_h, &pk_s, &pk_v, &pk_a); if (!(c >> 24)) pk_a = 0; } }
    float r0 = pk_r, g0 = pk_g, b0 = pk_b, a0 = pk_al;
    float nb = (sw - 102 * s) / 4 - 4 * s;
    num_box(sx + 102 * s, fy, nb, fh, "R", &pk_r, 0, 255, 1, 1);
    num_box(sx + 102 * s + (nb + 4 * s), fy, nb, fh, "G", &pk_g, 0, 255, 1, 1);
    num_box(sx + 102 * s + 2 * (nb + 4 * s), fy, nb, fh, "B", &pk_b, 0, 255, 1, 1);
    num_box(sx + 102 * s + 3 * (nb + 4 * s), fy, nb, fh, "A", &pk_al, 0, 255, 1, 1);
    if (r0 != pk_r || g0 != pk_g || b0 != pk_b || a0 != pk_al) {
        col_t c = ((col_t)clampf(pk_al, 0, 255) << 24) | ((col_t)clampf(pk_r, 0, 255) << 16) | ((col_t)clampf(pk_g, 0, 255) << 8) | (col_t)clampf(pk_b, 0, 255);
        to_hsv(c, &pk_h, &pk_s, &pk_v, &pk_a); if (!(c >> 24)) pk_a = 0;
    }
    float d = (sw - 5 * s * (NPRESET - 1)) / NPRESET, ly = fy + fh + 14 * s;
    float ts = 10.5f * s;
    text_ns(sx, ly, "PRESETS", ts, C_DIM); ly += 14 * s;
    color_row(sx, ly, sw, d, presets, NPRESET, 0); ly += d + 10 * s;
    text_ns(sx, ly, "RECENT", ts, C_DIM); ly += 14 * s;
    if (nrecent_cols) color_row(sx, ly, sw, d, recent_cols, nrecent_cols, 0); else text_ns(sx, ly, "Colors you pick show up here", 11 * s, C_DIM);
    ly += d + 10 * s;
    text_ns(sx, ly, "FAVORITES", ts, C_DIM);
    text_ns(sx + text_w("FAVORITES", ts) + 8 * s, ly, "right-click to remove", 9.5f * s, alpha(C_DIM, 0.7f));
    ly += 14 * s;
    color_row(sx, ly, sw - d - 5 * s, d, fav_cols, nfav_cols, 1);
    float fx = sx + (nfav_cols < 11 ? nfav_cols : 11) * (d + 5 * s);
    int fh2 = in_rect(fx, ly, d, d);
    rrect_border(fx, ly, d, d, d / 2, 1, fh2 ? ACC : TC(TH_BORDER), TC(TH_SEARCH));
    text_ns(fx + (d - text_w("+", 12 * s)) / 2, tcy(ly, d, 12 * s), "+", 12 * s, fh2 ? ACC : C_SUB);
    if (fh2 && mpress && nfav_cols < 12) { fav_cols[nfav_cols++] = hsv(pk_h, pk_s, pk_v, pk_a); global_save(); }
    ly += d + 12 * s;
    col_t cur = hsv(pk_h, pk_s, pk_v, pk_a);
    swatch(sx, ly, 30 * s, 28 * s, 6 * s, cur);
    float bw = 78 * s;
    if (button(sx + sw - bw, ly, bw, 28 * s, "Use theme", 0.88f, 0)) { float a = pk_a; to_hsv(ACC, &pk_h, &pk_s, &pk_v, &pk_a); pk_a = a > 0.05f ? a : 1; }
    if (button(sx + sw - 2 * bw - 6 * s, ly, bw, 28 * s, "Eyedropper", 0.88f, 0)) { eyedrop = 1; mpress = 0; }
    if (mpress) {
        if (in_rect(sx, sy, sw, sh)) pk_drag = 1;
        else if (in_rect(sx - 4 * s, hy - 4 * s, sw + 8 * s, hh + 8 * s)) pk_drag = 2;
        else if (in_rect(sx - 4 * s, ay - 4 * s, sw + 8 * s, hh + 8 * s)) pk_drag = 3;
    }
    if (!mdown) pk_drag = 0;
    if (pk_drag == 1) { pk_s = clampf((mx - sx) / sw, 0, 1); pk_v = 1 - clampf((my - sy) / sh, 0, 1); }
    if (pk_drag == 2) pk_h = clampf((mx - sx) / sw, 0, 0.9999f);
    if (pk_drag == 3) pk_a = clampf((mx - sx) / sw, 0, 1);
    col_t nc = hsv(pk_h, pk_s, pk_v, pk_a);
    if (nc != picker->c) { picker->c = nc; touch(pk_m, pk_i); }
    if (!num_target || (num_target != &pk_r && num_target != &pk_g && num_target != &pk_b && num_target != &pk_al)) picker_sync_fields();
}

/* ---------------------------------------------------------------- setting rows */
static int show_descs(void) { return SB(M_GENERAL, G_DESCS); }
static float row_height(const Setting *st) {
    if (st->type == ST_HEADER) return 46 * ui.s;
    return ui.rowh + (show_descs() && st->desc && st->desc[0] ? 14 * ui.s : 0);
}
static float row_height_c(const Setting *st, int crumb) {
    if (crumb && st->type != ST_HEADER && !(show_descs() && st->desc && st->desc[0])) return ui.rowh + 14 * ui.s;
    return row_height(st);
}
static void fmt_value(char *b, int cap, const Setting *st) {
    if (st->fmt && st->fmt[0] == '%') snprintf(b, (size_t)cap, "%d%%", (int)roundf_(st->v * 100));
    else if (st->fmt && st->fmt[0] == 'p') snprintf(b, (size_t)cap, "%d%%", (int)roundf_(st->v));
    else if (st->fmt && st->fmt[0] == 'x') snprintf(b, (size_t)cap, "%.2fx", st->v);
    else if (st->fmt && st->fmt[0] == 's') snprintf(b, (size_t)cap, "%.2gs", st->v);
    else if (st->step >= 1) snprintf(b, (size_t)cap, "%d", (int)roundf_(st->v));
    else snprintf(b, (size_t)cap, "%.1f", st->v);
}
/* control sizes shrink when a row is narrow (editor panel, small windows) */
static int row_narrow(float w) { return w < 420 * ui.s; }
static float slider_w(float w) { return row_narrow(w) ? w * 0.28f : minf(220 * ui.s, w * 0.42f); }
static float choice_w(const char *o, float w) { float s = ui.s; return row_narrow(w) ? clampf(text_w(o, 13 * s) + 50 * s, 96 * s, w * 0.42f) : clampf(text_w(o, 13 * s) + 64 * s, 150 * s, 220 * s); }
static float text_w_field(float w) { return row_narrow(w) ? w * 0.45f : minf(260 * ui.s, w * 0.5f); }
static float row_name_room(const Setting *st, float w) {
    float s = ui.s, r;
    switch (st->type) {
    case ST_BOOL: r = tog_w(); break;
    case ST_SLIDER: r = slider_w(w) + 62 * s; break;
    case ST_CHOICE: case ST_FONT: r = choice_w(st->type == ST_CHOICE ? st->opts[(int)(st->v + 0.5f)] : (st->str[0] ? st->str : "Default (Inter)"), w); break;
    case ST_COLOR: r = 64 * s + (row_narrow(w) ? 0 : text_w("#FFFFFFFF", 12 * s) + 12 * s); break;
    case ST_KEY: r = maxf(text_w(key_name((int)st->v), 13 * s) + 24 * s, 90 * s); break;
    case ST_TEXT: r = text_w_field(w); break;
    default: r = 0;
    }
    return w - r - 30 * s - 14 * s - 14 * s;   /* name inset, right padding, gap */
}
static float row_anim[M_COUNT][MAXS];
/* one setting row. crumb: text shown before the name (search results, favorites). Returns its height */
static float setting_row(int m, int i, Setting *st, float x, float yy, float w, const char *crumb) {
    float s = ui.s;
    if (st->type == ST_HEADER) {
        float y2 = yy + 12 * s;
        text_ns(x + 2 * s, y2, st->name, 15 * s, C_TEXT);
        float hw = text_w(st->name, 15 * s);
        rect(x + hw + 14 * s, y2 + 10 * s, w - hw - 16 * s, 1, C_LINE);
        return 46 * s;
    }
    float bh = row_height_c(st, crumb != 0) - 6 * s;
    int active = setting_active(st);
    int hov = in_rect(x, yy, w, bh);
    float ha = hover_anim(hash_xy(x, yy, st->name), hov, 1);
    float sa = g_alpha; g_alpha *= SV(M_APPEAR, A_CARDOP);
    rrect(x, yy, w, bh, cr(0.55f), lerpc(C_CARD, C_CARD_H, ha));
    g_alpha = sa;
    if (!active) g_alpha *= 0.4f;
    float ts = 14 * s, nx = x + 30 * s;
    /* favorite star */
    int shov = in_rect(x + 4 * s, yy, 24 * s, bh);
    if (st->fav || hov) star(x + 16 * s, yy + bh / 2, 5 * s, st->fav ? ACC : shov ? C_SUB : alpha(C_DIM, 0.6f));
    if (shov && mpress && m >= 0) { st->fav = !st->fav; global_save(); mpress = 0; }
    int descs = (show_descs() && st->desc && st->desc[0]) || crumb;
    float ny = descs ? yy + bh * 0.5f - ts * 1.05f : tcy(yy, bh, ts);
    float room = row_name_room(st, w), right_w = w - room - 58 * s;
    if (setting_changed(st) && active) room -= text_w("reset", 11 * s) + 16 * s;
    char fit[96]; text_fit(fit, sizeof fit, st->name, ts, room);
    text_ns(nx, ny, fit, ts, C_TEXT);
    if (descs) {
        /* second line: where the setting lives (search, favorites) and/or its description */
        char d[200];
        if (crumb && show_descs() && st->desc && st->desc[0]) snprintf(d, sizeof d, "%s  -  %s", crumb, st->desc);
        else s_cpy(d, crumb ? crumb : st->desc, sizeof d);
        char df[200]; text_fit(df, sizeof df, d, 11.5f * s, room);
        float cw = crumb ? minf(text_w(crumb, 11.5f * s), text_w(df, 11.5f * s)) : 0;
        if (crumb) text_ns(nx, ny + ts * 1.3f, df, 11.5f * s, alpha(ACC, 0.9f));
        if (crumb && s_len(df) > s_len(crumb)) { char *rest = df + s_len(crumb); text_ns(nx + cw, ny + ts * 1.3f, rest, 11.5f * s, C_SUB); }
        else if (!crumb) text_ns(nx, ny + ts * 1.3f, df, 11.5f * s, C_SUB);
    }
    if (hov) tooltip_candidate(st, active ? st->desc : 0);
    if (hov && !active) { static char why[96]; snprintf(why, sizeof why, "Turn %s '%s' to change this", st->depneed > 0.5f ? "on" : "off", st->dep->name); tooltip_candidate(st, why); }
    int saved_block = input_block; if (!active) input_block = 1;
    float rx = x + w - 14 * s, cy = yy + bh / 2;
    char b[48];
    /* reset link when changed from default */
    if (setting_changed(st) && active) {
        float lw = text_w("reset", 11 * s), lx = rx - right_w - lw - 12 * s;
        int lh = in_rect(lx - 4 * s, cy - 10 * s, lw + 8 * s, 20 * s);
        text_ns(lx, tcy(yy, bh, 11 * s), "reset", 11 * s, lh ? ACC : C_DIM);
        if (lh) tooltip_candidate(&st->def, "Back to the default value");
        if (lh && mpress) { setting_reset(st); touch(m, i); mpress = 0; }
    }
    switch (st->type) {
    case ST_BOOL: {
        float *a = m >= 0 ? &row_anim[m][i] : &row_anim[0][0];
        *a = SI(M_ANIM, AN_TOGGLE) == 0 ? approach(*a, st->v > 0.5f, dt, 16) : (st->v > 0.5f);
        toggle_switch(rx - tog_w(), cy - tog_h() / 2, *a);
        if (hov && mpress && !shov) { st->v = st->v > 0.5f ? 0 : 1; touch(m, i); }
    } break;
    case ST_SLIDER: {
        float tw = slider_w(w), tx = rx - tw - 62 * s, th = ui.sliderh;
        float f = (st->v - st->mn) / (st->mx - st->mn);
        int thov = in_rect(tx - 8 * s, cy - 11 * s, tw + 16 * s, 22 * s);
        if (thov && mpress) dragging_slider = st;
        if (thov && WHEEL_EDITS && wheel != 0 && !dragging_slider) { st->v = clampf(st->v + (wheel > 0 ? st->step : -st->step), st->mn, st->mx); wheel = 0; touch(m, i); }
        if (dragging_slider == st) {
            if (!mdown) dragging_slider = 0;
            float v = st->mn + clampf((mx - tx) / tw, 0, 1) * (st->mx - st->mn);
            v = clampf(st->mn + roundf_((v - st->mn) / st->step) * st->step, st->mn, st->mx);
            if (v != st->v) { st->v = v; touch(m, i); }
            f = (st->v - st->mn) / (st->mx - st->mn);
        }
        rrect(tx, cy - th / 2, tw, th, th / 2, TC(TH_SLIDER_BG));
        if (SB(M_APPEAR, A_GRADS)) { flush(); float sx0 = clip_x, sy0 = clip_y, sw0 = clip_w, sh0 = clip_h; int con = clip_on;
            float l = tx, t = cy - th / 2, r = tx + tw * f, bb = cy + th / 2;
            if (con) { l = maxf(l, sx0); t = maxf(t, sy0); r = minf(r, sx0 + sw0); bb = minf(bb, sy0 + sh0); }
            set_clip(l, t, maxf(0, r - l), maxf(0, bb - t)); grad_rect(tx, cy - th / 2, tw, th);
            if (con) set_clip(sx0, sy0, sw0, sh0); else no_clip(); }
        else rrect(tx, cy - th / 2, tw * f, th, th / 2, TC(TH_SLIDER));
        float kr = (thov || dragging_slider == st) ? 7.5f * s : 6.5f * s;
        shadow(tx + tw * f - kr, cy - kr, kr * 2, kr * 2, kr, 4 * s, 0x60000000);
        circle(tx + tw * f, cy, kr, 0xFFFFFFFF);
        float vs = 13 * s;
        int pct = st->fmt && st->fmt[0] == '%';
        if (num_editing(&st->v)) snprintf(b, sizeof b, "%s_", num_buf); else fmt_value(b, sizeof b, st);
        float vw = text_w(b, vs);
        int vh = in_rect(rx - 56 * s, cy - 12 * s, 58 * s, 24 * s);
        if (vh || num_editing(&st->v)) rrect(rx - vw - 6 * s, cy - 11 * s, vw + 10 * s, 22 * s, 5 * s, TC(TH_SEARCH));
        text_ns(rx - vw - 1 * s, tcy(yy, bh, vs), b, vs, num_editing(&st->v) ? ACC : C_SUB);
        if (vh) tooltip_candidate(&st->v, "Click to type an exact value");
        if (vh && mpress) num_begin(&st->v, st->mn, st->mx, m, i, pct ? 100 : 1);
    } break;
    case ST_CHOICE: case ST_FONT: {
        const char *o = st->type == ST_CHOICE ? st->opts[(int)(st->v + 0.5f)] : (st->str[0] ? st->str : "Default (Inter)");
        float vs = 13 * s, bw2 = choice_w(o, w), bh2 = 28 * s, bx = rx - bw2, by = cy - bh2 / 2;
        int dh = in_rect(bx, by, bw2, bh2);
        rrect_border(bx, by, bw2, bh2, 7 * s, 1, dh ? lerpc(TC(TH_BORDER), C_TEXT, 0.2f) : TC(TH_BORDER), TC(TH_BG2));
        char fo[64]; text_fit(fo, 64, o, vs, bw2 - 46 * s);
        if (st->type == ST_CHOICE) {
            int hl = in_rect(bx, by, 26 * s, bh2), hr = in_rect(bx + bw2 - 26 * s, by, 26 * s, bh2);
            text_ns(bx + 9 * s, tcy(by, bh2, vs), "<", vs, hl ? ACC : C_SUB);
            text_ns(bx + bw2 - 16 * s, tcy(by, bh2, vs), ">", vs, hr ? ACC : C_SUB);
            text_ns(bx + (bw2 - text_w(fo, vs)) / 2, tcy(by, bh2, vs), fo, vs, C_TEXT);
            int v = (int)(st->v + 0.5f);
            if (mpress && hl) { st->v = (float)((v + st->nopt - 1) % st->nopt); touch(m, i); }
            else if (mpress && hr) { st->v = (float)((v + 1) % st->nopt); touch(m, i); }
            else if (mpress && dh) open_dropdown(DD_CHOICE, st, m, i, bx, by + bh2 + 4 * s, bw2);
        } else {
            text_ns(bx + 10 * s, tcy(by, bh2, vs), fo, vs, C_TEXT);
            text_ns(bx + bw2 - 18 * s, tcy(by, bh2, vs), "v", vs * 0.9f, C_SUB);
            if (mpress && dh) open_dropdown(DD_FONT, st, m, i, bx, by + bh2 + 4 * s, bw2);
        }
    } break;
    case ST_COLOR: {
        float sw = 64 * s, sh = 26 * s, sx = rx - sw, sy = cy - sh / 2;
        snprintf(b, sizeof b, "#%08X", (unsigned)st->c);
        float vs = 12 * s;
        if (!row_narrow(w)) text_ns(sx - text_w(b, vs) - 12 * s, tcy(yy, bh, vs), b, vs, C_SUB);
        int shv = in_rect(sx, sy, sw, sh);
        rrect(sx - 2 * s, sy - 2 * s, sw + 4 * s, sh + 4 * s, 8 * s, picker == st ? ACC : (shv ? lerpc(TC(TH_BORDER), C_TEXT, 0.3f) : TC(TH_BORDER)));
        swatch(sx, sy, sw, sh, 6 * s, st->c);
        if (shv && mpress) { if (picker == st) close_picker(); else open_picker(st, m, i, sx + sw, sy + sh + 8 * s); mpress = 0; }
    } break;
    case ST_KEY: {
        const char *kn = capturing == st ? "Press a key..." : key_name((int)st->v);
        float vs = 13 * s, bw2 = maxf(text_w(kn, vs) + 24 * s, 90 * s), bh2 = 28 * s, bx = rx - bw2, by = cy - bh2 / 2;
        int kh = in_rect(bx, by, bw2, bh2);
        rrect_border(bx, by, bw2, bh2, 7 * s, 1.2f * s, capturing == st ? ACC : (kh ? lerpc(TC(TH_BORDER), C_TEXT, 0.25f) : TC(TH_BORDER)), TC(TH_BTN));
        text_ns(bx + (bw2 - text_w(kn, vs)) / 2, tcy(by, bh2, vs), kn, vs, capturing == st ? ACC : C_TEXT);
        if (kh) tooltip_candidate(&st->c, "Click, then press a key. Esc clears it");
        if (kh && mpress) { capturing = st; cap_m = m; cap_i = i; a_capture = 1; }
    } break;
    case ST_TEXT: {
        float fw = text_w_field(w);
        char before[48]; s_cpy(before, st->str, 48);
        text_field(rx - fw, cy - 15 * s, fw, 30 * s, st->str, 48, "Type here", 10 * s);
        if (!s_eq(before, st->str)) touch(m, i);
    } break;
    }
    input_block = saved_block;
    g_alpha = sa;
    return row_height_c(st, crumb != 0);
}
static float settings_refs(const Ref *refs, int n, float x, float y, float w, int crumbs) {
    float yy = y;
    for (int k = 0; k < n; k++) {
        Module *md = &mods[refs[k].m]; Setting *st = &md->s[refs[k].i];
        if (st->hidden) continue;
        float h = row_height_c(st, crumbs);
        if (yy + h < clip_y - 40 || (clip_on && yy > clip_y + clip_h + 40)) { yy += h; continue; }   /* off screen: skip drawing */
        yy += setting_row(refs[k].m, refs[k].i, st, x, yy, w, crumbs ? md->name : 0);
    }
    return yy - y;
}
static float settings_list(int m, float x, float y, float w) {
    static Ref refs[MAXS]; Module *md = &mods[m]; int n = 0;
    for (int i = 0; i < md->ns; i++) { refs[n].m = (short)m; refs[n].i = (short)i; n++; }
    return settings_refs(refs, n, x, y, w, 0);
}
static void reset_module(int m) { Module *md = &mods[m]; for (int i = 0; i < md->ns; i++) if (!(m == M_THEME && i == th_name)) setting_reset(&md->s[i]); if (m == M_THEME) theme_apply_preset(0); mark_dirty(); }
static void draw_tooltip(void) {
    if (!SB(M_GENERAL, G_TIPS) || !tip_cand) { tip_id = 0; return; }
    if (tip_cand != tip_id) { tip_id = tip_cand; tip_t0 = t_now; }
    if (t_now - tip_t0 < SV(M_GENERAL, G_TIPDELAY) || mdown) return;
    float s = ui.s, ts = 12 * s, w = minf(text_w(tip_text, ts) + 20 * s, SW - 8), h = 26 * s;
    float x = clampf(mx + 14 * s, 4, SW - w - 4), y = my + 20 * s;
    if (y + h > SH - 4) y = my - h - 8 * s;
    float a = clampf((float)(t_now - tip_t0 - SV(M_GENERAL, G_TIPDELAY)) * 8, 0, 1), sa = g_alpha; g_alpha = a;
    shadow(x, y, w, h, 6 * s, 8 * s, 0x60000000);
    rrect(x, y, w, h, 6 * s, TC(TH_TIP_BG));
    char t[200]; text_fit(t, sizeof t, tip_text, ts, w - 16 * s);
    text_ns(x + 10 * s, tcy(y, h, ts), t, ts, TC(TH_TIP_TEXT));
    g_alpha = sa;
}

/* ================================================================ Ember Launcher UI toolkit (immediate mode)
 * Every widget keeps an animation slot keyed by its id, so hover, press, toggles and selections ease or spring
 * according to the user's animation style and speed. */

typedef struct { col_t bg, side, card, card_h, btn, btn_h, acc, acc2, text, sub, dim, border, sep, field; } Theme;
static Theme T;

/* ---- animation settings (filled from the launcher settings every frame) */
enum { AN_SMOOTH, AN_FAST, AN_BOUNCY, AN_SNAPPY, AN_MINIMAL, AN_NONE };
static int anim_style = AN_SMOOTH; static float anim_speed = 1, ui_round = 12; static int hover_fx = 1, press_fx = 1;
static float now_t, dt;

typedef struct { uint32_t id; float x, v; int seen; } Slot;
#define NSLOT 1024
static Slot slots[NSLOT];
static uint32_t hash_s(const char *s, uint32_t h) { while (*s) h = (h ^ (unsigned char)*s++) * 16777619u; return h; }
static uint32_t hid(const char *s, int n) { return hash_s(s, 2166136261u) * 31u + (uint32_t)n * 2654435761u; }
static Slot *slot(uint32_t id, float init) {
    uint32_t i = id % NSLOT;
    for (int k = 0; k < 16; k++, i = (i + 1) % NSLOT) {
        if (slots[i].id == id) return &slots[i];
        if (!slots[i].id) { slots[i].id = id; slots[i].x = init; slots[i].v = 0; return &slots[i]; }
    }
    Slot *s = &slots[id % NSLOT]; s->id = id; s->x = init; s->v = 0; return s;
}
/* move an animated value towards target in the current style; returns the value */
static float anim_to(uint32_t id, float target) {
    Slot *s = slot(id, target);
    if (anim_style == AN_NONE) { s->x = target; s->v = 0; return target; }
    float sp = anim_speed;
    if (anim_style == AN_BOUNCY) {
        float k = 170 * sp * sp, d = 13 * sp, h = minf(dt, 0.033f);
        for (int i = 0; i < 2; i++) { s->v += ((target - s->x) * k - s->v * d) * h / 2; s->x += s->v * h / 2; }
        if (absf(target - s->x) < 0.0005f && absf(s->v) < 0.002f) { s->x = target; s->v = 0; }
        return s->x;
    }
    float speed = anim_style == AN_FAST ? 22 : anim_style == AN_SNAPPY ? 34 : anim_style == AN_MINIMAL ? 28 : 12;
    s->x = approach(s->x, target, dt, speed * sp);
    if (absf(target - s->x) < 0.001f) s->x = target;
    return s->x;
}
static float anim_id(const char *name, int n, float target) { return anim_to(hid(name, n), target); }
/* how much movement and scaling effects to show (Minimal turns them down) */
static float fx_k(void) { return anim_style == AN_MINIMAL || anim_style == AN_NONE ? 0 : 1; }

/* ---- input */
static float mx = -1, my = -1; static int mdown, mpress, mrelease, mright; static float wheel;
static char typed[64]; static int ntyped; static int key_back, key_enter, key_esc, key_tab;
static uint32_t active_id, focus_id, hot_id; static int want_hand, ui_input = 1;
static int in_rect(float x, float y, float w, float h) { return ui_input && mx >= x && my >= y && mx < x + w && my < y + h; }
static int hover(float x, float y, float w, float h) { int h_ = in_rect(x, y, w, h); if (h_) want_hand = 1; return h_; }
static int clicked(float x, float y, float w, float h) { return mpress && in_rect(x, y, w, h); }
static float scroll_y_off;   /* added to my while inside a scroll area (see scroll_begin) */

/* ---- popups (drawn after the page, on top) */
typedef struct { uint32_t id; float x, y, w; const char *const *opts; int n; int *sel; float t; int open; } Popup;
static Popup pop;
static int popup_consumed;

/* ---- toasts */
typedef struct { char msg[160]; col_t c; double t0; float y; int icon; } Toast;
static Toast toasts[5]; static int ntoasts;
static void toast(const char *msg, col_t c, int ic) {
    if (ntoasts == 5) { memmove(toasts, toasts + 1, sizeof(Toast) * 4); ntoasts--; }
    Toast *t = &toasts[ntoasts++]; snprintf(t->msg, sizeof t->msg, "%s", msg); t->c = c; t->t0 = now_t; t->y = -1; t->icon = ic;
}

/* ================================================================ widgets */
static void card(float x, float y, float w, float h, col_t c) {
    shadow(x, y + 3, w, h, ui_round, 10, alpha(0xFF000000, 0.22f));
    rrect(x, y, w, h, ui_round, c);
}
static void card_line(float x, float y, float w, float h, col_t fill) {
    box_sdf(x, y, w, h, ui_round, 1, fill, alpha(T.border, 0.9f));
}
enum { B_PRIMARY, B_SECONDARY, B_GHOST, B_DANGER };
static int button(const char *id, float x, float y, float w, float h, const char *label, int style, int ic) {
    uint32_t u = hid(id, 0);
    int hv = hover(x, y, w, h), down = hv && mdown;
    float th = anim_to(u, hv ? 1 : 0), tp = anim_to(u + 1, down ? 1 : 0);
    float k = 1 - 0.04f * tp * press_fx * fx_k() + 0.015f * th * hover_fx * fx_k();
    float cx = x + w / 2, cy = y + h / 2; w *= k; h *= k; x = cx - w / 2; y = cy - h / 2;
    float r = minf(ui_round, h / 2);
    col_t txt = T.text;
    if (style == B_PRIMARY) {
        if (th > 0.01f) shadow(x, y + 4, w, h, r, 14, alpha(T.acc, 0.35f * th));
        rrect(x, y, w, h, r, T.acc);
        float gw = w; SHAPE();
        grad_h(x + r, y, gw - 2 * r, h, alpha(T.acc, 0), alpha(T.acc2, 0.55f));
        clip_push(x + w - r, y - 1, r + 1, h + 2); rrect(x + w - r * 2, y, r * 2, h, r, alpha(T.acc2, 0.55f)); clip_pop();   /* only the rounded end */
        rrect(x, y, w, h, r, alpha(0xFFFFFFFF, 0.10f * th));
        txt = 0xFFFFFFFF;
    } else if (style == B_DANGER) {
        rrect(x, y, w, h, r, lerpc(alpha(0xFFE5484D, 0.16f), alpha(0xFFE5484D, 0.30f), th)); txt = 0xFFFF8F92;
    } else if (style == B_GHOST) {
        rrect(x, y, w, h, r, alpha(T.text, 0.06f * th));
        txt = lerpc(T.sub, T.text, th);
    } else {
        box_sdf(x, y, w, h, r, 1, lerpc(T.btn, T.btn_h, th), lerpc(T.border, alpha(T.acc, 0.6f), th * 0.6f));
    }
    float fs = minf(15, h * 0.4f);
    float lw = tw_(label, fs, W_SEMI) + (ic >= 0 ? fs + 8 : 0), lx = cx - lw / 2;
    if (ic >= 0) { icon(ic, lx + fs / 2, cy, fs, txt); lx += fs + 8; }
    tx_v(lx, y, h, label, fs, W_SEMI, txt);
    return hv && mpress;
}
static int toggle(const char *id, float x, float y, int *v) {
    float w = 44, h = 24; uint32_t u = hid(id, 0);
    int hv = hover(x - 4, y - 4, w + 8, h + 8);
    if (hv && mpress) *v = !*v;
    float t = anim_to(u, *v ? 1 : 0), th = anim_to(u + 1, hv ? 1 : 0);
    rrect(x, y, w, h, h / 2, lerpc(lerpc(T.btn, T.btn_h, th), T.acc, clampf(t, 0, 1)));
    float kx = x + 3 + (w - h) * t, ks = h - 6 + 2 * th * fx_k();
    shadow(kx, y + 3, h - 6, h - 6, (h - 6) / 2, 3, alpha(0xFF000000, 0.3f));
    circle(kx + (h - 6) / 2, y + h / 2, ks / 2, 0xFFFFFFFF);
    return hv && mpress;
}
static int slider(const char *id, float x, float y, float w, float *v, float mn, float mx_, float step, const char *fmt) {
    uint32_t u = hid(id, 0); float h = 22;
    int hv = hover(x - 6, y, w + 12, h);
    if (hv && mpress) active_id = u;
    int changed = 0;
    if (active_id == u) {
        if (!mdown) active_id = 0;
        else { float t = clampf((mx - x) / w, 0, 1), nvv = mn + (mx_ - mn) * t; if (step > 0) nvv = mn + roundf_((nvv - mn) / step) * step;
            if (nvv != *v) { *v = nvv; changed = 1; } }
        want_hand = 1;
    }
    float t = anim_to(u, (*v - mn) / (mx_ - mn)), th = anim_to(u + 1, (hv || active_id == u) ? 1 : 0);
    float ty = y + h / 2 - 3;
    rrect(x, ty, w, 6, 3, T.btn_h);
    SHAPE(); if (w * t > 6) { rrect(x, ty, w * t, 6, 3, T.acc); grad_h(x + 3, ty, maxf(0, w * t - 6), 6, alpha(T.acc, 0), alpha(T.acc2, 0.5f)); }
    float kx = x + w * t;
    if (th > 0.01f) circle(kx, ty + 3, 12 * th, alpha(T.acc, 0.18f * th));
    circle(kx, ty + 3, 8 + th * fx_k(), 0xFFFFFFFF);
    if (fmt) { char b[32]; snprintf(b, sizeof b, fmt, *v); tx_r(x - 14, y + 3, b, 13, W_SEMI, T.sub); }
    return changed;
}
static int segmented(const char *id, float x, float y, float w, float h, const char *const *opts, int n, int *sel) {
    uint32_t u = hid(id, 0); int changed = 0;
    box_sdf(x, y, w, h, minf(ui_round, h / 2), 1, T.field, T.border);
    float sw = (w - 6) / n, t = anim_to(u, (float)*sel);
    rrect(x + 3 + sw * t, y + 3, sw, h - 6, minf(ui_round - 2, (h - 6) / 2), T.acc);
    for (int i = 0; i < n; i++) {
        float bx = x + 3 + sw * i; int hv = hover(bx, y, sw, h);
        if (hv && mpress && *sel != i) { *sel = i; changed = 1; }
        float a = clampf(1 - absf(t - i), 0, 1);
        tx_c(bx + sw / 2, y + h / 2 - 13 * 0.62f, opts[i], 13, W_SEMI, lerpc(hv ? T.text : T.sub, 0xFFFFFFFF, a));
    }
    return changed;
}
static void dropdown(const char *id, float x, float y, float w, float h, const char *const *opts, int n, int *sel) {
    uint32_t u = hid(id, 0); int hv = hover(x, y, w, h);
    float th = anim_to(u, hv || (pop.open && pop.id == u) ? 1 : 0);
    box_sdf(x, y, w, h, minf(ui_round, h / 2), 1, lerpc(T.field, T.btn_h, th), lerpc(T.border, alpha(T.acc, 0.7f), th));
    char b[96]; snprintf(b, sizeof b, "%s", n > 0 && *sel >= 0 && *sel < n ? opts[*sel] : "-");
    while (tw_(b, 14, W_SEMI) > w - 46 && strlen(b) > 3) { b[strlen(b) - 4] = 0; strcat(b, "..."); }
    tx_v(x + 14, y, h, b, 14, W_SEMI, T.text);
    float open_t = anim_to(u + 7, pop.open && pop.id == u ? 1 : 0);
    float ax = x + w - 20, ay = y + h / 2;
    flush(); icon(IC_CHEVRON, ax, ay + (open_t - 0.5f) * 0, 12, lerpc(T.sub, T.acc, open_t));
    if (hv && mpress && n > 0) {
        if (pop.open && pop.id == u) pop.open = 0;
        else { pop.id = u; pop.x = x; pop.y = y + h + 6 - scroll_y_off; pop.w = w; pop.opts = opts; pop.n = n; pop.sel = sel; pop.open = 1; pop.t = 0; }
        popup_consumed = 1;
    }
}
static void popup_draw(void) {
    float t = anim_to(hid("popup", 0), pop.open ? 1 : 0);
    if (t < 0.01f) return;
    float ih = 34, h = pop.n * ih + 8, x = pop.x, y = pop.y;
    if (y + h > LH - 10) y = maxf(10, pop.y - h - 52);
    g_alpha = clampf(t, 0, 1);
    set_xf(0.96f + 0.04f * t, x + pop.w / 2, y, 0, (1 - t) * -6);
    shadow(x, y + 6, pop.w, h, ui_round, 18, alpha(0xFF000000, 0.45f));
    box_sdf(x, y, pop.w, h, ui_round, 1, T.card, T.border);
    for (int i = 0; i < pop.n; i++) {
        float iy = y + 4 + i * ih; int hv = pop.open && mx >= x && mx < x + pop.w && my >= iy && my < iy + ih;
        float ht = anim_id("popi", i + (int)(pop.id & 255) * 64, hv ? 1 : 0);
        if (hv) want_hand = 1;
        if (ht > 0.01f) rrect(x + 4, iy, pop.w - 8, ih, maxf(4, ui_round - 4), alpha(T.text, 0.07f * ht));
        int on = pop.sel && *pop.sel == i;
        if (on) rrect(x + 8, iy + 10, 3, ih - 20, 1.5f, T.acc);
        tx_v(x + 18 + 3 * ht * fx_k(), iy, ih, pop.opts[i], 14, on ? W_SEMI : W_MED, on ? T.text : T.sub);
        if (hv && mpress && pop.open) { *pop.sel = i; pop.open = 0; popup_consumed = 1; }
    }
    reset_xf(); g_alpha = 1;
    if (pop.open && mpress && !popup_consumed && !(mx >= x && mx < x + pop.w && my >= y && my < y + h)) { pop.open = 0; popup_consumed = 1; }
}
static void swatch(const char *id, int n, float x, float y, float r, col_t c, int selected, int *clicked_out) {
    uint32_t u = hid(id, n); int hv = hover(x - r, y - r, r * 2, r * 2);
    float th = anim_to(u, hv ? 1 : 0), ts = anim_to(u + 1, selected ? 1 : 0);
    if (ts > 0.01f) ring(x, y, r + 4, 2, alpha(T.text, ts));
    circle(x, y, r * (1 + 0.1f * th * fx_k()), c);
    if (ts > 0.5f) icon(IC_CHECK, x, y, r, alpha(((c >> 16 & 255) + (c >> 8 & 255) + (c & 255)) > 600 ? 0xFF000000 : 0xFFFFFFFF, ts));
    if (hv && mpress) *clicked_out = n;
}
/* single line text input */
static void text_field(const char *id, float x, float y, float w, float h, char *buf, int cap, const char *placeholder) {
    uint32_t u = hid(id, 0); int hv = hover(x, y, w, h);
    if (mpress) { if (hv) focus_id = u; else if (focus_id == u) focus_id = 0; }
    int f = focus_id == u;
    if (f) {
        for (int i = 0; i < ntyped; i++) { int n = (int)strlen(buf); if (n < cap - 1 && typed[i] >= 32 && typed[i] < 127) { buf[n] = typed[i]; buf[n + 1] = 0; } }
        if (key_back) { int n = (int)strlen(buf); if (n) buf[n - 1] = 0; }
        if (key_enter || key_esc) focus_id = 0;
    }
    float t = anim_to(u, f ? 1 : hv ? 0.4f : 0);
    box_sdf(x, y, w, h, minf(ui_round, h / 2), f ? 1.5f : 1, T.field, lerpc(T.border, T.acc, t));
    clip_push(x + 8, y, w - 16, h);
    float ex = buf[0] ? tx_v(x + 14, y, h, buf, 14, W_MED, T.text) : (tx_v(x + 14, y, h, placeholder, 14, W_MED, T.dim), x + 14);
    if (f && ((long)(now_t * 2) % 2 == 0)) rect(buf[0] ? ex + 1 : x + 14, y + h / 2 - 9, 2, 18, T.acc);
    clip_pop();
}

/* ---- scroll areas */
typedef struct { uint32_t id; float off, target, content, view; } Scroll;
static Scroll scrolls[16]; static int nscroll;
static Scroll *cur_scroll; static int scroll_saved_input;
static Scroll *scroll_get(uint32_t id) { for (int i = 0; i < nscroll; i++) if (scrolls[i].id == id) return &scrolls[i];
    Scroll *s = &scrolls[nscroll < 16 ? nscroll++ : 15]; memset(s, 0, sizeof *s); s->id = id; return s; }
/* returns the y offset to add to content; draw content then call scroll_end(content_height) */
static float scroll_begin(const char *id, float x, float y, float w, float h) {
    Scroll *s = scroll_get(hid(id, 0)); cur_scroll = s; s->view = h;
    if (in_rect(x, y, w, h) && wheel != 0 && !pop.open) s->target -= wheel * 70;
    float mxo = maxf(0, s->content - h);
    s->target = clampf(s->target, 0, mxo);
    s->off = anim_style == AN_NONE ? s->target : approach(s->off, s->target, dt, 16);
    if (absf(s->off - s->target) < 0.3f) s->off = s->target;
    clip_push(x, y, w, h);
    flush(); xf_dy -= s->off * S; scroll_y_off = s->off;
    my += s->off; scroll_saved_input = ui_input;
    if (!(mx >= x && mx < x + w && my - s->off >= y && my - s->off < y + h)) ui_input = 0;
    return 0;
}
static void scroll_end(float x, float y, float w, float h, float content) {
    Scroll *s = cur_scroll; s->content = content;
    flush(); xf_dy += s->off * S; my -= s->off; scroll_y_off = 0;
    clip_pop(); ui_input = scroll_saved_input;
    if (content > h + 1) {   /* thin scrollbar */
        float bh = maxf(30, h * h / content), by = y + (h - bh) * (s->off / maxf(1, content - h));
        rrect(x + w - 5, by, 3, bh, 1.5f, alpha(T.text, 0.22f));
    }
}

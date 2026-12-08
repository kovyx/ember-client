/* ================================================================ HUD */
typedef struct { float s, ts, pad, r, bw, lh; col_t text, acc, acc2, bg, border; int shadow, bar, chroma, cspeed, align; float minw; } Sty;
static float hud_base(void) { return SV(M_APPEAR, A_HUDSCALE) * clampf(SH / 900.f, 0.7f, 2.2f) * TOUCH_UI; }
static void hud_text_style(int m) {
    const char *fn = m >= 0 && mods[m].style >= 0 && STY(m, SS_FONT).str[0] ? STY(m, SS_FONT).str : mods[M_FONTS].s[F_HUDFONT].str;
    ts_hud.f = font_get(fn);
    ts_hud.size_mul = 1;
    ts_hud.bold = SB(M_FONTS, F_HUDBOLD); ts_hud.italic = SB(M_FONTS, F_HUDITAL); ts_hud.spacing = SV(M_FONTS, F_HUDSP);
    ts_hud.outline = SB(M_FONTS, F_HUDOUT); ts_hud.outline_c = SC(M_FONTS, F_HUDOUTC);
    ts_hud.shadow = m >= 0 && mods[m].style >= 0 ? STY(m, SS_SHADOW).v > 0.5f : 1; ts_hud.shadow_a = SV(M_FONTS, F_HUDSHA);
    tst = &ts_hud;
}
static Sty get_sty(int m) {
    Sty y;
    y.s = hud_base() * STY(m, SS_SCALE).v;
    y.ts = STY(m, SS_FONTSZ).v * y.s;
    y.pad = STY(m, SS_PAD).v * y.s;
    y.r = STY(m, SS_RADIUS).v * y.s;
    y.bw = STY(m, SS_BORDER).v > 0.5f ? STY(m, SS_BORDERW).v * y.s : 0;
    y.lh = y.ts * SV(M_FONTS, F_HUDLINE);
    int themed = STY(m, SS_THEMECOL).v > 0.5f;
    y.text = themed ? THEME(TH_HUD_TEXT) : STY(m, SS_TEXT).c;
    y.bg = alpha(themed ? THEME(TH_HUD_BG) : STY(m, SS_BG).c, STY(m, SS_BGOP).v);
    y.border = themed ? THEME(TH_HUD_BORDER) : STY(m, SS_BORDERC).c;
    y.chroma = STY(m, SS_CHROMA).v > 0.5f;
    y.cspeed = SB(M_PERF, P_ANIMCOL) ? (int)STY(m, SS_CSPEED).v : 0;
    if (y.chroma) { y.acc = hsv(chroma_t * y.cspeed / 40.f, 0.65f, 1, 1); y.acc2 = hsv(chroma_t * y.cspeed / 40.f + 0.18f, 0.65f, 1, 1); }
    else if (STY(m, SS_THEMEACC).v > 0.5f) { y.acc = ACC; y.acc2 = ACC2; }
    else { y.acc = STY(m, SS_ACC).c; y.acc2 = lerpc(y.acc, 0xFFFFFFFF, 0.35f); }
    y.shadow = STY(m, SS_SHADOW).v > 0.5f; y.bar = STY(m, SS_BAR).v > 0.5f;
    y.align = (int)(STY(m, SS_ALIGN).v + 0.5f); y.minw = STY(m, SS_MINW).v * y.s;
    hud_text_style(m);
    return y;
}
static void hud_box(float x, float y, float w, float h, const Sty *s) {
    if (s->bw > 0) box_sdf(x, y, w, h, s->r, s->bw, s->bg, s->border);
    else rrect(x, y, w, h, s->r, s->bg);
}
static float sty_text(float x, float y, const char *str, const Sty *s, float size, col_t c) {
    return s->chroma ? text_g(x, y, str, size, c, (col_t)s->cspeed, 2) : text_g(x, y, str, size, c, 0, 0);
}
/* anchors: 0 start, 1 center, 2 end. Auto picks by which third of the screen the element is in */
static int anchor_of(float setting, float pos) { int v = (int)(setting + 0.5f); if (v) return v - 1; return pos < 0.34f ? 0 : pos > 0.66f ? 2 : 1; }
static void hud_place(int m, float w, float h, float *x, float *y) {
    Module *md = &mods[m];
    int ax = md->style >= 0 ? anchor_of(STY(m, SS_ANCHX).v, md->x) : 0, ay = md->style >= 0 ? anchor_of(STY(m, SS_ANCHY).v, md->y) : 0;
    float px = md->x * SW - w * ax * 0.5f, py = md->y * SH - h * ay * 0.5f;
    px = clampf(px, 0, maxf(0, SW - w)); py = clampf(py, 0, maxf(0, SH - h));
    md->bx = px; md->by = py; md->bw = w; md->bh = h;
    *x = px; *y = py;
}
/* inverse of hud_place: stores the position for a box whose top-left is (nx, ny) */
static void hud_set_box_pos(int m, float nx, float ny) {
    Module *md = &mods[m];
    float w = md->bw, h = md->bh;
    float sx = md->style >= 0 ? STY(m, SS_ANCHX).v : 0, sy = md->style >= 0 ? STY(m, SS_ANCHY).v : 0;
    int ax = anchor_of(sx, (nx + w * 0.5f) / SW), ay = anchor_of(sy, (ny + h * 0.5f) / SH);
    md->x = clampf((nx + w * ax * 0.5f) / SW, 0, 1); md->y = clampf((ny + h * ay * 0.5f) / SH, 0, 1);
    md->bx = nx; md->by = ny;
}
static float align_x(float x, float w, float tw, const Sty *s, float lpad) {
    if (s->align == 1) return x + (w - tw) * 0.5f;
    if (s->align == 2) return x + w - s->pad - tw;
    return x + s->pad + lpad;
}
static void hud_label_c(int m, const char *str, col_t tc) {
    Sty s = get_sty(m);
    float bar = s.bar ? 3 * s.s : 0;
    float tw = text_w(str, s.ts), w = maxf(tw + s.pad * 2 + bar, s.minw), h = s.ts + s.pad * 1.5f, x, y;
    hud_place(m, w, h, &x, &y);
    hud_box(x, y, w, h, &s);
    if (s.bar) rect(x + s.bw, y + h * 0.25f, 2 * s.s, h * 0.5f, s.acc);
    sty_text(align_x(x, w, tw, &s, bar), tcy(y, h, s.ts), str, &s, s.ts, tc ? tc : s.text);
}
static void hud_label(int m, const char *str) { hud_label_c(m, str, 0); }
/* multi-line box shared by System Stats and Info Screen */
static void hud_lines(int m, char lines[][112], int n, int first_accent) {
    Sty s = get_sty(m);
    float w = 0, bar = s.bar ? 3 * s.s : 0;
    for (int i = 0; i < n; i++) w = maxf(w, text_w(lines[i], s.ts));
    float inner = w;
    w = maxf(w + s.pad * 2 + bar, s.minw);
    float h = s.lh * n + s.pad * 1.2f, x, y;
    hud_place(m, w, h, &x, &y);
    hud_box(x, y, w, h, &s);
    if (s.bar) rect(x + s.bw, y + h * 0.2f, 2 * s.s, h * 0.6f, s.acc);
    (void)inner;
    for (int i = 0; i < n; i++) {
        float tw = text_w(lines[i], s.ts);
        sty_text(align_x(x, w, tw, &s, bar), y + s.pad * 0.6f + s.lh * i + (s.lh - s.ts) * 0.5f - s.ts * 0.12f, lines[i], &s, s.ts, i == 0 && first_accent ? s.acc : s.text);
    }
}
static void hud_watermark(void) {
    Sty s = get_sty(M_WATERMARK);
    const char *name = mods[M_WATERMARK].s[0].str, *ver = "v" EMBER_VERSION;
    int logo = SB(M_WATERMARK, 2), showv = SB(M_WATERMARK, 1), wa = SI(M_ANIM, AN_WM);
    float vs = s.ts * 0.55f, lw = logo ? s.ts * 0.9f : 0;
    float w = text_w(name, s.ts) + s.pad * 2 + lw + (showv ? text_w(ver, vs) + 6 * s.s : 0), h = s.ts + s.pad * 1.3f, x, y;
    w = maxf(w, s.minw);
    hud_place(M_WATERMARK, w, h, &x, &y);
    hud_box(x, y, w, h, &s);
    if (s.bar) rect(x + s.bw, y + h * 0.25f, 2 * s.s, h * 0.5f, s.acc);
    float tx = x + s.pad;
    if (logo) {
        float pulse = wa == 0 && !reduced_motion() ? 0.75f + 0.25f * fsin((float)t_now * 3) : 1;
        float r = s.ts * 0.26f * (wa == 0 ? 0.92f + 0.08f * pulse : 1), cx = tx + s.ts * 0.27f + 1, cy = y + h * 0.5f;
        col_t a1 = wa == 2 ? grad_at(0) : s.acc, a2 = wa == 2 ? grad_at(1) : s.acc2;
        if (wa == 0 || wa == 1) shadow(cx - r, cy - r, r * 2, r * 2, r, r * (wa == 1 ? 2.2f : 1.2f), alpha(a1, (wa == 1 ? 0.7f : 0.5f) * pulse));
        circle(cx, cy, r, a1); circle(cx, cy + r * 0.2f, r * 0.5f, a2);
        tx += lw;
    }
    if (s.chroma) tx = sty_text(tx, tcy(y, h, s.ts), name, &s, s.ts, s.text);
    else if (SB(M_WATERMARK, 3)) {
        if (s.shadow) { int o = ts_hud.outline; ts_hud.outline = 0; text_raw(tx + 1, tcy(y, h, s.ts) + 1, name, s.ts, 0x88000000, 0, 0); ts_hud.outline = o; }
        int themed = STY(M_WATERMARK, SS_THEMEACC).v > 0.5f;
        tx = text_raw(tx, tcy(y, h, s.ts), name, s.ts, themed ? 0xFFFFFFFF : s.acc, s.acc2, themed ? 3 : 1);
    } else tx = text(tx, tcy(y, h, s.ts), name, s.ts, s.text);
    if (showv) text(tx + 6 * s.s, tcy(y, h, s.ts) + (s.ts - vs) * 0.72f, ver, vs, alpha(s.text, 0.6f));
}
static void case_conv(char *out, const char *in, int mode) {
    int i = 0;
    for (; in[i] && i < 63; i++) {
        char c = in[i];
        if (mode == 1 && c >= 'A' && c <= 'Z') c += 32;
        if (mode == 2 && c >= 'a' && c <= 'z') c -= 32;
        out[i] = c;
    }
    out[i] = 0;
}
static void hud_modlist(void) {
    Sty s = get_sty(M_MODLIST);
    float rh = s.ts + s.pad * 1.1f, sp = SV(M_MODLIST, 3) * s.s, bar = s.bar ? 3 * s.s : 0;
    int order[M_COUNT], n = 0, cm = SI(M_MODLIST, 1), anim = SB(M_ANIM, AN_HUD); float maxw = 0;
    static char names[M_COUNT][64];
    for (int m = M_FIRSTMOD; m < M_COUNT; m++) {
        if (m == M_MODLIST || !mods[m].toggleable) continue;
        if (!SB(M_MODLIST, 5) && mods[m].cat == CAT_RENDER) continue;
        if (!SB(M_MODLIST, 6) && mods[m].cat == CAT_HUD) continue;
        if ((anim ? mods[m].t_list < 0.01f : 1) && !mods[m].on) continue;
        case_conv(names[m], mods[m].name, cm);
        order[n++] = m;
        maxw = maxf(maxw, text_w(names[m], s.ts) + s.pad * 2 + bar);
    }
    int alpha_sort = SI(M_MODLIST, 0) == 1;
    for (int i = 1; i < n; i++)
        for (int j = i; j > 0; j--) {
            int a = order[j], b = order[j - 1], swap;
            if (alpha_sort) { const char *x = names[a], *y = names[b]; while (*x && *x == *y) x++, y++; swap = (unsigned char)*x < (unsigned char)*y; }
            else swap = text_w(names[a], s.ts) > text_w(names[b], s.ts);
            if (!swap) break;
            order[j] = b; order[j - 1] = a;
        }
    float total = 0; for (int i = 0; i < n; i++) total += (rh + sp) * (anim ? ease(mods[order[i]].t_list) : 1);
    if (maxw < 60 * s.s) maxw = 60 * s.s;
    float x, y; hud_place(M_MODLIST, maxw, maxf(total, rh), &x, &y);
    int side = SI(M_MODLIST, 2), right = side == 2 || (side == 0 && x + maxw * 0.5f > SW * 0.5f);
    float yy = y, sa = g_alpha;
    for (int i = 0; i < n; i++) {
        Module *md = &mods[order[i]]; float a = anim ? ease(md->t_list) : 1;
        float w = text_w(names[order[i]], s.ts) + s.pad * 2 + bar;
        float slide = (1 - a) * (w + 10 * s.s) * (right ? 1 : -1);
        float rx = (right ? x + maxw - w : x) + slide;
        float t = n > 1 ? (float)i / (n - 1) : 0;
        col_t c = s.chroma ? hsv(chroma_t * s.cspeed / 40.f - t * 0.4f, 0.65f, 1, 1)
                : SB(M_MODLIST, 4) ? (STY(M_MODLIST, SS_THEMEACC).v > 0.5f ? grad_at(t) : lerpc(s.acc, s.acc2, t)) : s.acc;
        g_alpha = sa * a;
        if (s.bw > 0 || s.r > 0.5f) hud_box(rx, yy, w, rh * a + 0.5f, &s);
        else rect(rx, yy, w, rh * a + 0.5f, s.bg);
        if (s.bar) rect(right ? rx + w - 2 * s.s : rx, yy, 2 * s.s, rh * a + 0.5f, c);
        text_g(rx + s.pad + (right ? 0 : bar), tcy(yy, rh, s.ts), names[order[i]], s.ts, c, 0, 0);
        yy += (rh + sp) * a;
    }
    g_alpha = sa;
}
static int cps(int b) {
    int n = 0; for (int i = 0; i < nclick[b]; i++) if (t_now - clicks[b][i] < 1.0) n++;
    return n;
}
static void sparkline(float x, float y, float w, float h, const float *v, int n, int pos, float maxv, col_t c) {
    float bw = w / n;
    for (int i = 0; i < n; i++) {
        float val = v[(pos + i) % n]; if (val < 0) continue;
        float bh = clampf(val / maxv, 0, 1) * h;
        rect(x + i * bw, y + h - bh, bw + 0.3f, maxf(1, bh), alpha(c, 0.85f));
    }
}
static void hud_cps(void) {
    static int shown_l, shown_r; static double shown_t;
    int left = SB(M_CPS, 0), right = SB(M_CPS, 1), fm = SI(M_CPS, 2);
    if (t_now - shown_t >= SV(M_CPS, 3)) { shown_l = cps(0); shown_r = cps(1); shown_t = t_now; }
    char b[48], v[24];
    if (left && right) snprintf(v, sizeof v, "%d | %d", shown_l, shown_r);
    else snprintf(v, sizeof v, "%d", right && !left ? shown_r : shown_l);
    if (fm == 0) snprintf(b, sizeof b, "CPS %s", v); else if (fm == 1) snprintf(b, sizeof b, "%s CPS", v); else s_cpy(b, v, sizeof b);
    if (!SB(M_CPS, 4)) { hud_label(M_CPS, b); return; }
    Sty s = get_sty(M_CPS);
    float bar = s.bar ? 3 * s.s : 0, gw = 50 * s.s, tw = text_w(b, s.ts);
    float w = maxf(tw + s.pad * 3 + bar + gw, s.minw), h = s.ts + s.pad * 1.5f, x, y;
    hud_place(M_CPS, w, h, &x, &y);
    hud_box(x, y, w, h, &s);
    if (s.bar) rect(x + s.bw, y + h * 0.25f, 2 * s.s, h * 0.5f, s.acc);
    sty_text(x + s.pad + bar, tcy(y, h, s.ts), b, &s, s.ts, s.text);
    sparkline(x + w - s.pad - gw, y + h * 0.2f, gw, h * 0.6f, cps_hist, 50, cps_hpos, 20, s.acc);
}
static void hud_fps(void) {
    int fm = SI(M_FPS, 0), extra = SI(M_FPS, 3);
    if (t_now - fps_shown_t >= SV(M_FPS, 1)) {
        double el = t_now - fps_shown_t;
        fps_shown = el > 0 && fps_count > 0 ? (float)(fps_count / el) : fps_val;
        fps_shown_lo = fps_lo; fps_shown_hi = fps_hi; fps_shown_1l = fps_1low;
        fps_count = 0; fps_lo = 1e9f; fps_hi = 0; fps_shown_t = t_now;
    }
    int f = (int)(fps_shown + 0.5f);
    char b[80], ft[24] = "", ex[40] = "";
    if (SB(M_FPS, 2)) snprintf(ft, sizeof ft, "  %.1f ms", ft_avg);
    if (extra == 1) snprintf(ex, sizeof ex, "  %d-%d", (int)(fps_shown_lo < 1e8f ? fps_shown_lo : 0), (int)fps_shown_hi);
    if (extra == 2) snprintf(ex, sizeof ex, "  1%% %d", (int)fps_shown_1l);
    if (fm == 0) snprintf(b, sizeof b, "FPS %d%s%s", f, ex, ft); else if (fm == 1) snprintf(b, sizeof b, "%d FPS%s%s", f, ex, ft); else snprintf(b, sizeof b, "%d%s%s", f, ex, ft);
    col_t c = 0;
    if (SB(M_FPS, 4)) c = f >= SV(M_FPS, 5) ? good_col() : f >= SV(M_FPS, 6) ? warn_col() : bad_col();
    hud_label_c(M_FPS, b, c);
}
static void hud_keystrokes(void) {
    Sty s = get_sty(M_KEYS);
    float ks = SV(M_KEYS, 5), sc = s.s * ks, k = 36 * sc, g = SV(M_KEYS, 6) * sc, ts = s.ts * ks;
    int arrows = SI(M_KEYS, 0) == 1, mouse = SB(M_KEYS, 1), space = SB(M_KEYS, 2), showcps = SB(M_KEYS, 3), counters = SB(M_KEYS, 4);
    col_t pc = SB(M_KEYS, 8) ? s.acc : SC(M_KEYS, 9), ptc = SC(M_KEYS, 10);
    float w = k * 3 + g * 2, h = k * 2 + g + (mouse ? g + k * 0.9f : 0) + (space ? g + k * 0.5f : 0), x, y;
    hud_place(M_KEYS, w, h, &x, &y);
    struct { int code; const char *l; float kx, ky, kw, kh; } keys[7] = {
        {arrows ? 38 : 'W', arrows ? "^" : "W", k + g, 0, k, k}, {arrows ? 37 : 'A', arrows ? "<" : "A", 0, k + g, k, k},
        {arrows ? 40 : 'S', arrows ? "v" : "S", k + g, k + g, k, k}, {arrows ? 39 : 'D', arrows ? ">" : "D", 2 * (k + g), k + g, k, k},
        {-1, "LMB", 0, 2 * (k + g), (w - g) / 2, k * 0.9f}, {-2, "RMB", (w + g) / 2, 2 * (k + g), (w - g) / 2, k * 0.9f},
        {32, "", 0, 2 * (k + g) + (mouse ? k * 0.9f + g : 0), w, k * 0.5f}};
    float sp = SV(M_KEYS, 7);
    for (int i = 0; i < 7; i++) {
        if (i >= 4 && i <= 5 && !mouse) continue;
        if (i == 6 && !space) continue;
        int down = keys[i].code == -1 ? mbdown[1] : keys[i].code == -2 ? mbdown[2] : keydown[keys[i].code];
        key_anim[i] = approach(key_anim[i], down ? 1 : 0, dt, sp);
        float a = key_anim[i];
        float kx = x + keys[i].kx, ky = y + keys[i].ky, kw = keys[i].kw, kh = keys[i].kh;
        col_t bg = lerpc(s.bg, alpha(pc, 0.92f), a);
        if (s.bw > 0) box_sdf(kx, ky, kw, kh, s.r, s.bw, bg, s.border); else rrect(kx, ky, kw, kh, s.r, bg);
        col_t tc = lerpc(s.text, ptc, a);
        char cnt[16]; snprintf(cnt, sizeof cnt, "%u", key_counts[i]);
        float ss = ts * 0.62f;
        if (i == 6) {
            rect(kx + kw * 0.3f, ky + kh * 0.5f - 1 * sc, kw * 0.4f, 2 * sc, tc);
            if (counters) text(kx + kw - text_w(cnt, ss) - 4 * sc, tcy(ky, kh, ss), cnt, ss, alpha(tc, 0.7f));
            continue;
        }
        const char *sub = 0; char b[16];
        if (i >= 4 && showcps) { snprintf(b, sizeof b, "%d CPS", cps(i - 4)); sub = b; }
        else if (counters) sub = cnt;
        if (sub) {
            float ls = i >= 4 ? ts * 0.9f : ts;
            sty_text(kx + (kw - text_w(keys[i].l, ls)) / 2, ky + kh * (i >= 4 ? 0.14f : 0.2f), keys[i].l, &s, ls, tc);
            text(kx + (kw - text_w(sub, ss)) / 2, ky + kh * 0.6f, sub, ss, alpha(tc, 0.72f));
        } else sty_text(kx + (kw - text_w(keys[i].l, ts)) / 2, tcy(ky, kh, ts), keys[i].l, &s, ts, tc);
    }
}
static void hud_stats(void) {
    char lines[3][112]; int n = 0, which[3];
    if (SB(M_STATS, 0)) { which[n] = 0; if (cpu_pct >= 0) snprintf(lines[n++], 112, "CPU %d%%", (int)(cpu_pct + 0.5f)); else snprintf(lines[n++], 112, "CPU --"); }
    if (SB(M_STATS, 1)) { which[n] = 1; if (gpu_pct >= 0) snprintf(lines[n++], 112, "GPU %d%%", (int)(gpu_pct + 0.5f)); else snprintf(lines[n++], 112, "GPU n/a"); }
    if (SB(M_STATS, 2)) { which[n] = 2; if (ram_mb >= 1024) snprintf(lines[n++], 112, "RAM %.2f GB", ram_mb / 1024); else if (ram_mb >= 0) snprintf(lines[n++], 112, "RAM %.0f MB", ram_mb); else snprintf(lines[n++], 112, "RAM --"); }
    if (!n) return;
    int row = SI(M_STATS, 3) == 1, graphs = SB(M_STATS, 4);
    if (!row && !graphs) { hud_lines(M_STATS, lines, n, 0); return; }
    Sty s = get_sty(M_STATS);
    float gap = s.ts * 0.9f, w = 0, h, bar = s.bar ? 3 * s.s : 0, gw = graphs ? 34 * s.s : 0;
    if (row) { for (int i = 0; i < n; i++) w += text_w(lines[i], s.ts) + (i ? gap : 0) + (graphs && which[i] < 2 ? gw + 6 * s.s : 0); h = s.ts + s.pad * 1.5f; }
    else { for (int i = 0; i < n; i++) w = maxf(w, text_w(lines[i], s.ts)); w += gw + 8 * s.s; h = s.lh * n + s.pad * 1.2f; }
    w = maxf(w + s.pad * 2 + bar, s.minw);
    float x, y; hud_place(M_STATS, w, h, &x, &y);
    hud_box(x, y, w, h, &s);
    if (s.bar) rect(x + s.bw, y + h * 0.2f, 2 * s.s, h * 0.6f, s.acc);
    float tx = x + s.pad + bar;
    for (int i = 0; i < n; i++) {
        const float *hist = which[i] == 0 ? cpu_hist : gpu_hist;
        if (row) {
            tx = sty_text(tx, tcy(y, h, s.ts), lines[i], &s, s.ts, s.text);
            if (graphs && which[i] < 2) { sparkline(tx + 6 * s.s, y + h * 0.22f, gw, h * 0.56f, hist, 40, stat_hpos, 100, s.acc); tx += gw + 6 * s.s; }
            tx += gap;
        } else {
            float ly = y + s.pad * 0.6f + s.lh * i;
            sty_text(tx, ly + (s.lh - s.ts) * 0.5f - s.ts * 0.12f, lines[i], &s, s.ts, s.text);
            if (graphs && which[i] < 2) sparkline(x + w - s.pad - gw, ly + s.lh * 0.2f, gw, s.lh * 0.6f, hist, 40, stat_hpos, 100, s.acc);
        }
    }
}
static void hud_graph(void) {
    Sty s = get_sty(M_GRAPH);
    float gw = SV(M_GRAPH, 0) * s.s, gh = SV(M_GRAPH, 1) * s.s, ts = s.ts * 0.75f;
    int N = (int)SV(M_GRAPH, 2), nums = SB(M_GRAPH, 3);
    float w = gw + s.pad * 2, h = gh + s.pad * 2 + (nums ? ts * 1.4f : 0), x, y;
    hud_place(M_GRAPH, w, h, &x, &y);
    hud_box(x, y, w, h, &s);
    float gx = x + s.pad, gy = y + s.pad + (nums ? ts * 1.4f : 0);
    float top = maxf(33.4f, ft_max * 1.15f);
    if (SB(M_GRAPH, 5)) rect(gx, gy + gh - gh * (16.7f / top), gw, 1, alpha(s.text, 0.25f));
    float bw = gw / N;
    for (int i = 0; i < N; i++) {
        float v = ft_hist[(ft_pos - N + i + 480) % 240];
        float bh = clampf(v / top, 0, 1) * gh;
        col_t c = v > 33.4f ? bad_col() : v > 20 ? warn_col() : s.acc;
        if (SB(M_GRAPH, 4)) rect(gx + i * bw, gy + gh - bh, bw + 0.5f, bh, alpha(c, 0.85f));
        else rect(gx + i * bw, gy + gh - bh, bw + 0.5f, maxf(1.5f, s.s * 1.5f), c);
    }
    if (nums) {
        char b[64]; snprintf(b, sizeof b, "%.1f ms   min %.1f   max %.1f", ft_avg, ft_min, ft_max);
        sty_text(gx, y + s.pad * 0.8f, b, &s, ts, s.text);
    }
}
static void hud_battery(void) {
    Sty s = get_sty(M_BATTERY);
    char b[32];
    if (bat_pct < 0) snprintf(b, sizeof b, "No battery");
    else snprintf(b, sizeof b, "%d%%%s", (int)(bat_pct + 0.5f), SB(M_BATTERY, 0) && bat_chg ? " +" : "");
    int icon = SB(M_BATTERY, 1) && bat_pct >= 0;
    float bar = s.bar ? 3 * s.s : 0, iw = icon ? s.ts * 1.6f : 0, tw = text_w(b, s.ts), w = maxf(tw + s.pad * 2 + iw + bar, s.minw), h = s.ts + s.pad * 1.5f, x, y;
    hud_place(M_BATTERY, w, h, &x, &y);
    hud_box(x, y, w, h, &s);
    if (s.bar) rect(x + s.bw, y + h * 0.25f, 2 * s.s, h * 0.5f, s.acc);
    float tx = align_x(x, w, tw + iw, &s, bar);
    if (icon) {
        float bw = s.ts * 1.15f, bh = s.ts * 0.62f, by = y + (h - bh) / 2, t = maxf(1, s.s);
        outline(tx, by, bw, bh, t, s.text);
        rect(tx + bw, by + bh * 0.3f, maxf(1.5f, 2 * s.s), bh * 0.4f, s.text);
        col_t fc = bat_pct < SV(M_BATTERY, 2) ? bad_col() : bat_chg ? good_col() : s.acc;
        rect(tx + 2 * t, by + 2 * t, (bw - 4 * t) * clampf(bat_pct / 100.f, 0, 1), bh - 4 * t, fc);
        tx += iw;
    }
    sty_text(tx, tcy(y, h, s.ts), b, &s, s.ts, s.text);
}
static void hud_info(void) {
    char l[10][112]; int n = 0;
    long sess = (long)(t_now - t_start);
    time_t tt = time(0); struct tm tm; localtime_r(&tt, &tm);
    snprintf(l[n++], 112, "Ember Client v" EMBER_VERSION "  -  profile: %s", prof_names[active_prof]);
    snprintf(l[n++], 112, "%d fps  (frame %.1f ms, min %.1f, max %.1f)", (int)(fps_val + 0.5f), ft_avg, ft_min, ft_max);
    snprintf(l[n++], 112, "Display: %dx%d", (int)SW, (int)SH);
    if (SB(M_INFO, 0)) { snprintf(l[n++], 112, "Renderer: %.80s", gl_renderer); snprintf(l[n++], 112, "GL: %.60s", gl_version); }
    if (SB(M_INFO, 1)) snprintf(l[n++], 112, "CPU %d%%   GPU %d%%   RAM %.0f MB", (int)maxf(0, cpu_pct), (int)maxf(0, gpu_pct), maxf(0, ram_mb));
    if (SB(M_INFO, 2) && bat_pct >= 0) snprintf(l[n++], 112, "Battery %d%%%s", (int)bat_pct, bat_chg ? " (charging)" : "");
    if (SB(M_INFO, 3)) snprintf(l[n++], 112, "CPS %d | %d    Mouse %s", cps(0), cps(1), locked() ? "captured" : "free");
    if (SB(M_INFO, 4)) snprintf(l[n++], 112, "Session %ld:%02ld:%02ld    Time %02d:%02d:%02d", sess / 3600, (sess / 60) % 60, sess % 60, tm.tm_hour, tm.tm_min, tm.tm_sec);
    if (SB(M_INFO, 5)) snprintf(l[n++], 112, "Ember overlay %.2f ms/frame", overlay_avg);
    hud_lines(M_INFO, l, n, 1);
}
static void hud_clock(void) {
    time_t t = time(0); struct tm tm; localtime_r(&t, &tm);
    int h = tm.tm_hour; char tb[32], db[32] = "", zb[24] = "", b[96];
    static const char *const wd[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    if (SB(M_CLOCK, 0)) { if (SB(M_CLOCK, 1)) snprintf(tb, sizeof tb, "%02d:%02d:%02d", h, tm.tm_min, tm.tm_sec); else snprintf(tb, sizeof tb, "%02d:%02d", h, tm.tm_min); }
    else {
        int h12 = h % 12 ? h % 12 : 12;
        if (SB(M_CLOCK, 1)) snprintf(tb, sizeof tb, "%d:%02d:%02d %s", h12, tm.tm_min, tm.tm_sec, h < 12 ? "AM" : "PM");
        else snprintf(tb, sizeof tb, "%d:%02d %s", h12, tm.tm_min, h < 12 ? "AM" : "PM");
    }
    switch (SI(M_CLOCK, 2)) {
    case 1: snprintf(db, sizeof db, "%02d/%02d  ", tm.tm_mday, tm.tm_mon + 1); break;
    case 2: snprintf(db, sizeof db, "%02d/%02d  ", tm.tm_mon + 1, tm.tm_mday); break;
    case 3: snprintf(db, sizeof db, "%04d-%02d-%02d  ", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday); break;
    case 4: snprintf(db, sizeof db, "%s  ", wd[tm.tm_wday % 7]); break;
    case 5: snprintf(db, sizeof db, "%s %02d/%02d  ", wd[tm.tm_wday % 7], tm.tm_mday, tm.tm_mon + 1); break;
    }
    if (SB(M_CLOCK, 3)) {
#ifdef _WIN32
        const char *zn = plat_tz_name(); long gmtoff = plat_tz_offset_seconds();
#else
        const char *zn = tm.tm_zone; long gmtoff = tm.tm_gmtoff;
#endif
        if (zn && zn[0] && zn[0] != '+' && zn[0] != '-' && s_len(zn) <= 6) snprintf(zb, sizeof zb, " %.8s", zn);
        else { long o = gmtoff / 60; snprintf(zb, sizeof zb, " UTC%c%ld%s", o < 0 ? '-' : '+', (o < 0 ? -o : o) / 60, (o % 60) ? ":30" : ""); }
    }
    snprintf(b, sizeof b, "%s%s%s", db, tb, zb);
    hud_label(M_CLOCK, b);
}
static void hud_session(void) {
    long s = (long)(t_now - t_start); char b[80], tb[32];
    if (SB(M_SESSION, 1)) { if (SB(M_SESSION, 2) && s < 3600) snprintf(tb, sizeof tb, "%ld:%02ld", s / 60, s % 60); else snprintf(tb, sizeof tb, "%ld:%02ld:%02ld", s / 3600, (s / 60) % 60, s % 60); }
    else { if (SB(M_SESSION, 2) && s < 3600) snprintf(tb, sizeof tb, "%ldm", s / 60); else snprintf(tb, sizeof tb, "%ld:%02ld", s / 3600, (s / 60) % 60); }
    snprintf(b, sizeof b, "%s%s%s", mods[M_SESSION].s[0].str, mods[M_SESSION].s[0].str[0] ? " " : "", tb);
    hud_label(M_SESSION, b);
}
static void draw_crosshair(void) {
    if (SB(M_CROSS, 10) && !locked()) return;
    float k = clampf(SH / 900.f, 0.8f, 2);
    float cx = roundf_(SW / 2), cy = roundf_(SH / 2), sz = SV(M_CROSS, 1) * k, th = SV(M_CROSS, 2), gap = SV(M_CROSS, 3);
    if (SB(M_CROSS, 9)) gap += click_kick * 4 * k;
    int st = SI(M_CROSS, 0);
    float sa = g_alpha; g_alpha *= SV(M_CROSS, 5);
    col_t c = SB(M_CROSS, 6) ? hsv(chroma_t * 0.15f, 0.7f, 1, 1) : SC(M_CROSS, 4), oc = SC(M_CROSS, 8);
    int ol = SB(M_CROSS, 7);
    if (st == 2) {
        float r = sz * 0.8f + gap;
        if (ol) ring(cx, cy, r, th + 2, oc);
        ring(cx, cy, r, th, c);
        g_alpha = sa; return;
    }
    for (int pass = ol ? 0 : 1; pass < 2; pass++) {
        col_t cc = pass ? c : oc; float o = pass ? 0 : 1, t2 = th / 2;
        if (st == 0 || st == 3 || st == 4) {
            if (st != 4) rect(cx - t2 - o, cy - gap - sz - o, th + 2 * o, sz + 2 * o, cc);
            rect(cx - t2 - o, cy + gap - o, th + 2 * o, sz + 2 * o, cc);
            rect(cx - gap - sz - o, cy - t2 - o, sz + 2 * o, th + 2 * o, cc);
            rect(cx + gap - o, cy - t2 - o, sz + 2 * o, th + 2 * o, cc);
        }
        if (st == 1 || st == 3) circle(cx, cy, th + o, cc);
        if (st == 5) { float hs = sz * 0.7f + gap; outline(cx - hs - o, cy - hs - o, hs * 2 + 2 * o, hs * 2 + 2 * o, th + 2 * o, cc); }
    }
    g_alpha = sa;
}
/* HUD modules sorted by layer (z), lowest first */
static int hud_order[M_COUNT], nhud_order;
static void sort_layers(void) {
    nhud_order = 0;
    for (int m = M_FIRSTMOD; m < M_COUNT; m++) if (mods[m].hud) hud_order[nhud_order++] = m;
    for (int i = 1; i < nhud_order; i++)
        for (int j = i; j > 0 && mods[hud_order[j]].z < mods[hud_order[j - 1]].z; j--) { int t = hud_order[j]; hud_order[j] = hud_order[j - 1]; hud_order[j - 1] = t; }
    for (int i = 0; i < nhud_order; i++) mods[hud_order[i]].z = i;   /* keep z compact */
}
static void extra_draw_hud(int m);
static void draw_hud_module(int m) {
    switch (m) {
    case M_WATERMARK: hud_watermark(); break;
    case M_MODLIST: hud_modlist(); break;
    case M_FPS: hud_fps(); break;
    case M_CPS: hud_cps(); break;
    case M_KEYS: hud_keystrokes(); break;
    case M_CLOCK: hud_clock(); break;
    case M_SESSION: hud_session(); break;
    case M_STATS: hud_stats(); break;
    case M_GRAPH: hud_graph(); break;
    case M_BATTERY: hud_battery(); break;
    case M_TEXT: case M_TEXT2: case M_TEXT3: case M_TEXT4: hud_label(m, mods[m].s[0].str[0] ? mods[m].s[0].str : " "); break;
    case M_INFO: hud_info(); break;
    default: extra_draw_hud(m); break;
    }
}
static void draw_hud(float fade) {
    sort_layers();
    int anim = SB(M_ANIM, AN_HUD) && !reduced_motion();
    for (int i = 0; i < nhud_order; i++) {
        int m = hud_order[i];
        Module *md = &mods[m];
        md->t_vis = anim ? approach(md->t_vis, md->on, dt, 10) : md->on;
        if (md->t_vis < 0.01f) continue;
        float sa = g_alpha; g_alpha *= STY(m, SS_OPACITY).v * md->t_vis * fade;
        g_shadow = 1;
        draw_hud_module(m);
        g_alpha = sa;
    }
    tst = &ts_gui;
    g_shadow = 1;
}

/* The HUD is kept on the GPU and rebuilt at most 30 times a second, or right away when a key or mouse button
 * changes. Frames in between only redraw the stored buffer: no text layout, no formatting, no upload. */
#define HUD_INTERVAL 0.030
static double hud_built_t; static float hud_dt; static double hud_uncached_until;
static void hud_replay(void) {
    if (!nrec) return;
    glBindVertexArray(hud_vao);
    int clip = 0, box = 0;
    for (int i = 0; i < nrec; i++) {
        const RecCmd *r = &rec[i];
        if (r->tex != cur_tex) { glBindTexture(GL_TEXTURE_2D, r->tex); cur_tex = r->tex; }
        if (r->clip) { scissor(r->sc[0], r->sc[1], r->sc[2], r->sc[3]); clip = 1; }
        else if (clip) { glDisable(GL_SCISSOR_TEST); clip = 0; }
        if (r->box_on != box) { box = r->box_on; glUniform4f(u_post, 1, 1, 1, box ? 2 : 0); }
        if (box) { glUniform4f(u_box, r->box[0], r->box[1], r->box[2], r->box[3]); glUniform4f(u_bc, r->bc[0], r->bc[1], r->bc[2], r->bc[3]); }
        glDrawArrays(GL_TRIANGLES, r->first, r->count);
    }
    if (clip) glDisable(GL_SCISSOR_TEST);
    if (box) glUniform4f(u_post, 1, 1, 1, 0);
    glBindVertexArray(vao);
}
static void draw_hud_cached(void) {
    static float cw, ch;
    hud_dt += dt;
    if (!vao || t_now < hud_uncached_until) { hud_dt = 0; hud_dirty = 1; draw_hud(1); return; }
    flush();
    if (hud_dirty || cw != SW || ch != SH || t_now - hud_built_t >= HUD_INTERVAL) {
        float frame_dt = dt; dt = minf(hud_dt, 0.1f); hud_dt = 0;   /* animations advance by the time since the last build */
        hud_dirty = 0; cw = SW; ch = SH; hud_built_t = t_now;
        rec_cur = (RecCmd){0}; nrec = rec_first = rec_full = 0; rec_on = 1;
        draw_hud(1);
        flush(); rec_on = 0;
        int n = nv; nv = 0; clip_on = 0;
        if (rec_full) {   /* unusually large HUD: draw it directly for a while */
            nrec = 0; hud_dirty = 1; hud_uncached_until = t_now + 5;
            dt = 0; need_tex(tex_atlas); draw_hud(1); dt = frame_dt;
            return;
        }
        dt = frame_dt;
        if (n) {
            glBindBuffer(GL_ARRAY_BUFFER, hud_vbo);
            glBufferData(GL_ARRAY_BUFFER, n * (GLsizeiptr)sizeof(Vtx), vb, GL_STREAM_DRAW);
            glBindBuffer(GL_ARRAY_BUFFER, vbo);
        }
    }
    hud_replay();
}

/* ================================================================ Windows: modules and the start screen
 * Included by main.c. Some modules change Linux drivers or files that must exist before the game starts; on Windows
 * Ember is loaded into the running game, so those are not offered. */
static void win_defaults(void) {
    mods[M_UNCAP].desc = "Removes the VSync wait, so the game can go above your screen's refresh rate";
    mods[M_UNCAP].s[0].name = "Works right away. Minecraft's own FPS limit still applies";
}
static void win_modules(void) {
    static const short never[] = {M_GLTHREAD, M_NOERR, M_GBOOST, M_CLEARWATER, M_HURTCOL, M_TEMP};
    for (unsigned i = 0; i < sizeof never / sizeof *never; i++) {
        int m = never[i];
        mods[m].extra = 1; mods[m].on = 0;               /* extra + off = not listed */
        if (page == m) { page = -1; popup = POP_NONE; }
    }
}

/* the Ember mark and a hint, for a few seconds after Ember starts drawing in the game */
static double intro_t0;
static int win_intro_on(void) {
    if (!intro_t0) intro_t0 = t_now;
    return t_now - intro_t0 < 4.0;
}
static void win_intro(void) {
    if (!win_intro_on() || gui_open || edit_mode) return;
    float t = (float)(t_now - intro_t0), in = reduced_motion() ? 1 : ease(t / 0.5f), out = 1 - ease((t - 3.4f) / 0.6f);
    float s = clampf(SH / 900.f, 0.7f, 2), w = 330 * s, h = 74 * s, x = (SW - w) / 2, y = 34 * s - (1 - in) * 50 * s;
    float ga = g_alpha; g_alpha = minf(in, out);
    shadow(x, y, w, h, 16 * s, 18 * s, 0x80000000);
    box_sdf(x, y, w, h, 16 * s, 1 * s, alpha(C_BG, 0.96f), C_LINE);
    float cx = x + 40 * s, cy = y + h / 2, p = 0.5f + 0.5f * fsin(t * 4);
    shadow(cx - 8 * s, cy - 8 * s, 16 * s, 16 * s, 8 * s, (14 + 4 * p) * s, alpha(ACC, 0.5f));
    circle(cx, cy, 17 * s, ACC); circle(cx, cy - s, 10.5f * s, lerpc(ACC, ACC2, 0.6f)); circle(cx, cy + 2 * s, 6 * s, lerpc(ACC2, 0xFFFFF4EC, 0.65f));
    char b[80]; snprintf(b, sizeof b, "Press %s to open the menu", key_name(a_guikey));
    text_ns(x + 74 * s, y + 17 * s, "Ember Client " EMBER_VERSION, 18 * s, C_TEXT);
    text_ns(x + 74 * s, y + 43 * s, b, 13 * s, C_SUB);
    rrect(x + 18 * s, y + h - 4 * s, (w - 36 * s) * clampf(t / 3.4f, 0, 1), 2 * s, s, ACC);
    g_alpha = ga;
}

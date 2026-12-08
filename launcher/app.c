/* ================================================================ Ember Launcher: settings, theme, pages, main loop */
#define LAUNCHER_VERSION "1.0"

/* ---- settings */
static const char *const theme_names_l[] = {"Ember Default", "AMOLED Black", "Midnight Blue", "Crimson", "Purple Neon", "Emerald",
                                            "Arctic", "Sunset", "Cyberpunk", "Monochrome", "Retro", "Sync with Ember"};
#define NTHEME 12
#define TH_SYNC 11
static const col_t theme_base[11][7] = {   /* bg, sidebar, card, accent, accent 2, text, secondary text (same as the client's presets) */
    {0xFF111318, 0xFF0B0D11, 0xFF181B22, 0xFFFF6A2B, 0xFFFFB347, 0xFFF0F2F5, 0xFF8B909B},
    {0xFF000000, 0xFF000000, 0xFF0D0D0F, 0xFFFF6A2B, 0xFFFFB347, 0xFFEDEDED, 0xFF8A8A8F},
    {0xFF0E1424, 0xFF0A0F1C, 0xFF151D33, 0xFF4D8DFF, 0xFF7FD1FF, 0xFFE6ECFA, 0xFF8C97B5},
    {0xFF140E10, 0xFF0E0A0B, 0xFF1E1416, 0xFFE8304A, 0xFFFF7A6B, 0xFFF1E6E8, 0xFFA08C90},
    {0xFF120E1C, 0xFF0C0914, 0xFF1B1529, 0xFFB44DFF, 0xFFFF4DD8, 0xFFEEE6FA, 0xFF9A8CB5},
    {0xFF0D1512, 0xFF090F0D, 0xFF13201B, 0xFF1FCF7F, 0xFF9BF2C5, 0xFFE6F2EC, 0xFF89A398},
    {0xFFEEF2F7, 0xFFE1E7EF, 0xFFFFFFFF, 0xFF2F80ED, 0xFF56CCF2, 0xFF1B2430, 0xFF5B6B7F},
    {0xFF1A1018, 0xFF130B12, 0xFF241621, 0xFFFF7849, 0xFFFF4D8D, 0xFFF7E8EE, 0xFFA88C9A},
    {0xFF0C0B10, 0xFF070609, 0xFF16141D, 0xFFFCEE0A, 0xFF00F0FF, 0xFFF2F2F2, 0xFF8E8A9E},
    {0xFF121212, 0xFF0B0B0B, 0xFF1C1C1C, 0xFFFFFFFF, 0xFFA0A0A0, 0xFFEDEDED, 0xFF8A8A8A},
    {0xFF1D1A14, 0xFF15130E, 0xFF28241B, 0xFFE9B44C, 0xFF9BC53D, 0xFFF0E6D2, 0xFFA89F8A},
};
static const char *const bg_names[] = {"Embers", "Aurora", "Waves", "Synthwave", "Nebula", "Solid"};
static const char *const anim_names[] = {"Smooth", "Fast", "Bouncy", "Snappy", "Minimal", "None"};
static const char *const trans_names[] = {"Slide", "Fade", "Scale", "Rise", "None"};
static const char *const launch_names[] = {"Hide launcher", "Keep open", "Close launcher"};
static const char *const size_names[] = {"Launcher default", "1280 x 720", "1600 x 900", "1920 x 1080", "2560 x 1440"};
static const int size_wh[][2] = {{0, 0}, {1280, 720}, {1600, 900}, {1920, 1080}, {2560, 1440}};
static const char *const fps_names[] = {"30 FPS", "60 FPS", "Uncapped"};
static const col_t accent_swatches[] = {0xFFFF6A2B, 0xFFE8304A, 0xFFFF4D8D, 0xFFB44DFF, 0xFF4D8DFF, 0xFF00C2FF, 0xFF1FCF7F, 0xFFA3E635, 0xFFFCEE0A, 0xFFFFFFFF};
#define NSWATCH 10

typedef struct {
    int theme, sync_profile, accent_mode; col_t accent; float hue;
    int bg_style; float bg_intensity, particles, glow; int parallax, bg_motion;
    int anim_style; float anim_speed; int transition, hover_fx, press_fx, splash;
    float roundness, ui_scale; int compact; char name[40]; int show_news, show_time;
    char version[64]; int eprofile, win_size, on_launch, fps_cap, check_updates;
    char ember_ver[32];
} Settings;
static Settings cfg;
static void settings_default(Settings *s) {
    memset(s, 0, sizeof *s);
    s->theme = TH_SYNC; s->sync_profile = -1; s->accent = 0xFFFF6A2B; s->hue = 0.06f;
    s->bg_style = 0; s->bg_intensity = 1; s->particles = 70; s->glow = 0.7f; s->parallax = 1; s->bg_motion = 1;
    s->anim_style = AN_SMOOTH; s->anim_speed = 1; s->transition = 0; s->hover_fx = 1; s->press_fx = 1; s->splash = 1;
    s->roundness = 12; s->ui_scale = 1; s->show_news = 1; s->show_time = 1;
    s->eprofile = -1; s->fps_cap = 1; s->check_updates = 1;
}
static char cfg_path[600];
static void settings_save(void) {
#ifndef _WIN32
    char dir[600]; snprintf(dir, sizeof dir, "%s/.config/ember-launcher", home); mkdirs(dir);
#endif
    char tmp[620]; snprintf(tmp, sizeof tmp, "%s.tmp", cfg_path);
    FILE *f = fopen(tmp, "w"); if (!f) return;
    Settings *s = &cfg;
    fprintf(f, "theme=%d\nsync_profile=%d\naccent_mode=%d\naccent=#%08X\nhue=%.4f\nbg_style=%d\nbg_intensity=%.3f\nparticles=%.0f\nglow=%.3f\n"
               "parallax=%d\nbg_motion=%d\nanim_style=%d\nanim_speed=%.3f\ntransition=%d\nhover_fx=%d\npress_fx=%d\nsplash=%d\nroundness=%.1f\n"
               "ui_scale=%.3f\ncompact=%d\nname=%s\nshow_news=%d\nshow_time=%d\nversion=%s\neprofile=%d\nwin_size=%d\non_launch=%d\nfps_cap=%d\n"
               "check_updates=%d\nember_ver=%s\n",
            s->theme, s->sync_profile, s->accent_mode, s->accent, s->hue, s->bg_style, s->bg_intensity, s->particles, s->glow, s->parallax,
            s->bg_motion, s->anim_style, s->anim_speed, s->transition, s->hover_fx, s->press_fx, s->splash, s->roundness, s->ui_scale,
            s->compact, s->name, s->show_news, s->show_time, s->version, s->eprofile, s->win_size, s->on_launch, s->fps_cap, s->check_updates, s->ember_ver);
    fclose(f); rename(tmp, cfg_path);
}
static void settings_load(void) {
#ifdef _WIN32
    snprintf(cfg_path, sizeof cfg_path, "%s/launcher.cfg", plat_data_dir());
#else
    snprintf(cfg_path, sizeof cfg_path, "%s/.config/ember-launcher/launcher.cfg", home);
#endif
    settings_default(&cfg);
    FILE *f = fopen(cfg_path, "r"); if (!f) return;
    char b[256]; Settings *s = &cfg;
    while (fgets(b, sizeof b, f)) {
        b[strcspn(b, "\r\n")] = 0; char *v = strchr(b, '='); if (!v) continue; *v++ = 0;
#define I(k) else if (!strcmp(b, #k)) s->k = atoi(v);
#define F(k) else if (!strcmp(b, #k)) s->k = (float)atof(v);
#define STR(k) else if (!strcmp(b, #k)) snprintf(s->k, sizeof s->k, "%s", v);
        if (0) {}
        I(theme) I(sync_profile) I(accent_mode) F(hue) I(bg_style) F(bg_intensity) F(particles) F(glow) I(parallax) I(bg_motion)
        I(anim_style) F(anim_speed) I(transition) I(hover_fx) I(press_fx) I(splash) F(roundness) F(ui_scale) I(compact) STR(name)
        I(show_news) I(show_time) STR(version) I(eprofile) I(win_size) I(on_launch) I(fps_cap) I(check_updates) STR(ember_ver)
        else if (!strcmp(b, "accent")) s->accent = parse_hex(v);
    }
    fclose(f);
    s->theme = s->theme < 0 || s->theme >= NTHEME ? 0 : s->theme; s->bg_style %= 6; s->anim_style %= 6; s->transition %= 5;
    s->ui_scale = clampf(s->ui_scale, 0.75f, 1.6f); s->win_size %= 5; s->on_launch %= 3; s->fps_cap %= 3;
}
static double save_at;   /* settings are saved shortly after the last change */
static void touch(void) { save_at = now_s() + 0.6; }

/* ---- theme: target colors, eased so theme changes animate */
static Theme target;
static double sync_read_t; static col_t sync_cols[7]; static int sync_ok;
static int sync_profile_index(void) { return cfg.sync_profile >= 0 ? cfg.sync_profile : cfg.eprofile >= 0 ? cfg.eprofile : eprof_active; }
static void read_sync_theme(void) {
    static const char *keys[7] = {"Main background", "Sidebar background", "Card background", "Primary accent", "Secondary accent", "Text primary", "Text secondary"};
    int p = sync_profile_index(), ok = 1;
    for (int i = 0; i < 7; i++) ok &= ember_theme_color(p, keys[i], &sync_cols[i]);
    sync_ok = ok;
}
static void theme_target(void) {
    const col_t *b = theme_base[0];
    if (cfg.theme == TH_SYNC) { if (now_s() - sync_read_t > 2) { read_sync_theme(); sync_read_t = now_s(); } if (sync_ok) b = sync_cols; }
    else b = theme_base[cfg.theme];
    Theme *t = &target;
    t->bg = b[0]; t->side = b[1]; t->card = b[2]; t->acc = b[3]; t->acc2 = b[4]; t->text = b[5]; t->sub = b[6];
    if (cfg.accent_mode) { t->acc = cfg.accent; float h, s, v, a; to_hsv(cfg.accent, &h, &s, &v, &a); t->acc2 = hsv(h + 0.07f, s * 0.75f, minf(1, v * 1.1f + 0.1f), 1); }
    t->card_h = lerpc(t->card, t->text, 0.05f); t->btn = lerpc(t->card, t->text, 0.04f); t->btn_h = lerpc(t->card, t->text, 0.10f);
    t->dim = lerpc(t->sub, t->bg, 0.35f); t->border = lerpc(t->card, t->text, 0.09f); t->sep = lerpc(t->card, t->text, 0.06f);
    t->field = lerpc(t->bg, t->card, 0.5f);
}
static void theme_ease(int instant) {
    theme_target();
    col_t *a = (col_t *)&T, *b = (col_t *)&target; int n = sizeof(Theme) / sizeof(col_t);
    float k = instant || cfg.anim_style == AN_NONE ? 1 : clampf(dt * 7 * cfg.anim_speed, 0, 1);
    for (int i = 0; i < n; i++) a[i] = lerpc(a[i], b[i], k);
}

/* ---- particles (Embers background) */
typedef struct { float x, y, vx, vy, r, life, max, depth, ph; } Spark;
static Spark sparks[260]; static int nsparks;
static unsigned rng_s = 12345;
static float rnd(void) { rng_s = rng_s * 1664525u + 1013904223u; return (rng_s >> 8) / 16777216.f; }
static void sparks_update(void) {
    int want = (int)cfg.particles; if (cfg.bg_style == 5) want = (int)(cfg.particles * 0.4f);
    float spd = cfg.bg_motion ? 1 : 0;
    for (int i = 0; i < nsparks; i++) {
        Spark *p = &sparks[i]; p->life += dt * spd;
        p->x += (p->vx + fsin(now_t * 0.9f + p->ph) * 6) * dt * spd; p->y += p->vy * dt * spd;
        if (p->life > p->max || p->y < -20) { sparks[i] = sparks[--nsparks]; i--; }
    }
    while (nsparks < want && nsparks < 260) {
        Spark *p = &sparks[nsparks++];
        p->x = rnd() * LW; p->y = LH + 10 - rnd() * (nsparks < want / 2 && now_t < 1 ? LH : 40); p->vx = (rnd() - 0.5f) * 10; p->vy = -(14 + rnd() * 40);
        p->r = 0.8f + rnd() * 2.2f; p->life = 0; p->max = 5 + rnd() * 9; p->depth = 0.3f + rnd() * 0.7f; p->ph = rnd() * 6.28f;
    }
}
static void sparks_draw(float px, float py) {
    for (int i = 0; i < nsparks; i++) {
        Spark *p = &sparks[i];
        float a = minf(1, p->life * 1.5f) * minf(1, (p->max - p->life) / 1.5f) * (0.35f + 0.65f * p->depth);
        a *= 0.65f + 0.35f * fsin(now_t * 7 + p->ph);
        if (a <= 0.01f) continue;
        float x = p->x + px * p->depth, y = p->y + py * p->depth;
        col_t c = lerpc(T.acc, T.acc2, fsin(p->ph) * 0.5f + 0.5f);
        glow(x, y, p->r * 7, alpha(c, a * 0.35f * cfg.glow));
        circle(x, y, p->r * p->depth + 0.4f, alpha(lerpc(c, 0xFFFFFFFF, 0.4f), a));
    }
}

/* ---- pages */
#ifdef _WIN32
#define PAGE2 "Minecraft"
#else
#define PAGE2 "Versions"
#endif
enum { P_HOME, P_VERSIONS, P_EMBER, P_CUSTOM, P_SETTINGS, P_ABOUT, NPAGE };
static const char *const page_names[NPAGE] = {"Play", PAGE2, "Ember", "Customize", "Settings", "About"};
static const int page_icons[NPAGE] = {IC_HOME, IC_CUBE, IC_FLAME, IC_BRUSH, IC_GEAR, IC_INFO};
static int page = P_HOME, prev_page = -1; static float trans = 1;
static int confirm_uninstall; static int vsel; static int running = 1;
static int win_mapped = 1;

/* dropdowns write their choice later in the frame (the popup is drawn last), so keep the box between frames */
static int dd_sync(int *box, int *last, int current) {
    if (*box != *last) { *last = *box; return 1; }
    *box = *last = current; return 0;
}
static void goto_page(int p) { if (p != page) { prev_page = page; page = p; trans = 0; pop.open = 0; } }
static int sel_version(void) {
    for (int i = 0; i < nversions; i++) if (!strcmp(versions[i].name, cfg.version)) return i;
    return nversions ? 0 : -1;
}
static const char *greeting(void) {
    time_t t = time(0); struct tm tm; localtime_r(&t, &tm);
    return tm.tm_hour < 5 ? "Good night" : tm.tm_hour < 12 ? "Good morning" : tm.tm_hour < 18 ? "Good afternoon" : "Good evening";
}
static int update_available(void) {
    if (net_state != NET_OK || !ember_installed) return 0;
    const char *inst = cfg.ember_ver[0] ? cfg.ember_ver : EMBER_VERSION;
    return ver_cmp(rel_tag + (rel_tag[0] == 'v'), inst) > 0;
}
static void page_header(float x, float y, const char *title, const char *sub) {
    tx(x, y, title, 30, W_BOLD, T.text);
    if (sub) tx(x, y + 42, sub, 14.5f, W_MED, T.sub);
}
static void section(float x, float y, float w, const char *name) {
    tx(x, y, name, 12, W_BOLD, alpha(T.acc, 0.95f));
    rect(x + tw_(name, 12, W_BOLD) + 12, y + 8, w - tw_(name, 12, W_BOLD) - 12, 1, T.sep);
}
/* setting row: label and description on the left, control area on the right (returns the control's x) */
static float row(float x, float y, float w, float h, const char *label, const char *desc, int n) {
    float t = anim_id("row", n, in_rect(x, y, w, h) ? 1 : 0);
    rrect(x, y, w, h, ui_round, lerpc(alpha(T.card, 0.85f), alpha(T.card_h, 0.95f), t));
    tx(x + 18, y + (desc ? h / 2 - 20 : h / 2 - 9), label, 15, W_SEMI, T.text);
    if (desc) tx(x + 18, y + h / 2 + 2, desc, 12.5f, W_MED, T.sub);
    return x + w - 18;
}

#ifdef _WIN32
#include "pages_win.c"
#else
#define NO_GAME_LABEL "LAUNCHER NOT FOUND"
#define UNINSTALL_DO start_job(1)
#define UNINSTALL_TEXT "This removes the client and puts back every game and launcher setting Ember changed. Your Ember profiles stay unless you delete the ember folder."
#define NO_GAME_HINT "Install the Minecraft Bedrock Launcher first"
#define GAME_KIND (inst_kind == INST_FLATPAK ? "Flatpak launcher, your own copy" : "Native launcher, your own copy")
#define HOME_LINE "Minecraft Bedrock on Linux  \xB7  63 modules  \xB7  click GUI"
#endif

/* ---- Play */
static void play_button(float x, float y, float w, float h) {
    int vi = sel_version(), can = vi >= 0 && game_state == G_IDLE && inst_kind != INST_NONE;
#ifdef _WIN32
    int install = inst_kind == INST_NONE && game_state == G_IDLE; can |= install;
#endif
    uint32_t u = hid("play", 0);
    int hv = hover(x, y, w, h) && can;
    float th = anim_to(u, hv ? 1 : 0), tp = anim_to(u + 1, hv && mdown ? 1 : 0), ts = anim_to(u + 2, game_state != G_IDLE ? 1 : 0);
    float k = 1 + (0.025f * th * cfg.hover_fx - 0.05f * tp * cfg.press_fx) * fx_k();
    float cx = x + w / 2, cy = y + h / 2, bw = w * k, bh = h * k, bx = cx - bw / 2, by = cy - bh / 2, r = minf(ui_round + 4, bh / 2);
    float pulse = 0.5f + 0.5f * fsin(now_t * 2.2f);
    if (can) shadow(bx, by + 8, bw, bh, r, 20 + 8 * th, alpha(T.acc, (0.28f + 0.12f * pulse * fx_k() + 0.2f * th) * cfg.glow));
    col_t c1 = can ? T.acc : T.btn_h, c2 = can ? T.acc2 : T.btn_h;
    if (game_state == G_RUNNING) { c1 = lerpc(c1, 0xFF1FBF6A, ts); c2 = lerpc(c2, 0xFF5BE39A, ts); }
    rrect(bx, by, bw, bh, r, c1);
    SHAPE(); grad_h(bx + r, by, bw - 2 * r, bh, alpha(c1, 0), alpha(c2, 0.75f));
    clip_push(bx + bw - r, by - 1, r + 1, bh + 2); rrect(bx + bw - 2 * r, by, 2 * r, bh, r, alpha(c2, 0.75f)); clip_pop();   /* only the rounded end */
    /* shimmer sweep */
    if (can && fx_k() > 0) {
        float sp = now_t * 0.45f; sp -= (float)(long)sp; float sx = bx - 80 + (bw + 160) * ease(sp * 1.6f);
        clip_push(bx + r * 0.6f, by, bw - r * 1.2f, bh);
        for (int i = 0; i < 6; i++) { float o = i * 6; tri(sx + o, by, sx + o + 22, by, sx + o - 18, by + bh, alpha(0xFFFFFFFF, 0.05f)); tri(sx + o + 22, by, sx + o + 4, by + bh, sx + o - 18, by + bh, alpha(0xFFFFFFFF, 0.05f)); }
        clip_pop();
    }
    rrect(bx, by, bw, bh, r, alpha(0xFFFFFFFF, 0.08f * th));
    const char *label = inst_kind == INST_NONE ? NO_GAME_LABEL : vi < 0 ? "NO VERSION" : game_state == G_STARTING ? "STARTING" : game_state == G_RUNNING ? "PLAYING" : "PLAY";
    float fs = 22 * k, lw = tw_(label, fs, W_BLACK), ic = 22 * k;
    if (game_state == G_STARTING) {
        float a0 = now_t * 6; arc(cx - lw / 2 - 6, cy, ic * 0.42f, 3, a0, a0 + 4.2f, 0xFFFFFFFF);
        tx(cx - lw / 2 + 14, cy - fs * 0.62f, label, fs, W_BLACK, 0xFFFFFFFF);
    } else if (game_state == G_RUNNING) {
        circle(cx - lw / 2 - 8, cy, 5 + 1.5f * pulse, 0xFFFFFFFF); tx(cx - lw / 2 + 8, cy - fs * 0.62f, label, fs, W_BLACK, 0xFFFFFFFF);
    } else {
        if (can) icon(inst_kind == INST_NONE ? IC_DOWN : IC_PLAY, cx - lw / 2 - 6, cy, ic, 0xFFFFFFFF);
        tx(cx - lw / 2 + (can ? 14 : 0), cy - fs * 0.62f, label, fs, W_BLACK, can ? 0xFFFFFFFF : T.sub);
    }
#ifdef _WIN32
    if (hv && mpress && install) { install_minecraft(); return; }
    if (hv && mpress && wgame.too_old) { toast("Update Minecraft in Microsoft Store first (1.21.120 or newer)", 0xFFFFB020, IC_INFO); open_store(); return; }
#endif
    if (hv && mpress && can) {
        int wh = cfg.win_size;
        if (launch_game(vi, cfg.eprofile, size_wh[wh][0], size_wh[wh][1])) {
            toast("Starting Minecraft with Ember", T.acc, IC_PLAY);
            if (cfg.on_launch == 2) { settings_save(); running = 0; }
        } else toast("Could not start Minecraft", 0xFFE5484D, IC_X);
    }
}
static void info_card(const char *id, float x, float y, float w, float h, int ic, const char *title, const char *line1, const char *line2, col_t dot, int go) {
    int hv = go >= 0 && hover(x, y, w, h);
    float t = anim_id(id, 0, hv ? 1 : 0);
    float lift = -3 * t * fx_k() * cfg.hover_fx;
    y += lift;
    shadow(x, y + 6, w, h, ui_round, 14, alpha(0xFF000000, 0.25f + 0.1f * t));
    box_sdf(x, y, w, h, ui_round, 1, alpha(lerpc(T.card, T.card_h, t), 0.92f), lerpc(T.border, alpha(T.acc, 0.6f), t));
    rrect(x + 16, y + 16, 38, 38, minf(ui_round, 12), alpha(T.acc, 0.14f));
    icon(ic, x + 35, y + 35, 18, T.acc);
    tx(x + 66, y + 17, title, 12, W_BOLD, T.sub);
    char b[120]; snprintf(b, sizeof b, "%s", line1); while (tw_(b, 16, W_BOLD) > w - 84 && strlen(b) > 4) { b[strlen(b) - 4] = 0; strcat(b, "..."); }
    tx(x + 66, y + 33, b, 16, W_BOLD, T.text);
    if (dot) circle(x + 22, y + h - 24, 4, dot);
    tx_wrap(x + (dot ? 32 : 16), y + h - 32, w - 48, line2, 13, W_MED, T.sub, 1.35f, 1);
    if (hv && mpress) goto_page(go);
}
static void page_home(float x, float y, float w, float h) {
    int vi = sel_version();
    float hero_h = h - 190;
    /* hero logo with orbiting sparks */
    float lx = x + w - 170, ly = y + hero_h * 0.42f, pulse = 0.5f + 0.5f * fsin(now_t * 1.8f);
    if (w > 760) {
        float k = fx_k();
        ember_logo(lx, ly, 62 + 3 * pulse * k, T.acc, T.acc2, pulse * cfg.glow);
        for (int i = 0; i < 3; i++) {
            float a = now_t * (0.6f + i * 0.25f) * (cfg.bg_motion ? 1 : 0) + i * 2.1f, rr = 96 + i * 18;
            ring(lx, ly, rr, 1, alpha(T.text, 0.05f));
            circle(lx + fcos(a) * rr, ly + fsin(a) * rr, 3 + i, lerpc(T.acc, T.acc2, i / 2.f));
            glow(lx + fcos(a) * rr, ly + fsin(a) * rr, 16, alpha(T.acc, 0.25f * cfg.glow));
        }
    }
    float ty = y + maxf(10, hero_h * 0.5f - 130);
    char g[96]; if (cfg.name[0]) snprintf(g, sizeof g, "%s, %s", greeting(), cfg.name); else snprintf(g, sizeof g, "%s", greeting());
    tx(x, ty, g, 16, W_SEMI, T.sub);
    tx_grad(x - 3, ty + 26, "EMBER", 78, W_BLACK, T.text, lerpc(T.text, T.acc2, 0.35f));
    tx_grad(x - 2, ty + 106, "CLIENT", 40, W_BLACK, T.acc, T.acc2);
    tx(x, ty + 160, HOME_LINE, 14.5f, W_MED, T.sub);
    /* play row */
    float py = ty + 200;
    play_button(x, py, 250, 64);
#ifdef _WIN32
    float dx = x + 274 - 186;
#else
    const char *vnames[32]; for (int i = 0; i < nversions; i++) vnames[i] = versions[i].name;
    static int vs = -99, vl = -99;
    if (dd_sync(&vs, &vl, vi) && vs >= 0 && vs < nversions) { snprintf(cfg.version, sizeof cfg.version, "%s", versions[vs].name); touch(); }
    float dx = x + 274;
    tx(dx, py - 2, "VERSION", 11, W_BOLD, T.sub);
    dropdown("home_ver", dx, py + 16, 170, 44, vnames, nversions, &vs);
#endif
    static const char *pn[17]; static int ps = -99, pl = -99;
    pn[0] = "Last used"; for (int i = 0; i < neprof; i++) pn[i + 1] = eprof[i];
    if (dd_sync(&ps, &pl, cfg.eprofile + 1)) { cfg.eprofile = ps - 1; touch(); }
    tx(dx + 186, py - 2, "EMBER PROFILE", 11, W_BOLD, T.sub);
    dropdown("home_prof", dx + 186, py + 16, 170, 44, pn, neprof + 1, &ps);
    /* info cards */
    float cy = y + h - 150, cw = (w - 32) / 3, ch = 132;
    char l1[96], l2[160];
    if (inst_kind == INST_NONE) { snprintf(l1, sizeof l1, "Not found"); snprintf(l2, sizeof l2, "%s", NO_GAME_HINT); }
    else { snprintf(l1, sizeof l1, "%s", vi >= 0 ? versions[vi].name : "No version");
        snprintf(l2, sizeof l2, "%s", GAME_KIND); }
    info_card("ic_mc", x, cy, cw, ch, IC_CUBE, "MINECRAFT", l1, l2, vi >= 0 ? 0xFF3DD68C : 0xFFE5484D, P_VERSIONS);
    int upd = update_available();
    snprintf(l1, sizeof l1, ember_installed ? "Ember %s" : "Not installed", cfg.ember_ver[0] ? cfg.ember_ver : EMBER_VERSION);
    snprintf(l2, sizeof l2, "%s", !ember_installed ? "Install it from the Ember page" : upd ? "Update available" : net_state == NET_OK ? "Up to date" : "Installed");
    info_card("ic_em", x + cw + 16, cy, cw, ch, IC_FLAME, "CLIENT", l1, l2, !ember_installed ? 0xFFE5484D : upd ? 0xFFFFB020 : 0xFF3DD68C, P_EMBER);
    if (cfg.show_news) {
        pthread_mutex_lock(&mu);
        if (net_state == NET_OK) { snprintf(l1, sizeof l1, "%s", rel_name[0] ? rel_name : rel_tag); snprintf(l2, sizeof l2, "Released %s", rel_date); }
        else snprintf(l1, sizeof l1, "%s", net_state == NET_LOADING ? "Loading..." : "Offline"), snprintf(l2, sizeof l2, "%s", net_state == NET_FAIL ? "Couldn't reach GitHub" : "Latest release notes");
        pthread_mutex_unlock(&mu);
        info_card("ic_news", x + 2 * (cw + 16), cy, cw, ch, IC_STAR, "WHAT'S NEW", l1, l2, 0, P_EMBER);
    } else {
        snprintf(l1, sizeof l1, "%s", neprof && (cfg.eprofile >= 0 ? cfg.eprofile : eprof_active) < neprof ? eprof[cfg.eprofile >= 0 ? cfg.eprofile : eprof_active] : "Default");
        info_card("ic_prof", x + 2 * (cw + 16), cy, cw, ch, IC_BRUSH, "PROFILE", l1, "Your HUD, modules and theme", 0, P_EMBER);
    }
}

/* ---- Versions */
#ifndef _WIN32
static void page_versions(float x, float y, float w, float h) {
    page_header(x, y, "Versions", "Minecraft versions you already own and installed with the Minecraft Bedrock Launcher.");
    float top = y + 84;
    if (button("ver_refresh", x + w - 130, y + 6, 130, 38, "Refresh", B_SECONDARY, IC_REFRESH)) {
        detect_game(); pthread_t t; pthread_create(&t, 0, sizes_thread, 0); pthread_detach(t); toast("Versions refreshed", T.acc, IC_REFRESH);
    }
    scroll_begin("ver_scroll", x - 10, top, w + 20, h - (top - y));
    float cw = (w - 20) / 2 > 300 ? (w - 20) / 2 : w, chh = 96; int cols = cw < w ? 2 : 1;
    int vi = sel_version(); float yy = top + 6;
    for (int i = 0; i < nversions; i++) {
        float cx = x + (i % cols) * (cw + 20), cy = top + 6 + (i / cols) * (chh + 16);
        int hv = hover(cx, cy, cw, chh), on = i == vi;
        float t = anim_id("vcard", i, hv ? 1 : 0), s = anim_id("vsel", i, on ? 1 : 0);
        shadow(cx, cy + 5, cw, chh, ui_round, 12, alpha(0xFF000000, 0.25f));
        box_sdf(cx, cy, cw, chh, ui_round, 1 + s, alpha(lerpc(T.card, T.card_h, t), 0.95f), lerpc(T.border, T.acc, s));
        rrect(cx + 18, cy + 22, 52, 52, minf(ui_round, 14), alpha(T.acc, 0.12f + 0.1f * s));
        icon(IC_CUBE, cx + 44, cy + 48, 24, T.acc);
        tx(cx + 86, cy + 24, versions[i].name, 19, W_BOLD, T.text);
        char b[96]; pthread_mutex_lock(&mu); long long by = versions[i].bytes; pthread_mutex_unlock(&mu);
        if (by >= 0) snprintf(b, sizeof b, "%.1f GB on disk%s", by / 1073741824.0, i == 0 ? "  \xB7  newest" : ""); else snprintf(b, sizeof b, "Measuring size...");
        tx(cx + 86, cy + 52, b, 13, W_MED, T.sub);
        if (s > 0.01f) { rrect(cx + cw - 104, cy + 33, 86, 30, 15, alpha(T.acc, s)); tx_c(cx + cw - 61, cy + 40, "SELECTED", 11.5f, W_BOLD, alpha(0xFFFFFFFF, s)); }
        if (hv && mpress) { snprintf(cfg.version, sizeof cfg.version, "%s", versions[i].name); touch(); }
        yy = cy + chh + 16;
    }
    if (!nversions) yy = top + 6;
    /* where to get more */
    float iy = yy + 10;
    box_sdf(x, iy, w, 118, ui_round, 1, alpha(T.card, 0.9f), T.border);
    icon(IC_DOWN, x + 36, iy + 40, 22, T.acc);
    tx(x + 66, iy + 22, nversions ? "Want another version?" : "No versions found", 17, W_BOLD, T.text);
    tx_wrap(x + 66, iy + 50, w - 330, "Ember Launcher never downloads or buys Minecraft. Download versions with the Minecraft Bedrock Launcher you already use, they show up here.", 13, W_MED, T.sub, 1.4f, 3);
    if (button("ver_official", x + w - 250, iy + 38, 230, 42, "Open Bedrock Launcher", B_SECONDARY, IC_LINK)) open_official_launcher();
    scroll_end(x - 10, top, w + 20, h - (top - y), iy + 130 - top);
    (void)vsel;
}
#endif

/* ---- Ember */
static void page_ember(float x, float y, float w, float h) {
    page_header(x, y, "Ember", "The client itself: install, update and pick which of your profiles to start with.");
    float top = y + 84;
    scroll_begin("em_scroll", x - 10, top, w + 20, h - (top - y));
    float cy = top + 6, ch = 150, pulse = 0.5f + 0.5f * fsin(now_t * 2);
    shadow(x, cy + 6, w, ch, ui_round, 16, alpha(0xFF000000, 0.3f));
    box_sdf(x, cy, w, ch, ui_round, 1, alpha(T.card, 0.95f), T.border);
    ember_logo(x + 74, cy + ch / 2, 38, T.acc, T.acc2, pulse * cfg.glow);
    char b[160]; int upd = update_available();
    snprintf(b, sizeof b, "Ember Client %s", ember_installed ? (cfg.ember_ver[0] ? cfg.ember_ver : EMBER_VERSION) : "");
    tx(x + 138, cy + 34, b, 24, W_BOLD, T.text);
    const char *st = job_state == JOB_RUN ? (job_kind ? "Uninstalling..." : "Downloading and installing...") : !ember_installed ? "Not installed" :
                     upd ? "An update is available" : net_state == NET_OK ? "Installed and up to date" : net_state == NET_LOADING ? "Checking for updates..." : "Installed";
    col_t sc = !ember_installed ? 0xFFE5484D : upd ? 0xFFFFB020 : 0xFF3DD68C;
    circle(x + 144, cy + 82, 4.5f, job_state == JOB_RUN ? T.acc : sc);
    tx(x + 156, cy + 73, st, 14, W_SEMI, T.sub);
    if (net_state == NET_OK) { snprintf(b, sizeof b, "Latest: %s  \xB7  %s", rel_tag, rel_date); tx(x + 138, cy + 102, b, 12.5f, W_MED, T.dim); }
    float bx = x + w - 20;
    if (job_state == JOB_RUN) {
        float a0 = now_t * 5; arc(bx - 30, cy + ch / 2, 14, 3, a0, a0 + 4, T.acc);
    } else {
        const char *lab = !ember_installed ? "Install" : upd ? "Update" : "Reinstall";
#ifdef _WIN32
        if (!upd) { if (button("em_repair", bx - 170, cy + 30, 170, 42, "Repair", ember_installed ? B_SECONDARY : B_PRIMARY, IC_REFRESH)) repair_ember(); } else
#endif
        if (button("em_install", bx - 170, cy + 30, 170, 42, lab, ember_installed && !upd ? B_SECONDARY : B_PRIMARY, IC_DOWN)) start_job(0);
        if (ember_installed && button("em_uninst", bx - 170, cy + 82, 170, 38, "Uninstall", B_DANGER, IC_TRASH)) confirm_uninstall = 1;
        if (button("em_folder", bx - 360, cy + 82, 176, 38, "Open folder", B_GHOST, IC_FOLDER)) { char p[700]; snprintf(p, sizeof p, "%s/ember", data_dir); if (exists(p)) open_path(p); }
        if (button("em_check", bx - 360, cy + 30, 176, 42, "Check updates", B_GHOST, IC_REFRESH)) fetch_release();
    }
    /* profiles */
    float py = cy + ch + 34;
    section(x, py, w, "PROFILES");
    py += 30;
    float pw = (w - 2 * 16) / 3, ph = 118;
    if (!neprof) { tx(x, py, "Start Minecraft once with Ember to create your profiles.", 14, W_MED, T.sub); py += 30; }
    for (int i = 0; i < neprof; i++) {
        float px = x + (i % 3) * (pw + 16), yy = py + (i / 3) * (ph + 16);
        int on = cfg.eprofile == i || (cfg.eprofile < 0 && eprof_active == i), hv = hover(px, yy, pw, ph);
        float t = anim_id("pcard", i, hv ? 1 : 0), s = anim_id("psel", i, on ? 1 : 0);
        static col_t pc[16][4]; static double pc_t[16];
        if (now_t - pc_t[i] > 2 || pc_t[i] == 0) {
            pc_t[i] = now_t + 0.001; pc[i][0] = 0xFF111318; pc[i][1] = 0xFF181B22; pc[i][2] = 0xFFFF6A2B; pc[i][3] = 0xFFFFB347;
            ember_theme_color(i, "Main background", &pc[i][0]); ember_theme_color(i, "Card background", &pc[i][1]);
            ember_theme_color(i, "Primary accent", &pc[i][2]); ember_theme_color(i, "Secondary accent", &pc[i][3]);
        }
        col_t *c = pc[i];
        shadow(px, yy + 5, pw, ph, ui_round, 12, alpha(0xFF000000, 0.25f));
        box_sdf(px, yy, pw, ph, ui_round, 1 + s, lerpc(c[0], c[1], 0.3f + 0.3f * t), lerpc(alpha(T.border, 0.8f), c[2], s));
        rrect(px + 14, yy + 14, 54, 30, 7, c[1]); rrect(px + 22, yy + 22, 28, 4, 2, c[2]); rrect(px + 22, yy + 32, 18, 4, 2, alpha(0xFFFFFFFF, 0.4f));
        for (int k = 0; k < 4; k++) circle(px + pw - 22 - k * 16, yy + 29, 6, c[3 - k]);
        tx(px + 14, yy + 60, eprof[i], 17, W_BOLD, 0xFFF4F4F6);
        tx(px + 14, yy + 86, on ? (cfg.eprofile < 0 ? "Last used, starts next" : "Starts with Ember") : "Click to start with this", 12.5f, W_MED, on ? c[2] : 0xFFA0A0AA);
        if (hv && mpress) { cfg.eprofile = i; touch(); char m[96]; snprintf(m, sizeof m, "Minecraft will start with %s", eprof[i]); toast(m, c[2], IC_CHECK); }
    }
    py += ((neprof + 2) / 3) * (ph + 16) + 18;
    /* changelog */
    section(x, py, w, "WHAT'S NEW");
    py += 30;
    pthread_mutex_lock(&mu);
    char body[6000]; snprintf(body, sizeof body, "%s", net_state == NET_OK ? rel_body : net_state == NET_LOADING ? "Loading release notes..." : "Release notes are unavailable offline.");
    char title[160]; snprintf(title, sizeof title, "%s", net_state == NET_OK ? (rel_name[0] ? rel_name : rel_tag) : "Release notes");
    pthread_mutex_unlock(&mu);
    float bh = 0; { float tmp = tx_wrap(-10000, 0, w - 48, body, 13.5f, W_MED, 0, 1.5f, 40); bh = tmp; }
    box_sdf(x, py, w, bh + 70, ui_round, 1, alpha(T.card, 0.9f), T.border);
    tx(x + 24, py + 20, title, 17, W_BOLD, T.text);
    tx_wrap(x + 24, py + 52, w - 48, body, 13.5f, W_MED, T.sub, 1.5f, 40);
    py += bh + 90;
    scroll_end(x - 10, top, w + 20, h - (top - y), py - top);
}

/* ---- Customize */
static void theme_card(int i, float x, float y, float w, float h) {
    int on = cfg.theme == i, hv = hover(x, y, w, h);
    float t = anim_id("tcard", i, hv ? 1 : 0), s = anim_id("tsel", i, on ? 1 : 0);
    const col_t *b = theme_base[i < 11 ? i : 0];
    col_t bg = b[0], card = b[2], acc = b[3], acc2 = b[4], txt = b[5];
    if (i == TH_SYNC) { if (now_s() - sync_read_t > 2) { read_sync_theme(); sync_read_t = now_s(); } if (sync_ok) { bg = sync_cols[0]; card = sync_cols[2]; acc = sync_cols[3]; acc2 = sync_cols[4]; txt = sync_cols[5]; } }
    y -= 2 * t * fx_k() * cfg.hover_fx;
    shadow(x, y + 4, w, h, ui_round, 10, alpha(0xFF000000, 0.25f));
    box_sdf(x, y, w, h, ui_round, 1 + s * 1.5f, bg, lerpc(lerpc(T.border, alpha(T.text, 0.3f), t), T.acc, s));
    rrect(x + 10, y + 10, w * 0.28f, h - 46, 5, lerpc(bg, card, 0.6f));
    rrect(x + w * 0.28f + 16, y + 10, w * 0.72f - 26, 18, 5, card); rrect(x + w * 0.28f + 24, y + 17, w * 0.3f, 4, 2, acc);
    rrect(x + w * 0.28f + 16, y + 34, w * 0.72f - 26, 18, 5, card); SHAPE(); grad_h(x + w * 0.28f + 24, y + 41, w * 0.35f, 4, acc, acc2);
    if (i == TH_SYNC) icon(IC_REFRESH, x + 10 + w * 0.14f, y + (h - 36) / 2 + 5, 14, acc);
    tx(x + 12, y + h - 28, theme_names_l[i], 13, W_SEMI, txt);
    if (hv && mpress) { cfg.theme = i; touch(); }
}
static void bg_card(int i, float x, float y, float w, float h) {
    int on = cfg.bg_style == i, hv = hover(x, y, w, h);
    float s = anim_id("bsel", i, on ? 1 : 0), t = anim_id("bcard", i, hv ? 1 : 0);
    y -= 2 * t * fx_k() * cfg.hover_fx;
    shadow(x, y + 4, w, h, ui_round, 10, alpha(0xFF000000, 0.25f));
    /* live preview: the background shader drawn into the card */
    SHAPE(); flush(); glUniform4f(u_post, 0, 0, 0, 5);
    float r, g, b; glUniform4f(u_fx0, now_t * (cfg.bg_motion ? 1 : 0), (float)i, 1.1f, w / maxf(1, h - 30));
    rgbf(T.acc, &r, &g, &b); glUniform4f(u_fx1, r, g, b, 1); rgbf(T.acc2, &r, &g, &b); glUniform4f(u_fx2, r, g, b, 1);
    rgbf(T.bg, &r, &g, &b); glUniform4f(u_fx3, r, g, b, 1);
    clip_push(x + 1, y + 1, w - 2, h - 31);
    quad(x, y, x + w, y + h - 30, 0, 0, 1, 1, 0xFFFFFFFF); flush(); glUniform4f(u_post, 1, 1, 1, 0);
    clip_pop();
    rrect(x, y + h - 32, w, 32, ui_round, T.card); rect(x, y + h - 32, w, 10, T.card);
    box_sdf(x, y, w, h, ui_round, 1 + s * 1.5f, 0, lerpc(lerpc(T.border, alpha(T.text, 0.3f), t), T.acc, s));
    tx(x + 12, y + h - 24, bg_names[i], 13, W_SEMI, T.text);
    if (hv && mpress) { cfg.bg_style = i; touch(); }
}
static void page_custom(float x, float y, float w, float h) {
    page_header(x, y, "Customize", "Make the launcher yours. Changes apply instantly and are saved automatically.");
    if (button("cu_reset", x + w - 150, y + 6, 150, 38, "Reset all", B_GHOST, IC_REFRESH)) {
        Settings keep = cfg; settings_default(&cfg);
        snprintf(cfg.version, sizeof cfg.version, "%s", keep.version); cfg.eprofile = keep.eprofile; cfg.win_size = keep.win_size;
        cfg.on_launch = keep.on_launch; snprintf(cfg.ember_ver, sizeof cfg.ember_ver, "%s", keep.ember_ver); snprintf(cfg.name, sizeof cfg.name, "%s", keep.name);
        touch(); toast("Appearance reset to defaults", T.acc, IC_REFRESH);
    }
    float top = y + 84, H = h - (top - y);
    scroll_begin("cu_scroll", x - 10, top, w + 20, H);
    float yy = top + 6, rh = 70; int rn = 0;
    /* theme */
    section(x, yy, w, "THEME"); yy += 28;
    int cols = w > 900 ? 6 : 4; float tw = (w - (cols - 1) * 14) / cols, th = 96;
    for (int i = 0; i < NTHEME; i++) theme_card(i, x + (i % cols) * (tw + 14), yy + (i / cols) * (th + 14), tw, th);
    yy += ((NTHEME + cols - 1) / cols) * (th + 14) + 6;
    if (cfg.theme == TH_SYNC) {
        float cx = row(x, yy, w, rh, "Sync from profile", "Follow the theme of one of your Ember client profiles", rn++);
        static const char *opts[17]; static int sel = -99, sl = -99; opts[0] = "The one you start with"; for (int i = 0; i < neprof; i++) opts[i + 1] = eprof[i];
        if (dd_sync(&sel, &sl, cfg.sync_profile + 1)) { cfg.sync_profile = sel - 1; sync_read_t = 0; touch(); }
        dropdown("cu_sync", cx - 230, yy + 13, 230, 44, opts, neprof + 1, &sel);
        yy += rh + 10;
    }
    /* accent */
    float cx = row(x, yy, w, rh, "Accent color", "Use the theme's accent or pick your own", rn++);
    static const char *am[] = {"Theme", "Custom"};
    if (segmented("cu_accm", cx - 200, yy + 15, 200, 40, am, 2, &cfg.accent_mode)) touch();
    yy += rh + 10;
    if (cfg.accent_mode) {
        float ah = 118; rrect(x, yy, w, ah, ui_round, alpha(T.card, 0.85f));
        int hit = -1;
        for (int i = 0; i < NSWATCH; i++) swatch("cu_sw", i, x + 34 + i * 46, yy + 36, 15, accent_swatches[i], cfg.accent == accent_swatches[i], &hit);
        if (hit >= 0) { cfg.accent = accent_swatches[hit]; float hh, s, v, a; to_hsv(cfg.accent, &hh, &s, &v, &a); cfg.hue = hh; touch(); }
        tx(x + 18, yy + 70, "Hue", 13, W_SEMI, T.sub);
        float hx = x + 70, hw = minf(w - 100, 520);
        rrect(hx - 1, yy + 75, hw + 2, 12, 6, T.border); clip_push(hx, yy + 76, hw, 10); hue_track(hx, yy + 76, hw, 10); clip_pop();
        uint32_t hu = hid("cu_hue", 0);
        if (hover(hx - 6, yy + 66, hw + 12, 30) && mpress) active_id = hu;
        if (active_id == hu) { if (!mdown) active_id = 0; else { cfg.hue = clampf((mx - hx) / hw, 0, 0.999f); cfg.accent = hsv(cfg.hue, 0.78f, 1, 1); touch(); } }
        float kx = hx + hw * anim_to(hu + 1, cfg.hue);
        circle(kx, yy + 81, 10, 0xFFFFFFFF); circle(kx, yy + 81, 7, hsv(cfg.hue, 0.78f, 1, 1));
        yy += ah + 10;
    }
    /* background */
    section(x, yy + 8, w, "BACKGROUND"); yy += 36;
    float bw = (w - 5 * 14) / 6, bh = 104;
    if (w < 900) bw = (w - 2 * 14) / 3;
    int bcols = w < 900 ? 3 : 6;
    for (int i = 0; i < 6; i++) bg_card(i, x + (i % bcols) * (bw + 14), yy + (i / bcols) * (bh + 14), bw, bh);
    yy += ((6 + bcols - 1) / bcols) * (bh + 14) + 6;
    cx = row(x, yy, w, rh, "Intensity", "How strong the background colors are", rn++);
    if (slider("cu_int", cx - 260, yy + 24, 260, &cfg.bg_intensity, 0, 1.6f, 0.05f, 0)) touch();
    { char b[16]; snprintf(b, sizeof b, "%d%%", (int)(cfg.bg_intensity * 100 + 0.5f)); tx_r(cx - 276, yy + 27, b, 13, W_SEMI, T.sub); }
    yy += rh + 10;
    cx = row(x, yy, w, rh, "Floating embers", "Glowing sparks drifting up over any background", rn++);
    if (slider("cu_part", cx - 260, yy + 24, 260, &cfg.particles, 0, 250, 5, "%.0f")) touch();
    yy += rh + 10;
    cx = row(x, yy, w, rh, "Glow", "Glow around the play button, logo and sparks", rn++);
    if (slider("cu_glow", cx - 260, yy + 24, 260, &cfg.glow, 0, 1.5f, 0.05f, 0)) touch();
    { char b[16]; snprintf(b, sizeof b, "%d%%", (int)(cfg.glow * 100 + 0.5f)); tx_r(cx - 276, yy + 27, b, 13, W_SEMI, T.sub); }
    yy += rh + 10;
    cx = row(x, yy, w, rh, "Animated background", "Turn off for a still background", rn++);
    if (toggle("cu_motion", cx - 44, yy + 23, &cfg.bg_motion)) touch();
    yy += rh + 10;
    cx = row(x, yy, w, rh, "Parallax", "The background follows your mouse a little", rn++);
    if (toggle("cu_par", cx - 44, yy + 23, &cfg.parallax)) touch();
    yy += rh + 10;
    /* animations */
    section(x, yy + 8, w, "ANIMATIONS"); yy += 36;
    cx = row(x, yy, w, rh, "Style", "How buttons, toggles and panels move", rn++);
    if (segmented("cu_anim", cx - 420, yy + 15, 420, 40, anim_names, 6, &cfg.anim_style)) touch();
    yy += rh + 10;
    cx = row(x, yy, w, rh, "Speed", "Slower or faster than normal", rn++);
    if (slider("cu_aspd", cx - 260, yy + 24, 260, &cfg.anim_speed, 0.25f, 2.5f, 0.05f, "%.2fx")) touch();
    yy += rh + 10;
    cx = row(x, yy, w, rh, "Page transition", "Animation when you switch pages", rn++);
    if (segmented("cu_trans", cx - 380, yy + 15, 380, 40, trans_names, 5, &cfg.transition)) touch();
    yy += rh + 10;
    cx = row(x, yy, w, rh, "Hover effects", "Cards lift and buttons grow under the mouse", rn++);
    if (toggle("cu_hover", cx - 44, yy + 23, &cfg.hover_fx)) touch();
    yy += rh + 10;
    cx = row(x, yy, w, rh, "Press effects", "Buttons squish when you click them", rn++);
    if (toggle("cu_press", cx - 44, yy + 23, &cfg.press_fx)) touch();
    yy += rh + 10;
    cx = row(x, yy, w, rh, "Startup animation", "The Ember logo intro when the launcher opens", rn++);
    if (toggle("cu_splash", cx - 44, yy + 23, &cfg.splash)) touch();
    yy += rh + 10;
    /* layout */
    section(x, yy + 8, w, "LAYOUT"); yy += 36;
    cx = row(x, yy, w, rh, "Your name", "Shown in the greeting on the Play page", rn++);
    text_field("cu_name", cx - 260, yy + 14, 260, 42, cfg.name, sizeof cfg.name, "Player name");
    { static char last[40]; if (strcmp(last, cfg.name)) { snprintf(last, sizeof last, "%s", cfg.name); touch(); } }
    yy += rh + 10;
    cx = row(x, yy, w, rh, "Roundness", "Corner radius of cards and buttons", rn++);
    if (slider("cu_round", cx - 260, yy + 24, 260, &cfg.roundness, 0, 24, 1, "%.0f px")) touch();
    yy += rh + 10;
    cx = row(x, yy, w, rh, "Interface scale", "Make everything bigger or smaller", rn++);
    if (slider("cu_scale", cx - 260, yy + 24, 260, &cfg.ui_scale, 0.75f, 1.6f, 0.05f, "%.2fx")) touch();
    yy += rh + 10;
    cx = row(x, yy, w, rh, "Compact sidebar", "Icons only, more room for the pages", rn++);
    if (toggle("cu_compact", cx - 44, yy + 23, &cfg.compact)) touch();
    yy += rh + 10;
    cx = row(x, yy, w, rh, "News on the Play page", "Show the latest Ember release", rn++);
    if (toggle("cu_news", cx - 44, yy + 23, &cfg.show_news)) touch();
    yy += rh + 10;
    cx = row(x, yy, w, rh, "Clock in the sidebar", "Current time under the menu", rn++);
    if (toggle("cu_clock", cx - 44, yy + 23, &cfg.show_time)) touch();
    yy += rh + 30;
    scroll_end(x - 10, top, w + 20, H, yy - top);
}

/* ---- Settings */
#ifndef _WIN32
static void page_settings(float x, float y, float w, float h) {
    page_header(x, y, "Settings", "How the launcher starts Minecraft.");
    float top = y + 84, H = h - (top - y);
    scroll_begin("se_scroll", x - 10, top, w + 20, H);
    float yy = top + 6, rh = 70, cx; int rn = 100;
    section(x, yy, w, "LAUNCHING"); yy += 28;
    cx = row(x, yy, w, rh, "When Minecraft starts", "What the launcher does while you play", rn++);
    if (segmented("se_launch", cx - 400, yy + 15, 400, 40, launch_names, 3, &cfg.on_launch)) touch();
    yy += rh + 10;
    cx = row(x, yy, w, rh, "Game window size", "Size of the Minecraft window when it opens", rn++);
    { static int s = -99, sl = -99; if (dd_sync(&s, &sl, cfg.win_size)) { cfg.win_size = s; touch(); }
      dropdown("se_size", cx - 220, yy + 13, 220, 44, size_names, 5, &s); }
    yy += rh + 10;
    cx = row(x, yy, w, rh, "Check for Ember updates", "Look for a new release when the launcher opens", rn++);
    if (toggle("se_upd", cx - 44, yy + 23, &cfg.check_updates)) touch();
    yy += rh + 10;
    cx = row(x, yy, w, rh, "Launcher frame rate", "Lower it to save battery while the launcher is open", rn++);
    if (segmented("se_fps", cx - 330, yy + 15, 330, 40, fps_names, 3, &cfg.fps_cap)) touch();
    yy += rh + 10;
    section(x, yy + 8, w, "MINECRAFT"); yy += 36;
    char b[700];
    snprintf(b, sizeof b, "%s", inst_kind == INST_FLATPAK ? "Minecraft Bedrock Launcher (Flatpak)" : inst_kind == INST_NATIVE ? "Minecraft Bedrock Launcher (native)" : "Not found");
    cx = row(x, yy, w, rh, "Found", b, rn++);
    if (button("se_detect", cx - 160, yy + 15, 160, 40, "Detect again", B_SECONDARY, IC_REFRESH)) { detect_game(); toast(inst_kind ? "Minecraft found" : "Minecraft Bedrock Launcher not found", inst_kind ? T.acc : 0xFFE5484D, IC_REFRESH); }
    yy += rh + 10;
    snprintf(b, sizeof b, "%s", data_dir[0] ? data_dir : "-");
    { char sh_[90]; snprintf(sh_, sizeof sh_, "%s", b); if (strlen(b) > 70) snprintf(sh_, sizeof sh_, "...%s", b + strlen(b) - 66); cx = row(x, yy, w, rh, "Game data folder", sh_, rn++); }
    if (data_dir[0] && button("se_open", cx - 160, yy + 15, 160, 40, "Open", B_SECONDARY, IC_FOLDER)) open_path(data_dir);
    yy += rh + 10;
    cx = row(x, yy, w, rh, "Game log", "What Minecraft printed the last time it started", rn++);
    if (button("se_log", cx - 160, yy + 15, 160, 40, "Open log", B_SECONDARY, IC_LINK)) { if (log_path[0] && exists(log_path)) open_path(log_path); else toast("No game log yet, start Minecraft first", T.acc, IC_INFO); }
    yy += rh + 10;
    cx = row(x, yy, w, rh, "Minecraft Bedrock Launcher", "Download other versions or change its own settings", rn++);
    if (button("se_off", cx - 160, yy + 15, 160, 40, "Open", B_SECONDARY, IC_LINK)) open_official_launcher();
    yy += rh + 30;
    scroll_end(x - 10, top, w + 20, H, yy - top);
}
#endif

/* ---- About */
static void page_about(float x, float y, float w, float h) {
    float cx = x + w / 2, pulse = 0.5f + 0.5f * fsin(now_t * 1.6f);
    float cy = y + h * 0.26f;
    ember_logo(cx, cy, 52, T.acc, T.acc2, pulse * cfg.glow);
    tx_c(cx, cy + 80, "Ember Launcher", 32, W_BLACK, T.text);
    char b[96]; snprintf(b, sizeof b, "Launcher %s  \xB7  Client %s  \xB7  by kovyx", LAUNCHER_VERSION, cfg.ember_ver[0] ? cfg.ember_ver : EMBER_VERSION);
    tx_c(cx, cy + 124, b, 14, W_MED, T.sub);
    float bw = 180, bx = cx - (bw * 3 + 24) / 2, by = cy + 168;
    if (button("ab_site", bx, by, bw, 44, "Website", B_PRIMARY, IC_LINK)) open_path("https://kovyx.github.io/ember-client/");
    if (button("ab_gh", bx + bw + 12, by, bw, 44, "GitHub", B_SECONDARY, IC_STAR)) open_path("https://github.com/" REPO);
    if (button("ab_bug", bx + 2 * (bw + 12), by, bw, 44, "Report a bug", B_SECONDARY, IC_INFO)) open_path("https://github.com/" REPO "/issues/new");
    float ty = by + 84, tw = minf(w, 680);
    tx_wrap(cx - tw / 2, ty, tw,
#ifdef _WIN32
            "Ember Launcher starts the Minecraft for Windows you own and loads the Ember client into it. Minecraft itself only ever comes "
            "from Microsoft Store. You sign in on Microsoft's own page, so Ember never sees your password, and no sign-in tokens are saved.",
#else
            "Ember Launcher starts the Minecraft Bedrock you already own through the Minecraft Bedrock Launcher, with the Ember client loaded. "
            "It never downloads, buys or shares Minecraft, and your Google sign-in stays with the official launcher.",
#endif
            14, W_MED, T.sub, 1.55f, 4);
    tx_wrap(cx - tw / 2, ty + 100, tw, "Free and open source under the MIT license. Inter font by Rasmus Andersson (SIL OFL). stb_truetype by Sean Barrett. "
            "Not affiliated with Mojang or Microsoft. Minecraft is a trademark of Mojang Studios.", 12.5f, W_MED, T.dim, 1.55f, 4);
}

static void draw_page(int p, float x, float y, float w, float h) {
    switch (p) {
    case P_HOME: page_home(x, y, w, h); break;
    case P_VERSIONS: page_versions(x, y, w, h); break;
    case P_EMBER: page_ember(x, y, w, h); break;
    case P_CUSTOM: page_custom(x, y, w, h); break;
    case P_SETTINGS: page_settings(x, y, w, h); break;
    case P_ABOUT: page_about(x, y, w, h); break;
    }
}

/* ---- sidebar */
static void sidebar(float sw) {
    float compact = anim_id("compact", 0, cfg.compact ? 1 : 0);
    rect(0, 0, sw, LH, alpha(T.side, 0.82f));
    rect(sw - 1, 0, 1, LH, alpha(T.border, 0.8f));
    float pulse = 0.5f + 0.5f * fsin(now_t * 1.8f);
    float lx = 38 - 2 * compact;
    ember_logo(lx, 46, 16, T.acc, T.acc2, pulse * cfg.glow * 0.6f);
    if (compact < 0.99f) {
        g_alpha = 1 - compact;
        tx(lx + 28, 29, "Ember", 22, W_BLACK, T.text);
        tx(lx + 29, 55, "LAUNCHER", 10, W_BOLD, T.sub);
        g_alpha = 1;
    }
    float iy = 104, ih = 46;
    float sel = anim_to(hid("navsel", 0), (float)page);
    float sy = iy + sel * (ih + 4);
    rrect(12, sy, sw - 24, ih, minf(ui_round, ih / 2), alpha(T.acc, 0.16f));
    rrect(12, sy + 12, 3, ih - 24, 1.5f, T.acc);
    for (int i = 0; i < NPAGE; i++) {
        float y = iy + i * (ih + 4); int hv = hover(12, y, sw - 24, ih);
        float t = anim_id("nav", i, hv ? 1 : 0), on = clampf(1 - absf(sel - i), 0, 1);
        if (t > 0.01f && page != i) rrect(12, y, sw - 24, ih, minf(ui_round, ih / 2), alpha(T.text, 0.05f * t));
        col_t c = lerpc(lerpc(T.sub, T.text, t), T.acc, on);
        float ix = compact > 0.5f ? sw / 2 : 38;
        icon(page_icons[i], ix + 2 * t * fx_k() * (compact < 0.5f), y + ih / 2, 17, c);
        if (compact < 0.99f) { g_alpha = 1 - compact; tx_v(64 + 3 * t * fx_k(), y, ih, page_names[i], 15, on > 0.5f ? W_SEMI : W_MED, lerpc(lerpc(T.sub, T.text, t), T.text, on)); g_alpha = 1; }
        if (hv && mpress) goto_page(i);
    }
    /* bottom: game status and clock */
    float by = LH - 74;
    rect(16, by - 14, sw - 32, 1, T.sep);
    col_t dc = game_state == G_RUNNING ? 0xFF3DD68C : game_state == G_STARTING ? T.acc : alpha(T.sub, 0.6f);
    circle(30, by + 12, 4.5f + (game_state != G_IDLE ? 1.5f * pulse : 0), dc);
    if (compact < 0.99f) {
        g_alpha = 1 - compact;
        tx(44, by + 3, game_state == G_RUNNING ? "Playing" : game_state == G_STARTING ? "Starting..." : "Ready", 13.5f, W_SEMI, T.text);
        if (cfg.show_time) { time_t tt = time(0); struct tm tm; localtime_r(&tt, &tm); char b[32]; snprintf(b, sizeof b, "%02d:%02d", tm.tm_hour, tm.tm_min); tx(44, by + 25, b, 12.5f, W_MED, T.sub); }
        g_alpha = 1;
    }
}

/* ---- modal */
static void confirm_dialog(void) {
    float t = anim_id("modal", 0, confirm_uninstall ? 1 : 0);
    if (t < 0.01f) return;
    rect(0, 0, LW, LH, alpha(0xFF000000, 0.55f * clampf(t, 0, 1)));
    float w = 440, h = 210, x = LW / 2 - w / 2, y = LH / 2 - h / 2;
    g_alpha = clampf(t, 0, 1);
    set_xf(0.92f + 0.08f * t, LW / 2, LH / 2, 0, 0);
    shadow(x, y + 10, w, h, ui_round, 30, alpha(0xFF000000, 0.5f));
    box_sdf(x, y, w, h, ui_round + 2, 1, T.card, T.border);
    icon(IC_TRASH, x + 40, y + 46, 22, 0xFFFF8F92);
    tx(x + 68, y + 32, "Uninstall Ember?", 20, W_BOLD, T.text);
    tx_wrap(x + 30, y + 78, w - 60, UNINSTALL_TEXT, 13.5f, W_MED, T.sub, 1.45f, 3);
    int in = ui_input; ui_input = confirm_uninstall;
    if (button("md_cancel", x + w - 300, y + h - 58, 130, 40, "Cancel", B_SECONDARY, -1) || key_esc) confirm_uninstall = 0;
    if (button("md_ok", x + w - 160, y + h - 58, 130, 40, "Uninstall", B_DANGER, -1)) { confirm_uninstall = 0; UNINSTALL_DO; }
    ui_input = in;
    reset_xf(); g_alpha = 1;
}

static void toasts_draw(void) {
    float y = LH - 24;
    for (int i = ntoasts - 1; i >= 0; i--) {
        Toast *t = &toasts[i]; float age = (float)(now_t - t->t0);
        if (age > 4) { memmove(toasts + i, toasts + i + 1, sizeof(Toast) * (ntoasts - i - 1)); ntoasts--; continue; }
        float in = ease(age / 0.3f), out = 1 - ease((age - 3.6f) / 0.4f), a = minf(in, out);
        float w = tw_(t->msg, 14, W_SEMI) + 70, h = 48;
        y -= h + 10;
        if (t->y < 0) t->y = y;
        t->y = anim_style == AN_NONE ? y : approach(t->y, y, dt, 14);
        float x = LW - w - 24 + (1 - in) * 40 * fx_k();
        g_alpha = a;
        shadow(x, t->y + 4, w, h, ui_round, 14, alpha(0xFF000000, 0.4f));
        box_sdf(x, t->y, w, h, minf(ui_round, 16), 1, T.card, T.border);
        rrect(x + 14, t->y + 14, 20, 20, 10, alpha(t->c, 0.2f)); icon(t->icon, x + 24, t->y + 24, 11, t->c);
        tx_v(x + 46, t->y, h, t->msg, 14, W_SEMI, T.text);
        g_alpha = 1;
    }
}

/* ---- splash */
static float splash_t = -1;
static int splash_draw(void) {
    if (splash_t < 0) return 0;
    splash_t += dt;
    float t = splash_t, k = ease(t / 0.7f), out = ease((t - 1.35f) / 0.45f);
    if (t > 1.8f) { splash_t = -1; return 0; }
    rect(0, 0, LW, LH, alpha(T.bg, 1 - out));
    g_alpha = 1 - out;
    float cx = LW / 2, cy = LH / 2 - 20;
    set_xf(0.7f + 0.3f * k + 0.25f * out, cx, cy, 0, 0);
    glow(cx, cy, 160 * k, alpha(T.acc, 0.35f * k));
    ember_logo(cx, cy, 46, T.acc, T.acc2, k);
    ring(cx, cy, 70 + 40 * ease(t / 1.0f), 2, alpha(T.acc, (1 - ease(t / 1.0f)) * 0.8f));
    float ta = ease((t - 0.35f) / 0.5f);
    g_alpha = minf(ta, 1 - out);
    tx_c(cx, cy + 72 + (1 - ta) * 14, "EMBER", 34, W_BLACK, T.text);
    tx_c(cx, cy + 116 + (1 - ta) * 14, "LAUNCHER", 12, W_BOLD, T.acc);
    reset_xf(); g_alpha = 1;
    return out < 1;
}

/* ================================================================ frame */
static void frame(void) {
#ifdef _WIN32
    S = cfg.ui_scale * w_dpi();
#else
    S = cfg.ui_scale * (SH > 1300 ? 1.25f : 1);
#endif
    LW = SW / S; LH = SH / S;
    anim_style = cfg.anim_style; anim_speed = cfg.anim_speed; ui_round = cfg.roundness; hover_fx = cfg.hover_fx; press_fx = cfg.press_fx;
    theme_ease(0);
    frame_begin(); reset_xf();
    want_hand = 0; popup_consumed = 0;
    /* a click while a popup is open belongs to the popup */
    int page_input = !(pop.open && mpress) && !confirm_uninstall && splash_t < 0;
    /* background */
    float px = 0, py = 0;
    if (cfg.parallax && mx >= 0) { px = (mx - LW / 2) * -0.02f; py = (my - LH / 2) * -0.02f; }
    static float bgt; if (cfg.bg_motion) bgt += dt;
    if (cfg.bg_style == 5) rect(0, 0, LW, LH, T.bg);
    else { set_xf(1.04f, LW / 2, LH / 2, px * 0.6f, py * 0.6f); background_shader(bgt, cfg.bg_style, cfg.bg_intensity, T.bg, T.acc, T.acc2); reset_xf(); }
    sparks_update(); sparks_draw(px * 2, py * 2);
#ifdef _WIN32
    if (setup_mode) { ui_input = 1; setup_page(); toasts_draw(); flush(); return; }
#endif
    /* sidebar + page */
    float sw = 76 + (232 - 76) * anim_id("compact_w", 0, cfg.compact ? 0 : 1);
    ui_input = page_input;
    sidebar(sw);
    float cx = sw + 40, cy = 34, cw = LW - sw - 80, ch = LH - 64;
    if (prev_page < 0 || cfg.transition == 4 || cfg.anim_style == AN_NONE) trans = 1;
    else trans = minf(1, trans + dt / (0.32f / cfg.anim_speed));
    float e = ease(trans);
    if (trans < 1 && prev_page >= 0) {
        ui_input = 0; g_alpha = 1 - e;
        float ox = cfg.transition == 0 ? -30 * e : 0, oy = cfg.transition == 3 ? -14 * e : 0, k = cfg.transition == 2 ? 1 + 0.03f * e : 1;
        set_xf(k, cx + cw / 2, cy + ch / 2, ox, oy);
        draw_page(prev_page, cx, cy, cw, ch);
        reset_xf();
        ui_input = page_input;
    }
    g_alpha = e;
    { float ox = cfg.transition == 0 ? 40 * (1 - e) : 0, oy = cfg.transition == 3 ? 24 * (1 - e) : 0, k = cfg.transition == 2 ? 0.96f + 0.04f * e : 1;
      set_xf(k, cx + cw / 2, cy + ch / 2, ox, oy); }
    draw_page(page, cx, cy, cw, ch);
    reset_xf(); g_alpha = 1;
    ui_input = 1;
    if (!confirm_uninstall && splash_t < 0) popup_draw(); else pop.open = 0;
    confirm_dialog();
    toasts_draw();
    splash_draw();
    flush();
    if (key_esc && pop.open) pop.open = 0;
}

/* ================================================================ optimization
 * Ember draws on top of the game, so it cannot change how Minecraft renders a frame. These modules work on what
 * is around the game instead, and only where it measurably helps:
 *   - FPS Unlock: turns off the swap interval (VSync) through EGL every frame we draw.
 *   - GL Threading / Skip GL Error Checks: Mesa driver options, set before the game creates its GL context.
 *   - Graphics Boost: writes faster values into the game's options.txt before the game reads it, keeps the
 *     original values and puts them back when the module (or one of its options) is turned off. */

#ifndef _WIN32
extern int setenv(const char *, const char *, int);
#endif

/* ---------------------------------------------------------------- FPS Unlock */
static unsigned (*egl_swap_interval)(EGLDisplay, int);
static int swap_state = -1;            /* interval we last set, -1 = untouched */
static double swap_t;
static void opt_frame(EGLDisplay d) {
    if (!egl_swap_interval) egl_swap_interval = (unsigned (*)(EGLDisplay, int))eglGetProcAddress("eglSwapInterval");
    if (!egl_swap_interval) return;
    if (mods[M_UNCAP].on) {
        /* re-applied every couple of seconds in case the game sets its own interval again */
        if (swap_state != 0 || t_now - swap_t > 2) {
            unsigned ok = egl_swap_interval(d, 0);
            if (swap_state != 0) LOG("FPS Unlock: eglSwapInterval(0) %s", ok ? "ok" : "failed");
            swap_state = 0; swap_t = t_now;
        }
    } else if (swap_state == 0) { egl_swap_interval(d, 1); swap_state = 1; }
}

/* The launcher paces frames to the refresh rate itself when its own "vsync" setting is on, which the EGL call
 * above cannot override. It reads mcpelauncher-client-settings.txt at start, so FPS Unlock switches that setting
 * off (from the next start) and puts the user's value back when the module is turned off. */
static int launcher_vsync_changed;
static void launcher_vsync(int unlock) {
    char path[600], mark[600], lines[64][160]; int n = 0, li = -1;
    snprintf(path, sizeof path, "%s/mcpelauncher-client-settings.txt", base_dir);
    snprintf(mark, sizeof mark, "%s/launcher_vsync_was_on", prof_dir);
    FILE *f = fopen(mark, "r"); int we_changed = f != 0; if (f) fclose(f);
    if (!unlock && !we_changed) return;
    f = fopen(path, "r"); if (!f) return;
    while (n < 64 && fgets(lines[n], sizeof lines[0], f)) {
        int l = s_len(lines[n]); while (l && (lines[n][l - 1] == '\n' || lines[n][l - 1] == '\r')) lines[n][--l] = 0;
        if (s_starts(lines[n], "vsync=")) li = n;
        n++;
    }
    fclose(f);
    const char *want = unlock ? "vsync=false" : "vsync=true";
    if (li >= 0 && s_eq(lines[li], want)) { if (!unlock) remove(mark); return; }
    if (unlock && li >= 0 && !s_eq(lines[li], "vsync=true")) return;   /* not a value we know: leave it */
    if (li < 0) { if (n >= 64) return; li = n++; }
    s_cpy(lines[li], want, sizeof lines[0]);
    char tmp[620]; snprintf(tmp, sizeof tmp, "%s.ember_tmp", path);
    f = fopen(tmp, "w"); if (!f) return;
    for (int i = 0; i < n; i++) { fputs(lines[i], f); fputs("\n", f); }
    fclose(f);
    if (rename(tmp, path) != 0) { remove(tmp); return; }
    if (unlock) { f = fopen(mark, "w"); if (f) { fputs("1\n", f); fclose(f); } }
    else remove(mark);
    launcher_vsync_changed = 1;
    LOG("FPS Unlock: launcher vsync %s (applies from the next start)", unlock ? "turned off" : "restored");
}
static int launcher_vsync_last = -1;

/* ---------------------------------------------------------------- driver options (must run before the GL context exists) */
static int opt_start_on[M_COUNT];
static void opt_env(void) {
#ifndef _WIN32
    if (mods[M_UNCAP].on) setenv("vblank_mode", "0", 1);     /* Mesa: never wait for vblank, whatever the app asks */
    if (mods[M_GLTHREAD].on) setenv("mesa_glthread", "true", 1);
    if (mods[M_NOERR].on) setenv("MESA_NO_ERROR", "1", 1);
#endif
}

/* ---------------------------------------------------------------- Graphics Boost (game options.txt) */
typedef struct { const char *key; int set; char val[24]; } OptKey;
enum { GB_KEYS = 10 };
static int gboost_build(OptKey *k) {
    int n = 0;
#define GB(key_, on_, ...) do { k[n].key = key_; k[n].set = (on_); snprintf(k[n].val, sizeof k[n].val, __VA_ARGS__); n++; } while (0)
    GB("gfx_viewdistance", SB(M_GBOOST, 0), "%d", SI(M_GBOOST, 1) * 16);
    GB("gfx_msaa", SB(M_GBOOST, 2), "1");
    GB("gfx_texel_aa_2", SB(M_GBOOST, 2), "0");
    GB("gfx_transparentleaves", SB(M_GBOOST, 3), "0");
    GB("gfx_smoothlighting", SB(M_GBOOST, 4), "0");
    GB("gfx_fancyskies", SB(M_GBOOST, 5), "0");
    GB("gfx_vsync", SB(M_GBOOST, 6), "0");
    GB("gfx_max_framerate", SB(M_GBOOST, 6), "0");
    GB("dev_file_watcher", SB(M_GBOOST, 7), "0");
    GB("gfx_multithreaded_renderer", SB(M_GBOOST, 8), "1");
#undef GB
    if (!mods[M_GBOOST].on) for (int i = 0; i < n; i++) k[i].set = 0;
    return n;
}
#define OPT_LINES 400
static char opt_lines[OPT_LINES][160]; static int opt_n;
static char bak_keys[GB_KEYS][48], bak_vals[GB_KEYS][48]; static int bak_n;
static int opt_find(const char *key) {
    int kl = s_len(key);
    for (int i = 0; i < opt_n; i++) if (s_starts(opt_lines[i], key) && opt_lines[i][kl] == ':') return i;
    return -1;
}
static void opt_set(const char *key, const char *val) {
    int i = opt_find(key);
    if (i < 0) { if (opt_n >= OPT_LINES) return; i = opt_n++; }
    snprintf(opt_lines[i], sizeof opt_lines[i], "%s:%s", key, val);
}
static int bak_find(const char *key) { for (int i = 0; i < bak_n; i++) if (s_eq(bak_keys[i], key)) return i; return -1; }
static int gboost_changed;       /* values written this start (for the info line) */
static void gboost_apply(void) {
    char path[600], bpath[600], tmp[620];
    snprintf(path, sizeof path, "%s/games/com.mojang/minecraftpe/options.txt", base_dir);
    snprintf(bpath, sizeof bpath, "%s/options_backup.txt", prof_dir);
    /* original values we replaced earlier ("key:value", "key:" = the line did not exist) */
    bak_n = 0;
    FILE *f = fopen(bpath, "r");
    if (f) {
        char line[160];
        while (fgets(line, sizeof line, f) && bak_n < GB_KEYS) {
            int n = s_len(line); while (n && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
            const char *c = s_find(line, ":"); if (!c) continue;
            int kl = (int)(c - line); if (kl <= 0 || kl >= 48) continue;
            s_cpy(bak_keys[bak_n], line, kl + 1); s_cpy(bak_vals[bak_n], c + 1, 48); bak_n++;
        }
        fclose(f);
    }
    OptKey k[GB_KEYS]; int nk = gboost_build(k);
    int any_set = 0; for (int i = 0; i < nk; i++) any_set |= k[i].set;
    if (!any_set && !bak_n) return;                   /* nothing to do and nothing to restore */
    opt_n = 0;
    f = fopen(path, "r");
    if (!f) { LOG("graphics boost: no options.txt yet (first start of the game?)"); return; }
    while (opt_n < OPT_LINES && fgets(opt_lines[opt_n], sizeof opt_lines[0], f)) {
        int n = s_len(opt_lines[opt_n]); while (n && (opt_lines[opt_n][n - 1] == '\n' || opt_lines[opt_n][n - 1] == '\r')) opt_lines[opt_n][--n] = 0;
        opt_n++;
    }
    fclose(f);
    int dirty = 0;
    gboost_changed = 0;
    for (int i = 0; i < nk; i++) {
        int b = bak_find(k[i].key), li = opt_find(k[i].key);
        if (k[i].set) {
            if (b < 0 && bak_n < GB_KEYS) {           /* remember the user's own value once */
                s_cpy(bak_keys[bak_n], k[i].key, 48);
                s_cpy(bak_vals[bak_n], li >= 0 ? opt_lines[li] + s_len(k[i].key) + 1 : "", 48);
                bak_n++;
            }
            /* render distance is only ever lowered: compare against the user's own value */
            if (s_eq(k[i].key, "gfx_viewdistance")) {
                int bi = bak_find(k[i].key);
                float own = bi >= 0 && bak_vals[bi][0] ? parse_f(bak_vals[bi]) : 1e9f;
                if (parse_f(k[i].val) > own) snprintf(k[i].val, sizeof k[i].val, "%s", bak_vals[bi]);
            }
            if (li < 0 || !s_eq(opt_lines[li] + s_len(k[i].key) + 1, k[i].val)) { opt_set(k[i].key, k[i].val); dirty = 1; }
            gboost_changed++;
        } else if (b >= 0) {                          /* option turned off: put the original back */
            if (bak_vals[b][0]) opt_set(k[i].key, bak_vals[b]);
            else if (li >= 0) { for (int j = li + 1; j < opt_n; j++) s_cpy(opt_lines[j - 1], opt_lines[j], sizeof opt_lines[0]); opt_n--; }
            for (int j = b + 1; j < bak_n; j++) { s_cpy(bak_keys[j - 1], bak_keys[j], 48); s_cpy(bak_vals[j - 1], bak_vals[j], 48); }
            bak_n--; dirty = 1;
        }
    }
    if (dirty) {
        snprintf(tmp, sizeof tmp, "%s.ember_tmp", path);
        f = fopen(tmp, "w");
        if (f) {
            for (int i = 0; i < opt_n; i++) { fputs(opt_lines[i], f); fputs("\n", f); }
            fclose(f);
            if (rename(tmp, path) != 0) { remove(tmp); LOG("graphics boost: could not replace options.txt"); }
        }
    }
    if (bak_n) {
        f = fopen(bpath, "w");
        if (f) { for (int i = 0; i < bak_n; i++) { char l[110]; snprintf(l, sizeof l, "%s:%s\n", bak_keys[i], bak_vals[i]); fputs(l, f); } fclose(f); }
    } else remove(bpath);
    LOG("graphics boost: %d game settings boosted, %d originals kept", gboost_changed, bak_n);
}

/* called from mod_init, before the game reads its options and creates the GL context */
static void opt_init(void) {
    opt_env();
    launcher_vsync(mods[M_UNCAP].on); launcher_vsync_last = mods[M_UNCAP].on;
    gboost_apply();
    for (int m = 0; m < M_COUNT; m++) opt_start_on[m] = mods[m].on;
}
/* these only take effect on the next game start: say so once when they change */
static int opt_hint_shown;
static void opt_update(void) {
    /* keep the launcher setting in step when the module is toggled while playing (takes effect next start) */
    if (mods[M_UNCAP].on != launcher_vsync_last) {
        launcher_vsync(mods[M_UNCAP].on); launcher_vsync_last = mods[M_UNCAP].on;
        if (launcher_vsync_changed) notify_c(NT_ALERT, mods[M_UNCAP].on ? "FPS Unlock: restart Minecraft to remove the 60 FPS cap" : "FPS Unlock off: restart Minecraft to cap at your refresh rate again", ACC);
        launcher_vsync_changed = 0;
    }
    static const int startup_only[] = {M_GLTHREAD, M_NOERR, M_GBOOST};
    for (unsigned i = 0; i < sizeof startup_only / sizeof *startup_only; i++) {
        int m = startup_only[i];
        if (mods[m].on != opt_start_on[m] && !(opt_hint_shown & (1 << i))) {
            char b[96]; snprintf(b, sizeof b, "%s: restart Minecraft to apply", mods[m].name);
            notify_c(NT_ALERT, b, ACC); opt_hint_shown |= 1 << i;
        }
    }
}

/* ---------------------------------------------------------------- Smooth Frames
 * Frames that arrive at uneven times look choppy even at a high average FPS: on a 60 Hz screen the compositor
 * shows some game frames and drops others, and rendering flat out starves the game's own threads (chunk loading,
 * ticks) on a small CPU. This paces frames to an exact, steady interval instead: sleep until just before the
 * frame is due, then wait out the last fraction of a millisecond precisely. */
static double sm_next;
static void smooth_pace(void) {
    if (!mods[M_SMOOTH].on) { sm_next = 0; return; }
    double frame = 1.0 / maxf(SV(M_SMOOTH, 0), 20), t = now_s();
    if (sm_next <= 0 || t >= sm_next || sm_next - t > frame * 1.5) { sm_next = (sm_next > 0 && t < sm_next + frame * 0.5 && t >= sm_next) ? sm_next + frame : t + frame; return; }
    double spin = SB(M_SMOOTH, 1) ? 0.0012 : 0;
    double wait = sm_next - t - spin;
#ifdef _WIN32
    if (wait > 0) plat_sleep_ns((long long)(wait * 1e9));
#else
    if (wait > 0) { struct timespec ts = {0, (long)(wait * 1e9)}; nanosleep(&ts, 0); }
#endif
    if (spin > 0) while (now_s() < sm_next) { }
    sm_next += frame;
}

/* ---------------------------------------------------------------- benchmark (dev command "bench <seconds>")
 * Besides the average it reports how even the frames are: the frame-time spread (standard deviation), the
 * average change from one frame to the next (jitter) and hitches (frames over twice the average frame time). */
static double bench_end, bench_start, bench_last, bench_sum, bench_sq, bench_jit; static int bench_frames;
static float bench_worst[8], bench_prev; static float bench_ft[4096]; static int bench_nft;
static void bench_begin(float secs) {
    bench_start = t_now; bench_end = t_now + secs; bench_frames = 0; bench_last = 0; bench_sum = bench_sq = bench_jit = 0; bench_prev = 0; bench_nft = 0;
    for (int i = 0; i < 8; i++) bench_worst[i] = 0;
}
static void bench_frame(void) {
    if (bench_end <= 0) return;
    double now = now_s();
    if (bench_last > 0) {
        float ft = (float)((now - bench_last) * 1000);
        bench_frames++; bench_sum += ft; bench_sq += (double)ft * ft;
        if (bench_prev > 0) bench_jit += absf(ft - bench_prev);
        bench_prev = ft;
        if (bench_nft < 4096) bench_ft[bench_nft++] = ft;
        for (int i = 0; i < 8; i++) if (ft > bench_worst[i]) { for (int j = 7; j > i; j--) bench_worst[j] = bench_worst[j - 1]; bench_worst[i] = ft; break; }
    }
    bench_last = now;
    if (t_now >= bench_end && bench_frames > 2) {
        double avg = bench_sum / bench_frames, sd = bench_sq / bench_frames - avg * avg; sd = sd > 0 ? __builtin_sqrt(sd) : 0;
        int hitch = 0; for (int i = 0; i < bench_nft; i++) if (bench_ft[i] > avg * 2) hitch++;
        float w = 0; for (int i = 0; i < 8; i++) w += bench_worst[i];
        LOG("bench: %.1f fps, frame %.2f ms, spread %.2f ms, jitter %.2f ms, hitches %d, worst-8 %.1f ms, smooth %s, ember %.3f ms/frame%s",
            1000 / avg, avg, sd, bench_jit / (bench_frames - 1), hitch, w / 8, mods[M_SMOOTH].on ? "on" : "off", overlay_avg, dev_pause ? " (paused)" : "");
        bench_end = 0;
    }
}

/* ================================================================ extra modules
 * Timers, input statistics, system monitors, alerts, screenshots, the FPS limiter and screen effects.
 * Everything here works from data the mod really has: input callbacks, the clock, /proc and /sys, and the frame. */

/* ---------------------------------------------------------------- alerts (toast + optional big banner) */
static char banner_msg[96]; static double banner_t = -100, flash_t = -100;
static void alert(const char *msg, int banner) {
    notify_c(NT_ALERT, msg, ACC);
    if (banner) { s_cpy(banner_msg, msg, sizeof banner_msg); banner_t = t_now; }
}
static void draw_alert_layer(void) {
    double fa = t_now - flash_t;
    if (fa < 0.35) rect(0, 0, SW, SH, alpha(0xFFFFFFFF, (float)(0.55 * (1 - fa / 0.35))));
    double age = t_now - banner_t;
    if (age > 4.5) return;
    float a = age < 0.3 ? (float)(age / 0.3) : age > 3.7 ? (float)((4.5 - age) / 0.8) : 1;
    float s = clampf(SH / 900.f, 0.7f, 2), ts = 28 * s;
    tst = &ts_gui;
    float tw = text_w(banner_msg, ts), w = tw + 80 * s, h = 68 * s, x = (SW - w) / 2, y = SH * 0.2f - (1 - ease(a)) * 24 * s;
    float sa = g_alpha; g_alpha *= a;
    shadow(x, y, w, h, 14 * s, 20 * s, 0x90000000);
    rrect(x, y, w, h, 14 * s, TC(TH_NOTIF_BG));
    grad_rect(x + 24 * s, y + h - 6 * s, w - 48 * s, 3 * s);
    text_ns(x + 40 * s, tcy(y, h - 4 * s, ts), banner_msg, ts, C_TEXT);
    g_alpha = sa;
}

/* ---------------------------------------------------------------- shared helpers */
typedef struct { double acc, start; int run; } Watch;
static double w_el(const Watch *w) { return w->acc + (w->run ? t_now - w->start : 0); }
static void w_toggle(Watch *w) { if (w->run) { w->acc += t_now - w->start; w->run = 0; } else { w->start = t_now; w->run = 1; } }
static void w_reset(Watch *w, int run) { w->acc = 0; w->start = t_now; w->run = run; }
static void fmt_dur(char *b, int cap, double sec, int tenths) {
    if (sec < 0) sec = 0;
    long t = (long)sec; long h = t / 3600, m = (t / 60) % 60, s = t % 60;
    if (tenths) { int d = (int)((sec - (double)t) * 10); if (h) snprintf(b, (size_t)cap, "%ld:%02ld:%02ld.%d", h, m, s, d); else snprintf(b, (size_t)cap, "%ld:%02ld.%d", m, s, d); }
    else if (h) snprintf(b, (size_t)cap, "%ld:%02ld:%02ld", h, m, s);
    else snprintf(b, (size_t)cap, "%ld:%02ld", m, s);
}
static void fmt_big(char *b, int cap, double v) {
    if (v < 1000) snprintf(b, (size_t)cap, "%d", (int)v);
    else if (v < 1e6) snprintf(b, (size_t)cap, "%.1fk", v / 1000);
    else snprintf(b, (size_t)cap, "%.2fM", v / 1e6);
}
static void fmt_rate(char *b, int cap, float bps, int bits) {
    if (bps < 0) { snprintf(b, (size_t)cap, "--"); return; }
    if (bits) { float v = bps * 8; if (v >= 1e6f) snprintf(b, (size_t)cap, "%.1f Mb/s", v / 1e6f); else snprintf(b, (size_t)cap, "%.0f kb/s", v / 1e3f); }
    else if (bps >= 1048576) snprintf(b, (size_t)cap, "%.1f MB/s", bps / 1048576);
    else snprintf(b, (size_t)cap, "%.0f KB/s", bps / 1024);
}
static void local_tm(struct tm *tm) { time_t t = time(0); localtime_r(&t, tm); }
/* text line plus a thin progress bar underneath */
static void hud_label_bar(int m, const char *str, float frac, col_t bc) {
    Sty s = get_sty(m);
    float bar = s.bar ? 3 * s.s : 0, bh = maxf(2, 3 * s.s), gap = 3 * s.s;
    float tw = text_w(str, s.ts), w = maxf(maxf(tw, 70 * s.s) + s.pad * 2 + bar, s.minw), h = s.ts + s.pad * 1.5f + bh + gap, x, y;
    hud_place(m, w, h, &x, &y);
    hud_box(x, y, w, h, &s);
    if (s.bar) rect(x + s.bw, y + h * 0.2f, 2 * s.s, h * 0.6f, s.acc);
    sty_text(align_x(x, w, tw, &s, bar), tcy(y, h - bh - gap, s.ts), str, &s, s.ts, s.text);
    float px = x + s.pad + bar, pw = w - s.pad * 2 - bar, py = y + h - s.pad * 0.7f - bh;
    rrect(px, py, pw, bh, bh / 2, alpha(s.text, 0.15f));
    if (frac > 0) rrect(px, py, maxf(bh, pw * clampf(frac, 0, 1)), bh, bh / 2, bc ? bc : s.acc);
}
/* multi-line box with an optional color per line (0 = text color) */
static void hud_lines_c(int m, char lines[][112], const col_t *cols, int n) {
    Sty s = get_sty(m);
    float w = 0, bar = s.bar ? 3 * s.s : 0;
    for (int i = 0; i < n; i++) w = maxf(w, text_w(lines[i], s.ts));
    w = maxf(w + s.pad * 2 + bar, s.minw);
    float h = s.lh * n + s.pad * 1.2f, x, y;
    hud_place(m, w, h, &x, &y);
    hud_box(x, y, w, h, &s);
    if (s.bar) rect(x + s.bw, y + h * 0.2f, 2 * s.s, h * 0.6f, s.acc);
    for (int i = 0; i < n; i++) {
        float tw = text_w(lines[i], s.ts);
        sty_text(align_x(x, w, tw, &s, bar), y + s.pad * 0.6f + s.lh * i + (s.lh - s.ts) * 0.5f - s.ts * 0.12f, lines[i], &s, s.ts, cols && cols[i] ? cols[i] : s.text);
    }
}
/* the same lines side by side */
static void hud_row_c(int m, char lines[][112], const col_t *cols, int n) {
    char b[112] = ""; int k = 0;
    for (int i = 0; i < n; i++) k += snprintf(b + k, sizeof b - (size_t)k, "%s%s", i ? "   " : "", lines[i]);
    (void)cols;
    hud_label(m, b);
}

/* ---------------------------------------------------------------- state */
static Watch sw, tmr, pomo;
static int tmr_done, pomo_phase, pomo_count;
static unsigned char prev_on[M_COUNT];
/* input statistics (the window thread only ever adds to in_*; we keep our own snapshots) */
static double apm_t[512]; static int apm_head, apm_n;
static unsigned key_freq[512], total_keys, total_clicks[2], click_base[2];
static float ms_speed, ms_peak, ms_dist_base, ms_last_dist, mv_last_dx, mv_last_dy; static int ms_scroll_base;
static float mv_x, mv_y, mv_tx[24], mv_ty[24]; static int mv_pos;
typedef struct { int key, n; double t; } KH;
static KH kh[16]; static int nkh;
static int afk_alerted;
static int goal_alerted;
static double cd_prev = -1, al_prev = -1; static int chime_last = -1;
static double break_next, lowfps_since = -1, lowfps_last = -1000;
static int bat_warned, bat_crit, bat_full;
static int temp_warned;

static const char *kh_name(int k) { return k == -1 ? "LMB" : k == -2 ? "RMB" : key_name(k); }
static void kh_push(int key) {
    if (SB(M_KEYHIST, 3) && nkh && kh[nkh - 1].key == key && t_now - kh[nkh - 1].t < SV(M_KEYHIST, 1)) { kh[nkh - 1].n++; kh[nkh - 1].t = t_now; return; }
    if (nkh == 16) { for (int i = 1; i < 16; i++) kh[i - 1] = kh[i]; nkh--; }
    kh[nkh].key = key; kh[nkh].n = 1; kh[nkh].t = t_now; nkh++;
}
static void apm_push(void) { apm_t[apm_head] = t_now; apm_head = (apm_head + 1) % 512; if (apm_n < 512) apm_n++; }
static int apm_now(void) { int c = 0; for (int i = 0; i < apm_n; i++) if (t_now - apm_t[(apm_head - 1 - i + 512) % 512] <= 60) c++; else break; return c; }

static int shot_req;
/* in-game key press (not in the menu). Returns 1 if a module used it */
static int extra_key(int k) {
    int used = 0;
    if (k > 0 && k < 512) { key_freq[k]++; total_keys++; apm_push(); }
    if (mods[M_KEYHIST].on && (!SB(M_KEYHIST, 4) || locked())) kh_push(k);
    if (k <= 0) return 0;
    if (mods[M_STOPWATCH].on) {
        if (k == SI(M_STOPWATCH, 2)) { w_toggle(&sw); used = 1; }
        if (k == SI(M_STOPWATCH, 3)) { w_reset(&sw, sw.run); used = 1; }
    }
    if (mods[M_TIMER].on) {
        if (k == SI(M_TIMER, 3)) { if (tmr_done) { w_reset(&tmr, 1); tmr_done = 0; } else w_toggle(&tmr); used = 1; }
        if (k == SI(M_TIMER, 4)) { w_reset(&tmr, 0); tmr_done = 0; used = 1; }
    }
    if (mods[M_POMO].on && k == SI(M_POMO, 4)) { w_toggle(&pomo); used = 1; }
    if (mods[M_MOUSE].on && k == SI(M_MOUSE, 4)) { ms_dist_base = in_dist; ms_scroll_base = in_scroll; ms_peak = 0; used = 1; }
    if (mods[M_CLICKS].on && k == SI(M_CLICKS, 3)) { click_base[0] = total_clicks[0]; click_base[1] = total_clicks[1]; used = 1; }
    if (mods[M_SHOT].on && k == SI(M_SHOT, 0)) { shot_req = 1; used = 1; }
    return used;
}
static void extra_click(int b) {
    if (b < 0 || b > 1) return;
    total_clicks[b]++; apm_push();
    if (mods[M_KEYHIST].on && SB(M_KEYHIST, 2)) kh_push(-1 - b);
}

/* ---------------------------------------------------------------- system readers */
static float net_down = -1, net_up = -1, wifi_dbm = 0, wifi_q = -1; static double net_rx, net_tx, net_t;
static float temp_cpu = -1000, temp_gpu = -1000; static char hw_cpu[80], hw_gpu[80]; static int hw_scanned;
static char si_cpu[80], si_kernel[64]; static int si_threads; static float si_uptime, si_load[3]; static int si_read;
static float proc_cpu = -1, proc_mem = -1; static int proc_threads; static long long proc_ticks; static double proc_t;
static void read_line(const char *path, char *out, int cap) {
    out[0] = 0;
    if (!read_file(path, out, cap)) return;
    for (int i = 0; out[i]; i++) if (out[i] == '\n') { out[i] = 0; break; }
}
static void sample_net(void) {
#ifdef _WIN32
    long long rx, tx;
    if (!plat_net_bytes(&rx, &tx)) return;
    double t = now_s();
    if (net_t > 0 && t > net_t && rx >= net_rx && tx >= net_tx) { net_down = (float)((rx - net_rx) / (t - net_t)); net_up = (float)((tx - net_tx) / (t - net_t)); }
    net_rx = (double)rx; net_tx = (double)tx; net_t = t; wifi_q = -1;
    return;
#elif defined(EMBER_ANDROID)
    long long arx, atx;
    double at;
    if (!and_net_bytes(&arx, &atx, &at) || at == net_t) return;
    if (net_t > 0 && at > net_t && arx >= net_rx && atx >= net_tx) { net_down = (float)((arx - net_rx) / (at - net_t)); net_up = (float)((atx - net_tx) / (at - net_t)); }
    net_rx = (double)arx; net_tx = (double)atx; net_t = at; wifi_q = -1;
    return;
#endif
#ifndef _WIN32
    static char buf[4096];
    if (!read_file("/proc/net/dev", buf, sizeof buf)) return;
    long long rx = 0, tx = 0;
    const char *p = buf;
    for (int line = 0; *p; line++) {
        const char *e = p; while (*e && *e != '\n') e++;
        if (line >= 2) {
            const char *c = p; while (c < e && *c != ':') c++;
            if (c < e) {
                const char *n = p; while (*n == ' ') n++;
                int lo = (c - n == 2 && n[0] == 'l' && n[1] == 'o');
                const char *q = c + 1; long long v[16];
                for (int i = 0; i < 16; i++) v[i] = parse_ll(&q);
                if (!lo) { rx += v[0]; tx += v[8]; }
            }
        }
        p = *e ? e + 1 : e;
    }
    double t = now_s();
    if (net_t > 0 && t > net_t && rx >= net_rx && tx >= net_tx) { net_down = (float)((rx - net_rx) / (t - net_t)); net_up = (float)((tx - net_tx) / (t - net_t)); }
    net_rx = (double)rx; net_tx = (double)tx; net_t = t;
    wifi_q = -1;
    if (read_file("/proc/net/wireless", buf, sizeof buf)) {
        const char *q = buf; int line = 0;
        while (*q && line < 2) { if (*q == '\n') line++; q++; }
        const char *c = q; while (*c && *c != ':' && *c != '\n') c++;
        if (*c == ':') {
            c++; parse_ll(&c);                 /* status */
            while (*c == ' ') c++;
            float ql = parse_f(c); while (*c && *c != ' ') c++;
            while (*c == ' ') c++;
            wifi_dbm = parse_f(c); wifi_q = clampf(ql / 70.f * 100, 0, 100);
        }
    }
#endif
}
static int name_is(const char *n, const char *const *list, int k) { for (int i = 0; i < k; i++) if (s_eq(n, list[i])) return 1; return 0; }
static void hw_scan(void) {
    static const char *const cpus[] = {"k10temp", "coretemp", "zenpower", "cpu_thermal", "soc_thermal"};
    static const char *const gpus[] = {"amdgpu", "radeon", "nouveau", "i915", "xe"};
    char n[64], acpi[80] = "";
    hw_cpu[0] = hw_gpu[0] = 0;
    for (int i = 0; i < 24; i++) {
        char p[80]; snprintf(p, sizeof p, "/sys/class/hwmon/hwmon%d/name", i);
        read_line(p, n, sizeof n); if (!n[0]) continue;
        snprintf(p, sizeof p, "/sys/class/hwmon/hwmon%d/temp1_input", i);
        if (!hw_cpu[0] && name_is(n, cpus, 5)) s_cpy(hw_cpu, p, sizeof hw_cpu);
        else if (!hw_gpu[0] && name_is(n, gpus, 5)) s_cpy(hw_gpu, p, sizeof hw_gpu);
        else if (!acpi[0] && s_eq(n, "acpitz")) s_cpy(acpi, p, sizeof acpi);
    }
    if (!hw_cpu[0]) s_cpy(hw_cpu, acpi[0] ? acpi : "/sys/class/thermal/thermal_zone0/temp", sizeof hw_cpu);
    hw_scanned = 1;
}
static void sample_temps(void) {
#ifdef _WIN32
    temp_cpu = temp_gpu = -1000; return;   /* Windows only exposes temperatures to admin WMI queries */
#endif
#ifndef _WIN32
    if (!hw_scanned) hw_scan();
    char b[32];
    temp_cpu = -1000; temp_gpu = -1000;
    if (hw_cpu[0] && read_file(hw_cpu, b, sizeof b)) temp_cpu = parse_f(b) / 1000;
    if (hw_gpu[0] && read_file(hw_gpu, b, sizeof b)) temp_gpu = parse_f(b) / 1000;
#endif
}
static void sample_sysinfo(void) {
#ifdef _WIN32
    if (!si_read) { plat_cpu_name(si_cpu, sizeof si_cpu); si_threads = plat_cpu_threads(); plat_os_version(si_kernel, sizeof si_kernel); si_read = 1; }
    si_uptime = plat_uptime();
    return;
#endif
#ifndef _WIN32
    static char buf[4096]; char b[128];
    if (!si_read) {
        if (read_file("/proc/cpuinfo", buf, sizeof buf)) {
            const char *m = s_find(buf, "model name");
            if (m) { m = s_find(m, ":"); if (m) { m++; while (*m == ' ') m++; int i = 0; while (m[i] && m[i] != '\n' && i < 79) { si_cpu[i] = m[i]; i++; } si_cpu[i] = 0; } }
        }
#ifdef EMBER_ANDROID
        if (!si_cpu[0]) and_soc_name(si_cpu, sizeof si_cpu);
#endif
        read_line("/sys/devices/system/cpu/present", b, sizeof b);
        const char *d = s_find(b, "-"); si_threads = d ? (int)parse_f(d + 1) + 1 : 1;
        read_line("/proc/sys/kernel/osrelease", si_kernel, sizeof si_kernel);
        si_read = 1;
    }
    if (read_file("/proc/uptime", b, sizeof b)) si_uptime = parse_f(b);
    if (read_file("/proc/loadavg", b, sizeof b)) { const char *p = b; for (int i = 0; i < 3; i++) { si_load[i] = parse_f(p); while (*p && *p != ' ') p++; while (*p == ' ') p++; } }
#endif
}
static void sample_proc(void) {
#ifdef _WIN32
    long long ticks;
    if (plat_proc_cpu_ticks(&ticks)) {
        double t = now_s();
        if (proc_t > 0 && t > proc_t) proc_cpu = (float)((ticks - proc_ticks) / 100.0 / (t - proc_t) * 100);
        proc_ticks = ticks; proc_t = t;
    }
    proc_mem = plat_proc_mem_mb(); proc_threads = plat_proc_threads();
    return;
#endif
#ifndef _WIN32
    static char buf[2048];
    if (read_file("/proc/self/stat", buf, sizeof buf)) {
        const char *p = buf, *r = 0;
        for (const char *c = buf; *c; c++) if (*c == ')') r = c;
        if (r) {
            p = r + 2;
            long long f[20];
            for (int i = 0; i < 20; i++) { while (*p == ' ') p++; if (*p >= '0' && *p <= '9') f[i] = parse_ll(&p); else { f[i] = 0; while (*p && *p != ' ') p++; } }
            long long ticks = f[11] + f[12];               /* utime + stime (fields 14 and 15) */
            proc_threads = (int)f[17];
            double t = now_s();
            if (proc_t > 0 && t > proc_t) proc_cpu = (float)((ticks - proc_ticks) / 100.0 / (t - proc_t) * 100);
            proc_ticks = ticks; proc_t = t;
        }
    }
    if (read_file("/proc/self/status", buf, sizeof buf)) { const char *r = s_find(buf, "VmRSS:"); if (r) { r += 6; proc_mem = (float)parse_ll(&r) / 1024.f; } }
#endif
}

/* ---------------------------------------------------------------- screenshot (PNG written with stored deflate blocks) */
static unsigned crc_table[256]; static int crc_ready;
static unsigned crc_upd(unsigned c, const unsigned char *b, int n) {
    if (!crc_ready) { for (unsigned i = 0; i < 256; i++) { unsigned k = i; for (int j = 0; j < 8; j++) k = k & 1 ? 0xEDB88320u ^ (k >> 1) : k >> 1; crc_table[i] = k; } crc_ready = 1; }
    for (int i = 0; i < n; i++) c = crc_table[(c ^ b[i]) & 0xFF] ^ (c >> 8);
    return c;
}
static void put32(unsigned char *p, unsigned v) { p[0] = (unsigned char)(v >> 24); p[1] = (unsigned char)(v >> 16); p[2] = (unsigned char)(v >> 8); p[3] = (unsigned char)v; }
static void png_chunk(FILE *f, const char *type, const unsigned char *d, int n) {
    unsigned char h[8]; put32(h, (unsigned)n); memcpy(h + 4, type, 4);
    fwrite(h, 1, 8, f); if (n) fwrite(d, 1, (size_t)n, f);
    unsigned c = crc_upd(0xFFFFFFFFu, h + 4, 4); c = crc_upd(c, d, n) ^ 0xFFFFFFFFu;
    unsigned char t[4]; put32(t, c); fwrite(t, 1, 4, f);
}
static void take_screenshot(void) {
    shot_req = 0;
    int w = (int)SW, h = (int)SH;
    if (w <= 0 || h <= 0 || w > 8192) return;
    char dir[480], path[560], name[64];
    if (SI(M_SHOT, 2) == 1) { home_path("Pictures", dir, sizeof dir); mkdir(dir, 0755); s_cpy(dir + s_len(dir), "/Ember", sizeof dir - (size_t)s_len(dir)); }
    else snprintf(dir, sizeof dir, "%s/screenshots", prof_dir);
    mkdir(dir, 0755);
    struct tm tm; local_tm(&tm);
    snprintf(name, sizeof name, "ember_%04d-%02d-%02d_%02d-%02d-%02d.png", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec);
    snprintf(path, sizeof path, "%s/%s", dir, name);
    FILE *f = fopen(path, "wb");
    if (!f && SI(M_SHOT, 2) == 1) {   /* no access to Pictures: fall back to the Ember folder */
        snprintf(dir, sizeof dir, "%s/screenshots", prof_dir); mkdir(dir, 0755);
        snprintf(path, sizeof path, "%s/%s", dir, name); f = fopen(path, "wb");
    }
    if (!f) { notify(NT_ERROR, "Screenshot failed: could not write the file"); return; }
    flush(); read_begin();
    static unsigned char px[8192 * 4], row[5 + 1 + 8192 * 3];
    static const unsigned char sig[8] = {0x89, 'P', 'N', 'G', 13, 10, 26, 10};
    fwrite(sig, 1, 8, f);
    unsigned char ih[13]; put32(ih, (unsigned)w); put32(ih + 4, (unsigned)h); ih[8] = 8; ih[9] = 2; ih[10] = ih[11] = ih[12] = 0;
    png_chunk(f, "IHDR", ih, 13);
    unsigned a1 = 1, a2 = 0; int rl = 1 + w * 3;
    for (int yy = 0; yy < h; yy++) {
        glReadPixels(0, h - 1 - yy, w, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
        int o = 0;
        if (yy == 0) { row[o++] = 0x78; row[o++] = 0x01; }       /* zlib header */
        row[o++] = yy == h - 1 ? 1 : 0;                          /* stored block, final on the last row */
        row[o++] = (unsigned char)rl; row[o++] = (unsigned char)(rl >> 8);
        row[o++] = (unsigned char)~rl; row[o++] = (unsigned char)(~rl >> 8);
        int d0 = o;
        row[o++] = 0;                                            /* filter: none */
        for (int x = 0; x < w; x++) { row[o++] = px[x * 4]; row[o++] = px[x * 4 + 1]; row[o++] = px[x * 4 + 2]; }
        for (int i = d0; i < o; i++) { a1 = (a1 + row[i]) % 65521; a2 = (a2 + a1) % 65521; }
        if (yy == h - 1) { put32(row + o, (a2 << 16) | a1); o += 4; }
        png_chunk(f, "IDAT", row, o);
    }
    png_chunk(f, "IEND", 0, 0);
    fclose(f);
    if (SB(M_SHOT, 3)) flash_t = t_now;
    if (SB(M_SHOT, 4)) { char b[96]; snprintf(b, sizeof b, "Screenshot saved: %s", name); notify_c(NT_ALERT, b, ACC); }
    LOG("screenshot saved to %s", path);
}

/* ---------------------------------------------------------------- FPS limiter (sleeps on the render thread) */
static double lim_next;
static void fps_limit(void) {
    if (!mods[M_LIMIT].on) { lim_next = 0; return; }
    float cap = SB(M_LIMIT, 1) && !locked() ? SV(M_LIMIT, 2) : SV(M_LIMIT, 0);
    double frame = 1.0 / maxf(cap, 5), t = now_s();
    if (lim_next <= 0 || t - lim_next > frame || lim_next - t > frame) { lim_next = t + frame; return; }
    double wait = lim_next - t;
#ifdef _WIN32
    if (wait > 0) plat_sleep_ns((long long)(wait * 1e9));
#else
    if (wait > 0) { struct timespec ts = {0, (long)(wait * 1e9)}; nanosleep(&ts, 0); }
#endif
    lim_next += frame;
}

/* ---------------------------------------------------------------- per-frame logic */
static void on_enable(int m) {
    switch (m) {
    case M_STOPWATCH: w_reset(&sw, SB(M_STOPWATCH, 4)); break;
    case M_TIMER: w_reset(&tmr, SB(M_TIMER, 5)); tmr_done = 0; break;
    case M_POMO: w_reset(&pomo, 1); pomo_phase = 0; pomo_count = 0; break;
    case M_BREAK: break_next = t_now + SV(M_BREAK, 0) * 60; break;
    case M_GOAL: goal_alerted = (t_now - t_start) >= SV(M_GOAL, 1) * 60; break;
    case M_LOWFPS: lowfps_since = -1; break;
    case M_BATALERT: bat_warned = bat_crit = bat_full = 0; break;
    case M_TEMP: temp_warned = 0; break;
    case M_COUNTDOWN: cd_prev = -1; break;
    case M_ALARM: al_prev = -1; break;
    }
}
static double secs_until(int hh, int mm) {
    struct tm tm; local_tm(&tm);
    double now = tm.tm_hour * 3600 + tm.tm_min * 60 + tm.tm_sec, tgt = hh * 3600 + mm * 60;
    double d = tgt - now; if (d <= 0) d += 86400;
    return d;
}
static double sys_t;
static void extra_update(void) {
    for (int m = M_FIRSTMOD; m < M_COUNT; m++) { if (mods[m].on && !prev_on[m]) on_enable(m); prev_on[m] = (unsigned char)mods[m].on; }
    char b[112];
    /* timer */
    if (mods[M_TIMER].on) {
        double total = SV(M_TIMER, 1) * 60 + SV(M_TIMER, 2);
        if (!tmr_done && total > 0 && w_el(&tmr) >= total) {
            if (SB(M_TIMER, 6)) { snprintf(b, sizeof b, "%s finished", mods[M_TIMER].s[0].str[0] ? mods[M_TIMER].s[0].str : "Timer"); alert(b, 1); }
            if (SB(M_TIMER, 8)) w_reset(&tmr, 1); else { tmr_done = 1; tmr.acc = total; tmr.run = 0; }
        }
    }
    /* pomodoro */
    if (mods[M_POMO].on) {
        double len = (pomo_phase == 0 ? SV(M_POMO, 0) : pomo_phase == 1 ? SV(M_POMO, 1) : SV(M_POMO, 2)) * 60;
        if (w_el(&pomo) >= len) {
            if (pomo_phase == 0) { pomo_count++; pomo_phase = pomo_count % (int)SV(M_POMO, 3) == 0 ? 2 : 1; }
            else pomo_phase = 0;
            w_reset(&pomo, 1);
            if (SB(M_POMO, 5)) alert(pomo_phase == 0 ? "Break over - back to focus" : pomo_phase == 2 ? "Focus done - take a long break" : "Focus done - take a short break", 1);
        }
    }
    /* mouse */
    float dd = in_dist - ms_last_dist; ms_last_dist = in_dist;
    float sp = dt > 0 ? dd / dt : 0;
    ms_speed = approach(ms_speed, sp, dt, 8);
    if (ms_speed > ms_peak) ms_peak = ms_speed;
    if (mods[M_MVIS].on) {
        float dx = in_dx - mv_last_dx, dy = in_dy - mv_last_dy; mv_last_dx = in_dx; mv_last_dy = in_dy;
        float k = SV(M_MVIS, 1) / 1500.f, tx = dt > 0 ? dx / dt * k : 0, ty = dt > 0 ? dy / dt * k : 0;
        float l = tx * tx + ty * ty; if (l > 1) { l = 1 / __builtin_sqrtf(l); tx *= l; ty *= l; }
        mv_x = approach(mv_x, tx, dt, SV(M_MVIS, 3)); mv_y = approach(mv_y, ty, dt, SV(M_MVIS, 3));
        mv_tx[mv_pos] = mv_x; mv_ty[mv_pos] = mv_y; mv_pos = (mv_pos + 1) % 24;
    } else { mv_last_dx = in_dx; mv_last_dy = in_dy; }
    /* AFK */
    double idle = t_now - (in_last_t > 0 ? in_last_t : t_start);
    if (idle < 1) afk_alerted = 0;
    if (mods[M_AFK].on && SV(M_AFK, 2) > 0 && !afk_alerted && idle >= SV(M_AFK, 2) * 60) {
        snprintf(b, sizeof b, "You have been AFK for %d minutes", (int)SV(M_AFK, 2)); alert(b, 1); afk_alerted = 1;
    }
    /* goal */
    if (mods[M_GOAL].on && SB(M_GOAL, 3) && !goal_alerted && t_now - t_start >= SV(M_GOAL, 1) * 60) {
        snprintf(b, sizeof b, "Play goal reached: %d minutes", (int)SV(M_GOAL, 1)); alert(b, 1); goal_alerted = 1;
    }
    /* event countdown and alarm: fire when the remaining time wraps around (target passed) */
    if (mods[M_COUNTDOWN].on) {
        double d = secs_until(SI(M_COUNTDOWN, 1), SI(M_COUNTDOWN, 2));
        if (cd_prev >= 0 && d > cd_prev + 600 && SB(M_COUNTDOWN, 4)) { snprintf(b, sizeof b, "%s is starting now", mods[M_COUNTDOWN].s[0].str[0] ? mods[M_COUNTDOWN].s[0].str : "Event"); alert(b, 1); }
        cd_prev = d;
    }
    if (mods[M_ALARM].on) {
        double d = secs_until(SI(M_ALARM, 0), SI(M_ALARM, 1));
        if (al_prev >= 0 && d > al_prev + 600) alert(mods[M_ALARM].s[2].str[0] ? mods[M_ALARM].s[2].str : "Alarm", SB(M_ALARM, 3));
        al_prev = d;
    }
    /* hourly chime */
    if (mods[M_CHIME].on) {
        struct tm tm; local_tm(&tm);
        int per = SI(M_CHIME, 0) == 0 ? 60 : SI(M_CHIME, 0) == 1 ? 30 : 15, stamp = tm.tm_yday * 1440 + tm.tm_hour * 60 + tm.tm_min;
        if (tm.tm_min % per == 0 && stamp != chime_last) {
            if (chime_last >= 0) { snprintf(b, sizeof b, "It's %02d:%02d", tm.tm_hour, tm.tm_min); alert(b, SB(M_CHIME, 1)); }
            chime_last = stamp;
        } else if (chime_last < 0) chime_last = stamp - 1;
    }
    /* break reminder */
    if (mods[M_BREAK].on && t_now >= break_next) {
        alert(mods[M_BREAK].s[1].str[0] ? mods[M_BREAK].s[1].str : "Time for a break", SB(M_BREAK, 2));
        break_next = t_now + SV(M_BREAK, 0) * 60;
    }
    /* low FPS */
    if (mods[M_LOWFPS].on && fps_val > 0) {
        if (fps_val < SV(M_LOWFPS, 0)) {
            if (lowfps_since < 0) lowfps_since = t_now;
            if (t_now - lowfps_since >= SV(M_LOWFPS, 1) && t_now - lowfps_last >= SV(M_LOWFPS, 2)) {
                snprintf(b, sizeof b, "Low FPS: %d", (int)(fps_val + 0.5f)); alert(b, SB(M_LOWFPS, 3)); lowfps_last = t_now;
            }
        } else lowfps_since = -1;
    }
    /* battery */
    if (mods[M_BATALERT].on && bat_pct >= 0) {
        if (bat_chg) { bat_warned = bat_crit = 0; if (SB(M_BATALERT, 2) && !bat_full && bat_pct >= 99.5f) { alert("Battery is full", 0); bat_full = 1; } }
        else {
            bat_full = 0;
            if (!bat_crit && bat_pct <= SV(M_BATALERT, 1)) { snprintf(b, sizeof b, "Battery critical: %d%%", (int)bat_pct); alert(b, SB(M_BATALERT, 3)); bat_crit = bat_warned = 1; }
            else if (!bat_warned && bat_pct <= SV(M_BATALERT, 0)) { snprintf(b, sizeof b, "Battery low: %d%%", (int)bat_pct); alert(b, SB(M_BATALERT, 3)); bat_warned = 1; }
        }
    }
    /* system readers, once a second while something needs them */
    if (t_now - sys_t >= 1) {
        sys_t = t_now;
        if (mods[M_NET].on) sample_net();
        if (mods[M_TEMP].on) sample_temps();
        if (mods[M_SYSINFO].on) sample_sysinfo();
        if (mods[M_PROC].on) sample_proc();
        if (mods[M_TEMP].on && SB(M_TEMP, 4)) {
            float hot = maxf(temp_cpu, temp_gpu), lim = SV(M_TEMP, 3);
            if (!temp_warned && hot > -999 && hot >= lim) { snprintf(b, sizeof b, "%s is running hot: %dC", temp_cpu >= temp_gpu ? "CPU" : "GPU", (int)hot); alert(b, 0); temp_warned = 1; }
            else if (temp_warned && hot < lim - 5) temp_warned = 0;
        }
    }
}

/* ---------------------------------------------------------------- HUD drawers */
static const char *label_or(int m, int i, const char *d) { return mods[m].s[i].str[0] ? mods[m].s[i].str : d; }
static void hud_stopwatch(void) {
    char t[32], b[80]; fmt_dur(t, sizeof t, w_el(&sw), SB(M_STOPWATCH, 1));
    snprintf(b, sizeof b, "%s%s%s%s", mods[M_STOPWATCH].s[0].str, mods[M_STOPWATCH].s[0].str[0] ? " " : "", t, sw.run ? "" : "  ||");
    hud_label(M_STOPWATCH, b);
}
static void hud_timer(void) {
    double total = SV(M_TIMER, 1) * 60 + SV(M_TIMER, 2), left = total - w_el(&tmr);
    char t[32], b[80]; fmt_dur(t, sizeof t, left < 0 ? 0 : left + (tmr.run ? 0.999 : 0), 0);
    snprintf(b, sizeof b, "%s%s%s%s", mods[M_TIMER].s[0].str, mods[M_TIMER].s[0].str[0] ? " " : "", tmr_done ? "Done!" : t, !tmr.run && !tmr_done ? "  ||" : "");
    int blink = tmr_done && ((long)(t_now * 2.5) & 1);
    if (SB(M_TIMER, 7)) hud_label_bar(M_TIMER, b, total > 0 ? (float)(left / total) : 0, tmr_done ? bad_col() : 0);
    else hud_label_c(M_TIMER, b, blink ? bad_col() : 0);
}
static void hud_pomo(void) {
    double len = (pomo_phase == 0 ? SV(M_POMO, 0) : pomo_phase == 1 ? SV(M_POMO, 1) : SV(M_POMO, 2)) * 60, left = len - w_el(&pomo);
    char t[32], b[80]; fmt_dur(t, sizeof t, left + (pomo.run ? 0.999 : 0), 0);
    snprintf(b, sizeof b, "%s %s  #%d%s", pomo_phase == 0 ? "Focus" : pomo_phase == 1 ? "Break" : "Long break", t, pomo_count + (pomo_phase == 0), pomo.run ? "" : "  ||");
    if (SB(M_POMO, 6)) hud_label_bar(M_POMO, b, (float)(1 - left / len), pomo_phase ? good_col() : 0);
    else hud_label(M_POMO, b);
}
static void hud_keyhist(void) {
    Sty s = get_sty(M_KEYHIST);
    int want = (int)SV(M_KEYHIST, 0); float fade = SV(M_KEYHIST, 1);
    int idx[16], n = 0;
    for (int i = nkh - 1; i >= 0 && n < want; i--) if (t_now - kh[i].t < fade + 0.4 || edit_mode) idx[n++] = i;
    char lab[16][40];
    float chip_h = s.ts + s.pad * 1.2f, gap = 3 * s.s, w = 0;
    int demo = n == 0 && edit_mode;
    if (demo) { s_cpy(lab[0], "W", 40); s_cpy(lab[1], "Space x2", 40); s_cpy(lab[2], "LMB", 40); n = 3; }
    else for (int k = 0; k < n; k++) { KH *e = &kh[idx[k]]; if (e->n > 1) snprintf(lab[k], 40, "%s x%d", kh_name(e->key), e->n); else s_cpy(lab[k], kh_name(e->key), 40); }
    if (!n) { mods[M_KEYHIST].bw = 0; return; }
    for (int k = 0; k < n; k++) w = maxf(w, text_w(lab[k], s.ts) + s.pad * 2);
    w = maxf(w, s.minw);
    float h = n * chip_h + (n - 1) * gap, x, y;
    hud_place(M_KEYHIST, w, h, &x, &y);
    int top = SB(M_KEYHIST, 5);
    for (int k = 0; k < n; k++) {
        float a = demo ? 1 : clampf((float)((fade + 0.4 - (t_now - kh[idx[k]].t)) / 0.4), 0, 1);
        int slot = top ? k : n - 1 - k;
        float cy = y + slot * (chip_h + gap), tw = text_w(lab[k], s.ts), cw = tw + s.pad * 2;
        float cx = s.align == 1 ? x + (w - cw) / 2 : s.align == 2 ? x + w - cw : (anchor_of(STY(M_KEYHIST, SS_ANCHX).v, mods[M_KEYHIST].x) == 2 ? x + w - cw : x);
        float sa = g_alpha; g_alpha *= a;
        hud_box(cx, cy, cw, chip_h, &s);
        sty_text(cx + s.pad, tcy(cy, chip_h, s.ts), lab[k], &s, s.ts, k == 0 && !demo && t_now - kh[idx[0]].t < 0.15 ? s.acc : s.text);
        g_alpha = sa;
    }
}
static void hud_mouse(void) {
    char l[4][112]; int n = 0;
    char a[32];
    if (SB(M_MOUSE, 0)) { fmt_big(a, sizeof a, ms_speed); snprintf(l[n++], 112, MOUSE_WORD " %s/s", a); }
    if (SB(M_MOUSE, 1)) { fmt_big(a, sizeof a, in_dist - ms_dist_base); snprintf(l[n++], 112, "Distance %s", a); }
    if (SB(M_MOUSE, 2)) snprintf(l[n++], 112, "Scrolls %d", in_scroll - ms_scroll_base);
    if (SB(M_MOUSE, 3)) { fmt_big(a, sizeof a, ms_peak); snprintf(l[n++], 112, "Peak %s/s", a); }
    if (!n) snprintf(l[n++], 112, "Mouse");
    hud_lines_c(M_MOUSE, l, 0, n);
}
static void hud_apm(void) {
    char l[4][112]; int n = 0;
    if (SB(M_APM, 0)) snprintf(l[n++], 112, "APM %d", apm_now());
    if (SB(M_APM, 1)) snprintf(l[n++], 112, "Keys %u", total_keys);
    if (SB(M_APM, 2)) snprintf(l[n++], 112, "Clicks %u", total_clicks[0] + total_clicks[1]);
    if (SB(M_APM, 3)) { int best = 0; for (int k = 1; k < 512; k++) if (key_freq[k] > key_freq[best]) best = k; snprintf(l[n++], 112, "Top key %s", key_freq[best] ? key_name(best) : "-"); }
    if (!n) snprintf(l[n++], 112, "Input");
    hud_lines_c(M_APM, l, 0, n);
}
static void hud_afk(void) {
    double idle = t_now - (in_last_t > 0 ? in_last_t : t_start);
    if (idle < SV(M_AFK, 1) && !edit_mode) { mods[M_AFK].bw = 0; return; }
    char t[32], b[80]; fmt_dur(t, sizeof t, idle, 0);
    snprintf(b, sizeof b, "%s %s", label_or(M_AFK, 0, "AFK"), t);
    hud_label(M_AFK, b);
}
static void hud_clicks(void) {
    char b[80]; int l = SB(M_CLICKS, 1), r = SB(M_CLICKS, 2);
    unsigned a = total_clicks[0] - click_base[0], c = total_clicks[1] - click_base[1];
    const char *lb = mods[M_CLICKS].s[0].str;
    if (l && r) snprintf(b, sizeof b, "%s%s%u | %u", lb, lb[0] ? " " : "", a, c);
    else snprintf(b, sizeof b, "%s%s%u", lb, lb[0] ? " " : "", l ? a : r ? c : a + c);
    hud_label(M_CLICKS, b);
}
static void hud_goal(void) {
    double goal = SV(M_GOAL, 1) * 60, el = t_now - t_start;
    char t[32], g[32], b[96]; fmt_dur(t, sizeof t, el, 0); fmt_dur(g, sizeof g, goal, 0);
    float f = (float)(el / goal);
    if (SB(M_GOAL, 2)) snprintf(b, sizeof b, "%s %s / %s  %d%%", label_or(M_GOAL, 0, "Goal"), t, g, (int)(minf(f, 9.99f) * 100));
    else snprintf(b, sizeof b, "%s %s / %s", label_or(M_GOAL, 0, "Goal"), t, g);
    hud_label_bar(M_GOAL, b, f, f >= 1 ? good_col() : 0);
}
static void hud_countdown(void) {
    double d = secs_until(SI(M_COUNTDOWN, 1), SI(M_COUNTDOWN, 2));
    char t[32], b[96];
    if (SB(M_COUNTDOWN, 3)) fmt_dur(t, sizeof t, d, 0);
    else { long m = (long)(d / 60) + 1; snprintf(t, sizeof t, "%ldh %02ldm", m / 60, m % 60); }
    snprintf(b, sizeof b, "%s in %s", label_or(M_COUNTDOWN, 0, "Event"), t);
    hud_label(M_COUNTDOWN, b);
}
static void hud_calendar(void) {
    static const char *const mn[] = {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};
    static const char *const wm[] = {"Mo", "Tu", "We", "Th", "Fr", "Sa", "Su"}, *const ws[] = {"Su", "Mo", "Tu", "We", "Th", "Fr", "Sa"};
    Sty s = get_sty(M_CALENDAR);
    struct tm tm; local_tm(&tm);
    int year = tm.tm_year + 1900, mon = tm.tm_mon, monday = SB(M_CALENDAR, 0);
    static const int dm[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int dim = dm[mon] + (mon == 1 && ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0));
    int first = ((tm.tm_wday - (tm.tm_mday - 1)) % 7 + 7) % 7;     /* weekday of the 1st, 0 = Sunday */
    int col0 = monday ? (first + 6) % 7 : first, rows = (col0 + dim + 6) / 7;
    float ts = s.ts * 0.8f, cw = ts * 2.1f, ch = ts * 1.6f, title = SB(M_CALENDAR, 1) ? s.ts * 1.7f : 0;
    float w = cw * 7 + s.pad * 2, h = title + ch * (rows + 1) + s.pad * 1.6f, x, y;
    hud_place(M_CALENDAR, w, h, &x, &y);
    hud_box(x, y, w, h, &s);
    float gx = x + s.pad, gy = y + s.pad * 0.8f;
    if (title > 0) { char b[40]; snprintf(b, sizeof b, "%s %d", mn[mon], year); sty_text(gx + 2 * s.s, tcy(gy, title, s.ts), b, &s, s.ts, s.acc); gy += title; }
    for (int c = 0; c < 7; c++) { const char *d = monday ? wm[c] : ws[c]; text_ns(gx + c * cw + (cw - text_w(d, ts)) / 2, tcy(gy, ch, ts), d, ts, alpha(s.text, 0.5f)); }
    gy += ch;
    for (int d = 1; d <= dim; d++) {
        int i = col0 + d - 1, r = i / 7, c = i % 7;
        float cx = gx + c * cw, cy = gy + r * ch;
        int weekend = monday ? c >= 5 : (c == 0 || c == 6);
        char b[4]; snprintf(b, sizeof b, "%d", d);
        col_t tc = SB(M_CALENDAR, 2) && weekend ? alpha(s.acc2, 0.9f) : s.text;
        if (d == tm.tm_mday) { rrect(cx + cw * 0.08f, cy + ch * 0.06f, cw * 0.84f, ch * 0.88f, ch * 0.3f, s.acc); tc = 0xFF111318; }
        text_ns(cx + (cw - text_w(b, ts)) / 2, tcy(cy, ch, ts), b, ts, tc);
    }
}
static void hud_note(void) {
    char l[5][112]; col_t c[5] = {0}; int n = 0; Sty s = get_sty(M_NOTE);
    if (SB(M_NOTE, 5) && mods[M_NOTE].s[0].str[0]) { s_cpy(l[n], mods[M_NOTE].s[0].str, 112); c[n++] = s.acc; }
    for (int i = 1; i <= 4; i++) if (mods[M_NOTE].s[i].str[0]) snprintf(l[n++], 112, "- %s", mods[M_NOTE].s[i].str);
    if (!n) s_cpy(l[n++], "Empty note", 112);
    hud_lines_c(M_NOTE, l, c, n);
}
static void hud_mvis(void) {
    Sty s = get_sty(M_MVIS);
    float R = SV(M_MVIS, 0) * s.s, w = R * 2 + s.pad * 2, h = w, x, y;
    hud_place(M_MVIS, w, h, &x, &y);
    hud_box(x, y, w, h, &s);
    float cx = x + w / 2, cy = y + h / 2;
    ring(cx, cy, R, maxf(1, s.s), alpha(s.text, 0.3f));
    rect(cx - R, cy - 0.5f, R * 2, 1, alpha(s.text, 0.12f)); rect(cx - 0.5f, cy - R, 1, R * 2, alpha(s.text, 0.12f));
    if (SB(M_MVIS, 2)) for (int i = 0; i < 24; i++) {
        int k = (mv_pos + i) % 24; float a = (float)i / 24;
        circle(cx + mv_tx[k] * R, cy + mv_ty[k] * R, maxf(1, 2.2f * s.s * a), alpha(s.acc, a * 0.5f));
    }
    rect(cx - 1, cy - 1, 2, 2, alpha(s.text, 0.5f));
    circle(cx + mv_x * R, cy + mv_y * R, 4 * s.s, s.acc);
}
static void hud_ticker(void) {
    Sty s = get_sty(M_TICKER);
    const char *str = mods[M_TICKER].s[0].str[0] ? mods[M_TICKER].s[0].str : " ";
    float w = SV(M_TICKER, 1) * s.s, h = s.ts + s.pad * 1.5f, x, y;
    hud_place(M_TICKER, w, h, &x, &y);
    hud_box(x, y, w, h, &s);
    float tw = text_w(str, s.ts), span = tw + 40 * s.s, off = (float)(t_now * SV(M_TICKER, 2) * s.s);
    off -= (float)(long)(off / span) * span;
    set_clip(x + s.pad * 0.5f, y, w - s.pad, h);
    for (float tx = x + w - off; tx > x - span; tx -= span) sty_text(tx, tcy(y, h, s.ts), str, &s, s.ts, s.text);
    for (float tx = x + w - off + span; tx < x + w; tx += span) sty_text(tx, tcy(y, h, s.ts), str, &s, s.ts, s.text);
    no_clip();
}
static void hud_net(void) {
    char l[3][112]; int n = 0, bits = SB(M_NET, 3); char a[32];
    if (SB(M_NET, 0)) { fmt_rate(a, sizeof a, net_down, bits); snprintf(l[n++], 112, "Down %s", a); }
    if (SB(M_NET, 1)) { fmt_rate(a, sizeof a, net_up, bits); snprintf(l[n++], 112, "Up %s", a); }
    if (SB(M_NET, 2)) { if (wifi_q >= 0) snprintf(l[n++], 112, "Wi-Fi %d dBm (%d%%)", (int)wifi_dbm, (int)wifi_q); else snprintf(l[n++], 112, "Wi-Fi n/a"); }
    if (!n) snprintf(l[n++], 112, "Network");
    if (SI(M_NET, 4) == 1) hud_row_c(M_NET, l, 0, n); else hud_lines_c(M_NET, l, 0, n);
}
static col_t temp_col(float t) { float w = SV(M_TEMP, 3); return !SB(M_TEMP, 5) ? 0 : t >= w ? bad_col() : t >= w - 15 ? warn_col() : good_col(); }
static void hud_temp(void) {
    char l[2][112]; col_t c[2] = {0}; int n = 0, f = SB(M_TEMP, 2);
    #define TCONV(t) (f ? (t) * 1.8f + 32 : (t))
    if (SB(M_TEMP, 0)) { if (temp_cpu > -999) { snprintf(l[n], 112, "CPU %d%s", (int)(TCONV(temp_cpu) + 0.5f), f ? "F" : "C"); c[n++] = temp_col(temp_cpu); } else snprintf(l[n++], 112, "CPU n/a"); }
    if (SB(M_TEMP, 1)) { if (temp_gpu > -999) { snprintf(l[n], 112, "GPU %d%s", (int)(TCONV(temp_gpu) + 0.5f), f ? "F" : "C"); c[n++] = temp_col(temp_gpu); } else snprintf(l[n++], 112, "GPU n/a"); }
    #undef TCONV
    if (!n) snprintf(l[n++], 112, "Temperatures");
    hud_lines_c(M_TEMP, l, c, n);
}
static void hud_sysinfo(void) {
    char l[6][112]; int n = 0;
    if (SB(M_SYSINFO, 0)) { if (si_cpu[0]) snprintf(l[n++], 112, "CPU  %.70s (%d threads)", si_cpu, si_threads); else snprintf(l[n++], 112, "CPU  unknown"); }
    if (SB(M_SYSINFO, 1)) snprintf(l[n++], 112, "GPU  %.90s", gl_renderer);
#ifdef _WIN32
    if (SB(M_SYSINFO, 2)) snprintf(l[n++], 112, "OS  %.60s", si_kernel);
#else
    if (SB(M_SYSINFO, 2)) snprintf(l[n++], 112, "Linux  %.60s", si_kernel);
#endif
    if (SB(M_SYSINFO, 3)) { long u = (long)si_uptime; snprintf(l[n++], 112, "Uptime  %ldd %ldh %02ldm", u / 86400, (u / 3600) % 24, (u / 60) % 60); }
#ifndef _WIN32
    if (SB(M_SYSINFO, 4)) snprintf(l[n++], 112, "Load  %.2f  %.2f  %.2f", si_load[0], si_load[1], si_load[2]);
#endif
    if (SB(M_SYSINFO, 5)) snprintf(l[n++], 112, "Display  %dx%d", (int)SW, (int)SH);
    if (!n) snprintf(l[n++], 112, "System Info");
    hud_lines_c(M_SYSINFO, l, 0, n);
}
static void hud_proc(void) {
    char l[3][112]; int n = 0;
    float cpu = proc_cpu; if (cpu >= 0 && SB(M_PROC, 3) && si_threads > 0) cpu /= (float)si_threads;
    if (!si_read) sample_sysinfo();
    if (SB(M_PROC, 0)) { if (cpu >= 0) snprintf(l[n++], 112, "Game CPU %d%%", (int)(cpu + 0.5f)); else snprintf(l[n++], 112, "Game CPU --"); }
    if (SB(M_PROC, 1)) { if (proc_mem >= 1024) snprintf(l[n++], 112, "Memory %.2f GB", proc_mem / 1024); else if (proc_mem >= 0) snprintf(l[n++], 112, "Memory %.0f MB", proc_mem); else snprintf(l[n++], 112, "Memory --"); }
    if (SB(M_PROC, 2)) snprintf(l[n++], 112, "Threads %d", proc_threads);
    if (!n) snprintf(l[n++], 112, "Process");
    hud_lines_c(M_PROC, l, 0, n);
}
/* peak / low / average of the smoothed FPS value, sampled on each 0.5 s update */
static void hud_fpsrec(void) {
    static double seen_t; static float rec_hi, rec_lo = 1e9f, rec_sum; static int rec_n;
    if (fps_t != seen_t) {
        seen_t = fps_t;
        if (fps_val > 0) {
            if (fps_val > rec_hi) rec_hi = fps_val;
            if (fps_val < rec_lo) rec_lo = fps_val;
            rec_sum += fps_val; rec_n++;
        }
    }
    char l[3][112]; int n = 0;
    if (SB(M_FPSREC, 0)) snprintf(l[n++], 112, "Peak %d fps", (int)(rec_hi + 0.5f));
    if (SB(M_FPSREC, 1)) snprintf(l[n++], 112, "Low %d fps", (int)((rec_lo < 1e8f ? rec_lo : 0) + 0.5f));
    if (SB(M_FPSREC, 2)) snprintf(l[n++], 112, "Avg %d fps", rec_n ? (int)(rec_sum / rec_n + 0.5f) : 0);
    if (!n) snprintf(l[n++], 112, "FPS Records");
    hud_lines_c(M_FPSREC, l, 0, n);
}
static void extra_draw_hud(int m) {
    switch (m) {
    case M_STOPWATCH: hud_stopwatch(); break;
    case M_TIMER: hud_timer(); break;
    case M_POMO: hud_pomo(); break;
    case M_KEYHIST: hud_keyhist(); break;
    case M_MOUSE: hud_mouse(); break;
    case M_APM: hud_apm(); break;
    case M_AFK: hud_afk(); break;
    case M_CLICKS: hud_clicks(); break;
    case M_GOAL: hud_goal(); break;
    case M_COUNTDOWN: hud_countdown(); break;
    case M_CALENDAR: hud_calendar(); break;
    case M_NOTE: hud_note(); break;
    case M_MVIS: hud_mvis(); break;
    case M_TICKER: hud_ticker(); break;
    case M_NET: hud_net(); break;
    case M_TEMP: hud_temp(); break;
    case M_SYSINFO: hud_sysinfo(); break;
    case M_PROC: hud_proc(); break;
    case M_FPSREC: hud_fpsrec(); break;
    }
}

/* ---------------------------------------------------------------- screen effects (one combined shader pass) + overlays */
static int night_active(void) {
    if (!mods[M_NIGHT].on) return 0;
    if (SI(M_NIGHT, 1) == 0) return 1;
    struct tm tm; local_tm(&tm);
    int a = SI(M_NIGHT, 2), b = SI(M_NIGHT, 3), h = tm.tm_hour;
    return a <= b ? (h >= a && h < b) : (h >= a || h < b);
}
static float bars_t;
/* analog horror: random glitch bursts and the tape overlay */
static float horror_burst, horror_next;
static unsigned horror_rng = 2463534242u;
static float horror_rand(void) { horror_rng ^= horror_rng << 13; horror_rng ^= horror_rng >> 17; horror_rng ^= horror_rng << 5; return (horror_rng & 0xFFFFFF) / 16777216.f; }
static void horror_frame(void) {
    if (!mods[M_HORROR].on) { horror_burst = 0; return; }
    horror_burst = maxf(0, horror_burst - dt * 4);
    if (SB(M_HORROR, 2) && t_now >= horror_next) {
        horror_burst = 0.4f + 0.6f * horror_rand();
        horror_next = (float)t_now + (2 + 10 * horror_rand()) / maxf(0.2f, SV(M_HORROR, 3));
    }
}
static void horror_overlay(void) {
    if (!mods[M_HORROR].on || !SB(M_HORROR, 4)) return;
    float s = maxf(14, SH / 30), m = s;
    col_t w = 0xE6E8E8E0;
    float x = text(m, m, "PLAY", s, w);
    float h = s * 0.8f, ty = m + s * 0.1f;           /* play triangle from thin bars */
    for (int i = 0; i < (int)h; i++) { float len = (h / 2 - absf(i - h / 2)) * 1.4f; rect(x + s * 0.3f, ty + i, len, 1, w); }
    if (t_now - (double)(long)t_now < 0.6) text(SW - m - s * 3.2f, m, "REC", s, 0xE6FF3030);
    time_t now = time(0); struct tm tm; localtime_r(&now, &tm);
    static const char *const mon[] = {"JAN","FEB","MAR","APR","MAY","JUN","JUL","AUG","SEP","OCT","NOV","DEC"};
    char b[64]; int hr = tm.tm_hour % 12 ? tm.tm_hour % 12 : 12;
    snprintf(b, sizeof b, "%s %2d:%02d:%02d", tm.tm_hour < 12 ? "AM" : "PM", hr, tm.tm_min, tm.tm_sec);
    text(m, SH - m - s * 2.3f, b, s, w);
    snprintf(b, sizeof b, "%s. %02d %d", mon[tm.tm_mon], tm.tm_mday, tm.tm_year + 1900);
    text(m, SH - m - s * 1.1f, b, s, w);
}
static void extra_render(void) {
    horror_frame();
    int night = night_active();
    int any = mods[M_SHARPEN].on || mods[M_CHROMA].on || mods[M_PIXEL].on || mods[M_GRAIN].on || mods[M_CRT].on || mods[M_CBLIND].on || night || mods[M_SFILTER].on || mods[M_DEEPFRY].on || mods[M_HORROR].on;
    if (any) {
        use_fx();
        grab(tex_frame, &frame_w, &frame_h);
        glUniform4f(u_post, 1, 1, 1, 4);
        glUniform4f(u_box, 1 / SW, 1 / SH, 0, 0);
        glUniform4f(u_fx0, maxf(mods[M_SHARPEN].on ? SV(M_SHARPEN, 0) : 0, mods[M_DEEPFRY].on ? SV(M_DEEPFRY, 0) * 2.5f : 0), mods[M_CHROMA].on ? SV(M_CHROMA, 0) : 0,
                    mods[M_PIXEL].on ? SV(M_PIXEL, 0) : 0, mods[M_GRAIN].on ? SV(M_GRAIN, 0) : 0);
        glUniform4f(u_fx1, mods[M_CRT].on ? SV(M_CRT, 0) : 0, SV(M_CRT, 1), mods[M_SFILTER].on ? SV(M_SFILTER, 0) + 1 : 0, SV(M_SFILTER, 1));
        glUniform4f(u_fx2, mods[M_CBLIND].on ? SV(M_CBLIND, 0) + 1 : 0, SV(M_CBLIND, 1), SV(M_CBLIND, 2), night ? SV(M_NIGHT, 0) : 0);
        glUniform4f(u_fx3, SB(M_GRAIN, 1) ? (float)((long)(t_now * 24) % 1000) : 0, SB(M_CHROMA, 1), mods[M_DEEPFRY].on ? SV(M_DEEPFRY, 0) : 0,
                    (float)(SB(M_DEEPFRY, 2) + 2 * SB(M_DEEPFRY, 1)));
        glUniform4f(u_fx4, mods[M_HORROR].on ? SV(M_HORROR, 0) : 0, (float)((long)(t_now * 1000) % 100000) / 1000.f, horror_burst, SV(M_HORROR, 1));
        glDisable(GL_BLEND);
        quad(0, 0, SW, SH, 0, 1, 1, 0, 0xFFFFFFFF);
        flush();
        glEnable(GL_BLEND);
        use_atlas();
    }
    if (mods[M_TINT].on) {
        float a = SV(M_TINT, 1) * (SB(M_TINT, 2) ? 0.6f + 0.4f * fsin((float)t_now * 2.2f) : 1);
        rect(0, 0, SW, SH, alpha(SC(M_TINT, 0) | 0xFF000000, a));
    }
    if (mods[M_GRID].on && !(SB(M_GRID, 4) && !locked())) {
        col_t c = alpha(SC(M_GRID, 2) | 0xFF000000, SV(M_GRID, 3));
        float t = maxf(1, SH / 1080.f);
        int type = SI(M_GRID, 0);
        if (type == 0) { for (int i = 1; i < 3; i++) { rect(SW * i / 3 - t / 2, 0, t, SH, c); rect(0, SH * i / 3 - t / 2, SW, t, c); } }
        else if (type == 1) { rect(SW / 2 - t / 2, 0, t, SH, c); rect(0, SH / 2 - t / 2, SW, t, c); }
        else { int n = (int)SV(M_GRID, 1); float cs = SW / n; for (int i = 1; i < n; i++) rect(cs * i - t / 2, 0, t, SH, c); for (float yy = cs; yy < SH; yy += cs) rect(0, yy - t / 2, SW, t, c); }
    }
    int bars_on = mods[M_BARS].on && (!SB(M_BARS, 2) || zoom_cur > 1.004f);
    bars_t = SB(M_BARS, 3) ? approach(bars_t, bars_on, dt, 7) : bars_on;
    if (bars_t > 0.002f) {
        static const float ratios[] = {2.39f, 2.0f, 1.85f, 21.f / 9.f};
        float r = ratios[SI(M_BARS, 0)], vis = SW / r, bh = (SH - vis) / 2 * ease(bars_t);
        if (bh > 0) { col_t c = SC(M_BARS, 1); rect(0, 0, SW, bh, c); rect(0, SH - bh, SW, bh, c); }
    }
    horror_overlay();
}

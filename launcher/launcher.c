/* Ember Launcher: starts Minecraft Bedrock (through the Minecraft Bedrock Launcher you already have) with Ember.
 * Unity build: the client's renderer (src/base.c) plus the launcher's own files. Build with launcher/build.sh. */
#define EMBER_LAUNCHER 1
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-variable"
#include "../src/base.c"
#include "gfx.c"
#include "ui.c"
#include "game.c"
#include "app.c"

static Display *dpy; static Window win; static EGLDisplay edpy; static EGLSurface esurf;
static Atom a_delete;
static XCursor cur_arrow, cur_hand; static int cur_is_hand;

/* the window icon: the Ember mark drawn into ARGB pixels (_NET_WM_ICON wants longs) */
static void set_icon(void) {
    enum { N = 64 }; static unsigned long data[2 + N * N];
    data[0] = N; data[1] = N;
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
        float dx = x + 0.5f - N / 2.f, dy = y + 0.5f - N / 2.f, d = __builtin_sqrtf(dx * dx + dy * dy);
        float r0 = N * 0.46f, r1 = N * 0.29f, r2 = N * 0.17f;
        float a = clampf(r0 - d, 0, 1);
        col_t c = 0xFFE8304A;
        float k1 = clampf(r1 - d, 0, 1); c = lerpc(c, 0xFFFF7A6B, k1);
        float d2 = __builtin_sqrtf(dx * dx + (dy - N * 0.06f) * (dy - N * 0.06f)); c = lerpc(c, 0xFFFFE8DE, clampf(r2 - d2, 0, 1));
        data[2 + y * N + x] = ((unsigned long)(a * 255) << 24) | (c & 0xFFFFFF);
    }
    XChangeProperty(dpy, win, XInternAtom(dpy, "_NET_WM_ICON", 0), 6 /* CARDINAL */, 32, 0, (const unsigned char *)data, 2 + N * N);
}
static int window_open(int w, int h) {
    dpy = XOpenDisplay(0);
    if (!dpy) { LOG("can't open the X display (is DISPLAY set?)"); return 0; }
    win = XCreateSimpleWindow(dpy, XDefaultRootWindow(dpy), 0, 0, (unsigned)w, (unsigned)h, 0, 0, 0x0B0D11);
    XSelectInput(dpy, win, X_EVENT_MASK);
    XStoreName(dpy, win, "Ember Launcher");
    static const char cls[] = "ember-launcher\0Ember Launcher";
    XChangeProperty(dpy, win, 67 /* WM_CLASS */, 31 /* STRING */, 8, 0, (const unsigned char *)cls, sizeof cls);
    Atom utf8 = XInternAtom(dpy, "UTF8_STRING", 0);
    XChangeProperty(dpy, win, XInternAtom(dpy, "_NET_WM_NAME", 0), utf8, 8, 0, (const unsigned char *)"Ember Launcher", 14);
    a_delete = XInternAtom(dpy, "WM_DELETE_WINDOW", 0); XSetWMProtocols(dpy, win, &a_delete, 1);
    XSizeHints hints; memset(&hints, 0, sizeof hints); hints.flags = X_PMinSize; hints.min_width = 900; hints.min_height = 600;
    XSetWMNormalHints(dpy, win, &hints);
    set_icon();
    cur_arrow = XCreateFontCursor(dpy, 68); cur_hand = XCreateFontCursor(dpy, 60);
    XDefineCursor(dpy, win, cur_arrow);
    XMapWindow(dpy, win);

    edpy = eglGetDisplay(dpy);
    if (!edpy || !eglInitialize(edpy, 0, 0)) { LOG("EGL init failed"); return 0; }
    eglBindAPI(EGL_OPENGL_ES_API);
    EGLConfig conf; EGLint n = 0;
    EGLint attr_ms[] = {EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_SURFACE_TYPE, EGL_WINDOW_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
                        EGL_SAMPLE_BUFFERS, 1, EGL_SAMPLES, 4, EGL_NONE};
    EGLint attr[] = {EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_SURFACE_TYPE, EGL_WINDOW_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT, EGL_NONE};
    if (!eglChooseConfig(edpy, attr_ms, &conf, 1, &n) || n < 1) if (!eglChooseConfig(edpy, attr, &conf, 1, &n) || n < 1) { LOG("no EGL config"); return 0; }
    esurf = eglCreateWindowSurface(edpy, conf, win, 0);
    EGLint cattr[] = {EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE};
    EGLContext ctx = eglCreateContext(edpy, conf, 0, cattr);
    if (!esurf || !ctx || !eglMakeCurrent(edpy, esurf, esurf, ctx)) { LOG("EGL context failed"); return 0; }
    eglSwapInterval(edpy, 1);
    SW = (float)w; SH = (float)h;
    return 1;
}
static void events(void) {
    mpress = mrelease = 0; wheel = 0; ntyped = 0; key_back = key_enter = key_esc = key_tab = 0;
    while (XPending(dpy)) {
        XEvent e; XNextEvent(dpy, &e);
        switch (e.type) {
        case X_MotionNotify: mx = e.xi.x / S; my = e.xi.y / S; break;
        case X_LeaveNotify: if (!mdown) mx = my = -1000; break;
        case X_ButtonPress:
            mx = e.xi.x / S; my = e.xi.y / S;
            if (e.xi.code == 1) { mdown = 1; mpress = 1; } else if (e.xi.code == 3) mright = 1;
            else if (e.xi.code == 4) wheel += 1; else if (e.xi.code == 5) wheel -= 1;
            break;
        case X_ButtonRelease: if (e.xi.code == 1) { mdown = 0; mrelease = 1; } else if (e.xi.code == 3) mright = 0; break;
        case X_KeyPress: {
            char b[16]; KeySym ks = 0; int n = XLookupString(&e.xi, b, sizeof b, &ks, 0);
            if (ks == XK_BackSpace) key_back = 1; else if (ks == XK_Return || ks == XK_KP_Enter) key_enter = 1;
            else if (ks == XK_Escape) key_esc = 1; else if (ks == XK_Tab) key_tab = 1;
            else for (int i = 0; i < n && ntyped < 63; i++) if ((unsigned char)b[i] >= 32) typed[ntyped++] = b[i];
            break; }
        case X_FocusOut: mdown = 0; break;
        case X_ConfigureNotify: SW = (float)e.xconfigure.width; SH = (float)e.xconfigure.height; break;
        case X_MapNotify: win_mapped = 1; break;
        case X_UnmapNotify: win_mapped = 0; break;
        case X_ClientMessage: if ((Atom)e.xclient.data.l[0] == a_delete) running = 0; break;
        }
    }
}

int main(int argc, char **argv) {
    signal(SIGCHLD, SIG_DFL); signal(SIGPIPE, SIG_IGN);
    int play_now = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--play")) play_now = 1;
        else if (!strcmp(argv[i], "--dry-run")) launch_dry_run = 1;
        else { printf("Ember Launcher %s\nusage: ember-launcher [--play] [--dry-run]\n  --play     start Minecraft with Ember right away\n  --dry-run  print the command PLAY would run and exit\n", LAUNCHER_VERSION); return 0; }
    }
    detect_game();
    settings_load();
    if (launch_dry_run) {
        if (inst_kind == INST_NONE) { printf("Minecraft Bedrock Launcher not found\n"); return 1; }
        printf("data: %s\nversions: %d\nember installed: %s\nprofiles: %d\n", data_dir, nversions, ember_installed ? "yes" : "no", neprof);
        return !launch_game(sel_version(), -1, size_wh[cfg.win_size][0], size_wh[cfg.win_size][1]);
    }
    if (!plat_load()) return 1;
    if (ember_installed && !cfg.ember_ver[0]) snprintf(cfg.ember_ver, sizeof cfg.ember_ver, "%s", EMBER_VERSION);
    if (!window_open(1180, 740)) return 1;
    if (!gl_init()) return 1;
    fonts_init();
    theme_ease(1);
    { pthread_t t; pthread_create(&t, 0, sizes_thread, 0); pthread_detach(t); }
    if (cfg.check_updates || cfg.show_news) fetch_release();
    if (cfg.splash && !play_now) splash_t = 0;
    if (play_now && launch_game(sel_version(), cfg.eprofile, size_wh[cfg.win_size][0], size_wh[cfg.win_size][1])) toast("Starting Minecraft with Ember", T.acc, IC_PLAY);
    double last = now_s();
    int job_seen = JOB_IDLE, net_seen = NET_IDLE, hidden_for_game = 0;
    while (running) {
        events();
        double t = now_s(); dt = (float)minf((float)(t - last), 0.05f); last = t; now_t = (float)t;
        poll_game();
        /* game lifecycle: hide while playing if asked, come back when it closes */
        if (game_state == G_RUNNING && cfg.on_launch == 0 && !hidden_for_game) { XUnmapWindow(dpy, win); XFlush(dpy); hidden_for_game = 1; }
        if (game_just_exited) {
            game_just_exited = 0;
            if (hidden_for_game) { XMapRaised(dpy, win); hidden_for_game = 0; }
            detect_game();
            if (game_exit_code == 0 || game_exit_code == 143 || game_exit_code == 130) toast("Minecraft closed", T.acc, IC_INFO);
            else { char m[96]; snprintf(m, sizeof m, "Minecraft stopped (code %d). See Settings > Game log", game_exit_code); toast(m, 0xFFE5484D, IC_X); }
        }
        pthread_mutex_lock(&mu); int js = job_state, ns = net_state; char jm[200]; snprintf(jm, sizeof jm, "%s", job_msg); pthread_mutex_unlock(&mu);
        if (js != job_seen) {
            if (js == JOB_OK || js == JOB_FAIL) {
                toast(jm, js == JOB_OK ? 0xFF3DD68C : 0xFFE5484D, js == JOB_OK ? IC_CHECK : IC_X);
                if (js == JOB_OK && !job_kind) { snprintf(cfg.ember_ver, sizeof cfg.ember_ver, "%s", rel_tag[0] ? rel_tag + (rel_tag[0] == 'v') : EMBER_VERSION); touch(); }
                detect_game(); job_state = JOB_IDLE; js = JOB_IDLE;
            }
            job_seen = js;
        }
        if (ns != net_seen) { if (ns == NET_OK && update_available()) toast("An Ember update is available", 0xFFFFB020, IC_DOWN); net_seen = ns; }
        if (save_at > 0 && t > save_at) { settings_save(); save_at = 0; }
        if (!win_mapped) { usleep(200000); continue; }
        int w = 0, h = 0; eglQuerySurface(edpy, esurf, EGL_WIDTH, &w); eglQuerySurface(edpy, esurf, EGL_HEIGHT, &h);
        if (w > 0 && h > 0) { SW = (float)w; SH = (float)h; }
        frame();
        if (want_hand != cur_is_hand) { cur_is_hand = want_hand; XDefineCursor(dpy, win, want_hand ? cur_hand : cur_arrow); }
        eglSwapBuffers(edpy, esurf);
        if (cfg.fps_cap == 0) { double spent = now_s() - t; if (spent < 1 / 30.0) usleep((useconds_t)((1 / 30.0 - spent) * 1e6)); }
    }
    settings_save();
    return 0;
}

/* Ember Launcher for Windows. One .exe: it is the setup (EmberSetup.exe), the launcher and the uninstaller, and it
 * carries EmberClient.dll inside. Built by windows/build.sh; windows.h stays in win_sys.c. */
#define EMBER_LAUNCHER 1
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-variable"
#include "../src/base.c"
#include "gfx.c"
#include "ui.c"
#include "game.c"
#include "app.c"
extern const char *plat_log_name; extern int gd_generation, gd_width, gd_height;
#define NO_D3D "Direct3D 11 doesn't work on this PC. Update your graphics driver and try again."

static void graphics_start(int *gen) {                   /* first frame, or the graphics device changed */
    *gen = gd_generation; nbaked = 0;
    if (!gl_init()) { w_ask("Ember Launcher", NO_D3D, 0); running = 0; }
}
int main(int argc, char **argv) {
    int play_now = 0, portable = 0; char err[300] = "";
    plat_log_name = "launcher.log";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--play")) play_now = 1;
        else if (!strcmp(argv[i], "--portable")) portable = 1;
        else if (!strcmp(argv[i], "--install") || !strcmp(argv[i], "--update")) {   /* without a window */
            if (!w_install(!strcmp(argv[i], "--install"), err, sizeof err)) { w_ask("Ember", err, 0); return 1; }
            if (!strcmp(argv[i], "--update")) w_run_installed("");
            return 0;
        }
        else if (!strcmp(argv[i], "--uninstall")) { if (w_ask("Ember", "Remove Ember Client and Ember Launcher from this PC?\n\nMinecraft is not touched.", 1)) w_uninstall_start(); return 0; }
        else if (!strcmp(argv[i], "--uninstall-finish")) { w_uninstall_finish(); return 0; }
    }
    setup_mode = !portable && !w_is_installed_copy();
    if (!setup_mode) { if (!w_single_instance()) return 0; if (!w_write_client(client_dll, sizeof client_dll)) LOG("EmberClient.dll could not be written"); }
    detect_game(); settings_load(); acc_load();
    snprintf(cfg.ember_ver, sizeof cfg.ember_ver, "%s", EMBER_VERSION);
    if (!w_open(1180, 740)) { w_ask("Ember Launcher", NO_D3D, 0); return 1; }
    fonts_init(); theme_ease(1);
    LOG("Ember Launcher " LAUNCHER_VERSION ", Minecraft %s", wgame.found ? wgame.version : "not found");
    if (!setup_mode && (cfg.check_updates || cfg.show_news)) fetch_release();
    if (cfg.splash && !play_now && !setup_mode) splash_t = 0;
    if (play_now && launch_game(sel_version(), cfg.eprofile, 0, 0)) toast("Starting Minecraft with Ember", T.acc, IC_PLAY);
    double last = now_s(), look = 0; int gen = 0, job_seen = JOB_IDLE, net_seen = NET_IDLE, acc_seen = acc_state, hidden = 0, hand = 0;
    while (running) {
        WinIn in; w_events(&in);
        if (in.closed) break;
        mx = in.mx / S; my = in.my / S; mdown = in.mdown; mpress = in.mpress; mrelease = in.mrelease; wheel = in.wheel; win_mapped = in.visible;
        memcpy(typed, in.typed, sizeof typed); ntyped = in.ntyped; key_back = in.back; key_enter = in.enter; key_esc = in.esc; key_tab = in.tab;
        double t = now_s(); dt = minf((float)(t - last), 0.05f); last = t; now_t = (float)t;
        if (wg_problem) { wg_problem = 0; if (hidden) w_show(1); hidden = -1; toast(wg_msg, BAD, IC_X); }      /* stay visible so it can be read */
        if (game_state == G_RUNNING && cfg.on_launch == 0 && !hidden) { w_show(0); hidden = 1; }
        if (wg_closed) { wg_closed = 0; if (hidden == 1) w_show(1); hidden = 0; detect_game(); toast("Minecraft closed", T.acc, IC_INFO); }
        if (watch_until > t && t > look) {               /* Microsoft Store is installing or updating Minecraft */
            int had = wgame.found && !wgame.too_old; look = t + 3; detect_game();
            if (!had && wgame.found && !wgame.too_old) { watch_until = 0; toast("Minecraft is installed, have fun!", GOOD, IC_CHECK); w_show(1); goto_page(P_HOME); }
        }
        if (acc_state != acc_seen) {
            acc_seen = acc_state;
            if (acc_seen == ACC_OWNED) { char m[120]; snprintf(m, sizeof m, "Signed in as %s", acc_name); toast(m, GOOD, IC_CHECK); w_show(1); }
            if (acc_seen == ACC_NOT_OWNED) { toast(NOT_BOUGHT, BAD, IC_X); w_show(1); }
        }
        pthread_mutex_lock(&mu); int js = job_state, ns = net_state; char jm[200]; snprintf(jm, sizeof jm, "%s", job_msg); pthread_mutex_unlock(&mu);
        if (js != job_seen) {
            if (js == JOB_OK) break;                     /* the new setup is running and starts the new launcher */
            if (js == JOB_FAIL) { toast(jm, BAD, IC_X); job_state = js = JOB_IDLE; }
            job_seen = js;
        }
        if (ns != net_seen) { if (ns == NET_OK && update_available()) toast("An Ember update is available", 0xFFFFB020, IC_DOWN); net_seen = ns; }
        if (save_at > 0 && t > save_at) { settings_save(); save_at = 0; }
        if (!win_mapped || !w_begin()) { plat_sleep_ns(100000000); continue; }
        if (gen != gd_generation) graphics_start(&gen);
        SW = (float)gd_width; SH = (float)gd_height;
        if (running) frame();
        if (want_hand != hand) { hand = want_hand; w_cursor(hand); }
        w_end(cfg.fps_cap != 2);
        if (cfg.fps_cap == 0) { double spent = now_s() - t; if (spent < 1 / 30.0) plat_sleep_ns((long long)((1 / 30.0 - spent) * 1e9)); }
    }
    if (!setup_mode) settings_save();
    return 0;
}

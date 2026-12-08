/* ================================================================ Ember Launcher on Windows: the game side
 * Included by game.c in place of its Linux part. Minecraft for Windows is found through Windows itself, started the
 * normal way, and EmberClient.dll is loaded into it (win_sys.c). Minecraft is only ever installed by Microsoft Store. */
static int exists(const char *p) { return w_exists(p) != 0; }
static WinGame wgame; static char client_dll[700]; static double watch_until;
static void detect_game(void) {
    snprintf(home, sizeof home, "%s", plat_home_dir());
    snprintf(data_dir, sizeof data_dir, "%s", plat_data_dir()); char *e = strrchr(data_dir, '/'); if (e) *e = 0;   /* profiles are in <data_dir>/Ember */
    w_find_game(&wgame);
    inst_kind = wgame.found ? INST_NATIVE : INST_NONE; nversions = 0;
    if (wgame.found) { Version *v = &versions[nversions++]; snprintf(v->name, sizeof v->name, "%s", wgame.version); snprintf(v->path, sizeof v->path, "%s", wgame.dir); v->bytes = -1; }
    ember_installed = client_dll[0] && exists(client_dll);
    read_ember_profiles();
}
enum { G_IDLE = WG_IDLE, G_STARTING = WG_STARTING, G_RUNNING = WG_RUNNING };
#define game_state wg_state
static void set_ember_profile(int idx);
static int launch_game(int vi, int eprofile, int w, int h) {
    (void)w; (void)h;
    if (vi < 0 || vi >= nversions || game_state != G_IDLE) return 0;
    w_write_client(client_dll, sizeof client_dll);       /* puts it back if it went missing */
    if (!exists(client_dll)) { LOG("EmberClient.dll is missing"); return 0; }
    if (eprofile >= 0 && eprofile < neprof) set_ember_profile(eprofile);
    return w_start_game(client_dll);
}
static void open_path(const char *p) { w_open_url(p); }
static void open_store(void) { open_path(STORE_PAGE); watch_until = now_s() + 3600; }   /* and notice when it is installed */

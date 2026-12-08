/* ================================================================ Ember Launcher on Windows: pages that differ (included by app.c) */
#define NO_GAME_LABEL "INSTALL"
#define NO_GAME_HINT "Click to install it"
#define GAME_KIND (wgame.too_old ? "Too old for Ember, update it" : "Your installed copy")
#define HOME_LINE "Minecraft for Windows  \xB7  58 modules  \xB7  click GUI"
#define UNINSTALL_TEXT "This removes Ember Launcher and the client from this PC. Minecraft is not touched. Your Ember profiles stay in the Ember folder."
#define UNINSTALL_DO do { w_uninstall_start(); running = 0; } while (0)
#define BAD 0xFFE5484D
#define GOOD 0xFF3DD68C

/* Minecraft isn't installed: the account has to own it, then Microsoft Store installs it */
static void install_minecraft(void) {
    if (!acc_ready()) { toast("Opening Microsoft Store, it checks that you own Minecraft", T.acc, IC_DOWN); open_store(); }
    else if (acc_state == ACC_OWNED) { toast("Click Install in Microsoft Store, Ember notices when it's done", T.acc, IC_DOWN); open_store(); }
    else if (acc_state == ACC_NOT_OWNED) { toast(NOT_BOUGHT, BAD, IC_X); goto_page(P_SETTINGS); }
    else { toast("Sign in with Microsoft first", T.acc, IC_INFO); goto_page(P_SETTINGS); }
}
static void repair_ember(void) {
    int ok = w_write_client(client_dll, sizeof client_dll); detect_game();
    toast(ok ? "Ember's files are fine" : "EmberClient.dll could not be written (blocked by an antivirus?)", ok ? GOOD : BAD, ok ? IC_CHECK : IC_X);
}

static void page_versions(float x, float y, float w, float h) {
    (void)h;
    page_header(x, y, "Minecraft", wgame.found ? "Ember uses the Minecraft for Windows that is installed on this PC." : "Minecraft for Windows isn't installed on this PC yet.");
    if (button("ver_refresh", x + w - 130, y + 6, 130, 38, "Refresh", B_SECONDARY, IC_REFRESH)) { detect_game(); toast(wgame.found ? "Minecraft found" : "Minecraft is not installed", wgame.found ? GOOD : BAD, IC_REFRESH); }
    float cy = y + 90, ch = 112;
    shadow(x, cy + 5, w, ch, ui_round, 12, alpha(0xFF000000, 0.25f));
    box_sdf(x, cy, w, ch, ui_round, 1, alpha(T.card, 0.95f), wgame.found ? alpha(T.acc, 0.6f) : T.border);
    rrect(x + 22, cy + 28, 56, 56, minf(ui_round, 14), alpha(T.acc, 0.14f)); icon(IC_CUBE, x + 50, cy + 56, 26, T.acc);
    char b[160]; snprintf(b, sizeof b, wgame.found ? "Minecraft %s" : "Minecraft for Windows", wgame.version);
    tx(x + 98, cy + 30, b, 21, W_BOLD, T.text);
    circle(x + 103, cy + 72, 4.5f, !wgame.found ? BAD : wgame.too_old ? 0xFFFFB020 : GOOD);
    tx(x + 115, cy + 63, !wgame.found ? (watch_until > now_s() ? "Waiting for Microsoft Store to install it..." : "Not installed") : wgame.too_old ? "Ember needs 1.21.120 or newer" : "Installed, ready to play", 14, W_SEMI, T.sub);
    float bx = x + w - 22;
    if (!wgame.found) { if (button("mc_install", bx - 200, cy + 34, 200, 44, "Install Minecraft", B_PRIMARY, IC_DOWN)) install_minecraft(); }
    else if (button("mc_update", bx - 200, cy + 34, 200, 44, wgame.too_old ? "Update Minecraft" : "Microsoft Store", wgame.too_old ? B_PRIMARY : B_SECONDARY, IC_LINK)) open_store();
    float iy = cy + ch + 20;
    box_sdf(x, iy, w, 96, ui_round, 1, alpha(T.card, 0.9f), T.border); icon(IC_INFO, x + 36, iy + 36, 20, T.acc);
    tx_wrap(x + 66, iy + 24, w - 100, "Minecraft is installed and updated by Microsoft Store, which also checks that your account owns it. "
            "Ember never downloads Minecraft from anywhere else. The preview version isn't supported.", 13.5f, W_MED, T.sub, 1.5f, 3);
}

static void account_card(float x, float y, float w, float h) {
    box_sdf(x, y, w, h, ui_round, 1, alpha(T.card, 0.92f), acc_state == ACC_NOT_OWNED || acc_state == ACC_ERROR ? alpha(BAD, 0.7f) : acc_state == ACC_OWNED ? alpha(GOOD, 0.5f) : T.border);
    rrect(x + 20, y + 22, 18, 18, 2, 0xFFF25022); rrect(x + 40, y + 22, 18, 18, 2, 0xFF7FBA00); rrect(x + 20, y + 42, 18, 18, 2, 0xFF00A4EF); rrect(x + 40, y + 42, 18, 18, 2, 0xFFFFB900);
    float tx0 = x + 78, bx = x + w - 20, tw = w - 78 - 230; char b[300]; int st = acc_state;
    const char *title = "Microsoft account", *text = "";
    switch (st) {
    case ACC_OUT: text = acc_ready() ? "Sign in with the account that owns Minecraft Bedrock. Then you can install the game from here." :
                         "Sign-in isn't set up in this version of Ember yet. Installing Minecraft goes through Microsoft Store, which checks that you own it."; break;
    case ACC_START: text = "Connecting to Microsoft..."; break;
    case ACC_CODE: title = "Type this code on Microsoft's page"; snprintf(b, sizeof b, "%s  \xB7  waiting for you to sign in", acc_url + 8); text = b; break;
    case ACC_CHECK: text = "Checking if you own Minecraft..."; break;
    case ACC_OWNED: title = acc_name; text = "Owns Minecraft Bedrock"; break;
    case ACC_NOT_OWNED: title = NOT_BOUGHT; snprintf(b, sizeof b, "Signed in as %s. Buy Minecraft for Windows in Microsoft Store, or sign in with another account.", acc_name); text = b; break;
    case ACC_ERROR: title = "Couldn't check your account"; text = acc_err; break;
    }
    tx(tx0, y + 20, title, 17, W_BOLD, st == ACC_NOT_OWNED ? BAD : T.text);
    tx_wrap(tx0, y + 46, st == ACC_CODE ? tw - 190 : tw, text, 13, W_MED, T.sub, 1.4f, 3);
    if (st == ACC_CODE) {
        float cw = tw_(acc_code, 24, W_BLACK) + 32; rrect(bx - 194 - cw, y + 28, cw, 46, minf(ui_round, 12), T.field); tx_c(bx - 194 - cw / 2, y + 37, acc_code, 24, W_BLACK, T.acc);
        if (button("ac_open", bx - 180, y + 14, 180, 38, "Copy and open", B_PRIMARY, IC_LINK)) { w_copy(acc_code); open_path(acc_url); toast("Code copied, paste it on Microsoft's page", T.acc, IC_CHECK); }
        if (button("ac_cancel", bx - 180, y + 58, 180, 34, "Cancel", B_GHOST, -1)) { acc_run++; acc_state = ACC_OUT; }
    } else if (st == ACC_START || st == ACC_CHECK) { float a0 = now_t * 5; arc(bx - 30, y + h / 2, 14, 3, a0, a0 + 4, T.acc); }
    else if (st == ACC_OWNED) { if (button("ac_out", bx - 160, y + 32, 160, 40, "Sign out", B_SECONDARY, -1)) acc_sign_out(); }
    else if (st == ACC_NOT_OWNED) {
        if (button("ac_buy", bx - 200, y + 14, 200, 38, "Microsoft Store", B_PRIMARY, IC_LINK)) open_store();
        if (button("ac_again", bx - 200, y + 58, 200, 34, "Other account", B_GHOST, -1)) { acc_sign_out(); acc_sign_in(); }
    } else if (!acc_ready()) { if (button("ac_store", bx - 200, y + 32, 200, 40, "Microsoft Store", B_SECONDARY, IC_LINK)) open_store(); }
    else if (button("ac_in", bx - 180, y + 32, 180, 42, st == ACC_ERROR ? "Try again" : "Sign in", B_PRIMARY, -1)) acc_sign_in();
}
static void page_settings(float x, float y, float w, float h) {
    page_header(x, y, "Settings", "Your account and how the launcher starts Minecraft.");
    float top = y + 84, H = h - (top - y);
    scroll_begin("se_scroll", x - 10, top, w + 20, H);
    float yy = top + 6, rh = 70, cx; int rn = 100;
    section(x, yy, w, "ACCOUNT"); yy += 28;
    account_card(x, yy, w, 106); yy += 116;
    section(x, yy + 8, w, "MINECRAFT"); yy += 36;
    char b[700];
    if (wgame.found) snprintf(b, sizeof b, "Version %s is installed%s", wgame.version, wgame.too_old ? ", Ember needs 1.21.120 or newer" : ""); else snprintf(b, sizeof b, "Not installed on this PC");
    cx = row(x, yy, w, rh, "Minecraft for Windows", b, rn++);
    if (!wgame.found) { if (button("se_install", cx - 190, yy + 15, 190, 40, "Install Minecraft", B_PRIMARY, IC_DOWN)) install_minecraft(); }
    else if (button("se_detect", cx - 160, yy + 15, 160, 40, "Detect again", B_SECONDARY, IC_REFRESH)) { detect_game(); toast(wgame.found ? "Minecraft found" : "Minecraft is not installed", wgame.found ? GOOD : BAD, IC_REFRESH); }
    yy += rh + 10;
    section(x, yy + 8, w, "LAUNCHING"); yy += 36;
    cx = row(x, yy, w, rh, "When Minecraft starts", "What the launcher does while you play", rn++);
    if (segmented("se_launch", cx - 400, yy + 15, 400, 40, launch_names, 3, &cfg.on_launch)) touch();
    yy += rh + 10;
    cx = row(x, yy, w, rh, "Check for Ember updates", "Look for a new release when the launcher opens", rn++);
    if (toggle("se_upd", cx - 44, yy + 23, &cfg.check_updates)) touch();
    yy += rh + 10;
    cx = row(x, yy, w, rh, "Launcher frame rate", "Lower it to save battery while the launcher is open", rn++);
    if (segmented("se_fps", cx - 330, yy + 15, 330, 40, fps_names, 3, &cfg.fps_cap)) touch();
    yy += rh + 10;
    section(x, yy + 8, w, "FILES"); yy += 36;
    cx = row(x, yy, w, rh, "Ember folder", "Your profiles, themes and launcher settings", rn++);
    if (button("se_open", cx - 160, yy + 15, 160, 40, "Open", B_SECONDARY, IC_FOLDER)) open_path(plat_data_dir());
    yy += rh + 10;
    cx = row(x, yy, w, rh, "Ember log", "What the client did the last time Minecraft started", rn++);
    if (button("se_log", cx - 160, yy + 15, 160, 40, "Open log", B_SECONDARY, IC_LINK)) { snprintf(b, sizeof b, "%s/client.log", plat_data_dir()); if (exists(b)) open_path(b); else toast("No log yet, start Minecraft first", T.acc, IC_INFO); }
    yy += rh + 30;
    scroll_end(x - 10, top, w + 20, H, yy - top);
}

/* ---- setup: what EmberSetup.exe shows when it isn't the installed copy */
static int setup_mode, setup_desktop = 1; static volatile int setup_state; static char setup_err[300];   /* 0 ask, 1 working, 2 done, 3 failed */
static void *setup_thread(void *u) { (void)u; setup_state = w_install(setup_desktop, setup_err, sizeof setup_err) ? 2 : 3; return 0; }
static void setup_page(void) {
    float cx = LW / 2, cy = LH * 0.28f, pulse = 0.5f + 0.5f * fsin(now_t * 1.8f);
    ember_logo(cx, cy, 58, T.acc, T.acc2, pulse * cfg.glow);
    tx_c(cx, cy + 86, "Ember Client", 40, W_BLACK, T.text);
    tx_c(cx, cy + 138, "for Minecraft for Windows", 15, W_MED, T.sub);
    float y = cy + 186;
    if (setup_state == 1) { float a0 = now_t * 5; arc(cx, y + 30, 18, 4, a0, a0 + 4, T.acc); tx_c(cx, y + 66, "Installing...", 15, W_SEMI, T.sub); return; }
    if (setup_state == 2) { w_run_installed(""); running = 0; return; }
    if (button("su_go", cx - 130, y, 260, 58, setup_state == 3 ? "Try again" : "Install", B_PRIMARY, IC_DOWN)) { setup_state = 1; pthread_t t; pthread_create(&t, 0, setup_thread, 0); pthread_detach(t); }
    toggle("su_desk", cx - 92, y + 80, &setup_desktop); tx(cx - 36, y + 82, "Desktop shortcut", 14.5f, W_SEMI, T.text);
    char b[700]; snprintf(b, sizeof b, "Installs to %s", w_install_dir());
    if (setup_state == 3) tx_c(cx, y + 126, setup_err, 13.5f, W_SEMI, BAD); else tx_c(cx, y + 126, b, 12.5f, W_MED, T.dim);
}

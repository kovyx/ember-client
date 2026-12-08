/* ================================================================ UI state (render thread only) */
static float mx, my;
static int mdown, mpress, mrelease, rpress, rdown;
static float wheel;
static int key_presses[32], nkp, key_releases[32], nkr;
enum { VIEW_MODULES, VIEW_SETTINGS };
static int gui_open, edit_mode, view = VIEW_MODULES;
static float gui_t, t_edit, t_side, t_page;
static int cat = CAT_ALL, page = -1, set_page = 0;
static float scroll, scroll_t, sscroll, sscroll_t, side_scroll, side_scroll_t;
static char search[32], set_search[32];
static char *edit_buf; static int edit_cap, enter_pressed;
static Setting *capturing, *dragging_slider;
static int cap_m = -1, cap_i;
static int drag_mod = -1, sel_mod = -1; static float drag_ox, drag_oy;
static int resizing; static float resize_start, resize_sx;
static int cursor_virtual;
static double t_start, t_last, gui_open_t;
static float dt;
static int fps_count; static double fps_t; static float fps_val, fps_lo, fps_hi, fps_1low, ft_hist[240]; static int ft_pos; static float ft_min, ft_max, ft_avg;
static double fps_shown_t; static float fps_shown, fps_shown_lo, fps_shown_hi, fps_shown_1l;
static double clicks[2][64]; static int nclick[2];
static unsigned key_counts[7];
static float zoom_cur = 1, zoom_extra = 1;
static float key_anim[8], click_kick;
static float cpu_pct = -1, gpu_pct = -1, ram_mb = -1, bat_pct = -1; static int bat_chg; static double stat_t;
static long long cpu_prev_total, cpu_prev_idle;
static float cps_hist[50]; static int cps_hpos; static double cps_hist_t;
static double overlay_ms; static float overlay_avg;
static int hud_dirty = 1, size_dirty = 1;   /* rebuild the cached HUD / ask for the window size again */
static int dev_pause;   /* test mode: skip all Ember work (dev command "pause 1") */
static int hud_hidden_f1, effects_reduced;

/* ---------------------------------------------------------------- notifications */
typedef struct { char msg[80]; col_t col; double t; float a; } Toast;
static Toast toasts[6]; static int ntoast;
static void notify_c(int kind, const char *msg, col_t c) {
    /* alerts come from modules the user turned on for exactly that, so they ignore the notification switches */
    if (!SB(M_NOTIF, N_ON) && kind != NT_ALERT) return;
    static const int ev[] = {-1, N_EV_MOD, N_EV_PROF, N_EV_THEME, N_EV_SAVE, N_EV_IO, N_EV_ERR, -1};
    if (ev[kind] >= 0 && !SB(M_NOTIF, ev[kind])) return;
    int max = SI(M_NOTIF, N_MAX);
    while (ntoast >= max || ntoast >= 6) { for (int i = 1; i < ntoast; i++) toasts[i - 1] = toasts[i]; ntoast--; }
    s_cpy(toasts[ntoast].msg, msg, 80); toasts[ntoast].col = c; toasts[ntoast].t = t_now; toasts[ntoast].a = 0; ntoast++;
    if (kind == NT_ERROR) LOG("%s", msg);
}
static void notify(int kind, const char *msg) { notify_c(kind, msg, kind == NT_ERROR ? bad_col() : ACC); }
static void notify_font_error(const char *name) { char b[96]; snprintf(b, sizeof b, "Font %.40s could not be loaded, using Inter", name); notify(NT_ERROR, b); }
static void mark_dirty(void) { dirty = 1; dirty_t = t_now; }
static void set_on(int m, int on) {
    if (!mods[m].toggleable || mods[m].on == on) return;
    mods[m].on = on;
    char b[64]; snprintf(b, sizeof b, "%s %s", mods[m].name, on ? "enabled" : "disabled");
    notify_c(NT_MODULE, b, on ? ACC : C_SUB);
    mark_dirty();
}

/* ---------------------------------------------------------------- hit testing and clipping */
static float clip_x, clip_y, clip_w, clip_h; static int clip_on;
static int input_block;   /* a popup owns the mouse this frame */
static int in_rect(float x, float y, float w, float h) {
    if (input_block) return 0;
    if (clip_on && (mx < clip_x || my < clip_y || mx >= clip_x + clip_w || my >= clip_y + clip_h)) return 0;
    return mx >= x && my >= y && mx < x + w && my < y + h;
}
static GLint s_sc[4]; static int sc_saved;   /* the game's scissor box, read only on frames that clip something */
static void scissor(GLint x, GLint y, GLsizei w, GLsizei h) {
    if (!sc_saved) { glGetIntegerv(GL_SCISSOR_BOX, s_sc); sc_saved = 1; }
    glEnable(GL_SCISSOR_TEST); glScissor(x, y, w, h);
}
static void set_clip(float x, float y, float w, float h) {
    flush();
    clip_on = 1; clip_x = x; clip_y = y; clip_w = w; clip_h = h;
    /* scissor in screen space: apply the animation transform */
    float sx = xf_cx + (x - xf_cx) * xf_s + xf_dx, sy = xf_cy + (y - xf_cy) * xf_s + xf_dy;
    GLint cy = (GLint)(SH - (sy + h * xf_s)), cw = (GLint)maxf(0, w * xf_s), ch = (GLint)maxf(0, h * xf_s);
    if (rec_on) { rec_cur.clip = 1; rec_cur.sc[0] = (GLint)sx; rec_cur.sc[1] = cy; rec_cur.sc[2] = cw; rec_cur.sc[3] = ch; return; }
    scissor((GLint)sx, cy, cw, ch);
}
static void no_clip(void) { flush(); clip_on = 0; if (rec_on) { rec_cur.clip = 0; return; } glDisable(GL_SCISSOR_TEST); }

/* ---------------------------------------------------------------- HUD editor history */
typedef struct { float x[M_COUNT], y[M_COUNT], sc[M_COUNT]; unsigned char on[M_COUNT], lock[M_COUNT]; int z[M_COUNT]; } Snap;
static Snap hist[48]; static int hpos, hcount; static double last_scale_t;
static Snap take_snap(void) {
    Snap s;
    for (int m = 0; m < M_COUNT; m++) {
        s.x[m] = mods[m].x; s.y[m] = mods[m].y; s.sc[m] = mods[m].style >= 0 ? STY(m, SS_SCALE).v : 1;
        s.on[m] = (unsigned char)mods[m].on; s.lock[m] = (unsigned char)mods[m].lock; s.z[m] = mods[m].z;
    }
    return s;
}
static void apply_snap(const Snap *s) {
    for (int m = 0; m < M_COUNT; m++) {
        mods[m].x = s->x[m]; mods[m].y = s->y[m]; if (mods[m].style >= 0) STY(m, SS_SCALE).v = s->sc[m];
        mods[m].on = s->on[m]; mods[m].lock = s->lock[m]; mods[m].z = s->z[m];
    }
    mark_dirty();
}
static void hist_push(void) {
    if (hpos >= 48) { for (int i = 1; i < 48; i++) hist[i - 1] = hist[i]; hpos = 47; }
    hist[hpos++] = take_snap(); hcount = hpos;
}
static void undo(void) {
    if (hpos <= 0) return;
    if (hpos == hcount) { hist_push(); hpos--; }
    hpos--; apply_snap(&hist[hpos]);
}
static void redo(void) { if (hpos + 1 < hcount) { hpos++; apply_snap(&hist[hpos]); } }

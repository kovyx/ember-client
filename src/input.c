/* ================================================================ input (callbacks run on the window thread) */
enum { EV_KEY = 1, EV_BTN, EV_MOVE_ABS, EV_MOVE_REL, EV_SCROLL, EV_TOGGLE_GUI, EV_ZOOMSCROLL, EV_CLICK, EV_OPEN_SETTINGS, EV_OPEN_EDITOR, EV_TOUCH, EV_CHAR };
typedef struct { int type, a, b; float x, y; double t; } Ev;
#define QN 512
static Ev q[QN];
static volatile int q_head, q_tail;
static volatile char q_lock;
static void push_ev(int type, int a, int b, float x, float y) {
    while (__atomic_test_and_set(&q_lock, __ATOMIC_ACQUIRE)) {}
    int n = (q_head + 1) % QN;
    if (n != q_tail) { Ev *e = &q[q_head]; e->type = type; e->a = a; e->b = b; e->x = x; e->y = y; e->t = now_s(); q_head = n; }
    __atomic_clear(&q_lock, __ATOMIC_RELEASE);
}
static int pop_ev(Ev *out) {
    int r = 0;
    while (__atomic_test_and_set(&q_lock, __ATOMIC_ACQUIRE)) {}
    if (q_tail != q_head) { *out = q[q_tail]; q_tail = (q_tail + 1) % QN; r = 1; }
    __atomic_clear(&q_lock, __ATOMIC_RELEASE);
    return r;
}
static void *win;
static volatile int a_gui, a_capture, a_guikey = K_RSHIFT, a_setkey, a_editkey, a_zoomkey = 'C', a_zoomscroll = 1, a_cpscap;
static volatile unsigned char keydown[512], mbdown[8];
static volatile float mouse_motion;     /* accumulated relative mouse movement while playing (motion blur) */
static volatile int dbg;
/* input statistics: only ever added to here; the render thread keeps its own snapshots */
static volatile float in_dist, in_dx, in_dy; static volatile int in_scroll; static volatile double in_last_t;
static double lim_t[64]; static int lim_n, lim_swallow;

static int locked(void) { return win ? game_window_is_mouse_locked(win) : 0; }

static _Bool cb_key(void *u, int key, int action) {
    (void)u;
    if (dbg) LOG("key %d act %d gui=%d", key, action, a_gui);
    in_last_t = now_s();
    if (key >= 0 && key < 512) keydown[key] = action != 2;
    if (a_capture) { push_ev(EV_KEY, key, action, 0, 0); return action != 2; }
    if (key == a_guikey && key != 0) { if (action == 0) push_ev(EV_TOGGLE_GUI, 0, 0, 0, 0); return 1; }
    if (!a_gui && key != 0 && (key == a_setkey || key == a_editkey)) {
        if (action == 0) push_ev(key == a_setkey ? EV_OPEN_SETTINGS : EV_OPEN_EDITOR, 0, 0, 0, 0);
        return 1;
    }
    push_ev(EV_KEY, key, action, 0, 0);
    if (a_gui) return action != 2;
    return 0;
}
static _Bool cb_button(void *u, double x, double y, int btn, int action) {
    (void)u;
    if (dbg) LOG("btn %d act %d at %.0f,%.0f gui=%d", btn, action, x, y, a_gui);
    if (btn >= 0 && btn < 8) mbdown[btn] = action == 0;
    in_last_t = now_s();
    if (a_gui) { push_ev(EV_BTN, btn, action, (float)x, (float)y); return action == 0; }
    if (btn == 1 && action == 1 && lim_swallow) { lim_swallow = 0; return 1; }
    if (action == 0 && (btn == 1 || btn == 2) && locked()) {
        if (btn == 1 && a_cpscap > 0) {
            double t = now_s(); int n = 0;
            for (int i = 0; i < lim_n; i++) if (t - lim_t[i] < 1.0) lim_t[n++] = lim_t[i];
            lim_n = n;
            if (lim_n >= a_cpscap) { lim_swallow = 1; mbdown[1] = 0; return 1; }
            if (lim_n < 64) lim_t[lim_n++] = t;
        }
        push_ev(EV_CLICK, btn, 0, 0, 0);
    }
    return 0;
}
static _Bool cb_move(void *u, double x, double y, _Bool rel) {
    (void)u;
    if (!a_gui) {
        if (rel) { float d = (float)((x < 0 ? -x : x) + (y < 0 ? -y : y)); mouse_motion += d; in_dist += d; in_dx += (float)x; in_dy += (float)y; if (d > 0) in_last_t = now_s(); }
        return 0;
    }
    in_last_t = now_s();
    push_ev(rel ? EV_MOVE_REL : EV_MOVE_ABS, 0, 0, (float)x, (float)y);
    return 1;
}
static _Bool cb_scroll(void *u, double x, double y, double dx, double dy) {
    (void)u; (void)x; (void)y; (void)dx;
    in_last_t = now_s();
    if (!a_gui) in_scroll++;
    if (a_gui) { push_ev(EV_SCROLL, 0, 0, 0, (float)dy); return 1; }
    int zk = a_zoomkey;
    if (a_zoomscroll && zk > 0 && zk < 512 && keydown[zk] && locked()) { push_ev(EV_ZOOMSCROLL, 0, 0, 0, (float)dy); return 1; }
    return 0;
}
static void on_window_created(void *u) {
    (void)u;
    win = game_window_get_primary_window();
    if (!win) { LOG("no primary window"); return; }
    game_window_add_keyboard_callback(win, 0, cb_key);
    game_window_add_mouse_button_callback(win, 0, cb_button);
    game_window_add_mouse_position_callback(win, 0, cb_move);
    game_window_add_mouse_scroll_callback(win, 0, cb_scroll);
    LOG("input hooked");
}

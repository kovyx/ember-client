/* ================================================================ Windows: the client as seen by client_win.c
 * Included last by ember.c. client_win.c is compiled on its own because windows.h clashes with Ember's names. */
#include "client_api.h"

void ember_start(void) { mod_init(); }
void ember_frame(void) { on_swap(0, 0, 0); }
void ember_graphics_lost(void) {                         /* new device: every texture, buffer and program is gone */
    gl_ok = gl_failed = 0; fonts_ready = 0; vao_ready = 0; vao = hud_vao = 0;
    frame_w = frame_h = prev_w = prev_h = prev_valid = 0;
    for (int i = 1; i < MAXFONTS; i++) { fonts[i].tex = 0; fonts[i].state = 0; }
    hud_dirty = size_dirty = 1;
}
int ember_key(int key, int action) { return cb_key(0, key, action); }
void ember_char(int c) { if (c >= 32 && c < 127) push_ev(EV_CHAR, c, 0, 0, 0); }
int ember_button(double x, double y, int btn, int action) { return cb_button(0, x, y, btn, action); }
void ember_move(double x, double y, int relative) { cb_move(0, x, y, relative != 0); }
int ember_scroll(double dy) { return cb_scroll(0, 0, 0, 0, dy); }
int ember_menu_open(void) { return a_gui; }
int ember_cps_limited(void) { return a_cpscap > 0; }
int ember_zoom_scroll(void) { int k = a_zoomkey; return a_zoomscroll && k > 0 && k < 512 && keydown[k]; }
void ember_release_all(void) {                           /* the window lost focus: no key is held any more */
    for (int i = 0; i < 512; i++) if (keydown[i]) { keydown[i] = 0; push_ev(EV_KEY, i, 2, 0, 0); }
    for (int i = 0; i < 8; i++) mbdown[i] = 0;
    if (a_gui) push_ev(EV_BTN, 1, 1, 0, 0);
}
int ember_drawing(void) { return gl_ok && !gl_failed; }

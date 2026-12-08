#ifndef EMBER_CLIENT_API_H
#define EMBER_CLIENT_API_H
void ember_start(void);
void ember_frame(void);              /* between gd_begin and gd_end */
void ember_graphics_lost(void);
/* input; a non-zero answer means "Ember used it, hide it from the game" */
int ember_key(int key, int action);  /* action 0 = press, 1 = repeat, 2 = release */
void ember_char(int c);
int ember_button(double x, double y, int btn, int action);
void ember_move(double x, double y, int relative);
int ember_scroll(double dy);
int ember_menu_open(void);
int ember_cps_limited(void);
int ember_zoom_scroll(void);
void ember_release_all(void);
int ember_drawing(void);

/* shared with the launcher: "Local\EmberClient.<process id>" */
enum { EMBER_LOADED = 1, EMBER_DRAWING = 2, EMBER_FAILED = 3 };
typedef struct { unsigned size; volatile int state, api; char version[16]; char error[256]; } EmberStatus;
#endif

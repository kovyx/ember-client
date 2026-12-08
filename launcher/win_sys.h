/* Ember Launcher on Windows: everything that needs windows.h (win_sys.c), reached through plain C types. */
#ifndef EMBER_WIN_SYS_H
#define EMBER_WIN_SYS_H

/* ---- window and drawing (Direct3D 11 through src/win/gl_d3d.c) */
typedef struct { float mx, my; int mdown, mpress, mrelease, ntyped, back, enter, esc, tab, closed, visible; float wheel; char typed[64]; } WinIn;
int w_open(int w, int h);
void w_events(WinIn *in);            /* one-frame fields are reset by the caller */
int w_begin(void);
void w_end(int wait_for_screen);
void w_cursor(int hand);
void w_show(int show);
float w_dpi(void);                   /* 1 = 100 % */
void w_copy(const char *text);
void w_open_url(const char *url);    /* a web page, a folder or a ms-windows-store link */
int w_ask(const char *title, const char *text, int question);   /* message box; 1 = yes / ok */
int w_exists(const char *path);      /* 0 no, 1 file, 2 folder */
int w_single_instance(void);         /* 0 = another launcher window was brought to the front */

/* ---- Minecraft for Windows */
typedef struct { int found, too_old; char version[64]; char dir[600]; } WinGame;
void w_find_game(WinGame *g);
enum { WG_IDLE, WG_STARTING, WG_RUNNING };
extern volatile int wg_state, wg_closed, wg_problem;   /* closed / problem: set once, the launcher clears them */
extern char wg_msg[300];
int w_start_game(const char *dll);   /* start Minecraft (or use the running one) and load Ember into it */

/* ---- web: HTTP status, or 0 = no connection. out is always terminated */
int w_http(const char *method, const char *url, const char *headers, const char *body, char *out, int cap);
int w_download(const char *url, const char *path);
void w_url_encode(const char *in, char *out, int cap);

/* ---- setup: copies this .exe to %LOCALAPPDATA%\Programs\Ember, no administrator rights needed */
const char *w_install_dir(void);
int w_is_installed_copy(void);
int w_write_client(char *dll_path, int cap);            /* puts EmberClient.dll next to the launcher */
int w_install(int desktop_icon, char *err, int cap);
void w_run_installed(const char *args);
int w_run(const char *exe, const char *args);
void w_uninstall_start(void);        /* from the installed copy: hands over to a copy in %TEMP% */
void w_uninstall_finish(void);       /* in that copy */
#endif

/* Windows platform layer for Ember Client, included by base.c instead of the Linux libc/launcher declarations.
 * It deliberately does not include windows.h (its macros clash with Ember's names); everything Windows-specific
 * lives in client_win.c and sys_win.c and is reached through the small API below.
 *
 * The rest of the client stays unchanged: client_win.c implements the same game_window_* API the Linux launcher has,
 * and a small "GL on Direct3D" layer (gl_d3d.c) behind eglGetProcAddress, so the renderer runs as it does on Linux. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ---- libc differences */
FILE *plat_fopen(const char *path, const char *mode);   /* UTF-8 paths, always binary */
int plat_remove(const char *path);
int plat_rename(const char *from, const char *to);      /* replaces an existing file */
#define fopen plat_fopen
#define remove plat_remove
#define rename plat_rename
int plat_mkdir(const char *path);
#define mkdir(p, m) plat_mkdir(p)
static inline struct tm *plat_localtime_r(const time_t *t, struct tm *out) { return localtime_s(out, t) == 0 ? out : 0; }
#define localtime_r plat_localtime_r
long plat_tz_offset_seconds(void);           /* local time minus UTC */
const char *plat_tz_name(void);

typedef struct DIR DIR;
struct dirent { unsigned char d_type; char d_name[260]; };   /* d_type 4 = directory, as on Linux */
DIR *plat_opendir(const char *);
struct dirent *plat_readdir(DIR *);
int plat_closedir(DIR *);
#define opendir plat_opendir
#define readdir plat_readdir
#define closedir plat_closedir

double plat_now(void);
void plat_sleep_ns(long long ns);
const char *plat_data_dir(void);             /* %APPDATA%\Ember (created) */
const char *plat_home_dir(void);             /* %USERPROFILE% */
void plat_log(const char *fmt, ...);
#define LOG(...) plat_log(__VA_ARGS__)

/* ---- system statistics (the Linux build reads /proc and /sys instead) */
int plat_cpu_times(long long *idle, long long *total);
float plat_proc_mem_mb(void);
int plat_battery(float *pct, int *charging);
int plat_net_bytes(long long *rx, long long *tx);
void plat_cpu_name(char *out, int cap);
int plat_cpu_threads(void);
float plat_uptime(void);
int plat_proc_cpu_ticks(long long *ticks100); /* user+kernel time of the game in 1/100 s */
int plat_proc_threads(void);
void plat_os_version(char *out, int cap);

/* ---- EGL / GL entry points (served by gl_d3d.c) */
typedef void *EGLDisplay;
typedef void *EGLSurface;
void *plat_gl_proc(const char *name);
unsigned plat_query_surface(EGLDisplay, EGLSurface, int, int *);
#define eglGetProcAddress plat_gl_proc
#define eglQuerySurface plat_query_surface
#define EGL_HEIGHT 0x3056
#define EGL_WIDTH 0x3057

/* ---- the same window API the Linux launcher (mcpelauncher) gives mods */
void *game_window_get_primary_window(void);
_Bool game_window_is_mouse_locked(void *);
void game_window_add_keyboard_callback(void *, void *, _Bool (*)(void *, int, int));
void game_window_add_mouse_button_callback(void *, void *, _Bool (*)(void *, double, double, int, int));
void game_window_add_mouse_position_callback(void *, void *, _Bool (*)(void *, double, double, _Bool));
void game_window_add_mouse_scroll_callback(void *, void *, _Bool (*)(void *, double, double, double, double));
void game_window_add_window_creation_callback(void *, void (*)(void *));
void game_window_add_swap_buffers_callback(void *, void (*)(void *, EGLDisplay, EGLSurface));

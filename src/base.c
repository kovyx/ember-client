/*
 * Ember Client - a PvP / HUD client mod for the Minecraft Bedrock Launcher
 * (mcpelauncher, Linux). Loaded by the launcher from data/mcpelauncher/mods/.
 *
 * Everything is drawn by us with OpenGL right before the game presents a frame
 * (game_window_add_swap_buffers_callback), and input comes from the launcher's
 * window callbacks (returning true swallows the event so the game never sees it).
 */
#include <stdint.h>
#include <stddef.h>
#include "font_atlas.h"

#define EMBER_VERSION "2.0"

#if defined(EMBER_LAUNCHER) && defined(_WIN32)
#include "../launcher/plat_win.h"
#elif defined(EMBER_LAUNCHER)
#include "../launcher/plat.h"   /* Ember Launcher: a normal Linux program with the real libc */
#elif defined(_WIN32)
#include "win/plat_win.h"
#else
/* ================================================================ libc (bionic, via launcher shim) */
typedef struct FILE FILE;
extern FILE *fopen(const char *, const char *);
extern int fclose(FILE *);
extern char *fgets(char *, int, FILE *);
extern int fputs(const char *, FILE *);
extern int snprintf(char *, size_t, const char *, ...);
extern char *getenv(const char *);
extern int mkdir(const char *, unsigned);
extern int remove(const char *);
extern int rename(const char *, const char *);
extern void *memcpy(void *, const void *, size_t);
extern void *memset(void *, int, size_t);
extern size_t fread(void *, size_t, size_t, FILE *);
extern size_t fwrite(const void *, size_t, size_t, FILE *);
typedef struct DIR DIR;
struct dirent { uint64_t d_ino; int64_t d_off; unsigned short d_reclen; unsigned char d_type; char d_name[256]; };
extern DIR *opendir(const char *);
extern struct dirent *readdir(DIR *);
extern int closedir(DIR *);
struct timespec { long tv_sec; long tv_nsec; };
extern int clock_gettime(int, struct timespec *);
extern int nanosleep(const struct timespec *, struct timespec *);
typedef long time_t;
struct tm { int tm_sec, tm_min, tm_hour, tm_mday, tm_mon, tm_year, tm_wday, tm_yday, tm_isdst; long tm_gmtoff; const char *tm_zone; };
extern time_t time(time_t *);
extern struct tm *localtime_r(const time_t *, struct tm *);
extern int __android_log_print(int prio, const char *tag, const char *fmt, ...);
#define LOG(...) __android_log_print(4, "EmberClient", __VA_ARGS__)

/* ================================================================ launcher APIs */
typedef void *EGLDisplay;
typedef void *EGLSurface;
extern void *eglGetProcAddress(const char *);
extern unsigned eglQuerySurface(EGLDisplay, EGLSurface, int, int *);
#define EGL_HEIGHT 0x3056
#define EGL_WIDTH 0x3057

extern void *game_window_get_primary_window(void);
extern _Bool game_window_is_mouse_locked(void *);
extern void game_window_add_keyboard_callback(void *, void *, _Bool (*)(void *, int, int));
extern void game_window_add_mouse_button_callback(void *, void *, _Bool (*)(void *, double, double, int, int));
extern void game_window_add_mouse_position_callback(void *, void *, _Bool (*)(void *, double, double, _Bool));
extern void game_window_add_mouse_scroll_callback(void *, void *, _Bool (*)(void *, double, double, double, double));
extern void game_window_add_window_creation_callback(void *, void (*)(void *));
extern void game_window_add_swap_buffers_callback(void *, void (*)(void *, EGLDisplay, EGLSurface));

#endif

#ifdef EMBER_ANDROID
#define TOUCH_UI 1.4f                 /* phone screens are small: HUD, editor and notifications are drawn larger */
#define MOUSE_WORD "Swipe"
static char and_dir[400];             /* where LeviLauncher lets Ember keep its files */
static int and_battery(float *pct, int *charging);
static int and_net_bytes(long long *rx, long long *tx, double *t);
static volatile int and_kb, and_ms;   /* a real keyboard / mouse is connected */
#define KEYS_UI and_kb                /* show key settings and the Keybinds page */
static void and_soc_name(char *out, int cap);
#else
#define TOUCH_UI 1.0f
#define MOUSE_WORD "Mouse"
#define KEYS_UI 1
#endif

/* ================================================================ small helpers */
static int s_len(const char *s) { int n = 0; while (s[n]) n++; return n; }
static int s_eq(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return *a == *b; }
static int s_starts(const char *a, const char *p) { while (*p && *a == *p) a++, p++; return !*p; }
static void s_cpy(char *d, const char *s, int cap) { int i = 0; for (; s[i] && i < cap - 1; i++) d[i] = s[i]; d[i] = 0; }
static const char *s_find(const char *h, const char *n) { for (; *h; h++) if (s_starts(h, n)) return h; return 0; }
static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static float minf(float a, float b) { return a < b ? a : b; }
static float maxf(float a, float b) { return a > b ? a : b; }
static float absf(float a) { return a < 0 ? -a : a; }
static float roundf_(float v) { return (float)(long)(v + (v >= 0 ? 0.5f : -0.5f)); }
static float approach(float cur, float target, float dt, float speed) {
    float a = dt * speed; if (a > 1) a = 1; return cur + (target - cur) * a;
}
static float ease(float t) { t = clampf(t, 0, 1); return t * t * (3 - 2 * t); }
static float fsin(float x) {
    const float PI = 3.14159265f, TAU = 6.2831853f;
    x -= TAU * (float)(long)(x / TAU); if (x > PI) x -= TAU; if (x < -PI) x += TAU;
    float y = 1.27323954f * x - 0.405284735f * x * absf(x);
    return 0.225f * (y * absf(y) - y) + y;
}
static float fcos(float x) { return fsin(x + 1.5707963f); }
#ifdef _WIN32
static double now_s(void) { return plat_now(); }
#else
static double now_s(void) { struct timespec t; clock_gettime(1, &t); return t.tv_sec + t.tv_nsec * 1e-9; }
#endif
static float parse_f(const char *s) {
    float sign = 1, v = 0, frac = 0.1f; int dot = 0;
    while (*s == ' ' || *s == '\t') s++;
    if (*s == '-') sign = -1, s++;
    for (; *s; s++) {
        if (*s == '.') { dot = 1; continue; }
        if (*s < '0' || *s > '9') break;
        if (dot) { v += (*s - '0') * frac; frac *= 0.1f; } else v = v * 10 + (*s - '0');
    }
    return sign * v;
}
static uint32_t parse_hex(const char *s) {
    uint32_t v = 0; if (*s == '#') s++;
    for (; *s; s++) {
        int d = (*s >= '0' && *s <= '9') ? *s - '0' : (*s >= 'a' && *s <= 'f') ? *s - 'a' + 10 : (*s >= 'A' && *s <= 'F') ? *s - 'A' + 10 : -1;
        if (d < 0) break;
        v = v * 16 + (uint32_t)d;
    }
    return v;
}
static int read_file(const char *path, char *buf, int cap) {
    FILE *f = fopen(path, "r"); if (!f) { buf[0] = 0; return 0; }
    int n = 0; buf[0] = 0;
    while (n < cap - 1 && fgets(buf + n, cap - n, f)) n += s_len(buf + n);
    fclose(f); return n;
}

/* ================================================================ colors (0xAARRGGBB) */
typedef uint32_t col_t;
static col_t lerpc(col_t a, col_t b, float t) {
    t = clampf(t, 0, 1); col_t o = 0;
    for (int sh = 0; sh < 32; sh += 8) {
        float x = ((a >> sh) & 255) * (1 - t) + ((b >> sh) & 255) * t;
        o |= (col_t)(x + 0.5f) << sh;
    }
    return o;
}
static col_t alpha(col_t c, float a) { return (c & 0xFFFFFF) | ((col_t)(clampf(((c >> 24) & 255) * a, 0, 255)) << 24); }
static col_t hsv(float h, float s, float v, float a) {
    h -= (float)(long)h; if (h < 0) h += 1;
    float f = h * 6; int i = (int)f; f -= i;
    float p = v * (1 - s), q = v * (1 - f * s), t = v * (1 - (1 - f) * s), r, g, b;
    switch (i % 6) { case 0: r = v, g = t, b = p; break; case 1: r = q, g = v, b = p; break; case 2: r = p, g = v, b = t; break;
                     case 3: r = p, g = q, b = v; break; case 4: r = t, g = p, b = v; break; default: r = v, g = p, b = q; }
    return ((col_t)(a * 255 + 0.5f) << 24) | ((col_t)(r * 255 + 0.5f) << 16) | ((col_t)(g * 255 + 0.5f) << 8) | (col_t)(b * 255 + 0.5f);
}
static void to_hsv(col_t c, float *h, float *s, float *v, float *a) {
    float r = ((c >> 16) & 255) / 255.f, g = ((c >> 8) & 255) / 255.f, b = (c & 255) / 255.f;
    float mx = maxf(r, maxf(g, b)), mn = minf(r, minf(g, b)), d = mx - mn;
    *v = mx; *s = mx > 0 ? d / mx : 0; *a = (c >> 24) / 255.f;
    if (d <= 0) return;
    float hh = mx == r ? (g - b) / d : mx == g ? 2 + (b - r) / d : 4 + (r - g) / d;
    hh /= 6; if (hh < 0) hh += 1; *h = hh;
}

static col_t ACC, ACC2;
static col_t theme_cache[40];   /* filled from the theme settings every frame (see theme_refresh) */
#define TC(i) (theme_cache[i])
enum { TH_BG, TH_BG2, TH_SIDE, TH_PANEL, TH_CARD, TH_CARD_H, TH_BTN, TH_BTN_H, TH_ACC, TH_ACC2, TH_TEXT, TH_SUB, TH_MUTED,
       TH_BORDER, TH_SEP, TH_MOD_ON, TH_MOD_OFF, TH_TOG_ON, TH_TOG_OFF, TH_SLIDER, TH_SLIDER_BG, TH_SCROLL, TH_TIP_BG,
       TH_TIP_TEXT, TH_SEARCH, TH_NOTIF_BG, TH_HUD_BG, TH_HUD_TEXT, TH_HUD_BORDER, TH_COUNT };
#define C_BG      TC(TH_BG)
#define C_SIDE    TC(TH_SIDE)
#define C_CARD    TC(TH_CARD)
#define C_CARD_H  TC(TH_CARD_H)
#define C_LINE    TC(TH_SEP)
#define C_TEXT    TC(TH_TEXT)
#define C_SUB     TC(TH_SUB)
#define C_DIM     TC(TH_MUTED)
#define NPRESET 12
static const col_t presets[NPRESET] = {0xFFFFFFFF, 0xFF000000, 0xFFFF4B4B, 0xFFFF8A2B, 0xFFFFE04B, 0xFF4BFF7A,
                                       0xFF4BE8FF, 0xFF4B7BFF, 0xFFB04BFF, 0xFFFF4BC8, 0xFF8B909B, 0x00000000};

/* ================================================================ GL */
typedef unsigned int GLuint; typedef int GLint; typedef unsigned int GLenum; typedef int GLsizei;
typedef float GLfloat; typedef unsigned char GLboolean; typedef intptr_t GLsizeiptr; typedef char GLchar;
#define GL_TRIANGLES 4
#define GL_BLEND 0x0BE2
#define GL_SRC_ALPHA 0x0302
#define GL_ONE_MINUS_SRC_ALPHA 0x0303
#define GL_ONE 1
#define GL_DEPTH_TEST 0x0B71
#define GL_CULL_FACE 0x0B44
#define GL_SCISSOR_TEST 0x0C11
#define GL_STENCIL_TEST 0x0B90
#define GL_TEXTURE_2D 0x0DE1
#define GL_TEXTURE_MIN_FILTER 0x2801
#define GL_TEXTURE_MAG_FILTER 0x2800
#define GL_TEXTURE_WRAP_S 0x2802
#define GL_TEXTURE_WRAP_T 0x2803
#define GL_LINEAR 0x2601
#define GL_CLAMP_TO_EDGE 0x812F
#define GL_RGBA 0x1908
#define GL_RGB 0x1907
#define GL_UNSIGNED_BYTE 0x1401
#define GL_FLOAT 0x1406
#define GL_ARRAY_BUFFER 0x8892
#define GL_STREAM_DRAW 0x88E0
#define GL_VERTEX_SHADER 0x8B31
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#define GL_CURRENT_PROGRAM 0x8B8D
#define GL_ARRAY_BUFFER_BINDING 0x8894
#define GL_TEXTURE_BINDING_2D 0x8069
#define GL_ACTIVE_TEXTURE 0x84E0
#define GL_TEXTURE0 0x84C0
#define GL_VIEWPORT 0x0BA2
#define GL_SCISSOR_BOX 0x0C10
#define GL_COLOR_WRITEMASK 0x0C23
#define GL_BLEND_SRC_RGB 0x80C9
#define GL_BLEND_DST_RGB 0x80C8
#define GL_BLEND_SRC_ALPHA 0x80CB
#define GL_BLEND_DST_ALPHA 0x80CA
#define GL_BLEND_EQUATION_RGB 0x8009
#define GL_BLEND_EQUATION_ALPHA 0x883D
#define GL_FUNC_ADD 0x8006
#define GL_FRAMEBUFFER 0x8D40
#define GL_DRAW_FRAMEBUFFER_BINDING 0x8CA6
#define GL_READ_FRAMEBUFFER_BINDING 0x8CAA
#define GL_READ_FRAMEBUFFER 0x8CA8
#define GL_DRAW_FRAMEBUFFER 0x8CA9
#define GL_VERTEX_ARRAY_BINDING 0x85B5
#define GL_SAMPLER_BINDING 0x8919
#define GL_VERSION 0x1F02
#define GL_RENDERER 0x1F01
#define GL_UNPACK_ALIGNMENT 0x0CF5
#define GL_UNPACK_ROW_LENGTH 0x0CF2
#define GL_UNPACK_SKIP_ROWS 0x0CF3
#define GL_UNPACK_SKIP_PIXELS 0x0CF4
#define GL_PIXEL_UNPACK_BUFFER 0x88EC
#define GL_PIXEL_UNPACK_BUFFER_BINDING 0x88EF
#define GL_READ_BUFFER 0x0C02
#define GL_BACK 0x0405

#define GLFN(ret, name, args) static ret (*name) args;
#define GL_FUNCS(X) \
    X(void, glEnable, (GLenum)) X(void, glDisable, (GLenum)) X(GLboolean, glIsEnabled, (GLenum)) \
    X(void, glGetIntegerv, (GLenum, GLint *)) X(void, glGetBooleanv, (GLenum, GLboolean *)) \
    X(const unsigned char *, glGetString, (GLenum)) X(GLenum, glGetError, (void)) \
    X(void, glBlendFuncSeparate, (GLenum, GLenum, GLenum, GLenum)) X(void, glBlendEquationSeparate, (GLenum, GLenum)) \
    X(void, glViewport, (GLint, GLint, GLsizei, GLsizei)) X(void, glScissor, (GLint, GLint, GLsizei, GLsizei)) \
    X(void, glColorMask, (GLboolean, GLboolean, GLboolean, GLboolean)) \
    X(void, glGenTextures, (GLsizei, GLuint *)) X(void, glBindTexture, (GLenum, GLuint)) X(void, glActiveTexture, (GLenum)) \
    X(void, glTexParameteri, (GLenum, GLenum, GLint)) X(void, glPixelStorei, (GLenum, GLint)) \
    X(void, glTexImage2D, (GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *)) \
    X(void, glCopyTexSubImage2D, (GLenum, GLint, GLint, GLint, GLint, GLint, GLsizei, GLsizei)) \
    X(void, glGenBuffers, (GLsizei, GLuint *)) X(void, glBindBuffer, (GLenum, GLuint)) \
    X(void, glBufferData, (GLenum, GLsizeiptr, const void *, GLenum)) \
    X(GLuint, glCreateShader, (GLenum)) X(void, glShaderSource, (GLuint, GLsizei, const GLchar *const *, const GLint *)) \
    X(void, glCompileShader, (GLuint)) X(void, glGetShaderiv, (GLuint, GLenum, GLint *)) \
    X(void, glGetShaderInfoLog, (GLuint, GLsizei, GLsizei *, GLchar *)) X(GLuint, glCreateProgram, (void)) \
    X(void, glAttachShader, (GLuint, GLuint)) X(void, glBindAttribLocation, (GLuint, GLuint, const GLchar *)) \
    X(void, glLinkProgram, (GLuint)) X(void, glGetProgramiv, (GLuint, GLenum, GLint *)) X(void, glUseProgram, (GLuint)) \
    X(GLint, glGetUniformLocation, (GLuint, const GLchar *)) X(void, glUniform1i, (GLint, GLint)) \
    X(void, glUniform2f, (GLint, GLfloat, GLfloat)) X(void, glUniform4f, (GLint, GLfloat, GLfloat, GLfloat, GLfloat)) \
    X(void, glEnableVertexAttribArray, (GLuint)) X(void, glDisableVertexAttribArray, (GLuint)) \
    X(void, glVertexAttribPointer, (GLuint, GLint, GLenum, GLboolean, GLsizei, const void *)) \
    X(void, glDrawArrays, (GLenum, GLint, GLsizei)) X(void, glBindFramebuffer, (GLenum, GLuint)) \
    X(void, glReadPixels, (GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *)) X(void, glDeleteTextures, (GLsizei, const GLuint *))
GL_FUNCS(GLFN)
static void (*glGenVertexArrays)(GLsizei, GLuint *);
static void (*glBindVertexArray)(GLuint);
static void (*glBindSampler)(GLuint, GLuint);
static void (*glReadBuffer)(GLenum);

static int gl_ok, gl_failed, gl_desktop, gl3;
static GLuint prog, prog_fx, vbo, vao, hud_vbo, hud_vao, tex_atlas, tex_frame, tex_prev;
static GLint u_scr, u_tex, u_post, u_post2, u_box, u_bc, u_fx0, u_fx1, u_fx2, u_fx3, u_fx4;
static int frame_w, frame_h, prev_w, prev_h, prev_valid;
static char gl_renderer[96], gl_version[96];

/* ================================================================ vertex batch */
typedef struct { float x, y, u, v; uint32_t c; } Vtx;
#define MAXV 36000
static Vtx vb[MAXV];
static int nv;
static float SW, SH;
static float g_alpha = 1;
#define WU (1.5f / FONT_W)
#define WV (1.5f / FONT_H)

static uint32_t pack(col_t c) {
    uint32_t a = (uint32_t)(((c >> 24) & 255) * g_alpha);
    return (a << 24) | ((c & 255) << 16) | (c & 0xFF00) | ((c >> 16) & 255);
}
static void flush(void);
/* HUD cache: while rec_on, flush() stores a draw command instead of drawing (see hud_cached in hud.c) */
typedef struct { GLuint tex; int first, count, box_on, clip; float box[4], bc[4]; GLint sc[4]; } RecCmd;
#define MAXREC 512
static RecCmd rec[MAXREC], rec_cur; static int nrec, rec_on, rec_first, rec_full;
/* global transform used by the menu open/close animations: scale about (xf_cx, xf_cy), then offset */
static float xf_s = 1, xf_cx, xf_cy, xf_dx, xf_dy;
static float italic_k;   /* synthetic italic shear, only set while drawing glyphs */
static float glyph_base;
static void vtx(float x, float y, float u, float v, uint32_t c) {
    if (italic_k != 0) x += (glyph_base - y) * italic_k;
    if (xf_s != 1) { x = xf_cx + (x - xf_cx) * xf_s; y = xf_cy + (y - xf_cy) * xf_s; }
    Vtx *p = &vb[nv++]; p->x = x + xf_dx; p->y = y + xf_dy; p->u = u; p->v = v; p->c = c;
}
static GLuint cur_tex;
static void need_tex(GLuint t) { if (cur_tex != t) { flush(); glBindTexture(GL_TEXTURE_2D, t); cur_tex = t; } }
#define SHAPE() need_tex(tex_atlas)
static void quad4(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1,
                  col_t c00, col_t c10, col_t c01, col_t c11) {
    if (nv + 6 > MAXV) flush();
    uint32_t a = pack(c00), b = pack(c10), c = pack(c01), d = pack(c11);
    vtx(x0, y0, u0, v0, a); vtx(x1, y0, u1, v0, b); vtx(x1, y1, u1, v1, d);
    vtx(x0, y0, u0, v0, a); vtx(x1, y1, u1, v1, d); vtx(x0, y1, u0, v1, c);
}
static void quad(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, col_t c) {
    quad4(x0, y0, x1, y1, u0, v0, u1, v1, c, c, c, c);
}
static void rect(float x, float y, float w, float h, col_t c) { SHAPE(); if (w > 0 && h > 0) quad(x, y, x + w, y + h, WU, WV, WU, WV, c); }
static void grad_h(float x, float y, float w, float h, col_t a, col_t b) { SHAPE(); quad4(x, y, x + w, y + h, WU, WV, WU, WV, a, b, a, b); }
static void grad_v(float x, float y, float w, float h, col_t a, col_t b) { SHAPE(); quad4(x, y, x + w, y + h, WU, WV, WU, WV, a, a, b, b); }
static void outline(float x, float y, float w, float h, float t, col_t c) {
    rect(x, y, w, t, c); rect(x, y + h - t, w, t, c); rect(x, y + t, t, h - 2 * t, c); rect(x + w - t, y + t, t, h - 2 * t, c);
}
static void nine(float x, float y, float w, float h, float r, col_t c, int sx, int sy) {
    if (w <= 0 || h <= 0) return;
    SHAPE();
    r = minf(r, minf(w, h) * 0.5f);
    float u0 = sx / (float)FONT_W, u1 = (sx + 32) / (float)FONT_W, u2 = (sx + 64) / (float)FONT_W;
    float v0 = sy / (float)FONT_H, v1 = (sy + 32) / (float)FONT_H, v2 = (sy + 64) / (float)FONT_H;
    float xa = x + r, xb = x + w - r, ya = y + r, yb = y + h - r;
    quad(x, y, xa, ya, u0, v0, u1, v1, c);   quad(xa, y, xb, ya, u1, v0, u1, v1, c);   quad(xb, y, x + w, ya, u1, v0, u2, v1, c);
    quad(x, ya, xa, yb, u0, v1, u1, v1, c);  quad(xa, ya, xb, yb, u1, v1, u1, v1, c);  quad(xb, ya, x + w, yb, u1, v1, u2, v1, c);
    quad(x, yb, xa, y + h, u0, v1, u1, v2, c); quad(xa, yb, xb, y + h, u1, v1, u1, v2, c); quad(xb, yb, x + w, y + h, u1, v1, u2, v2, c);
}
static void rrect(float x, float y, float w, float h, float r, col_t c) {
    if (r < 0.75f) rect(x, y, w, h, c); else nine(x, y, w, h, r, c, CIRCLE_X, CIRCLE_Y);
}
static void rrect_border(float x, float y, float w, float h, float r, float t, col_t border, col_t fill) {
    rrect(x, y, w, h, r, border); rrect(x + t, y + t, w - 2 * t, h - 2 * t, maxf(0, r - t), fill);
}
static void shadow(float x, float y, float w, float h, float r, float spread, col_t c) {
    nine(x - spread, y - spread, w + 2 * spread, h + 2 * spread, r + spread, c, GLOW_X, GLOW_Y);
}
static void circle(float cx, float cy, float rad, col_t c) { nine(cx - rad, cy - rad, rad * 2, rad * 2, rad, c, CIRCLE_X, CIRCLE_Y); }
static void ring(float cx, float cy, float r, float th, col_t c) {
    SHAPE();
    uint32_t p = pack(c);
    for (int i = 0; i < 48; i++) {
        float a0 = i * 6.2831853f / 48, a1 = (i + 1) * 6.2831853f / 48;
        float s0 = fsin(a0), c0 = fcos(a0), s1 = fsin(a1), c1 = fcos(a1), ri = r - th / 2, ro = r + th / 2;
        if (nv + 6 > MAXV) flush();
        vtx(cx + c0 * ri, cy + s0 * ri, WU, WV, p); vtx(cx + c0 * ro, cy + s0 * ro, WU, WV, p); vtx(cx + c1 * ro, cy + s1 * ro, WU, WV, p);
        vtx(cx + c0 * ri, cy + s0 * ri, WU, WV, p); vtx(cx + c1 * ro, cy + s1 * ro, WU, WV, p); vtx(cx + c1 * ri, cy + s1 * ri, WU, WV, p);
    }
}
/* checkerboard behind colors with alpha (cells are cut to the box, so no scissor is needed) */
static void checker(float x, float y, float w, float h, float cell) {
    rect(x, y, w, h, 0xFF9A9A9A);
    int row = 0;
    for (float yy = 0; yy < h; yy += cell, row++)
        for (float xx = (row & 1) ? cell : 0; xx < w; xx += cell * 2)
            rect(x + xx, y + yy, minf(cell, w - xx), minf(cell, h - yy), 0xFF6A6A6A);
}
/* exact anti-aliased rounded box with a border, drawn by the SDF shader path (own draw call) */
static void box_sdf(float x, float y, float w, float h, float r, float bw, col_t fill, col_t border) {
    if (w <= 0 || h <= 0) return;
    SHAPE(); flush();
    float a = ((border >> 24) & 255) / 255.f * g_alpha;
    if (rec_on) {
        float rad = r; RecCmd *rc = &rec_cur; rc->box_on = 1;
        rc->box[0] = w; rc->box[1] = h; rc->box[2] = minf(rad, minf(w, h) * 0.5f); rc->box[3] = bw;
        rc->bc[0] = ((border >> 16) & 255) / 255.f; rc->bc[1] = ((border >> 8) & 255) / 255.f; rc->bc[2] = (border & 255) / 255.f; rc->bc[3] = a;
        quad(x, y, x + w, y + h, 0, 0, w, h, fill);
        flush(); rc->box_on = 0;
        return;
    }
    glUniform4f(u_post, 0, 0, 0, 2);
    glUniform4f(u_box, w, h, minf(r, minf(w, h) * 0.5f), bw);
    glUniform4f(u_bc, ((border >> 16) & 255) / 255.f, ((border >> 8) & 255) / 255.f, (border & 255) / 255.f, a);
    quad(x, y, x + w, y + h, 0, 0, w, h, fill);
    flush();
    glUniform4f(u_post, 1, 1, 1, 0);
}


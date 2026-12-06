/* Ember Launcher platform layer: the real libc, plus X11 and EGL loaded with dlopen at runtime.
 * No X11/EGL/GL development headers are needed to build, and the binary only needs the libraries
 * every Linux desktop that runs Minecraft already has (libX11, libEGL, Mesa). Included by src/base.c. */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <dlfcn.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/wait.h>

#define LOG(...) (fprintf(stderr, "[ember-launcher] " __VA_ARGS__), fputc('\n', stderr))

/* ---------------------------------------------------------------- EGL (subset) */
typedef void *EGLDisplay, *EGLSurface, *EGLContext, *EGLConfig;
typedef int EGLint;
#define EGL_NONE 0x3038
#define EGL_RED_SIZE 0x3024
#define EGL_GREEN_SIZE 0x3023
#define EGL_BLUE_SIZE 0x3022
#define EGL_ALPHA_SIZE 0x3021
#define EGL_SAMPLES 0x3031
#define EGL_SAMPLE_BUFFERS 0x3032
#define EGL_SURFACE_TYPE 0x3033
#define EGL_WINDOW_BIT 0x0004
#define EGL_RENDERABLE_TYPE 0x3040
#define EGL_OPENGL_ES2_BIT 0x0004
#define EGL_OPENGL_ES_API 0x30A0
#define EGL_CONTEXT_CLIENT_VERSION 0x3098
#define EGL_HEIGHT 0x3056
#define EGL_WIDTH 0x3057
static void *(*eglGetProcAddress)(const char *);
static EGLDisplay (*eglGetDisplay)(void *);
static unsigned (*eglInitialize)(EGLDisplay, EGLint *, EGLint *);
static unsigned (*eglBindAPI)(unsigned);
static unsigned (*eglChooseConfig)(EGLDisplay, const EGLint *, EGLConfig *, EGLint, EGLint *);
static EGLSurface (*eglCreateWindowSurface)(EGLDisplay, EGLConfig, unsigned long, const EGLint *);
static EGLContext (*eglCreateContext)(EGLDisplay, EGLConfig, EGLContext, const EGLint *);
static unsigned (*eglMakeCurrent)(EGLDisplay, EGLSurface, EGLSurface, EGLContext);
static unsigned (*eglSwapBuffers)(EGLDisplay, EGLSurface);
static unsigned (*eglSwapInterval)(EGLDisplay, EGLint);
static unsigned (*eglQuerySurface)(EGLDisplay, EGLSurface, EGLint, EGLint *);

/* ---------------------------------------------------------------- X11 (subset, LP64 layouts) */
typedef struct _XDisplay Display;
typedef unsigned long XID, Window, Atom, KeySym, XTime, XCursor;
typedef int XBool;
typedef struct { int type; unsigned long serial; XBool send_event; Display *display; Window window, root, subwindow; XTime time;
                 int x, y, x_root, y_root; unsigned int state; unsigned int code; XBool same_screen; } XInputEvent;  /* key, button, motion */
typedef struct { int type; unsigned long serial; XBool send_event; Display *display; Window event, window;
                 int x, y, width, height, border_width; Window above; XBool override_redirect; } XConfigureEvent;
typedef struct { int type; unsigned long serial; XBool send_event; Display *display; Window window; Atom message_type; int format;
                 union { char b[20]; short s[10]; long l[5]; } data; } XClientMessageEvent;
typedef union { int type; XInputEvent xi; XConfigureEvent xconfigure; XClientMessageEvent xclient; long pad[24]; } XEvent;
typedef struct { long flags; int x, y, width, height, min_width, min_height, max_width, max_height, width_inc, height_inc;
                 struct { int x, y; } min_aspect, max_aspect; int base_width, base_height, win_gravity; } XSizeHints;
enum { X_KeyPress = 2, X_KeyRelease = 3, X_ButtonPress = 4, X_ButtonRelease = 5, X_MotionNotify = 6, X_LeaveNotify = 8,
       X_FocusIn = 9, X_FocusOut = 10, X_Expose = 12, X_UnmapNotify = 18, X_MapNotify = 19, X_ConfigureNotify = 22, X_ClientMessage = 33 };
#define X_EVENT_MASK ((1L << 0) | (1L << 1) | (1L << 2) | (1L << 3) | (1L << 5) | (1L << 6) | (1L << 15) | (1L << 17) | (1L << 21))
#define X_PMinSize (1L << 4)
static Display *(*XOpenDisplay)(const char *);
static Window (*XDefaultRootWindow)(Display *);
static Window (*XCreateSimpleWindow)(Display *, Window, int, int, unsigned, unsigned, unsigned, unsigned long, unsigned long);
static int (*XSelectInput)(Display *, Window, long);
static int (*XMapWindow)(Display *, Window);
static int (*XMapRaised)(Display *, Window);
static int (*XUnmapWindow)(Display *, Window);
static int (*XStoreName)(Display *, Window, const char *);
static Atom (*XInternAtom)(Display *, const char *, XBool);
static int (*XSetWMProtocols)(Display *, Window, Atom *, int);
static int (*XPending)(Display *);
static int (*XNextEvent)(Display *, XEvent *);
static int (*XLookupString)(XInputEvent *, char *, int, KeySym *, void *);
static int (*XChangeProperty)(Display *, Window, Atom, Atom, int, int, const unsigned char *, int);
static XCursor (*XCreateFontCursor)(Display *, unsigned);
static int (*XDefineCursor)(Display *, Window, XCursor);
static void (*XSetWMNormalHints)(Display *, Window, XSizeHints *);
static int (*XFlush)(Display *);
static int (*XCloseDisplay)(Display *);

#define XK_Escape 0xff1b
#define XK_BackSpace 0xff08
#define XK_Return 0xff0d
#define XK_KP_Enter 0xff8d
#define XK_Tab 0xff09
#define XK_Left 0xff51
#define XK_Right 0xff53
#define XK_Up 0xff52
#define XK_Down 0xff54
#define XK_F11 0xffc8

static int plat_load(void) {
    void *x = dlopen("libX11.so.6", RTLD_NOW | RTLD_GLOBAL), *e = dlopen("libEGL.so.1", RTLD_NOW | RTLD_GLOBAL);
    if (!x) { LOG("libX11.so.6 not found"); return 0; }
    if (!e) { LOG("libEGL.so.1 not found (install Mesa)"); return 0; }
#define LX(n) if (!(*(void **)&n = dlsym(x, #n))) { LOG("missing %s", #n); return 0; }
#define LE(n) if (!(*(void **)&n = dlsym(e, #n))) { LOG("missing %s", #n); return 0; }
    LX(XOpenDisplay) LX(XDefaultRootWindow) LX(XCreateSimpleWindow) LX(XSelectInput) LX(XMapWindow) LX(XMapRaised) LX(XUnmapWindow)
    LX(XStoreName) LX(XInternAtom) LX(XSetWMProtocols) LX(XPending) LX(XNextEvent) LX(XLookupString) LX(XChangeProperty)
    LX(XCreateFontCursor) LX(XDefineCursor) LX(XSetWMNormalHints) LX(XFlush) LX(XCloseDisplay)
    LE(eglGetProcAddress) LE(eglGetDisplay) LE(eglInitialize) LE(eglBindAPI) LE(eglChooseConfig) LE(eglCreateWindowSurface)
    LE(eglCreateContext) LE(eglMakeCurrent) LE(eglSwapBuffers) LE(eglSwapInterval) LE(eglQuerySurface)
    return 1;
}

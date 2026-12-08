/* ================================================================ Ember Client for Windows
 * EmberClient.dll, loaded into Minecraft for Windows (the GDK version, 1.21.120 and newer) by Ember Launcher.
 *
 *   frames   Present / Present1 of the game's swap chain: Ember draws just before the picture goes to the screen.
 *            ResizeBuffers / ResizeBuffers1: Ember lets go of the old buffers first.
 *            ExecuteCommandLists: which Direct3D 12 queue the game draws with.
 *   keyboard the window procedure (the game reads keys from window messages)
 *   mouse    the window procedure for Ember itself. The game reads the mouse through Microsoft's GameInput, so
 *            IGameInputReading::GetMouseState is filtered while the menu is open.
 *
 * All hooks replace entries in function tables of system interfaces. No game code is read or changed, so nothing
 * here depends on the Minecraft version. */
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <d3d11.h>
#include <d3d12.h>
#include <dxgi1_5.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include "gl_d3d.h"
#include "client_api.h"

#define EMBER_VERSION "2.0"
extern void plat_log(const char *fmt, ...);
#define LOG plat_log
#define REL(p) do { if (p) { IUnknown_Release((IUnknown *)(p)); (p) = 0; } } while (0)

static EmberStatus *status; static EmberStatus status_local;
static HWND game_wnd; static WNDPROC game_proc; static int wnd_unicode;
static volatile LONG started;

static void set_status(int state, const char *err) {
    if (status->state == state) return;
    if (err) snprintf(status->error, sizeof status->error, "%s", err);
    status->api = gd_api; status->state = state;
}
static int patch(void **slot, void *to, void **orig) {
    DWORD old;
    if (*slot == to) return 1;
    if (!VirtualProtect(slot, sizeof *slot, PAGE_READWRITE, &old)) return 0;
    *orig = InterlockedExchangePointer(slot, to);
    VirtualProtect(slot, sizeof *slot, old, &old);
    return 1;
}

/* ---------------------------------------------------------------- cursor
 * While playing, the game hides the cursor and keeps it inside the window. While Ember's menu is open the cursor has
 * to move freely: the game's own ClipCursor / SetCursorPos calls are remembered instead of carried out. Ember draws
 * its own cursor when the system one is hidden. */
static BOOL (WINAPI *o_clip)(const RECT *); static BOOL (WINAPI *o_setpos)(int, int);
static RECT clip_want; static int clip_have, menu_was; static POINT pos_before;
static BOOL WINAPI h_clip(const RECT *r) {
    if (r) { clip_want = *r; clip_have = 1; } else clip_have = 0;
    return ember_menu_open() ? TRUE : o_clip(r);
}
static BOOL WINAPI h_setpos(int x, int y) { return ember_menu_open() ? TRUE : o_setpos(x, y); }
static int focused(void) { return game_wnd && GetForegroundWindow() == game_wnd; }

void *game_window_get_primary_window(void) { return game_wnd ? (void *)game_wnd : (void *)&started; }
_Bool game_window_is_mouse_locked(void *w) {             /* playing = our window is in front and the cursor is hidden */
    static int was; static ULONGLONG t; ULONGLONG now = GetTickCount64(); (void)w;
    if (now - t < 15) return was;
    t = now;
    CURSORINFO c; c.cbSize = sizeof c;
    was = focused() && GetCursorInfo(&c) && c.flags == 0;
    return was;
}
void game_window_add_keyboard_callback(void *w, void *u, _Bool (*f)(void *, int, int)) { (void)w; (void)u; (void)f; }
void game_window_add_mouse_button_callback(void *w, void *u, _Bool (*f)(void *, double, double, int, int)) { (void)w; (void)u; (void)f; }
void game_window_add_mouse_position_callback(void *w, void *u, _Bool (*f)(void *, double, double, _Bool)) { (void)w; (void)u; (void)f; }
void game_window_add_mouse_scroll_callback(void *w, void *u, _Bool (*f)(void *, double, double, double, double)) { (void)w; (void)u; (void)f; }
void game_window_add_window_creation_callback(void *u, void (*f)(void *)) { f(u); }
void game_window_add_swap_buffers_callback(void *u, void (*f)(void *, void *, void *)) { (void)u; (void)f; }   /* ember_frame() is called directly */

static void to_screen_px(POINT p, double *x, double *y) {  /* window coordinates -> the size the game renders at */
    RECT r; GetClientRect(game_wnd, &r);
    *x = p.x; *y = p.y;
    if (r.right > 0 && r.bottom > 0 && gd_width && gd_height) { *x = (double)p.x * gd_width / r.right; *y = (double)p.y * gd_height / r.bottom; }
}
static void cursor_frame(void) {                         /* once per frame, on the render thread */
    int menu = ember_menu_open();
    if (menu != menu_was) {
        menu_was = menu;
        if (menu) {
            GetCursorPos(&pos_before);
            (o_clip ? o_clip : ClipCursor)(0);
            if (game_window_is_mouse_locked(0)) { RECT r; GetClientRect(game_wnd, &r); POINT c = {r.right / 2, r.bottom / 2}; ClientToScreen(game_wnd, &c); (o_setpos ? o_setpos : SetCursorPos)(c.x, c.y); }
        } else if (focused()) {
            if (clip_have) { (o_setpos ? o_setpos : SetCursorPos)(pos_before.x, pos_before.y); (o_clip ? o_clip : ClipCursor)(&clip_want); }
        }
    }
    if (menu && focused()) {
        static POINT last; POINT p; double x, y;
        if (GetCursorPos(&p) && ScreenToClient(game_wnd, &p) && (p.x != last.x || p.y != last.y)) { last = p; to_screen_px(p, &x, &y); ember_move(x, y, 0); }
    }
}
/* the game's import table: which address it calls for a system function */
static int hook_import(const char *fn, void *to, void **orig) {
    unsigned char *m = (unsigned char *)GetModuleHandleW(0);
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(m + ((IMAGE_DOS_HEADER *)m)->e_lfanew);
    IMAGE_DATA_DIRECTORY *dd = &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    void *target = (void *)GetProcAddress(GetModuleHandleW(L"user32.dll"), fn);
    *orig = target;
    if (!dd->VirtualAddress || !target) return 0;
    for (IMAGE_IMPORT_DESCRIPTOR *d = (IMAGE_IMPORT_DESCRIPTOR *)(m + dd->VirtualAddress); d->Name; d++)
        for (void **t = (void **)(m + d->FirstThunk); *t; t++) if (*t == target) { void *o; return patch(t, to, &o); }
    return 0;
}

/* ---------------------------------------------------------------- window messages */
static volatile LONG btn_allowed; static volatile int btn_seen;   /* mouse buttons the CPS limiter let through */
static int vk_code(WPARAM w, LPARAM l) {                 /* Ember's codes: Windows codes, right-hand keys + 256 */
    int ext = (l >> 24) & 1, scan = (int)(l >> 16) & 255;
    switch (w) {
    case VK_SHIFT: return scan == 0x36 ? 16 | 256 : 16;
    case VK_CONTROL: return ext ? 17 | 256 : 17;
    case VK_MENU: return ext ? 18 | 256 : 18;
    case VK_LWIN: case VK_RWIN: return 1;
    default: return w < 256 ? (int)w : 0;
    }
}
static LRESULT pass(HWND h, UINT m, WPARAM w, LPARAM l) { return wnd_unicode ? CallWindowProcW(game_proc, h, m, w, l) : CallWindowProcA(game_proc, h, m, w, l); }
static volatile LONG title_due;
static void set_title(HWND h) {                          /* on the window's own thread, so nobody waits for anybody */
    wchar_t t[128]; InternalGetWindowText(h, t, 100);
    if (!wcsstr(t, L"Ember")) { if (!t[0]) wcscpy(t, L"Minecraft"); wcscat(t, L" | Ember Client"); SetWindowTextW(h, t); }
}
static LRESULT CALLBACK ember_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    int menu = ember_menu_open(), btn = 0, up = 0;
    if (title_due && InterlockedExchange(&title_due, 0)) set_title(h);
    switch (m) {
    case WM_KEYDOWN: case WM_SYSKEYDOWN: {
        if (w == VK_F4 && (GetKeyState(VK_MENU) & 0x8000)) break;                    /* Alt+F4 always works */
        int k = vk_code(w, l);
        if (k && ember_key(k, (l >> 30) & 1)) return 0;
        break; }
    case WM_KEYUP: case WM_SYSKEYUP: { int k = vk_code(w, l); if (k && ember_key(k, 2)) return 0; break; }
    case WM_CHAR: if (menu) { ember_char((int)w); return 0; } break;
    case WM_DEADCHAR: case WM_SYSCHAR: case WM_UNICHAR: if (menu) return 0; break;
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: btn = 1; break;
    case WM_LBUTTONUP: btn = 1; up = 1; break;
    case WM_RBUTTONDOWN: case WM_RBUTTONDBLCLK: btn = 2; break;
    case WM_RBUTTONUP: btn = 2; up = 1; break;
    case WM_MBUTTONDOWN: case WM_MBUTTONDBLCLK: btn = 3; break;
    case WM_MBUTTONUP: btn = 3; up = 1; break;
    case WM_XBUTTONDOWN: case WM_XBUTTONDBLCLK: btn = GET_XBUTTON_WPARAM(w) == 1 ? 4 : 5; break;
    case WM_XBUTTONUP: btn = GET_XBUTTON_WPARAM(w) == 1 ? 4 : 5; up = 1; break;
    case WM_MOUSEWHEEL: if (ember_scroll(GET_WHEEL_DELTA_WPARAM(w) / 120.0)) return 0; break;
    case WM_MOUSEMOVE: case WM_MOUSEHWHEEL: if (menu) return 0; break;               /* the position is read every frame */
    case WM_INPUT: if (menu) return DefWindowProcW(h, m, w, l); break;               /* Windows wants its clean-up there */
    case WM_KILLFOCUS: ember_release_all(); btn_allowed = 0; break;
    }
    if (btn) {
        POINT p = {GET_X_LPARAM(l), GET_Y_LPARAM(l)}; double x, y; to_screen_px(p, &x, &y);
        int used = ember_button(x, y, btn, up);
        LONG bit = 1L << (btn - 1);
        btn_seen = 1;
        if (up || used) InterlockedAnd(&btn_allowed, ~bit); else InterlockedOr(&btn_allowed, bit);
        if (used) return m >= WM_XBUTTONDOWN && m <= WM_XBUTTONDBLCLK;
    }
    return pass(h, m, w, l);
}
static void hook_window(HWND h) {
    if (!h || h == game_wnd) return;
    game_wnd = h; wnd_unicode = IsWindowUnicode(h);
    game_proc = (WNDPROC)(wnd_unicode ? SetWindowLongPtrW(h, GWLP_WNDPROC, (LONG_PTR)ember_proc) : SetWindowLongPtrA(h, GWLP_WNDPROC, (LONG_PTR)ember_proc));
    LOG("window hooked%s", game_proc ? "" : " (failed)");
    title_due = 1; PostMessageW(h, WM_NULL, 0, 0);
}

/* ---------------------------------------------------------------- GameInput
 * The layout below is the same in versions 1 to 4 of Microsoft's GameInput.h. Positions and the wheel are running
 * totals; the game uses the difference between two reads. Hiding movement therefore means: keep showing the old total
 * while the menu is open, and afterwards go on from there (an offset), so the camera does not jump. */
typedef struct { uint32_t buttons, positions; int64_t x, y, ax, ay, wx, wy; } GiMouse;
typedef bool (STDMETHODCALLTYPE *GiMouseFn)(void *, GiMouse *);
typedef uint32_t (STDMETHODCALLTYPE *GiCountFn)(void *);
typedef uint32_t (STDMETHODCALLTYPE *GiKeysFn)(void *, uint32_t, void *);
enum { GI_STAMP = 4, GI_DEVICE = 5, GI_KEYCOUNT = 12, GI_KEYS = 13, GI_MOUSE = 14 };
static struct { void **vt; GiMouseFn mouse; GiCountFn count; GiKeysFn keys; } gi[8]; static int ngi;
static struct { void *dev; uint64_t stamp; int64_t raw[4], off[4], held[4]; int init, frozen[2]; } gs[8]; static int ngs;
static CRITICAL_SECTION gi_cs; static __thread int gi_depth; static volatile int gi_used;
static int gi_find(void *self) { void **vt = *(void ***)self; for (int i = 0; i < ngi; i++) if (gi[i].vt == vt) return i; return 0; }
static void gi_filter(void *self, GiMouse *s) {
    void **vt = *(void ***)self, *dev = 0;
    ((void (STDMETHODCALLTYPE *)(void *, void **))vt[GI_DEVICE])(self, &dev);
    uint64_t stamp = ((uint64_t (STDMETHODCALLTYPE *)(void *))vt[GI_STAMP])(self);
    void *key = dev; REL(dev);                           /* only used to tell two mice apart */
    int64_t raw[4] = {s->x, s->y, s->wx, s->wy}, dx = 0, dy = 0;
    int menu = ember_menu_open(), freeze[2] = {menu, menu || ember_zoom_scroll()};
    EnterCriticalSection(&gi_cs);
    int i = 0; while (i < ngs && gs[i].dev != key) i++;
    if (i == ngs) { if (ngs < 8) ngs++; else i = 7; memset(&gs[i], 0, sizeof gs[i]); gs[i].dev = key; }
    if (!gs[i].init) { gs[i].init = 1; gs[i].stamp = stamp; memcpy(gs[i].raw, raw, sizeof raw); }
    if (stamp > gs[i].stamp) { dx = raw[0] - gs[i].raw[0]; dy = raw[1] - gs[i].raw[1]; gs[i].stamp = stamp; memcpy(gs[i].raw, raw, sizeof raw); }
    for (int g = 0; g < 2; g++) {                        /* g 0 = movement, 1 = wheel */
        if (freeze[g] && !gs[i].frozen[g]) for (int k = g * 2; k < g * 2 + 2; k++) gs[i].held[k] = raw[k] - gs[i].off[k];
        if (freeze[g]) for (int k = g * 2; k < g * 2 + 2; k++) gs[i].off[k] = raw[k] - gs[i].held[k];
        gs[i].frozen[g] = freeze[g];
    }
    s->x = raw[0] - gs[i].off[0]; s->y = raw[1] - gs[i].off[1]; s->wx = raw[2] - gs[i].off[2]; s->wy = raw[3] - gs[i].off[3];
    LeaveCriticalSection(&gi_cs);
    if (menu) s->buttons = 0;
    else {
        if (ember_cps_limited() && btn_seen) s->buttons &= ~1u | (uint32_t)(btn_allowed & 1);
        if (dx || dy) ember_move((double)dx, (double)dy, 1);   /* motion blur and the mouse modules */
    }
}
static bool STDMETHODCALLTYPE h_gi_mouse(void *self, GiMouse *s) {
    GiMouseFn f = gi[gi_find(self)].mouse;
    gi_depth++; bool ok = f(self, s); gi_depth--;
    if (ok && s && !gi_depth) {
        if (!gi_used) { gi_used = 1; LOG("the game reads the mouse through GameInput"); }
        gi_depth++; gi_filter(self, s); gi_depth--;
    }
    return ok;
}
static uint32_t STDMETHODCALLTYPE h_gi_count(void *self) { return ember_menu_open() && !gi_depth ? 0 : gi[gi_find(self)].count(self); }
static uint32_t STDMETHODCALLTYPE h_gi_keys(void *self, uint32_t n, void *o) { return ember_menu_open() && !gi_depth ? 0 : gi[gi_find(self)].keys(self, n, o); }
static void gi_hook(IUnknown *reading) {
    void **vt = *(void ***)reading, *o;
    for (int i = 0; i < ngi; i++) if (gi[i].vt == vt) return;
    if (ngi == 8) return;
    gi[ngi].vt = vt; gi[ngi].mouse = (GiMouseFn)vt[GI_MOUSE]; gi[ngi].count = (GiCountFn)vt[GI_KEYCOUNT]; gi[ngi].keys = (GiKeysFn)vt[GI_KEYS];
    ngi++;                                               /* the originals are known before the first call can arrive */
    patch(&vt[GI_MOUSE], (void *)h_gi_mouse, &o); patch(&vt[GI_KEYCOUNT], (void *)h_gi_count, &o); patch(&vt[GI_KEYS], (void *)h_gi_keys, &o);
    LOG("GameInput hooked (table %d)", ngi);
}
static int gi_try(void) {                                /* a reading only exists once the mouse or keyboard was used */
    static const GUID ver[4] = {
        {0xf2daae4c, 0x4d21, 0x4250, {0x89, 0x53, 0x4f, 0x79, 0x1e, 0x62, 0x79, 0xab}}, {0x20efc1c7, 0x5d9a, 0x43ba, {0xb2, 0x6f, 0xb8, 0x07, 0xfa, 0x48, 0x60, 0x9c}},
        {0xbbaa66d2, 0x837a, 0x40f7, {0xa3, 0x03, 0x91, 0x7d, 0x50, 0x09, 0x55, 0xf4}}, {0x40ffb7e4, 0x6150, 0x407a, {0xb4, 0x39, 0x13, 0x2b, 0xad, 0xc0, 0x8d, 0x2d}}};
    static const wchar_t *const dll[2] = {L"GameInputRedist.dll", L"GameInput.dll"};
    static IUnknown *in[8]; static int nin, made[2], loaded;
    for (int d = 0; d < 2; d++) {
        HMODULE m = GetModuleHandleW(dll[d]); if (!m || made[d]) continue;
        made[d] = loaded = 1;
        HRESULT (WINAPI *init)(const GUID *, void **) = (HRESULT (WINAPI *)(const GUID *, void **))(void *)GetProcAddress(m, "GameInputInitialize");
        if (!init) { LOG("%ls has no GameInputInitialize", dll[d]); continue; }
        for (int v = 0; v < 4; v++) { void *p = 0; if (nin < 8 && SUCCEEDED(init(&ver[v], &p)) && p) in[nin++] = p; }
        LOG("%ls: %d interfaces", dll[d], nin);
    }
    int got = 0;
    for (int i = 0; i < nin; i++) for (uint32_t kind = 0x10; kind <= 0x20; kind += 0x10) {     /* keyboard, mouse */
        IUnknown *r = 0; void **vt = *(void ***)in[i];
        if (SUCCEEDED(((HRESULT (STDMETHODCALLTYPE *)(void *, uint32_t, void *, void **))vt[4])(in[i], kind, 0, (void **)&r)) && r) { gi_hook(r); if (kind == 0x20) got++; IUnknown_Release(r); }
    }
    return loaded && nin && got == nin;
}

/* ---------------------------------------------------------------- frames */
typedef HRESULT (STDMETHODCALLTYPE *PresentFn)(IDXGISwapChain *, UINT, UINT);
typedef HRESULT (STDMETHODCALLTYPE *Present1Fn)(IDXGISwapChain1 *, UINT, UINT, const DXGI_PRESENT_PARAMETERS *);
typedef HRESULT (STDMETHODCALLTYPE *ResizeFn)(IDXGISwapChain *, UINT, UINT, UINT, DXGI_FORMAT, UINT);
typedef HRESULT (STDMETHODCALLTYPE *Resize1Fn)(IDXGISwapChain3 *, UINT, UINT, UINT, DXGI_FORMAT, UINT, const UINT *, IUnknown *const *);
typedef void (STDMETHODCALLTYPE *ExecFn)(ID3D12CommandQueue *, UINT, ID3D12CommandList *const *);
static struct { void **vt; PresentFn present; Present1Fn present1; ResizeFn resize; Resize1Fn resize1; } sw[4]; static int nsw;
static struct { void **vt; ExecFn exec; } qt[4]; static int nqt;
static ID3D12CommandQueue *volatile last_queue; static __thread ID3D12CommandQueue *my_queue;
static __thread int in_ember;
static CRITICAL_SECTION draw_cs;
static int sw_find(void *s) { void **vt = *(void ***)s; for (int i = 0; i < nsw; i++) if (sw[i].vt == vt) return i; return 0; }

static void STDMETHODCALLTYPE h_exec(ID3D12CommandQueue *q, UINT n, ID3D12CommandList *const *l) {
    void **vt = *(void ***)q; int i = 0; while (i < nqt - 1 && qt[i].vt != vt) i++;
    if (!in_ember && my_queue != q) {
        D3D12_COMMAND_QUEUE_DESC d; ((D3D12_COMMAND_QUEUE_DESC *(STDMETHODCALLTYPE *)(ID3D12CommandQueue *, D3D12_COMMAND_QUEUE_DESC *))vt[18])(q, &d);
        if (d.Type == D3D12_COMMAND_LIST_TYPE_DIRECT) { my_queue = q; last_queue = q; }
    }
    qt[i].exec(q, n, l);
}
static int same_device(ID3D12CommandQueue *q, IDXGISwapChain *s) {
    ID3D12Device *a = 0, *b = 0; int same = 0;
    if (q && SUCCEEDED(ID3D12CommandQueue_GetDevice(q, &IID_ID3D12Device, (void **)&a)) && SUCCEEDED(IDXGISwapChain_GetDevice(s, &IID_ID3D12Device, (void **)&b))) same = a == b;
    REL(a); REL(b); return same;
}
static void draw(IDXGISwapChain *s, UINT flags) {
    if (in_ember || (flags & DXGI_PRESENT_TEST)) return;
    EnterCriticalSection(&draw_cs); in_ember = 1;
    static IDXGISwapChain *known; static int gen, frames, ok_size, checked; static ID3D12CommandQueue *queue;
    if (s != known) {                                    /* the game's window; ignore the tiny ones other programs create */
        DXGI_SWAP_CHAIN_DESC d; HWND h = 0;
        if (SUCCEEDED(IDXGISwapChain_GetDesc(s, &d))) h = d.OutputWindow;
        if (!h || !IsWindow(h)) { while ((h = FindWindowExW(0, h, L"Bedrock", 0))) { DWORD pid; GetWindowThreadProcessId(h, &pid); if (pid == GetCurrentProcessId()) break; } }
        ok_size = h && IsWindowVisible(h) && d.BufferDesc.Width >= 200 && d.BufferDesc.Height >= 150;
        if (ok_size) { known = s; hook_window(h); queue = 0; checked = 0; }
    }
    if (ok_size && s == known) {
        if (!checked) {                                  /* Direct3D 12: the queue this thread, or else the game, last used */
            ID3D12Device *d12 = 0;
            if (SUCCEEDED(IDXGISwapChain_GetDevice(s, &IID_ID3D12Device, (void **)&d12))) {
                REL(d12); queue = same_device(my_queue, s) ? my_queue : same_device(last_queue, s) ? last_queue : 0; checked = queue != 0;
            } else checked = 1;
        }
        if (checked && gd_begin(s, queue)) {
            if (gen != gd_generation) { gen = gd_generation; ember_graphics_lost(); }
            cursor_frame();
            ember_frame();
            gd_end();
            if (ember_drawing()) { if (++frames == 1) LOG("first frame drawn, %dx%d", gd_width, gd_height); set_status(EMBER_DRAWING, 0); }
            else set_status(EMBER_FAILED, gd_error);
        } else if (checked && gd_error[0]) set_status(EMBER_FAILED, gd_error);
    } else if (!ok_size) known = 0;
    in_ember = 0; LeaveCriticalSection(&draw_cs);
}
static UINT unlock(IDXGISwapChain *s, UINT *interval, UINT flags) {   /* FPS Unlock */
    if (!gd_unlock_fps || in_ember) return flags;
    *interval = 0;
    DXGI_SWAP_CHAIN_DESC d; BOOL full = 0;
    if (SUCCEEDED(IDXGISwapChain_GetDesc(s, &d)) && (d.Flags & DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING) && SUCCEEDED(IDXGISwapChain_GetFullscreenState(s, &full, 0)) && !full) flags |= DXGI_PRESENT_ALLOW_TEARING;
    return flags;
}
static HRESULT STDMETHODCALLTYPE h_present(IDXGISwapChain *s, UINT interval, UINT flags) {
    PresentFn f = sw[sw_find(s)].present;
    if (in_ember) return f(s, interval, flags);
    draw(s, flags); flags = unlock(s, &interval, flags);
    in_ember = 1; HRESULT hr = f(s, interval, flags); in_ember = 0;     /* Present may call Present1 inside */
    return hr;
}
static HRESULT STDMETHODCALLTYPE h_present1(IDXGISwapChain1 *s, UINT interval, UINT flags, const DXGI_PRESENT_PARAMETERS *p) {
    Present1Fn f = sw[sw_find(s)].present1;
    if (in_ember) return f(s, interval, flags, p);
    draw((IDXGISwapChain *)s, flags); flags = unlock((IDXGISwapChain *)s, &interval, flags);
    in_ember = 1; HRESULT hr = f(s, interval, flags, p); in_ember = 0;
    return hr;
}
static void before_resize(void) { if (in_ember) return; EnterCriticalSection(&draw_cs); gd_release_buffers(); LeaveCriticalSection(&draw_cs); }
static HRESULT STDMETHODCALLTYPE h_resize(IDXGISwapChain *s, UINT n, UINT w, UINT h, DXGI_FORMAT f, UINT fl) { before_resize(); return sw[sw_find(s)].resize(s, n, w, h, f, fl); }
static HRESULT STDMETHODCALLTYPE h_resize1(IDXGISwapChain3 *s, UINT n, UINT w, UINT h, DXGI_FORMAT f, UINT fl, const UINT *m, IUnknown *const *q) { before_resize(); return sw[sw_find(s)].resize1(s, n, w, h, f, fl, m, q); }

static void hook_swapchain(IDXGISwapChain1 *s) {
    void **vt = *(void ***)s, *o; IDXGISwapChain3 *s3 = 0;
    for (int i = 0; i < nsw; i++) if (sw[i].vt == vt) return;
    if (nsw == 4) return;
    int has3 = SUCCEEDED(IDXGISwapChain1_QueryInterface(s, &IID_IDXGISwapChain3, (void **)&s3)) && *(void ***)s3 == vt;
    REL(s3);
    sw[nsw].vt = vt; sw[nsw].present = (PresentFn)vt[8]; sw[nsw].present1 = (Present1Fn)vt[22]; sw[nsw].resize = (ResizeFn)vt[13]; if (has3) sw[nsw].resize1 = (Resize1Fn)vt[39];
    nsw++;
    patch(&vt[13], (void *)h_resize, &o); if (has3) patch(&vt[39], (void *)h_resize1, &o);
    patch(&vt[8], (void *)h_present, &o); patch(&vt[22], (void *)h_present1, &o);
}
/* a small invisible window with its own swap chain: only used to find the function tables the game's objects share */
static int hook_graphics(void) {
    HMODULE dxgi = LoadLibraryW(L"dxgi.dll"), m11 = LoadLibraryW(L"d3d11.dll"), m12 = GetModuleHandleW(L"d3d12.dll");
    HRESULT (WINAPI *mkfac)(REFIID, void **) = (void *)GetProcAddress(dxgi, "CreateDXGIFactory1");
    PFN_D3D11_CREATE_DEVICE mk11 = (PFN_D3D11_CREATE_DEVICE)(void *)GetProcAddress(m11, "D3D11CreateDevice");
    PFN_D3D12_CREATE_DEVICE mk12 = m12 ? (PFN_D3D12_CREATE_DEVICE)(void *)GetProcAddress(m12, "D3D12CreateDevice") : 0;
    if (!mkfac) return 0;
    HWND w = CreateWindowExW(0, L"STATIC", L"", WS_OVERLAPPED, 0, 0, 64, 64, 0, 0, 0, 0);
    IDXGIFactory2 *fac = 0; HRESULT hr = mkfac(&IID_IDXGIFactory2, (void **)&fac);
    DXGI_SWAP_CHAIN_DESC1 d; memset(&d, 0, sizeof d); d.Width = d.Height = 64; d.Format = DXGI_FORMAT_R8G8B8A8_UNORM; d.SampleDesc.Count = 1; d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; d.BufferCount = 2; d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    if (SUCCEEDED(hr) && mk11) {
        ID3D11Device *dev = 0; IDXGISwapChain1 *s = 0;
        hr = mk11(0, D3D_DRIVER_TYPE_HARDWARE, 0, 0, 0, 0, D3D11_SDK_VERSION, &dev, 0, 0);
        if (SUCCEEDED(hr)) hr = IDXGIFactory2_CreateSwapChainForHwnd(fac, (IUnknown *)dev, w, &d, 0, 0, &s);
        if (SUCCEEDED(hr)) hook_swapchain(s); else LOG("Direct3D 11 probe failed (0x%08lX)", (unsigned long)hr);
        REL(s); if (dev) { ID3D11DeviceContext *c = 0; ID3D11Device_GetImmediateContext(dev, &c); ID3D11DeviceContext_ClearState(c); ID3D11DeviceContext_Flush(c); REL(c); } REL(dev);
    }
    DestroyWindow(w); w = CreateWindowExW(0, L"STATIC", L"", WS_OVERLAPPED, 0, 0, 64, 64, 0, 0, 0, 0);
    if (fac && mk12) {
        ID3D12Device *dev = 0; ID3D12CommandQueue *q = 0; IDXGISwapChain1 *s = 0; D3D12_COMMAND_QUEUE_DESC qd; memset(&qd, 0, sizeof qd);
        hr = mk12(0, D3D_FEATURE_LEVEL_11_0, &IID_ID3D12Device, (void **)&dev);
        if (SUCCEEDED(hr)) hr = ID3D12Device_CreateCommandQueue(dev, &qd, &IID_ID3D12CommandQueue, (void **)&q);
        if (SUCCEEDED(hr)) {
            void **vt = *(void ***)q, *o; qt[0].vt = vt; qt[0].exec = (ExecFn)vt[10]; nqt = 1; patch(&vt[10], (void *)h_exec, &o);
            hr = IDXGIFactory2_CreateSwapChainForHwnd(fac, (IUnknown *)q, w, &d, 0, 0, &s);
        }
        if (SUCCEEDED(hr)) hook_swapchain(s); else LOG("Direct3D 12 probe failed (0x%08lX)", (unsigned long)hr);
        REL(s); REL(q); REL(dev);
    }
    REL(fac); DestroyWindow(w);
    LOG("graphics hooked: %d swap chain tables, Direct3D 12 %s", nsw, nqt ? "yes" : "not in use");
    return nsw > 0;
}

/* ---------------------------------------------------------------- start */
static DWORD WINAPI start(void *u) {
    (void)u;
    LOG("Ember Client " EMBER_VERSION " for Windows");
    ember_start();
    set_status(EMBER_LOADED, 0);
    if (!hook_import("ClipCursor", (void *)h_clip, (void **)&o_clip)) LOG("the game does not import ClipCursor");
    if (!hook_import("SetCursorPos", (void *)h_setpos, (void **)&o_setpos)) LOG("the game does not import SetCursorPos");
    GetClipCursor(&clip_want); clip_have = clip_want.right - clip_want.left < GetSystemMetrics(SM_CXVIRTUALSCREEN);
    if (!hook_graphics()) { set_status(EMBER_FAILED, "Direct3D could not be hooked"); LOG("no swap chain table found, Ember cannot draw"); return 0; }
    for (int i = 0; i < 1200; i++) {                     /* the game loads GameInput and Direct3D 12 when it wants */
        static int gi_ok;
        if (!gi_ok) gi_ok = gi_try();
        if (!nqt && GetModuleHandleW(L"d3d12.dll")) hook_graphics();
        if (gi_ok && nqt) break;
        Sleep(i < 120 ? 250 : 2000);
    }
    return 0;
}
BOOL WINAPI DllMain(HINSTANCE self, DWORD why, void *r) {
    (void)r;
    if (why != DLL_PROCESS_ATTACH || InterlockedExchange(&started, 1)) return TRUE;
    DisableThreadLibraryCalls(self);
    InitializeCriticalSection(&gi_cs); InitializeCriticalSection(&draw_cs);
    wchar_t n[64]; swprintf(n, 64, L"Local\\EmberClient.%lu", GetCurrentProcessId());
    HANDLE m = CreateFileMappingW(INVALID_HANDLE_VALUE, 0, PAGE_READWRITE, 0, sizeof(EmberStatus), n);
    status = m ? MapViewOfFile(m, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(EmberStatus)) : 0;
    if (!status) status = &status_local;
    status->size = sizeof *status; strcpy(status->version, EMBER_VERSION);
    HMODULE pin; GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN | GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, (LPCWSTR)(void *)DllMain, &pin);   /* never unloaded: the hooks point here */
    HANDLE t = CreateThread(0, 1 << 20, start, 0, 0, 0); if (t) CloseHandle(t);
    return TRUE;
}

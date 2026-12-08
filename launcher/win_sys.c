/* ================================================================ Ember Launcher: Windows system layer (see win_sys.h) */
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <shellapi.h>
#include <shlobj.h>
#include <tlhelp32.h>
#include <winhttp.h>
#include <appmodel.h>
#include <stdio.h>
#include "win_sys.h"
#include "../src/win/gl_d3d.h"
#include "../src/win/client_api.h"

extern void plat_log(const char *fmt, ...);
#define LOG plat_log
#define REL(p) do { if (p) { IUnknown_Release((IUnknown *)(p)); (p) = 0; } } while (0)
static void to_w(const char *s, wchar_t *o, int cap) { if (!MultiByteToWideChar(CP_UTF8, 0, s, -1, o, cap)) o[0] = 0; }
static void to_u(const wchar_t *s, char *o, int cap) { if (!WideCharToMultiByte(CP_UTF8, 0, s, -1, o, cap, 0, 0)) o[0] = 0; }

/* ---------------------------------------------------------------- window */
static HWND wnd; static WinIn cur; static HCURSOR c_arrow, c_hand; static int is_hand;
static ID3D11Device *dev; static ID3D11DeviceContext *ctx; static IDXGISwapChain1 *sc; static int sc_w, sc_h, want_w, want_h;
#define SHOW_MSG L"EmberLauncherShow"
static UINT show_msg;

float w_dpi(void) { UINT d = wnd ? GetDpiForWindow(wnd) : 96; return d ? d / 96.f : 1; }
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (show_msg && m == show_msg) { w_show(1); return 0; }
    switch (m) {
    case WM_MOUSEMOVE: { cur.mx = (float)GET_X_LPARAM(l); cur.my = (float)GET_Y_LPARAM(l); TRACKMOUSEEVENT t = {sizeof t, TME_LEAVE, h, 0}; TrackMouseEvent(&t); return 0; }
    case WM_MOUSELEAVE: if (!cur.mdown) cur.mx = cur.my = -10000; return 0;
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: cur.mx = (float)GET_X_LPARAM(l); cur.my = (float)GET_Y_LPARAM(l); cur.mdown = cur.mpress = 1; SetCapture(h); return 0;
    case WM_LBUTTONUP: cur.mdown = 0; cur.mrelease = 1; ReleaseCapture(); return 0;
    case WM_MOUSEWHEEL: cur.wheel += GET_WHEEL_DELTA_WPARAM(w) / 120.f; return 0;
    case WM_KILLFOCUS: cur.mdown = 0; break;
    case WM_KEYDOWN: if (w == VK_BACK) cur.back = 1; else if (w == VK_RETURN) cur.enter = 1; else if (w == VK_ESCAPE) cur.esc = 1; else if (w == VK_TAB) cur.tab = 1; break;
    case WM_CHAR: if (w >= 32 && w < 256 && w != 127 && cur.ntyped < 63) cur.typed[cur.ntyped++] = (char)w; return 0;
    case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT) { SetCursor(is_hand ? c_hand : c_arrow); return TRUE; } break;
    case WM_SIZE: cur.visible = w != SIZE_MINIMIZED && IsWindowVisible(h); if (w != SIZE_MINIMIZED) { want_w = LOWORD(l); want_h = HIWORD(l); } return 0;
    case WM_GETMINMAXINFO: { float d = w_dpi(); MINMAXINFO *i = (MINMAXINFO *)l; i->ptMinTrackSize.x = (LONG)(900 * d); i->ptMinTrackSize.y = (LONG)(600 * d); return 0; }
    case WM_DPICHANGED: { RECT *r = (RECT *)l; SetWindowPos(h, 0, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE); return 0; }
    case WM_ERASEBKGND: return 1;
    case WM_CLOSE: cur.closed = 1; return 0;
    }
    return DefWindowProcW(h, m, w, l);
}
int w_single_instance(void) {
    show_msg = RegisterWindowMessageW(SHOW_MSG);
    CreateMutexW(0, 0, L"Local\\EmberLauncher");
    if (GetLastError() != ERROR_ALREADY_EXISTS) return 1;
    HWND o = FindWindowW(L"EmberLauncher", 0);
    if (!o) return 1;                                    /* the other one is just closing */
    DWORD pid; GetWindowThreadProcessId(o, &pid); AllowSetForegroundWindow(pid); PostMessageW(o, show_msg, 0, 0);
    return 0;
}
static int make_swapchain(void) {
    static const D3D_DRIVER_TYPE kinds[2] = {D3D_DRIVER_TYPE_HARDWARE, D3D_DRIVER_TYPE_WARP};
    HRESULT hr = E_FAIL; IDXGIDevice1 *dx = 0; IDXGIAdapter *ad = 0; IDXGIFactory2 *fac = 0;
    for (int i = 0; i < 2 && FAILED(hr); i++) hr = D3D11CreateDevice(0, kinds[i], 0, 0, 0, 0, D3D11_SDK_VERSION, &dev, 0, &ctx);
    if (SUCCEEDED(hr)) hr = ID3D11Device_QueryInterface(dev, &IID_IDXGIDevice1, (void **)&dx);
    if (SUCCEEDED(hr)) { IDXGIDevice1_SetMaximumFrameLatency(dx, 1); hr = IDXGIDevice1_GetAdapter(dx, &ad); }
    if (SUCCEEDED(hr)) hr = IDXGIAdapter_GetParent(ad, &IID_IDXGIFactory2, (void **)&fac);
    if (SUCCEEDED(hr)) {
        DXGI_SWAP_CHAIN_DESC1 d; memset(&d, 0, sizeof d);
        d.Format = DXGI_FORMAT_R8G8B8A8_UNORM; d.SampleDesc.Count = 1; d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; d.BufferCount = 2; d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD; d.Scaling = DXGI_SCALING_NONE;
        hr = IDXGIFactory2_CreateSwapChainForHwnd(fac, (IUnknown *)dev, wnd, &d, 0, 0, &sc);
        if (SUCCEEDED(hr)) { IDXGIFactory2_MakeWindowAssociation(fac, wnd, DXGI_MWA_NO_ALT_ENTER); IDXGISwapChain1_GetDesc1(sc, &d); sc_w = (int)d.Width; sc_h = (int)d.Height; }
    }
    REL(fac); REL(ad); REL(dx);
    if (FAILED(hr)) LOG("Direct3D 11 could not be started (0x%08lX)", (unsigned long)hr);
    return SUCCEEDED(hr);
}
int w_open(int w, int h) {
    HINSTANCE in = GetModuleHandleW(0); c_arrow = LoadCursorW(0, (LPCWSTR)IDC_ARROW); c_hand = LoadCursorW(0, (LPCWSTR)IDC_HAND);
    CoInitializeEx(0, COINIT_APARTMENTTHREADED);
    WNDCLASSEXW c; memset(&c, 0, sizeof c); c.cbSize = sizeof c; c.lpfnWndProc = proc; c.hInstance = in; c.lpszClassName = L"EmberLauncher"; c.hIcon = LoadIconW(in, MAKEINTRESOURCEW(1)); c.hCursor = c_arrow;
    RegisterClassExW(&c);
    float d = GetDpiForSystem() / 96.f; RECT wa, r = {0, 0, (LONG)(w * d), (LONG)(h * d)};
    AdjustWindowRectExForDpi(&r, WS_OVERLAPPEDWINDOW, 0, 0, GetDpiForSystem());
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int ww = min(r.right - r.left, wa.right - wa.left), wh = min(r.bottom - r.top, wa.bottom - wa.top);
    wnd = CreateWindowExW(0, L"EmberLauncher", L"Ember Launcher", WS_OVERLAPPEDWINDOW, wa.left + (wa.right - wa.left - ww) / 2, wa.top + (wa.bottom - wa.top - wh) / 2, ww, wh, 0, 0, in, 0);
    if (!wnd) return 0;
    BOOL dark = 1; HMODULE dwm = LoadLibraryW(L"dwmapi.dll");
    if (dwm) { HRESULT (WINAPI *set)(HWND, DWORD, const void *, DWORD) = (void *)GetProcAddress(dwm, "DwmSetWindowAttribute"); if (set) set(wnd, 20, &dark, sizeof dark); }
    gd_msaa = 4; cur.mx = cur.my = -10000;
    if (!make_swapchain()) return 0;
    ShowWindow(wnd, SW_SHOWNORMAL); SetForegroundWindow(wnd); cur.visible = 1;
    return 1;
}
void w_events(WinIn *o) {
    cur.mpress = cur.mrelease = cur.ntyped = cur.back = cur.enter = cur.esc = cur.tab = cur.closed = 0; cur.wheel = 0;
    MSG m; while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
    *o = cur;
}
int w_begin(void) {
    if (!cur.visible) return 0;
    if (want_w > 0 && want_h > 0 && (want_w != sc_w || want_h != sc_h)) {
        gd_release_buffers();
        if (SUCCEEDED(IDXGISwapChain1_ResizeBuffers(sc, 0, (UINT)want_w, (UINT)want_h, DXGI_FORMAT_UNKNOWN, 0))) { sc_w = want_w; sc_h = want_h; }
    }
    return gd_begin(sc, 0);
}
void w_end(int wait) {
    gd_end();
    HRESULT hr = IDXGISwapChain1_Present(sc, wait ? 1 : 0, 0);
    if (hr == DXGI_STATUS_OCCLUDED) Sleep(50);
    if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET) {     /* driver update or crash: start over */
        gd_release_buffers(); REL(sc); REL(ctx); REL(dev);
        if (!make_swapchain()) cur.closed = 1;
    }
}
void w_cursor(int hand) { is_hand = hand; SetCursor(hand ? c_hand : c_arrow); }
void w_show(int show) {
    if (!show) { ShowWindow(wnd, SW_HIDE); cur.visible = 0; return; }
    ShowWindow(wnd, IsIconic(wnd) ? SW_RESTORE : SW_SHOW); SetForegroundWindow(wnd); cur.visible = 1;
}
void w_copy(const char *t) {
    wchar_t w[256]; to_w(t, w, 256); SIZE_T n = (wcslen(w) + 1) * 2; HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, n); if (!g) return;
    memcpy(GlobalLock(g), w, n); GlobalUnlock(g);
    if (OpenClipboard(wnd)) { EmptyClipboard(); if (!SetClipboardData(CF_UNICODETEXT, g)) GlobalFree(g); CloseClipboard(); } else GlobalFree(g);
}
void w_open_url(const char *u) {
    wchar_t w[1000]; to_w(u, w, 1000);
    if (!strstr(u, "://")) for (wchar_t *p = w; *p; p++) if (*p == '/') *p = '\\';
    if ((INT_PTR)ShellExecuteW(wnd, L"open", w, 0, 0, SW_SHOWNORMAL) <= 32) LOG("could not open %s", u);
}
int w_ask(const char *title, const char *text, int q) {
    wchar_t a[200], b[1200]; to_w(title, a, 200); to_w(text, b, 1200);
    int r = MessageBoxW(wnd, b, a, q ? MB_YESNO | MB_ICONQUESTION : MB_OK | MB_ICONINFORMATION); return r == IDYES || r == IDOK;
}
int w_exists(const char *p) { wchar_t w[700]; to_w(p, w, 700); DWORD a = GetFileAttributesW(w); return a == INVALID_FILE_ATTRIBUTES ? 0 : a & FILE_ATTRIBUTE_DIRECTORY ? 2 : 1; }

/* ---------------------------------------------------------------- Minecraft */
#define MC_FAMILY L"Microsoft.MinecraftUWP_8wekyb3d8bbwe"
#define MC_EXE L"Minecraft.Windows.exe"
volatile int wg_state, wg_closed, wg_problem; char wg_msg[300];
static const wchar_t *test_game(void) {                  /* development: a stand-in program instead of Minecraft */
    static wchar_t p[600]; wchar_t d[4];
    return GetEnvironmentVariableW(L"EMBER_DEV", d, 4) && GetEnvironmentVariableW(L"EMBER_TEST_GAME", p, 600) ? p : 0;
}
void w_find_game(WinGame *g) {
    memset(g, 0, sizeof *g);
    const wchar_t *t = test_game();
    if (t) { g->found = GetFileAttributesW(t) != INVALID_FILE_ATTRIBUTES; snprintf(g->version, sizeof g->version, "Test"); to_u(t, g->dir, sizeof g->dir); char *e = strrchr(g->dir, '\\'); if (e) *e = 0; return; }
    UINT32 n = 0, len = 0; HMODULE k = GetModuleHandleW(L"kernel32.dll");
    LONG (WINAPI *find)(PCWSTR, UINT32 *, PWSTR *, UINT32 *, WCHAR *) = (void *)GetProcAddress(k, "GetPackagesByPackageFamily");
    LONG (WINAPI *where)(PCWSTR, UINT32 *, PWSTR) = (void *)GetProcAddress(k, "GetPackagePathByFullName");
    if (!find || !where || find(MC_FAMILY, &n, 0, &len, 0) != ERROR_INSUFFICIENT_BUFFER || !n) return;
    PWSTR *names = calloc(n, sizeof *names); WCHAR *buf = calloc(len + 1, sizeof *buf);
    if (names && buf && find(MC_FAMILY, &n, names, &len, buf) == ERROR_SUCCESS && n) {
        int a = 0, b = 0, c = 0, d = 0; g->found = 1;
        /* Microsoft.MinecraftUWP_1.21.12004.0_x64__8wekyb3d8bbwe is Minecraft 1.21.120 */
        const wchar_t *v = wcschr(names[0], '_');
        if (v && swscanf(v + 1, L"%d.%d.%d.%d", &a, &b, &c, &d) >= 3) {
            int patch = c >= 100 ? c / 100 : c;
            snprintf(g->version, sizeof g->version, "%d.%d.%d", a, b, patch);
            g->too_old = a == 1 && (b < 21 || (b == 21 && patch < 120));        /* older ones are sandboxed store apps */
        } else snprintf(g->version, sizeof g->version, "Installed");
        wchar_t p[600]; UINT32 pl = 600; if (where(names[0], &pl, p) == ERROR_SUCCESS) to_u(p, g->dir, sizeof g->dir);
    }
    free(names); free(buf);
}
static DWORD find_process(void) {
    HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0); if (s == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W e; e.dwSize = sizeof e; DWORD pid = 0;
    for (BOOL ok = Process32FirstW(s, &e); ok && !pid; ok = Process32NextW(s, &e)) if (!_wcsicmp(e.szExeFile, MC_EXE)) pid = e.th32ProcessID;
    CloseHandle(s); return pid;
}
static HWND has_window(DWORD pid) {
    for (HWND h = 0; (h = FindWindowExW(0, h, L"Bedrock", 0));) { DWORD p = 0; GetWindowThreadProcessId(h, &p); if (p == pid && IsWindowVisible(h)) return h; }
    return 0;
}
static EmberStatus *map_status(DWORD pid, HANDLE *m) {
    wchar_t n[64]; swprintf(n, 64, L"Local\\EmberClient.%lu", pid);
    *m = OpenFileMappingW(FILE_MAP_READ, 0, n); if (!*m) return 0;
    EmberStatus *s = MapViewOfFile(*m, FILE_MAP_READ, 0, 0, sizeof *s);
    if (!s) { CloseHandle(*m); *m = 0; }
    return s;
}
static const char *load_into(HANDLE p, const wchar_t *dll) {
    SIZE_T n = (wcslen(dll) + 1) * sizeof *dll;
    void *m = VirtualAllocEx(p, 0, n, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!m || !WriteProcessMemory(p, m, dll, n, 0)) return "Windows did not allow Ember to load into Minecraft";
    HANDLE t = CreateRemoteThread(p, 0, 0, (LPTHREAD_START_ROUTINE)(void *)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "LoadLibraryW"), m, 0, 0);
    if (!t) return "Windows did not allow Ember to load into Minecraft";
    DWORD r = WaitForSingleObject(t, 30000), code = 0; GetExitCodeThread(t, &code); CloseHandle(t);
    if (r == WAIT_OBJECT_0) VirtualFreeEx(p, m, 0, MEM_RELEASE);
    return r != WAIT_OBJECT_0 ? "Loading Ember took too long" : !code ? "EmberClient.dll could not be loaded (was it removed by an antivirus?)" : 0;
}
static wchar_t dll_w[700];
static void problem(const char *m) { snprintf(wg_msg, sizeof wg_msg, "%s", m); LOG("problem: %s", m); wg_problem = 1; }
static DWORD WINAPI game_thread(void *u) {
    (void)u;
    DWORD pid = find_process(); HANDLE p = 0, m = 0; EmberStatus *st = 0;
    if (!pid) {
        const wchar_t *t = test_game(); wchar_t dir[600]; SHELLEXECUTEINFOW x; memset(&x, 0, sizeof x); x.cbSize = sizeof x; x.nShow = SW_SHOWNORMAL; x.fMask = SEE_MASK_FLAG_NO_UI;
        x.lpFile = t ? t : L"shell:AppsFolder\\" MC_FAMILY L"!Game";
        wchar_t args[64] = L"";
        if (t) { wcscpy(dir, t); wchar_t *e = wcsrchr(dir, '\\'); if (e) *e = 0; x.lpDirectory = dir; GetEnvironmentVariableW(L"EMBER_TEST_ARGS", args, 64); x.lpParameters = args; }
        CoInitializeEx(0, COINIT_APARTMENTTHREADED);
        if (!ShellExecuteExW(&x)) { problem("Minecraft could not be started"); wg_state = WG_IDLE; return 0; }
        LOG("Minecraft asked to start");
    } else LOG("Minecraft is already running");
    for (int i = 0; i < 600; i++) {                      /* up to 2 minutes: the first start can install updates */
        DWORD n = find_process(); if (n) pid = n;
        if (pid && has_window(pid)) break;
        Sleep(200);
    }
    if (!pid || !has_window(pid)) { problem("Minecraft didn't open. Start it once from the Start menu, then try again"); wg_state = WG_IDLE; return 0; }
    p = OpenProcess(PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION | PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ | SYNCHRONIZE, 0, pid);
    if (!p) {
        problem(GetLastError() == ERROR_ACCESS_DENIED ? "Minecraft is running as administrator, so Ember can't reach it. Start it normally" : "Minecraft closed while starting");
        wg_state = WG_IDLE; return 0;
    }
    /* the window opens before the game has finished loading its own libraries; wait until it handles messages */
    for (int i = 0, ok = 0; i < 240 && ok < 3 && WaitForSingleObject(p, 0) == WAIT_TIMEOUT; i++) {
        DWORD_PTR r; HWND h = has_window(pid);
        if (h && SendMessageTimeoutW(h, WM_NULL, 0, 0, SMTO_ABORTIFHUNG, 1000, &r)) ok++; else ok = 0;
        Sleep(250);
    }
    if (WaitForSingleObject(p, 0) != WAIT_TIMEOUT) { CloseHandle(p); problem("Minecraft closed while starting"); wg_state = WG_IDLE; return 0; }
    st = map_status(pid, &m);
    if (st) LOG("Ember is already loaded");
    else { const char *e = load_into(p, dll_w); if (e) problem(e); else { LOG("Ember loaded"); st = map_status(pid, &m); } }
    if (st) {
        for (int i = 0; i < 300 && st->state != EMBER_DRAWING && st->state != EMBER_FAILED && WaitForSingleObject(p, 0) == WAIT_TIMEOUT; i++) Sleep(100);
        if (st->state == EMBER_FAILED) { char b[280]; snprintf(b, sizeof b, "Ember can't draw: %.200s", st->error[0] ? st->error : "see the Ember log"); problem(b); }
        else if (st->state == EMBER_DRAWING) LOG("Ember is drawing (Direct3D %d)", st->api);
        else if (WaitForSingleObject(p, 0) == WAIT_TIMEOUT) problem("Ember is loaded but nothing was drawn yet, see the Ember log");
        UnmapViewOfFile(st); CloseHandle(m);
    }
    wg_state = WG_RUNNING;
    WaitForSingleObject(p, INFINITE); CloseHandle(p);
    LOG("Minecraft closed"); wg_closed = 1; wg_state = WG_IDLE;
    return 0;
}
int w_start_game(const char *dll) {
    if (wg_state != WG_IDLE) return 0;
    to_w(dll, dll_w, 700); for (wchar_t *c = dll_w; *c; c++) if (*c == '/') *c = '\\';
    wg_state = WG_STARTING;
    HANDLE t = CreateThread(0, 0, game_thread, 0, 0, 0); if (!t) { wg_state = WG_IDLE; return 0; }
    CloseHandle(t); return 1;
}

/* ---------------------------------------------------------------- web */
void w_url_encode(const char *s, char *o, int cap) {
    int n = 0;
    for (; *s && n < cap - 4; s++) {
        if ((*s >= 'a' && *s <= 'z') || (*s >= 'A' && *s <= 'Z') || (*s >= '0' && *s <= '9') || strchr("-_.~", *s)) o[n++] = *s;
        else n += snprintf(o + n, 4, "%%%02X", (unsigned char)*s);
    }
    o[n] = 0;
}
/* out (text) or file, one of the two */
static int http(const char *method, const char *url, const char *headers, const char *body, char *out, int cap, HANDLE file) {
    wchar_t wu[1000], host[200] = L"", path[900] = L"", wm[8], wh[8192] = L""; URL_COMPONENTS c; int status = 0, n = 0, whole = 0;
    if (out) out[0] = 0;
    to_w(url, wu, 1000); to_w(method, wm, 8); if (headers) to_w(headers, wh, 8192);
    memset(&c, 0, sizeof c); c.dwStructSize = sizeof c; c.lpszHostName = host; c.dwHostNameLength = 200; c.lpszUrlPath = path; c.dwUrlPathLength = 900;
    if (!WinHttpCrackUrl(wu, 0, 0, &c)) return 0;
    HINTERNET s = WinHttpOpen(L"EmberLauncher", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, 0, 0, 0), con = 0, r = 0;
    if (!s) s = WinHttpOpen(L"EmberLauncher", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, 0, 0, 0);
    if (s) { WinHttpSetTimeouts(s, 10000, 10000, 15000, 30000); con = WinHttpConnect(s, host, c.nPort, 0); }
    if (con) r = WinHttpOpenRequest(con, wm, path, 0, 0, 0, c.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0);
    DWORD bl = body ? (DWORD)strlen(body) : 0;
    if (r && WinHttpSendRequest(r, wh[0] ? wh : 0, (DWORD)-1, (void *)body, bl, bl, 0) && WinHttpReceiveResponse(r, 0)) {
        DWORD sl = sizeof status; WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, 0, &status, &sl, 0);
        static __thread char tmp[16384]; DWORD got = 0;
        for (;;) {
            if (!WinHttpReadData(r, tmp, sizeof tmp, &got)) break;
            if (!got) { whole = 1; break; }
            if (file) { DWORD wr; if (!WriteFile(file, tmp, got, &wr, 0) || wr != got) break; }
            else { int k = min((int)got, cap - 1 - n); memcpy(out + n, tmp, (size_t)k); n += k; out[n] = 0; }
        }
        if (!whole) status = 0;                          /* cut off half way: not an answer */
    }
    if (!status) LOG("no answer from %ls (error %lu)", host, GetLastError());
    if (r) WinHttpCloseHandle(r);
    if (con) WinHttpCloseHandle(con);
    if (s) WinHttpCloseHandle(s);
    return status;
}
int w_http(const char *m, const char *u, const char *h, const char *b, char *out, int cap) { return http(m, u, h, b, out, cap, 0); }
int w_download(const char *url, const char *path) {
    wchar_t w[700]; to_w(path, w, 700);
    HANDLE f = CreateFileW(w, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); if (f == INVALID_HANDLE_VALUE) return 0;
    int st = http("GET", url, 0, 0, 0, 0, f); CloseHandle(f);
    if (st != 200) DeleteFileW(w);
    return st == 200;
}

/* ---------------------------------------------------------------- setup */
#define UNINST L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\EmberClient"
#define EXE_NAME L"Ember Launcher.exe"
static const wchar_t *inst_dir(void) {
    static wchar_t d[600]; PWSTR p = 0;
    if (!d[0]) { if (SUCCEEDED(SHGetKnownFolderPath(&FOLDERID_LocalAppData, 0, 0, &p))) swprintf(d, 600, L"%ls\\Programs\\Ember", p); CoTaskMemFree(p); }
    return d;
}
static void self(wchar_t *o, int cap) { GetModuleFileNameW(0, o, (DWORD)cap); }
const char *w_install_dir(void) { static char d[700]; if (!d[0]) to_u(inst_dir(), d, sizeof d); return d; }
int w_is_installed_copy(void) { wchar_t a[700], b[700]; self(a, 700); swprintf(b, 700, L"%ls\\%ls", inst_dir(), EXE_NAME); return !_wcsicmp(a, b); }
static int write_dll(const wchar_t *dir, wchar_t *path, int cap) {
    HRSRC r = FindResourceW(0, L"EMBERDLL", (LPCWSTR)RT_RCDATA); if (!r) return 0;
    const void *data = LockResource(LoadResource(0, r)); DWORD n = SizeofResource(0, r);
    swprintf(path, (size_t)cap, L"%ls\\EmberClient.dll", dir);
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, 0, OPEN_EXISTING, 0, 0);
    if (f != INVALID_HANDLE_VALUE) {                     /* already the right one? */
        int same = 0; DWORD got = 0; void *b = malloc(n);
        if (b && GetFileSize(f, 0) == n && ReadFile(f, b, n, &got, 0) && got == n) same = !memcmp(b, data, n);
        free(b); CloseHandle(f);
        if (same) return 1;
        wchar_t old[740]; swprintf(old, 740, L"%ls.old", path); DeleteFileW(old); MoveFileExW(path, old, MOVEFILE_REPLACE_EXISTING);   /* works while a running game uses it */
    }
    DWORD wr = 0; f = CreateFileW(path, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); if (f == INVALID_HANDLE_VALUE) return 0;
    int ok = WriteFile(f, data, n, &wr, 0) && wr == n; CloseHandle(f); return ok;
}
int w_write_client(char *o, int cap) {
    wchar_t d[700], p[740]; self(d, 700); wchar_t *e = wcsrchr(d, '\\'); if (e) *e = 0;
    int ok = write_dll(d, p, 740); to_u(p, o, cap); return ok;
}
static int shortcut(const wchar_t *lnk, const wchar_t *exe) {
    IShellLinkW *l = 0; IPersistFile *f = 0;
    HRESULT hr = CoCreateInstance(&CLSID_ShellLink, 0, CLSCTX_INPROC_SERVER, &IID_IShellLinkW, (void **)&l);
    if (SUCCEEDED(hr)) { IShellLinkW_SetPath(l, exe); IShellLinkW_SetWorkingDirectory(l, inst_dir()); IShellLinkW_SetDescription(l, L"Minecraft with Ember Client"); hr = IShellLinkW_QueryInterface(l, &IID_IPersistFile, (void **)&f); }
    if (SUCCEEDED(hr)) hr = IPersistFile_Save(f, lnk, TRUE);
    REL(f); REL(l); return SUCCEEDED(hr);
}
static void link_path(const KNOWNFOLDERID *id, wchar_t *o, int cap) { PWSTR p = 0; o[0] = 0; if (SUCCEEDED(SHGetKnownFolderPath(id, 0, 0, &p))) swprintf(o, (size_t)cap, L"%ls\\Ember Launcher.lnk", p); CoTaskMemFree(p); }
int w_install(int desktop, char *err, int cap) {
    wchar_t me[700], exe[700], dll[740], lnk[700], u[760]; self(me, 700); swprintf(exe, 700, L"%ls\\%ls", inst_dir(), EXE_NAME);
    CoInitializeEx(0, COINIT_APARTMENTTHREADED);
    SHCreateDirectoryExW(0, inst_dir(), 0);
    BOOL ok = 0; for (int i = 0; i < 25 && !(ok = CopyFileW(me, exe, 0)); i++) Sleep(200);      /* an update: the old launcher is just closing */
    if (!ok) { snprintf(err, (size_t)cap, "Could not write to %s. Close Ember Launcher and try again", w_install_dir()); return 0; }
    if (!write_dll(inst_dir(), dll, 740)) { snprintf(err, (size_t)cap, "EmberClient.dll could not be written (blocked by an antivirus?)"); return 0; }
    link_path(&FOLDERID_Programs, lnk, 700); if (lnk[0] && !shortcut(lnk, exe)) LOG("no Start menu shortcut");
    if (desktop) { link_path(&FOLDERID_Desktop, lnk, 700); if (lnk[0]) shortcut(lnk, exe); }
    HKEY k;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, UNINST, 0, 0, 0, KEY_WRITE, 0, &k, 0) == ERROR_SUCCESS) {
#define RS(name, val) RegSetValueExW(k, name, 0, REG_SZ, (const BYTE *)(val), (DWORD)((wcslen(val) + 1) * 2))
        RS(L"DisplayName", L"Ember Client"); RS(L"DisplayVersion", L"2.0"); RS(L"Publisher", L"kovyx"); RS(L"DisplayIcon", exe); RS(L"InstallLocation", inst_dir());
        RS(L"URLInfoAbout", L"https://kovyx.github.io/ember-client/"); swprintf(u, 760, L"\"%ls\" --uninstall", exe); RS(L"UninstallString", u);
        DWORD one = 1, kb = 3000; RegSetValueExW(k, L"NoModify", 0, REG_DWORD, (BYTE *)&one, 4); RegSetValueExW(k, L"NoRepair", 0, REG_DWORD, (BYTE *)&one, 4); RegSetValueExW(k, L"EstimatedSize", 0, REG_DWORD, (BYTE *)&kb, 4);
        RegCloseKey(k);
    }
    LOG("installed to %s", w_install_dir()); return 1;
}
static int run_w(const wchar_t *exe, const wchar_t *args) {
    wchar_t cmd[1600]; swprintf(cmd, 1600, L"\"%ls\" %ls", exe, args); STARTUPINFOW si; PROCESS_INFORMATION pi; memset(&si, 0, sizeof si); si.cb = sizeof si;
    wchar_t tmp[MAX_PATH]; GetTempPathW(MAX_PATH, tmp);
    if (!CreateProcessW(exe, cmd, 0, 0, 0, 0, 0, tmp, &si, &pi)) return 0;
    AllowSetForegroundWindow(pi.dwProcessId); CloseHandle(pi.hThread); CloseHandle(pi.hProcess); return 1;
}
int w_run(const char *exe, const char *args) { wchar_t a[700], b[200]; to_w(exe, a, 700); to_w(args, b, 200); for (wchar_t *c = a; *c; c++) if (*c == '/') *c = '\\'; return run_w(a, b); }
void w_run_installed(const char *args) { wchar_t exe[700], b[200]; swprintf(exe, 700, L"%ls\\%ls", inst_dir(), EXE_NAME); to_w(args, b, 200); run_w(exe, b); }
void w_uninstall_start(void) {                           /* a program can't delete itself while it runs */
    wchar_t me[700], t[MAX_PATH], p[MAX_PATH + 40]; self(me, 700); GetTempPathW(MAX_PATH, t); swprintf(p, MAX_PATH + 40, L"%lsEmberUninstall.exe", t);
    if (CopyFileW(me, p, 0)) run_w(p, L"--uninstall-finish");
}
void w_uninstall_finish(void) {                          /* removes exactly the files setup created, nothing else */
    static const wchar_t *const files[] = {EXE_NAME, L"EmberClient.dll", L"EmberClient.dll.old"}; wchar_t p[700];
    link_path(&FOLDERID_Programs, p, 700); DeleteFileW(p); link_path(&FOLDERID_Desktop, p, 700); DeleteFileW(p);
    int left = 0;
    for (int i = 0; i < 3; i++) {
        swprintf(p, 700, L"%ls\\%ls", inst_dir(), files[i]);
        for (int k = 0; k < 25 && !DeleteFileW(p) && GetLastError() != ERROR_FILE_NOT_FOUND && GetLastError() != ERROR_PATH_NOT_FOUND; k++) Sleep(200);
        left |= GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES;
    }
    if (!left) { RemoveDirectoryW(inst_dir()); RegDeleteKeyW(HKEY_CURRENT_USER, UNINST); }
    MessageBoxW(0, left ? L"Some files are still in use. Close Minecraft and uninstall Ember again." : L"Ember was uninstalled.\n\nYour Ember profiles are still in %APPDATA%\\Ember. Delete that folder if you don't want them any more.", L"Ember", MB_OK | MB_ICONINFORMATION);
}

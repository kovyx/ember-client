/* A stand-in GameInputRedist.dll with the same function table as Microsoft's GameInput (versions 1 to 4). The fake mouse
 * moves 5 units to the right per read and holds the real left button, so the tests can see what the "game" gets. */
#include <windows.h>
#include <stdint.h>
#include <stdbool.h>
typedef struct { uint32_t buttons, positions; int64_t x, y, ax, ay, wx, wy; } GiMouse;
static int64_t pos; static uint64_t stamp;
static HRESULT STDMETHODCALLTYPE qi(void *s, const GUID *i, void **o) { (void)s; (void)i; *o = 0; return E_NOINTERFACE; }
static ULONG STDMETHODCALLTYPE ref(void *s) { (void)s; return 1; }
static uint64_t STDMETHODCALLTYPE get_stamp(void *s) { (void)s; return stamp; }
static void STDMETHODCALLTYPE get_device(void *s, void **o) { (void)s; *o = 0; }
static uint32_t STDMETHODCALLTYPE zero(void *s) { (void)s; return 0; }
static bool STDMETHODCALLTYPE mouse(void *s, GiMouse *m) { (void)s; ZeroMemory(m, sizeof *m); m->x = pos; m->y = pos / 2; m->buttons = GetAsyncKeyState(VK_LBUTTON) & 0x8000 ? 1 : 0; return 1; }
static void *rvt[24] = {qi, ref, ref, zero, get_stamp, get_device, zero, zero, zero, zero, zero, zero, zero, zero, mouse, zero, zero, zero, zero, zero, zero, zero, zero, zero};
static void **reading = rvt;
static HRESULT STDMETHODCALLTYPE current(void *s, uint32_t kind, void *d, void **o) { (void)s; (void)d; if (kind != 0x20 && kind != 0x10) return E_FAIL; if (kind == 0x20) { pos += 5; stamp++; } *o = &reading; return S_OK; }
static void *ivt[20] = {qi, ref, ref, zero, current, zero, zero, zero, zero, zero, zero, zero, zero, zero, zero, zero, zero, zero, zero, zero};
static void **input = ivt;
__declspec(dllexport) HRESULT WINAPI GameInputInitialize(const GUID *i, void **o) { (void)i; *o = &input; return S_OK; }

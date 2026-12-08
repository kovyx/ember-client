/* A stand-in for Minecraft for Windows, to test Ember without the game: window class "Bedrock", a moving picture drawn
 * with Direct3D 11 or 12, keys from window messages and the mouse from GameInput (fakeinput.c). It writes everything
 * the "game" receives to game.log.   Minecraft.Windows.exe [11|12] [seconds] [play] */
#define COBJMACROS
#define INITGUID
#define WIDL_EXPLICIT_AGGREGATE_RETURNS
#define WIDL_C_INLINE_WRAPPERS
#include <windows.h>
#include <d3d11_1.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>
static FILE *out; static int running = 1, want_w, want_h;
#define LOGF(...) (fprintf(out, __VA_ARGS__), fputc('\n', out), fflush(out))
#define CHK(x) do { HRESULT hr_ = (x); if (FAILED(hr_)) { LOGF("FAILED %s: 0x%08lX", #x, (unsigned long)hr_); ExitProcess(3); } } while (0)
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_KEYDOWN: LOGF("key down %d", (int)w); if (w == 'R') SetWindowPos(h, 0, 0, 0, 1000, 640, SWP_NOMOVE | SWP_NOZORDER); break;
    case WM_KEYUP: LOGF("key up %d", (int)w); break;
    case WM_CHAR: LOGF("char %d", (int)w); break;
    case WM_LBUTTONDOWN: LOGF("left down"); break;
    case WM_LBUTTONUP: LOGF("left up"); break;
    case WM_MOUSEWHEEL: LOGF("wheel"); break;
    case WM_SIZE: want_w = LOWORD(l); want_h = HIWORD(l); break;
    case WM_SETTEXT: LOGF("title %ls", (wchar_t *)l); break;
    case WM_DESTROY: running = 0; break;
    }
    return DefWindowProcW(h, m, w, l);
}
typedef struct { uint32_t buttons, positions; int64_t x, y, ax, ay, wx, wy; } GiMouse;
static IUnknown *gi;
static void poll_mouse(void) {
    static GiMouse last; GiMouse s; IUnknown *r = 0;
    if (!gi || FAILED(((HRESULT(STDMETHODCALLTYPE *)(void *, uint32_t, void *, void **))(*(void ***)gi)[4])(gi, 0x20, 0, (void **)&r)) || !r) return;
    if (((bool(STDMETHODCALLTYPE *)(void *, GiMouse *))(*(void ***)r)[14])(r, &s)) {
        static int n; static int64_t sum; sum += llabs(s.x - last.x) * (n > 0);
        if (s.buttons != last.buttons) LOGF("gameinput buttons %u", s.buttons);
        if (n++ % 30 == 29) { LOGF("camera moved %lld", (long long)sum); sum = 0; }
        last = s;
    }
    IUnknown_Release(r);
}
int main(int argc, char **argv) {
    int api = argc > 1 ? atoi(argv[1]) : 11, secs = argc > 2 ? atoi(argv[2]) : 20, play = argc > 3;
    out = fopen("game.log", "w");
    WNDCLASSW wc = {0}; wc.lpfnWndProc = proc; wc.lpszClassName = L"Bedrock"; wc.hInstance = GetModuleHandleW(0); wc.hCursor = LoadCursor(0, IDC_ARROW); RegisterClassW(&wc);
    HWND w = CreateWindowExW(0, L"Bedrock", L"Minecraft", WS_POPUP | WS_VISIBLE, 0, 0, 1280, 720, 0, 0, wc.hInstance, 0);
    SetForegroundWindow(w); SetFocus(w);
    if (play) { ShowCursor(0); RECT r = {600, 300, 680, 420}; ClipCursor(&r); SetCursorPos(640, 360); }
    HMODULE gm = LoadLibraryW(L"GameInputRedist.dll"); static const GUID v3 = {0x20efc1c7, 0x5d9a, 0x43ba, {0xb2, 0x6f, 0xb8, 0x07, 0xfa, 0x48, 0x60, 0x9c}};
    if (gm) ((HRESULT(WINAPI *)(const GUID *, void **))(void *)GetProcAddress(gm, "GameInputInitialize"))(&v3, (void **)&gi);
    IDXGIFactory4 *fac; CHK(CreateDXGIFactory1(&IID_IDXGIFactory4, (void **)&fac));
    DXGI_SWAP_CHAIN_DESC1 d = {0}; d.Width = 1280; d.Height = 720; d.Format = DXGI_FORMAT_R8G8B8A8_UNORM; d.SampleDesc.Count = 1; d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; d.BufferCount = 3; d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    IDXGISwapChain1 *s1; IDXGISwapChain3 *sc; int cw = 1280, ch = 720; enum { N = 3 };
    ID3D11Device *d11 = 0; ID3D11DeviceContext1 *ctx = 0; ID3D11DeviceContext *c0 = 0; ID3D11RenderTargetView *rtv = 0;
    ID3D12Device *d12 = 0; ID3D12CommandQueue *q = 0; ID3D12CommandAllocator *al[N] = {0}; ID3D12GraphicsCommandList *cl = 0; ID3D12DescriptorHeap *hp = 0; ID3D12Resource *bb[N] = {0}; ID3D12Fence *fe = 0; UINT64 fv = 0, fr[N] = {0}; UINT inc = 0;
    if (api == 11) {
        CHK(D3D11CreateDevice(0, D3D_DRIVER_TYPE_HARDWARE, 0, 0, 0, 0, D3D11_SDK_VERSION, &d11, 0, &c0)); CHK(ID3D11DeviceContext_QueryInterface(c0, &IID_ID3D11DeviceContext1, (void **)&ctx));
        CHK(IDXGIFactory4_CreateSwapChainForHwnd(fac, (IUnknown *)d11, w, &d, 0, 0, &s1));
    } else {
        CHK(D3D12CreateDevice(0, D3D_FEATURE_LEVEL_11_0, &IID_ID3D12Device, (void **)&d12));
        D3D12_COMMAND_QUEUE_DESC qd = {0}; CHK(ID3D12Device_CreateCommandQueue(d12, &qd, &IID_ID3D12CommandQueue, (void **)&q));
        for (int i = 0; i < N; i++) CHK(ID3D12Device_CreateCommandAllocator(d12, 0, &IID_ID3D12CommandAllocator, (void **)&al[i]));
        CHK(ID3D12Device_CreateCommandList(d12, 0, 0, al[0], 0, &IID_ID3D12GraphicsCommandList, (void **)&cl)); ID3D12GraphicsCommandList_Close(cl);
        D3D12_DESCRIPTOR_HEAP_DESC hd = {D3D12_DESCRIPTOR_HEAP_TYPE_RTV, N, 0, 0}; CHK(ID3D12Device_CreateDescriptorHeap(d12, &hd, &IID_ID3D12DescriptorHeap, (void **)&hp));
        inc = ID3D12Device_GetDescriptorHandleIncrementSize(d12, D3D12_DESCRIPTOR_HEAP_TYPE_RTV); CHK(ID3D12Device_CreateFence(d12, 0, 0, &IID_ID3D12Fence, (void **)&fe));
        CHK(IDXGIFactory4_CreateSwapChainForHwnd(fac, (IUnknown *)q, w, &d, 0, 0, &s1));
    }
    CHK(IDXGISwapChain1_QueryInterface(s1, &IID_IDXGISwapChain3, (void **)&sc));
    LOGF("running on Direct3D %d", api);
    ULONGLONG t0 = GetTickCount64(); int frames = 0, fresh = 1;
    while (running && GetTickCount64() - t0 < (ULONGLONG)secs * 1000) {
        MSG m; while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
        poll_mouse();
        if (want_w && (want_w != cw || want_h != ch)) {
            if (d11) { if (rtv) ID3D11RenderTargetView_Release(rtv); rtv = 0; ID3D11DeviceContext_ClearState(c0); CHK(IDXGISwapChain3_ResizeBuffers(sc, 0, want_w, want_h, 0, 0)); }
            else {
                fv++; ID3D12CommandQueue_Signal(q, fe, fv); while (ID3D12Fence_GetCompletedValue(fe) < fv) Sleep(1);
                for (int i = 0; i < N; i++) { if (bb[i]) ID3D12Resource_Release(bb[i]); bb[i] = 0; }
                UINT masks[N] = {1, 1, 1}; IUnknown *qs[N] = {(IUnknown *)q, (IUnknown *)q, (IUnknown *)q};
                HRESULT hr = IDXGISwapChain3_ResizeBuffers1(sc, N, want_w, want_h, DXGI_FORMAT_R8G8B8A8_UNORM, 0, masks, qs);
                if (FAILED(hr)) { LOGF("ResizeBuffers1 0x%08lX, using ResizeBuffers", (unsigned long)hr); CHK(IDXGISwapChain3_ResizeBuffers(sc, 0, want_w, want_h, 0, 0)); }
            }
            cw = want_w; ch = want_h; fresh = 1; LOGF("resized to %dx%d", cw, ch);
        }
        float t = (GetTickCount64() - t0) / 1000.f;
        float sky[4] = {0.45f, 0.68f, 0.95f, 1}, col[4][4] = {{0.35f, 0.62f, 0.25f, 1}, {0.45f, 0.32f, 0.2f, 1}, {0.95f, 0.9f, 0.4f, 1}, {0.5f, 0.5f, 0.52f, 1}};
        int bx = (int)(cw * (0.5f + 0.35f * sinf(t)));
        D3D11_RECT rc[4] = {{0, ch * 2 / 3, cw, ch * 3 / 4}, {0, ch * 3 / 4, cw, ch}, {bx - 40, 60, bx + 40, 140}, {cw / 5, ch / 2, cw / 3, ch * 2 / 3}};
        if (d11) {
            if (fresh) { ID3D11Texture2D *b; CHK(IDXGISwapChain3_GetBuffer(sc, 0, &IID_ID3D11Texture2D, (void **)&b)); CHK(ID3D11Device_CreateRenderTargetView(d11, (ID3D11Resource *)b, 0, &rtv)); ID3D11Texture2D_Release(b); }
            ID3D11DeviceContext_ClearRenderTargetView(c0, rtv, sky);
            ID3D11Resource *back; ID3D11RenderTargetView_GetResource(rtv, &back); static uint32_t px[2000 * 1200];   /* Wine has no ClearView */
            for (int i = 0; i < 4; i++) {
                int rw = rc[i].right - rc[i].left, rh = rc[i].bottom - rc[i].top; uint32_t c = 0xFF000000u | (uint32_t)(col[i][2] * 255) << 16 | (uint32_t)(col[i][1] * 255) << 8 | (uint32_t)(col[i][0] * 255);
                for (int k = 0; k < rw * rh; k++) px[k] = c;
                D3D11_BOX b = {rc[i].left, rc[i].top, 0, rc[i].right, rc[i].bottom, 1}; ID3D11DeviceContext_UpdateSubresource(c0, back, 0, &b, px, rw * 4, 0);
            }
            ID3D11Resource_Release(back);
            CHK(IDXGISwapChain3_Present(sc, 1, 0));
        } else {
            UINT i = IDXGISwapChain3_GetCurrentBackBufferIndex(sc); while (ID3D12Fence_GetCompletedValue(fe) < fr[i]) Sleep(0);
            D3D12_CPU_DESCRIPTOR_HANDLE h = ID3D12DescriptorHeap_GetCPUDescriptorHandleForHeapStart(hp); h.ptr += inc * i;
            if (!bb[i]) { CHK(IDXGISwapChain3_GetBuffer(sc, i, &IID_ID3D12Resource, (void **)&bb[i])); ID3D12Device_CreateRenderTargetView(d12, bb[i], 0, h); }
            ID3D12CommandAllocator_Reset(al[i]); ID3D12GraphicsCommandList_Reset(cl, al[i], 0);
            D3D12_RESOURCE_BARRIER b = {0}; b.Transition.pResource = bb[i]; b.Transition.Subresource = 0; b.Transition.StateBefore = 0; b.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET; ID3D12GraphicsCommandList_ResourceBarrier(cl, 1, &b);
            ID3D12GraphicsCommandList_ClearRenderTargetView(cl, h, sky, 0, 0); for (int k = 0; k < 4; k++) ID3D12GraphicsCommandList_ClearRenderTargetView(cl, h, col[k], 1, (D3D12_RECT *)&rc[k]);
            b.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET; b.Transition.StateAfter = 0; ID3D12GraphicsCommandList_ResourceBarrier(cl, 1, &b);
            CHK(ID3D12GraphicsCommandList_Close(cl)); ID3D12CommandList *l = (ID3D12CommandList *)cl; ID3D12CommandQueue_ExecuteCommandLists(q, 1, &l);
            CHK(IDXGISwapChain3_Present(sc, 1, 0)); fv++; ID3D12CommandQueue_Signal(q, fe, fv); fr[i] = fv;
        }
        fresh = 0; frames++;
    }
    LOGF("done, %d frames in %.1f s", frames, (GetTickCount64() - t0) / 1000.f);
    if (d11) { D3D_FEATURE_LEVEL x = ID3D11Device_GetFeatureLevel(d11); HRESULT hr = ID3D11Device_GetDeviceRemovedReason(d11); LOGF("device %x state 0x%lX", x, (unsigned long)hr); }
    else LOGF("device state 0x%lX", (unsigned long)ID3D12Device_GetDeviceRemovedReason(d12));
    fclose(out); ExitProcess(0);
}

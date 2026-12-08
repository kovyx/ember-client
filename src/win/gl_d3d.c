/* ================================================================ GL on Direct3D
 * Ember draws with a small, fixed subset of OpenGL ES: two shader programs, one vertex layout, plain 2D textures,
 * alpha blending, a scissor box, copying the screen into a texture and reading pixels back. This file provides those
 * functions on top of Direct3D 11 and Direct3D 12, so the renderer and all modules are the same code on every system.
 *
 *   front end   keeps the GL state (programs, uniforms, buffers, textures)
 *   back ends   d11_* and d12_*: textures, draws, screen copies, read back
 *   shaders     the GLSL fragment shaders are translated to HLSL text and compiled with d3dcompiler_47 (part of Windows)
 *
 * Coordinates: GL counts rows from the bottom, Direct3D from the top. Scissor boxes and gl_FragCoord are converted;
 * textures copied from the screen are sampled upside down (uscr4.z) so the GL texture coordinates stay right. */
#define COBJMACROS
#define WIDL_EXPLICIT_AGGREGATE_RETURNS
#define WIDL_C_INLINE_WRAPPERS
#define INITGUID
#include <windows.h>
#include <d3d11.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <d3dcompiler.h>
#include <stdio.h>
#include <stdint.h>
#include "gl_d3d.h"

int gd_generation, gd_width, gd_height, gd_api, gd_msaa;
volatile int gd_unlock_fps;
char gd_error[256];
extern void plat_log(const char *fmt, ...);

#define REL(p) do { if (p) { IUnknown_Release((IUnknown *)(p)); (p) = 0; } } while (0)
static int fail(const char *what, HRESULT hr) {
    snprintf(gd_error, sizeof gd_error, "%s failed (0x%08lX)", what, (unsigned long)hr);
    plat_log("graphics: %s", gd_error);
    return 0;
}

/* ---------------------------------------------------------------- GL objects */
enum { U_SCR, U_POST, U_POST2, U_BOX, U_BC, U_FX0, U_FX1, U_FX2, U_FX3, U_FX4, U_COUNT };
static const char *const u_names[U_COUNT] = {"uscr", "upost", "upost2", "ubox", "ubc", "ufx0", "ufx1", "ufx2", "ufx3", "ufx4"};
#define U_TEX 100
enum { VSTRIDE = 20 };                       /* Vtx in base.c: float x, y, u, v; uint32 color */

typedef struct { int ok, vertex; char *src; ID3DBlob *code; char log[600]; } Shader;
typedef struct { int shader, linked; float u[U_COUNT][4]; ID3D11PixelShader *ps; ID3D12PipelineState *pso[2]; } Prog;
typedef struct { int used, w, h, from_screen; ID3D11Texture2D *t11; ID3D11ShaderResourceView *srv11; ID3D12Resource *t12; DXGI_FORMAT fmt; } Tex;
typedef struct { unsigned char *data; size_t size, cap; unsigned ver; unsigned up_frame, up_ver; D3D12_GPU_VIRTUAL_ADDRESS up_va; } Buf;
#define NSH 16
#define NPR 8
#define NTEX 64
#define NBUF 16
#define NVAO 16
static Shader sh[NSH]; static int nsh;
static Prog pr[NPR]; static int npr;
static Tex tx[NTEX];
static Buf bf[NBUF]; static int nbf;
static unsigned vao_buf[NVAO]; static int nvao;
static unsigned cur_prog, cur_tex, cur_buf, cur_vao;
static int blend_on, scissor_on, sc_box[4], u_dirty;
static ID3DBlob *vs_code;
static char adapter[128];
static DXGI_FORMAT bb_fmt;                   /* format of the back buffer, as a plain UNORM/float view */

static DXGI_FORMAT view_fmt(DXGI_FORMAT f) {
    switch (f) {
    case DXGI_FORMAT_R8G8B8A8_TYPELESS: case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB: return DXGI_FORMAT_R8G8B8A8_UNORM;
    case DXGI_FORMAT_B8G8R8A8_TYPELESS: case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB: return DXGI_FORMAT_B8G8R8A8_UNORM;
    default: return f;
    }
}
static int full_box(D3D12_RECT *r) {         /* the GL scissor box in Direct3D coordinates */
    r->left = 0; r->top = 0; r->right = gd_width; r->bottom = gd_height;
    if (!scissor_on) return 1;
    int x0 = sc_box[0], x1 = x0 + sc_box[2], y1 = gd_height - sc_box[1], y0 = y1 - sc_box[3];
    if (x0 > 0) r->left = x0;
    if (y0 > 0) r->top = y0;
    if (x1 < gd_width) r->right = x1;
    if (y1 < gd_height) r->bottom = y1;
    return r->right > r->left && r->bottom > r->top;
}

/* ---------------------------------------------------------------- shaders: GLSL -> HLSL */
static const char HLSL_HEAD[] =
    "cbuffer U : register(b0) { float4 uscr4, upost, upost2, ubox, ubc, ufx0, ufx1, ufx2, ufx3, ufx4; };\n"
    "Texture2D ttex : register(t0); SamplerState tsmp : register(s0);\n"
    "struct V { float4 pos : SV_Position; float2 t : TEXCOORD0; float4 c : COLOR0; };\n";
static const char HLSL_VS[] =
    "V main(float2 p : POSITION, float2 t : TEXCOORD0, float4 c : COLOR0) {\n"
    "  V o; o.pos = float4(p.x/uscr4.x*2.0-1.0, 1.0-p.y/uscr4.y*2.0, 0.0, 1.0); o.t = t; o.c = c; return o; }\n";
static const char HLSL_PS[] =
    "static float2 vt; static float4 vc; static float4 gl_FragColor; static float4 gl_FragCoord;\n"
    "float4 tex_at(float2 p) { if (uscr4.z > 0.5) p.y = 1.0-p.y; return ttex.SampleLevel(tsmp, p, 0.0); }\n"
    "float gl_mod(float a, float b) { return a-b*floor(a/b); }\n"
    "#define vec2 float2\n#define vec3 float3\n#define vec4 float4\n#define mix lerp\n#define fract frac\n"
    "#define mod gl_mod\n#define texture2D(s, p) tex_at(p)\n#define line line_\n#define main gl_main\n";
static const char HLSL_PS_END[] =
    "\n#undef main\n"
    "float4 main(V i) : SV_Target { vt = i.t; vc = i.c; gl_FragColor = float4(0.0, 0.0, 0.0, 0.0);\n"
    "  gl_FragCoord = float4(i.pos.x, uscr4.w-i.pos.y, 0.0, 1.0); gl_main(); return gl_FragColor; }\n";

static int ident(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'; }
/* vecN(x) with one argument fills every component in GLSL; HLSL only does that as a cast: ((floatN)(x)) */
static char *conv(char *o, const char *s, const char *end) {
    while (s < end) {
        int word = s == end - 1 || !ident(s[0]);
        if (!word && end - s > 5 && !strncmp(s, "vec", 3) && s[3] >= '2' && s[3] <= '4' && s[4] == '(') {
            int depth = 0, args = 1; const char *e = s + 4;
            for (; e < end; e++) {
                if (*e == '(') depth++;
                else if (*e == ')') { if (--depth == 0) break; }
                else if (*e == ',' && depth == 1) args++;
            }
            if (args == 1 && e < end) {
                o += sprintf(o, "((float%c)(", s[3]); o = conv(o, s + 5, e); o += sprintf(o, "))"); s = e + 1; continue;
            }
        }
        if (!word) { while (s < end && ident(*s)) *o++ = *s++; continue; }
        *o++ = *s++;
    }
    return o;
}
static int starts(const char *s, const char *p) { return !strncmp(s, p, strlen(p)); }
static char *to_hlsl(const char *glsl) {
    size_t n = strlen(glsl);
    char *out = malloc(n * 3 + sizeof HLSL_HEAD + sizeof HLSL_PS + sizeof HLSL_PS_END + 64), *o = out;
    if (!out) return 0;
    o += sprintf(o, "%s%s", HLSL_HEAD, HLSL_PS);
    while (*glsl) {                          /* line by line: declarations are replaced by the ones above */
        const char *e = strchr(glsl, '\n'); if (!e) e = glsl + strlen(glsl);
        if (!starts(glsl, "#version") && !starts(glsl, "precision ") && !starts(glsl, "uniform ") && !starts(glsl, "varying ")) { o = conv(o, glsl, e); *o++ = '\n'; }
        glsl = *e ? e + 1 : e;
    }
    strcpy(o, HLSL_PS_END);
    return out;
}
static ID3DBlob *hlsl_compile(const char *src, const char *target, char *log, size_t cap) {
    static pD3DCompile comp;
    if (!comp) {
        HMODULE m = LoadLibraryW(L"d3dcompiler_47.dll");
        comp = m ? (pD3DCompile)(void *)GetProcAddress(m, "D3DCompile") : 0;
        if (!comp) { snprintf(log, cap, "d3dcompiler_47.dll is missing"); return 0; }
    }
    ID3DBlob *code = 0, *err = 0;
    HRESULT hr = comp(src, strlen(src), "ember", 0, 0, "main", target, D3DCOMPILE_OPTIMIZATION_LEVEL2, 0, &code, &err);
    if (FAILED(hr)) { snprintf(log, cap, "0x%08lX %s", (unsigned long)hr, err ? (const char *)ID3D10Blob_GetBufferPointer(err) : ""); REL(code); }
    REL(err);
    return code;
}
static int vs_ready(void) {
    if (vs_code) return 1;
    char src[sizeof HLSL_HEAD + sizeof HLSL_VS], log[300] = "";
    sprintf(src, "%s%s", HLSL_HEAD, HLSL_VS);
    vs_code = hlsl_compile(src, "vs_5_0", log, sizeof log);
    if (!vs_code) { snprintf(gd_error, sizeof gd_error, "vertex shader: %.200s", log); plat_log("graphics: %s", gd_error); }
    return vs_code != 0;
}

/* ================================================================ Direct3D 11 */
static struct {
    ID3D11Device *dev; ID3D11DeviceContext *ctx;
    ID3D11VertexShader *vs; ID3D11InputLayout *il; ID3D11Buffer *cb, *vb; UINT vb_cap, vb_pos;
    ID3D11BlendState *blend[2]; ID3D11RasterizerState *rs; ID3D11DepthStencilState *ds; ID3D11SamplerState *smp;
    ID3D11Texture2D *bb, *ms; ID3D11RenderTargetView *rtv;
} a;
/* the game's pipeline state, put back after Ember has drawn */
static struct {
    ID3D11RenderTargetView *rtv[8]; ID3D11DepthStencilView *dsv; ID3D11BlendState *bs; float bf[4]; UINT mask; ID3D11DepthStencilState *ds; UINT ref;
    ID3D11RasterizerState *rs; D3D11_VIEWPORT vp[16]; UINT nvp; D3D11_RECT sc[16]; UINT nsc; ID3D11InputLayout *il; D3D11_PRIMITIVE_TOPOLOGY top;
    ID3D11Buffer *vb, *vscb, *pscb; UINT stride, off; ID3D11ShaderResourceView *srv; ID3D11SamplerState *smp;
    ID3D11VertexShader *vs; ID3D11PixelShader *ps; ID3D11GeometryShader *gs; ID3D11HullShader *hs; ID3D11DomainShader *dsh;
    ID3D11ClassInstance *ci[3][64]; UINT nci[3];
} s11;

static void d11_release_buffers(void) { REL(a.rtv); REL(a.ms); REL(a.bb); }
static void d11_destroy(void) {
    d11_release_buffers();
    REL(a.vs); REL(a.il); REL(a.cb); REL(a.vb); REL(a.blend[0]); REL(a.blend[1]); REL(a.rs); REL(a.ds); REL(a.smp); REL(a.ctx); REL(a.dev);
    memset(&a, 0, sizeof a);
}
static int d11_create(ID3D11Device *dev) {
    HRESULT hr;
    a.dev = dev; ID3D11Device_AddRef(dev);
    ID3D11Device_GetImmediateContext(dev, &a.ctx);
    if (!vs_ready()) return 0;
    const void *c = ID3D10Blob_GetBufferPointer(vs_code); SIZE_T n = ID3D10Blob_GetBufferSize(vs_code);
    if (FAILED(hr = ID3D11Device_CreateVertexShader(dev, c, n, 0, &a.vs))) return fail("CreateVertexShader", hr);
    static const D3D11_INPUT_ELEMENT_DESC il[3] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 8, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, 16, D3D11_INPUT_PER_VERTEX_DATA, 0}};
    if (FAILED(hr = ID3D11Device_CreateInputLayout(dev, il, 3, c, n, &a.il))) return fail("CreateInputLayout", hr);
    D3D11_BUFFER_DESC bd = {sizeof pr[0].u, D3D11_USAGE_DYNAMIC, D3D11_BIND_CONSTANT_BUFFER, D3D11_CPU_ACCESS_WRITE, 0, 0};
    if (FAILED(hr = ID3D11Device_CreateBuffer(dev, &bd, 0, &a.cb))) return fail("CreateBuffer", hr);
    for (int i = 0; i < 2; i++) {
        D3D11_BLEND_DESC b = {0}; D3D11_RENDER_TARGET_BLEND_DESC *t = &b.RenderTarget[0];
        t->BlendEnable = i; t->SrcBlend = D3D11_BLEND_SRC_ALPHA; t->DestBlend = D3D11_BLEND_INV_SRC_ALPHA; t->BlendOp = D3D11_BLEND_OP_ADD;
        t->SrcBlendAlpha = D3D11_BLEND_ONE; t->DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA; t->BlendOpAlpha = D3D11_BLEND_OP_ADD; t->RenderTargetWriteMask = 15;
        if (FAILED(hr = ID3D11Device_CreateBlendState(dev, &b, &a.blend[i]))) return fail("CreateBlendState", hr);
    }
    D3D11_RASTERIZER_DESC rd = {0}; rd.FillMode = D3D11_FILL_SOLID; rd.CullMode = D3D11_CULL_NONE; rd.ScissorEnable = 1; rd.DepthClipEnable = 1; rd.MultisampleEnable = gd_msaa > 1;
    if (FAILED(hr = ID3D11Device_CreateRasterizerState(dev, &rd, &a.rs))) return fail("CreateRasterizerState", hr);
    D3D11_DEPTH_STENCIL_DESC dd = {0}; dd.DepthFunc = D3D11_COMPARISON_ALWAYS; dd.StencilReadMask = dd.StencilWriteMask = 255;
    dd.FrontFace.StencilFailOp = dd.FrontFace.StencilDepthFailOp = dd.FrontFace.StencilPassOp = D3D11_STENCIL_OP_KEEP; dd.FrontFace.StencilFunc = D3D11_COMPARISON_ALWAYS;
    dd.BackFace = dd.FrontFace;
    if (FAILED(hr = ID3D11Device_CreateDepthStencilState(dev, &dd, &a.ds))) return fail("CreateDepthStencilState", hr);
    D3D11_SAMPLER_DESC sd = {0}; sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR; sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sd.ComparisonFunc = D3D11_COMPARISON_NEVER; sd.MaxLOD = D3D11_FLOAT32_MAX;
    if (FAILED(hr = ID3D11Device_CreateSamplerState(dev, &sd, &a.smp))) return fail("CreateSamplerState", hr);
    return 1;
}
static void d11_save(void) {
    ID3D11DeviceContext *c = a.ctx;
    memset(&s11, 0, sizeof s11);
    ID3D11DeviceContext_OMGetRenderTargets(c, 8, s11.rtv, &s11.dsv);
    ID3D11DeviceContext_OMGetBlendState(c, &s11.bs, s11.bf, &s11.mask);
    ID3D11DeviceContext_OMGetDepthStencilState(c, &s11.ds, &s11.ref);
    ID3D11DeviceContext_RSGetState(c, &s11.rs);
    s11.nvp = 16; ID3D11DeviceContext_RSGetViewports(c, &s11.nvp, s11.vp);
    s11.nsc = 16; ID3D11DeviceContext_RSGetScissorRects(c, &s11.nsc, s11.sc);
    ID3D11DeviceContext_IAGetInputLayout(c, &s11.il); ID3D11DeviceContext_IAGetPrimitiveTopology(c, &s11.top);
    ID3D11DeviceContext_IAGetVertexBuffers(c, 0, 1, &s11.vb, &s11.stride, &s11.off);
    ID3D11DeviceContext_VSGetConstantBuffers(c, 0, 1, &s11.vscb); ID3D11DeviceContext_PSGetConstantBuffers(c, 0, 1, &s11.pscb);
    ID3D11DeviceContext_PSGetShaderResources(c, 0, 1, &s11.srv); ID3D11DeviceContext_PSGetSamplers(c, 0, 1, &s11.smp);
    for (int i = 0; i < 3; i++) s11.nci[i] = 64;
    ID3D11DeviceContext_VSGetShader(c, &s11.vs, s11.ci[0], &s11.nci[0]);
    ID3D11DeviceContext_PSGetShader(c, &s11.ps, s11.ci[1], &s11.nci[1]);
    ID3D11DeviceContext_GSGetShader(c, &s11.gs, s11.ci[2], &s11.nci[2]);
    ID3D11DeviceContext_HSGetShader(c, &s11.hs, 0, 0); ID3D11DeviceContext_DSGetShader(c, &s11.dsh, 0, 0);
}
static void d11_restore(void) {
    ID3D11DeviceContext *c = a.ctx;
    ID3D11DeviceContext_PSSetShaderResources(c, 0, 1, &s11.srv);
    ID3D11DeviceContext_OMSetRenderTargets(c, 8, s11.rtv, s11.dsv);
    ID3D11DeviceContext_OMSetBlendState(c, s11.bs, s11.bf, s11.mask);
    ID3D11DeviceContext_OMSetDepthStencilState(c, s11.ds, s11.ref);
    ID3D11DeviceContext_RSSetState(c, s11.rs);
    ID3D11DeviceContext_RSSetViewports(c, s11.nvp, s11.vp); ID3D11DeviceContext_RSSetScissorRects(c, s11.nsc, s11.sc);
    ID3D11DeviceContext_IASetInputLayout(c, s11.il); ID3D11DeviceContext_IASetPrimitiveTopology(c, s11.top);
    ID3D11DeviceContext_IASetVertexBuffers(c, 0, 1, &s11.vb, &s11.stride, &s11.off);
    ID3D11DeviceContext_VSSetConstantBuffers(c, 0, 1, &s11.vscb); ID3D11DeviceContext_PSSetConstantBuffers(c, 0, 1, &s11.pscb);
    ID3D11DeviceContext_PSSetSamplers(c, 0, 1, &s11.smp);
    ID3D11DeviceContext_VSSetShader(c, s11.vs, s11.ci[0], s11.nci[0]);
    ID3D11DeviceContext_PSSetShader(c, s11.ps, s11.ci[1], s11.nci[1]);
    ID3D11DeviceContext_GSSetShader(c, s11.gs, s11.ci[2], s11.nci[2]);
    ID3D11DeviceContext_HSSetShader(c, s11.hs, 0, 0); ID3D11DeviceContext_DSSetShader(c, s11.dsh, 0, 0);
    for (int i = 0; i < 8; i++) REL(s11.rtv[i]);
    REL(s11.dsv); REL(s11.bs); REL(s11.ds); REL(s11.rs); REL(s11.il); REL(s11.vb); REL(s11.vscb); REL(s11.pscb); REL(s11.srv); REL(s11.smp);
    REL(s11.vs); REL(s11.ps); REL(s11.gs); REL(s11.hs); REL(s11.dsh);
    for (int i = 0; i < 3; i++) for (UINT k = 0; k < s11.nci[i] && k < 64; k++) REL(s11.ci[i][k]);
}
static void d11_bind(void) {
    ID3D11DeviceContext *c = a.ctx; static const float zero[4];
    D3D11_VIEWPORT vp = {0, 0, (float)gd_width, (float)gd_height, 0, 1};
    ID3D11ShaderResourceView *none = 0;
    ID3D11DeviceContext_PSSetShaderResources(c, 0, 1, &none);
    ID3D11DeviceContext_OMSetRenderTargets(c, 1, &a.rtv, 0);
    ID3D11DeviceContext_OMSetDepthStencilState(c, a.ds, 0);
    ID3D11DeviceContext_OMSetBlendState(c, a.blend[blend_on], zero, 0xFFFFFFFF);
    ID3D11DeviceContext_RSSetState(c, a.rs); ID3D11DeviceContext_RSSetViewports(c, 1, &vp);
    ID3D11DeviceContext_IASetInputLayout(c, a.il); ID3D11DeviceContext_IASetPrimitiveTopology(c, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_VSSetShader(c, a.vs, 0, 0); ID3D11DeviceContext_GSSetShader(c, 0, 0, 0);
    ID3D11DeviceContext_HSSetShader(c, 0, 0, 0); ID3D11DeviceContext_DSSetShader(c, 0, 0, 0);
    ID3D11DeviceContext_VSSetConstantBuffers(c, 0, 1, &a.cb); ID3D11DeviceContext_PSSetConstantBuffers(c, 0, 1, &a.cb);
    ID3D11DeviceContext_PSSetSamplers(c, 0, 1, &a.smp);
}
static int d11_begin(IDXGISwapChain *sc) {
    HRESULT hr;
    if (!a.rtv) {
        if (FAILED(hr = IDXGISwapChain_GetBuffer(sc, 0, &IID_ID3D11Texture2D, (void **)&a.bb))) return fail("GetBuffer", hr);
        D3D11_TEXTURE2D_DESC d; ID3D11Texture2D_GetDesc(a.bb, &d);
        bb_fmt = view_fmt(d.Format);
        ID3D11Texture2D *target = a.bb;
        if (gd_msaa > 1 && d.SampleDesc.Count == 1) {
            D3D11_TEXTURE2D_DESC m = d; m.SampleDesc.Count = (UINT)gd_msaa; m.SampleDesc.Quality = 0; m.BindFlags = D3D11_BIND_RENDER_TARGET; m.MiscFlags = 0; m.CPUAccessFlags = 0; m.Usage = D3D11_USAGE_DEFAULT; m.Format = bb_fmt;
            if (SUCCEEDED(ID3D11Device_CreateTexture2D(a.dev, &m, 0, &a.ms))) { target = a.ms; d = m; }
        }
        D3D11_RENDER_TARGET_VIEW_DESC rd = {0}; rd.Format = bb_fmt;
        rd.ViewDimension = d.SampleDesc.Count > 1 ? D3D11_RTV_DIMENSION_TEXTURE2DMS : D3D11_RTV_DIMENSION_TEXTURE2D;
        hr = ID3D11Device_CreateRenderTargetView(a.dev, (ID3D11Resource *)target, &rd, &a.rtv);
        /* a swap chain buffer may only allow its own format */
        if (FAILED(hr)) hr = ID3D11Device_CreateRenderTargetView(a.dev, (ID3D11Resource *)target, 0, &a.rtv);
        if (FAILED(hr)) { d11_release_buffers(); return fail("CreateRenderTargetView", hr); }
    }
    D3D11_TEXTURE2D_DESC d; ID3D11Texture2D_GetDesc(a.bb, &d);
    gd_width = (int)d.Width; gd_height = (int)d.Height;
    d11_save(); d11_bind();
    return 1;
}
static void d11_end(void) {
    if (a.ms) ID3D11DeviceContext_ResolveSubresource(a.ctx, (ID3D11Resource *)a.bb, 0, (ID3D11Resource *)a.ms, 0, bb_fmt);
    d11_restore();
}
static void d11_tex(Tex *t, const void *px) {
    REL(t->srv11); REL(t->t11);
    D3D11_TEXTURE2D_DESC d = {0}; d.Width = (UINT)t->w; d.Height = (UINT)t->h; d.MipLevels = d.ArraySize = 1; d.SampleDesc.Count = 1;
    d.Format = t->fmt = px ? DXGI_FORMAT_R8G8B8A8_UNORM : bb_fmt; d.Usage = D3D11_USAGE_DEFAULT; d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA sd = {px, (UINT)t->w * 4, 0};
    HRESULT hr = ID3D11Device_CreateTexture2D(a.dev, &d, px ? &sd : 0, &t->t11);
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreateShaderResourceView(a.dev, (ID3D11Resource *)t->t11, 0, &t->srv11);
    if (FAILED(hr)) fail("texture", hr);
}
static void d11_copy_screen(Tex *t) {
    if (!t->t11) return;
    ID3D11ShaderResourceView *none = 0; ID3D11DeviceContext_PSSetShaderResources(a.ctx, 0, 1, &none);
    ID3D11Texture2D *src = a.ms ? a.ms : a.bb;
    D3D11_TEXTURE2D_DESC d; ID3D11Texture2D_GetDesc(src, &d);
    if (d.SampleDesc.Count > 1) ID3D11DeviceContext_ResolveSubresource(a.ctx, (ID3D11Resource *)t->t11, 0, (ID3D11Resource *)src, 0, bb_fmt);
    else ID3D11DeviceContext_CopyResource(a.ctx, (ID3D11Resource *)t->t11, (ID3D11Resource *)src);
}
static void d11_draw(Prog *p, Tex *t, Buf *b, int first, int count) {
    D3D12_RECT r; if (!full_box(&r)) return;
    D3D11_RECT sr = {r.left, r.top, r.right, r.bottom};
    ID3D11DeviceContext *c = a.ctx; D3D11_MAPPED_SUBRESOURCE m;
    UINT need = (UINT)count * VSTRIDE;
    if (!a.vb || need > a.vb_cap) {
        REL(a.vb); a.vb_cap = need > (1u << 20) ? need : 1u << 20; a.vb_pos = a.vb_cap;
        D3D11_BUFFER_DESC bd = {a.vb_cap, D3D11_USAGE_DYNAMIC, D3D11_BIND_VERTEX_BUFFER, D3D11_CPU_ACCESS_WRITE, 0, 0};
        if (FAILED(ID3D11Device_CreateBuffer(a.dev, &bd, 0, &a.vb))) return;
    }
    int wrap = a.vb_pos + need > a.vb_cap; if (wrap) a.vb_pos = 0;
    if (FAILED(ID3D11DeviceContext_Map(c, (ID3D11Resource *)a.vb, 0, wrap ? D3D11_MAP_WRITE_DISCARD : D3D11_MAP_WRITE_NO_OVERWRITE, 0, &m))) return;
    memcpy((char *)m.pData + a.vb_pos, b->data + (size_t)first * VSTRIDE, need);
    ID3D11DeviceContext_Unmap(c, (ID3D11Resource *)a.vb, 0);
    if (u_dirty) {
        if (SUCCEEDED(ID3D11DeviceContext_Map(c, (ID3D11Resource *)a.cb, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) { memcpy(m.pData, p->u, sizeof p->u); ID3D11DeviceContext_Unmap(c, (ID3D11Resource *)a.cb, 0); }
        u_dirty = 0;
    }
    UINT stride = VSTRIDE, off = 0; static const float zero[4];
    ID3D11DeviceContext_IASetVertexBuffers(c, 0, 1, &a.vb, &stride, &off);
    ID3D11DeviceContext_PSSetShader(c, p->ps, 0, 0);
    ID3D11DeviceContext_OMSetBlendState(c, a.blend[blend_on], zero, 0xFFFFFFFF);
    ID3D11DeviceContext_RSSetScissorRects(c, 1, &sr);
    ID3D11DeviceContext_PSSetShaderResources(c, 0, 1, &t->srv11);
    ID3D11DeviceContext_Draw(c, (UINT)count, a.vb_pos / VSTRIDE);
    a.vb_pos += need;
}

/* ================================================================ Direct3D 12 */
#define NFRAMES 4
#define MAXBB 16
typedef struct { ID3D12CommandAllocator *alloc; UINT64 fence; ID3D12Resource *up; unsigned char *up_ptr; size_t up_cap, up_pos; ID3D12Resource *old[16]; int nold; } Frame12;
static struct {
    ID3D12Device *dev; ID3D12CommandQueue *q; ID3D12GraphicsCommandList *cl; ID3D12RootSignature *rs; ID3D12DescriptorHeap *rtvh, *srvh;
    ID3D12Fence *fence; UINT64 fv; HANDLE ev; Frame12 f[NFRAMES]; int fi; unsigned frame_no;
    ID3D12Resource *bb[MAXBB]; UINT cur, rtv_inc, srv_inc; D3D12_RESOURCE_STATES bb_state; int open; DXGI_FORMAT pso_fmt;
} b;

static void d12_wait(UINT64 v) {
    if (!b.fence || ID3D12Fence_GetCompletedValue(b.fence) >= v) return;
    if (SUCCEEDED(ID3D12Fence_SetEventOnCompletion(b.fence, v, b.ev))) WaitForSingleObject(b.ev, 2000);   /* never hang the game */
}
static void d12_idle(void) { if (b.q && b.fence) { b.fv++; if (SUCCEEDED(ID3D12CommandQueue_Signal(b.q, b.fence, b.fv))) d12_wait(b.fv); } }
static void d12_release_buffers(void) { d12_idle(); for (int i = 0; i < MAXBB; i++) REL(b.bb[i]); }
static void d12_destroy(void) {
    d12_release_buffers();
    for (int i = 0; i < NFRAMES; i++) { Frame12 *f = &b.f[i]; for (int k = 0; k < f->nold; k++) REL(f->old[k]); REL(f->alloc); REL(f->up); }
    REL(b.cl); REL(b.rs); REL(b.rtvh); REL(b.srvh); REL(b.fence); if (b.ev) CloseHandle(b.ev); REL(b.q); REL(b.dev);
    memset(&b, 0, sizeof b);
}
static D3D12_CPU_DESCRIPTOR_HANDLE d12_cpu(ID3D12DescriptorHeap *h, UINT inc, UINT i) { D3D12_CPU_DESCRIPTOR_HANDLE r; r = ID3D12DescriptorHeap_GetCPUDescriptorHandleForHeapStart(h); r.ptr += (SIZE_T)inc * i; return r; }
static int d12_buffer(size_t n, ID3D12Resource **out, D3D12_HEAP_TYPE type, D3D12_RESOURCE_STATES st) {
    D3D12_HEAP_PROPERTIES hp = {0}; hp.Type = type; hp.CreationNodeMask = hp.VisibleNodeMask = 1;
    D3D12_RESOURCE_DESC d = {0}; d.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER; d.Width = n; d.Height = 1; d.DepthOrArraySize = d.MipLevels = 1; d.SampleDesc.Count = 1; d.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    HRESULT hr = ID3D12Device_CreateCommittedResource(b.dev, &hp, 0, &d, st, 0, &IID_ID3D12Resource, (void **)out);
    return SUCCEEDED(hr) ? 1 : fail("CreateCommittedResource", hr);
}
static int d12_create(ID3D12Device *dev, ID3D12CommandQueue *q) {
    HRESULT hr;
    b.dev = dev; ID3D12Device_AddRef(dev); b.q = q; ID3D12CommandQueue_AddRef(q);
    if (!vs_ready()) return 0;
    if (FAILED(hr = ID3D12Device_CreateFence(dev, 0, D3D12_FENCE_FLAG_NONE, &IID_ID3D12Fence, (void **)&b.fence))) return fail("CreateFence", hr);
    b.ev = CreateEventW(0, 0, 0, 0);
    for (int i = 0; i < NFRAMES; i++) if (FAILED(hr = ID3D12Device_CreateCommandAllocator(dev, D3D12_COMMAND_LIST_TYPE_DIRECT, &IID_ID3D12CommandAllocator, (void **)&b.f[i].alloc))) return fail("CreateCommandAllocator", hr);
    if (FAILED(hr = ID3D12Device_CreateCommandList(dev, 1, D3D12_COMMAND_LIST_TYPE_DIRECT, b.f[0].alloc, 0, &IID_ID3D12GraphicsCommandList, (void **)&b.cl))) return fail("CreateCommandList", hr);
    ID3D12GraphicsCommandList_Close(b.cl);
    D3D12_DESCRIPTOR_HEAP_DESC hd = {D3D12_DESCRIPTOR_HEAP_TYPE_RTV, MAXBB, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 1};
    if (FAILED(hr = ID3D12Device_CreateDescriptorHeap(dev, &hd, &IID_ID3D12DescriptorHeap, (void **)&b.rtvh))) return fail("CreateDescriptorHeap", hr);
    hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV; hd.NumDescriptors = NTEX; hd.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    if (FAILED(hr = ID3D12Device_CreateDescriptorHeap(dev, &hd, &IID_ID3D12DescriptorHeap, (void **)&b.srvh))) return fail("CreateDescriptorHeap", hr);
    b.rtv_inc = ID3D12Device_GetDescriptorHandleIncrementSize(dev, D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    b.srv_inc = ID3D12Device_GetDescriptorHandleIncrementSize(dev, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    /* root signature: the uniforms as constants, one texture, one fixed sampler */
    D3D12_DESCRIPTOR_RANGE range = {D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 0, 0};
    D3D12_ROOT_PARAMETER rp[2]; memset(rp, 0, sizeof rp);
    rp[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS; rp[0].Constants.Num32BitValues = U_COUNT * 4; rp[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
    rp[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE; rp[1].DescriptorTable.NumDescriptorRanges = 1; rp[1].DescriptorTable.pDescriptorRanges = &range; rp[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    D3D12_STATIC_SAMPLER_DESC ss = {0}; ss.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR; ss.AddressU = ss.AddressV = ss.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    ss.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER; ss.MaxLOD = D3D12_FLOAT32_MAX; ss.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    D3D12_ROOT_SIGNATURE_DESC rd = {2, rp, 1, &ss, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT};
    PFN_D3D12_SERIALIZE_ROOT_SIGNATURE ser = (PFN_D3D12_SERIALIZE_ROOT_SIGNATURE)(void *)GetProcAddress(GetModuleHandleW(L"d3d12.dll"), "D3D12SerializeRootSignature");
    if (!ser) return fail("D3D12SerializeRootSignature", E_NOINTERFACE);
    ID3DBlob *sig = 0, *err = 0;
    hr = ser(&rd, D3D_ROOT_SIGNATURE_VERSION_1, &sig, &err); REL(err);
    if (SUCCEEDED(hr)) hr = ID3D12Device_CreateRootSignature(dev, 0, ID3D10Blob_GetBufferPointer(sig), ID3D10Blob_GetBufferSize(sig), &IID_ID3D12RootSignature, (void **)&b.rs);
    REL(sig);
    return SUCCEEDED(hr) ? 1 : fail("CreateRootSignature", hr);
}
static ID3D12PipelineState *d12_pso(Prog *p, int blend) {
    if (p->pso[blend]) return p->pso[blend];
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d; memset(&d, 0, sizeof d);
    static const D3D12_INPUT_ELEMENT_DESC il[3] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 8, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
        {"COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, 16, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0}};
    ID3DBlob *ps = sh[p->shader].code;
    d.pRootSignature = b.rs;
    d.VS.pShaderBytecode = ID3D10Blob_GetBufferPointer(vs_code); d.VS.BytecodeLength = ID3D10Blob_GetBufferSize(vs_code);
    d.PS.pShaderBytecode = ID3D10Blob_GetBufferPointer(ps); d.PS.BytecodeLength = ID3D10Blob_GetBufferSize(ps);
    D3D12_RENDER_TARGET_BLEND_DESC *t = &d.BlendState.RenderTarget[0];
    t->BlendEnable = blend; t->SrcBlend = D3D12_BLEND_SRC_ALPHA; t->DestBlend = D3D12_BLEND_INV_SRC_ALPHA; t->BlendOp = D3D12_BLEND_OP_ADD;
    t->SrcBlendAlpha = D3D12_BLEND_ONE; t->DestBlendAlpha = D3D12_BLEND_INV_SRC_ALPHA; t->BlendOpAlpha = D3D12_BLEND_OP_ADD; t->LogicOp = D3D12_LOGIC_OP_NOOP; t->RenderTargetWriteMask = 15;
    d.SampleMask = 0xFFFFFFFF; d.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID; d.RasterizerState.CullMode = D3D12_CULL_MODE_NONE; d.RasterizerState.DepthClipEnable = 1;
    d.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_ALWAYS;
    d.DepthStencilState.FrontFace.StencilFailOp = d.DepthStencilState.FrontFace.StencilDepthFailOp = d.DepthStencilState.FrontFace.StencilPassOp = D3D12_STENCIL_OP_KEEP;
    d.DepthStencilState.FrontFace.StencilFunc = D3D12_COMPARISON_FUNC_ALWAYS; d.DepthStencilState.BackFace = d.DepthStencilState.FrontFace;
    d.InputLayout.pInputElementDescs = il; d.InputLayout.NumElements = 3; d.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    d.NumRenderTargets = 1; d.RTVFormats[0] = bb_fmt; d.SampleDesc.Count = 1;
    HRESULT hr = ID3D12Device_CreateGraphicsPipelineState(b.dev, &d, &IID_ID3D12PipelineState, (void **)&p->pso[blend]);
    if (FAILED(hr)) { fail("CreateGraphicsPipelineState", hr); return 0; }
    return p->pso[blend];
}
static void d12_barrier(ID3D12Resource *r, D3D12_RESOURCE_STATES from, D3D12_RESOURCE_STATES to) {
    if (from == to) return;
    D3D12_RESOURCE_BARRIER x; memset(&x, 0, sizeof x);
    x.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION; x.Transition.pResource = r; x.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    x.Transition.StateBefore = from; x.Transition.StateAfter = to;
    ID3D12GraphicsCommandList_ResourceBarrier(b.cl, 1, &x);
}
static void d12_bb(D3D12_RESOURCE_STATES to) { d12_barrier(b.bb[b.cur], b.bb_state, to); b.bb_state = to; }
static void d12_bind(void) {
    D3D12_VIEWPORT vp = {0, 0, (float)gd_width, (float)gd_height, 0, 1};
    D3D12_CPU_DESCRIPTOR_HANDLE rtv = d12_cpu(b.rtvh, b.rtv_inc, b.cur);
    ID3D12GraphicsCommandList_SetDescriptorHeaps(b.cl, 1, &b.srvh);
    ID3D12GraphicsCommandList_SetGraphicsRootSignature(b.cl, b.rs);
    ID3D12GraphicsCommandList_OMSetRenderTargets(b.cl, 1, &rtv, 0, 0);
    ID3D12GraphicsCommandList_RSSetViewports(b.cl, 1, &vp);
    ID3D12GraphicsCommandList_IASetPrimitiveTopology(b.cl, D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    u_dirty = 1;
}
static int d12_open(void) {                  /* next frame slot: its last commands must be finished */
    b.fi = (b.fi + 1) % NFRAMES; b.frame_no++;
    Frame12 *f = &b.f[b.fi];
    d12_wait(f->fence);
    if (ID3D12Fence_GetCompletedValue(b.fence) < f->fence) return 0;
    for (int i = 0; i < f->nold; i++) REL(f->old[i]);
    f->nold = 0; f->up_pos = 0;
    if (FAILED(ID3D12CommandAllocator_Reset(f->alloc)) || FAILED(ID3D12GraphicsCommandList_Reset(b.cl, f->alloc, 0))) return 0;
    b.open = 1;
    return 1;
}
static void d12_submit(void) {
    b.open = 0;
    HRESULT hr = ID3D12GraphicsCommandList_Close(b.cl);
    if (FAILED(hr)) { fail("command list", hr); return; }
    ID3D12CommandList *l = (ID3D12CommandList *)b.cl;
    ID3D12CommandQueue_ExecuteCommandLists(b.q, 1, &l);
    b.fv++; ID3D12CommandQueue_Signal(b.q, b.fence, b.fv); b.f[b.fi].fence = b.fv;
}
static void d12_sync(void) { d12_submit(); d12_wait(b.fv); if (d12_open()) d12_bind(); }    /* finish everything so far, then go on */
static int d12_begin(IDXGISwapChain *sc) {
    IDXGISwapChain3 *s3 = 0; HRESULT hr = IDXGISwapChain_QueryInterface(sc, &IID_IDXGISwapChain3, (void **)&s3);
    if (FAILED(hr)) return fail("IDXGISwapChain3", hr);
    b.cur = IDXGISwapChain3_GetCurrentBackBufferIndex(s3); REL(s3);
    if (b.cur >= MAXBB) return 0;
    if (!b.bb[b.cur]) {
        if (FAILED(hr = IDXGISwapChain_GetBuffer(sc, b.cur, &IID_ID3D12Resource, (void **)&b.bb[b.cur]))) return fail("GetBuffer", hr);
        D3D12_RESOURCE_DESC d; d = ID3D12Resource_GetDesc(b.bb[b.cur]);
        bb_fmt = view_fmt(d.Format);
        D3D12_RENDER_TARGET_VIEW_DESC rd = {0}; rd.Format = bb_fmt; rd.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
        ID3D12Device_CreateRenderTargetView(b.dev, b.bb[b.cur], &rd, d12_cpu(b.rtvh, b.rtv_inc, b.cur));
    }
    if (b.pso_fmt != bb_fmt) {               /* pipelines are made for one screen format */
        d12_idle();
        for (int i = 0; i < NPR; i++) { REL(pr[i].pso[0]); REL(pr[i].pso[1]); }
        b.pso_fmt = bb_fmt;
    }
    D3D12_RESOURCE_DESC d; d = ID3D12Resource_GetDesc(b.bb[b.cur]);
    gd_width = (int)d.Width; gd_height = (int)d.Height;
    if (!d12_open()) return 0;
    b.bb_state = D3D12_RESOURCE_STATE_PRESENT;
    d12_bb(D3D12_RESOURCE_STATE_RENDER_TARGET);
    d12_bind();
    return 1;
}
static void d12_end(void) { if (b.open) { d12_bb(D3D12_RESOURCE_STATE_PRESENT); d12_submit(); } }
static D3D12_GPU_VIRTUAL_ADDRESS d12_upload(const void *data, size_t n) {
    Frame12 *f = &b.f[b.fi];
    if (!f->up || f->up_pos + n > f->up_cap) {
        if (f->up) { if (f->nold == 16) d12_sync(); f = &b.f[b.fi]; if (f->up) { f->old[f->nold++] = f->up; f->up = 0; } }
        f->up_cap = n > (2u << 20) ? n * 2 : 2u << 20; f->up_pos = 0;
        if (!d12_buffer(f->up_cap, &f->up, D3D12_HEAP_TYPE_UPLOAD, D3D12_RESOURCE_STATE_GENERIC_READ)) return 0;
        D3D12_RANGE none = {0, 0};
        if (FAILED(ID3D12Resource_Map(f->up, 0, &none, (void **)&f->up_ptr))) { REL(f->up); return 0; }
    }
    size_t at = f->up_pos; memcpy(f->up_ptr + at, data, n); f->up_pos = (at + n + 255) & ~(size_t)255;
    return ID3D12Resource_GetGPUVirtualAddress(f->up) + at;
}
static void d12_tex(Tex *t, const void *px) {
    if (t->t12) { d12_sync(); REL(t->t12); }  /* rare (another font, window resized): nothing may still be using it */
    D3D12_HEAP_PROPERTIES hp = {0}; hp.Type = D3D12_HEAP_TYPE_DEFAULT; hp.CreationNodeMask = hp.VisibleNodeMask = 1;
    D3D12_RESOURCE_DESC d = {0}; d.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D; d.Width = (UINT64)t->w; d.Height = (UINT)t->h; d.DepthOrArraySize = d.MipLevels = 1; d.SampleDesc.Count = 1;
    d.Format = t->fmt = px ? DXGI_FORMAT_R8G8B8A8_UNORM : bb_fmt;
    HRESULT hr = ID3D12Device_CreateCommittedResource(b.dev, &hp, 0, &d, px ? D3D12_RESOURCE_STATE_COPY_DEST : D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, 0, &IID_ID3D12Resource, (void **)&t->t12);
    if (FAILED(hr)) { fail("texture", hr); return; }
    if (px) {
        D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp; UINT64 total = 0;
        ID3D12Device_GetCopyableFootprints(b.dev, &d, 0, 1, 0, &fp, 0, 0, &total);
        ID3D12Resource *up = 0; unsigned char *p = 0; D3D12_RANGE none = {0, 0};
        if (d12_buffer((size_t)total, &up, D3D12_HEAP_TYPE_UPLOAD, D3D12_RESOURCE_STATE_GENERIC_READ) && SUCCEEDED(ID3D12Resource_Map(up, 0, &none, (void **)&p))) {
            for (int y = 0; y < t->h; y++) memcpy(p + (size_t)y * fp.Footprint.RowPitch, (const char *)px + (size_t)y * t->w * 4, (size_t)t->w * 4);
            ID3D12Resource_Unmap(up, 0, 0);
            D3D12_TEXTURE_COPY_LOCATION dst, src; memset(&dst, 0, sizeof dst); memset(&src, 0, sizeof src);
            dst.pResource = t->t12; dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX; src.pResource = up; src.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT; src.PlacedFootprint = fp;
            ID3D12GraphicsCommandList_CopyTextureRegion(b.cl, &dst, 0, 0, 0, &src, 0);
        }
        d12_barrier(t->t12, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
        if (up) { Frame12 *f = &b.f[b.fi]; if (f->nold == 16) { d12_sync(); REL(up); } else f->old[f->nold++] = up; }
    }
    D3D12_SHADER_RESOURCE_VIEW_DESC sd; memset(&sd, 0, sizeof sd); sd.Format = t->fmt; sd.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    sd.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING; sd.Texture2D.MipLevels = 1;
    ID3D12Device_CreateShaderResourceView(b.dev, t->t12, &sd, d12_cpu(b.srvh, b.srv_inc, (UINT)(t - tx)));
}
static void d12_copy_screen(Tex *t) {
    if (!t->t12) return;
    d12_barrier(t->t12, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_DEST);
    d12_bb(D3D12_RESOURCE_STATE_COPY_SOURCE);
    ID3D12GraphicsCommandList_CopyResource(b.cl, t->t12, b.bb[b.cur]);
    d12_bb(D3D12_RESOURCE_STATE_RENDER_TARGET);
    d12_barrier(t->t12, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
}
static void d12_draw(Prog *p, Tex *t, Buf *v, int first, int count) {
    D3D12_RECT r; if (!full_box(&r) || !b.open) return;
    ID3D12PipelineState *pso = d12_pso(p, blend_on); if (!pso) return;
    if (v->up_frame != b.frame_no || v->up_ver != v->ver) {   /* one upload per frame serves all draws from this buffer */
        D3D12_GPU_VIRTUAL_ADDRESS va = d12_upload(v->data, v->size); if (!va) return;
        v->up_va = va; v->up_frame = b.frame_no; v->up_ver = v->ver;
    }
    D3D12_VERTEX_BUFFER_VIEW vv = {v->up_va, (UINT)v->size, VSTRIDE};
    ID3D12GraphicsCommandList_SetPipelineState(b.cl, pso);
    ID3D12GraphicsCommandList_IASetVertexBuffers(b.cl, 0, 1, &vv);
    ID3D12GraphicsCommandList_RSSetScissorRects(b.cl, 1, &r);
    if (u_dirty) { ID3D12GraphicsCommandList_SetGraphicsRoot32BitConstants(b.cl, 0, U_COUNT * 4, p->u, 0); u_dirty = 0; }
    D3D12_GPU_DESCRIPTOR_HANDLE h; h = ID3D12DescriptorHeap_GetGPUDescriptorHandleForHeapStart(b.srvh); h.ptr += (UINT64)b.srv_inc * (UINT)(t - tx);
    ID3D12GraphicsCommandList_SetGraphicsRootDescriptorTable(b.cl, 1, h);
    ID3D12GraphicsCommandList_DrawInstanced(b.cl, (UINT)count, 1, (UINT)first, 0);
}

/* ================================================================ reading the screen back */
static unsigned char *shot; static size_t shot_cap; static int shot_ok;   /* RGBA, top row first; kept until the next draw */
static float half_f(uint16_t h) { int e = (h >> 10) & 31; float m = (float)(h & 1023) / 1024.f, v = e ? (1 + m) : m * 2; for (int k = e ? e : 1; k < 15; k++) v *= 0.5f; for (int k = 15; k < e; k++) v *= 2; return h >> 15 ? -v : v; }
static unsigned char unit8(float v) { return v <= 0 ? 0 : v >= 1 ? 255 : (unsigned char)(v * 255 + 0.5f); }
static void shot_rows(const unsigned char *src, size_t pitch) {
    for (int y = 0; y < gd_height; y++) {
        const unsigned char *s = src + (size_t)y * pitch; unsigned char *d = shot + (size_t)y * gd_width * 4;
        if (bb_fmt == DXGI_FORMAT_R8G8B8A8_UNORM) memcpy(d, s, (size_t)gd_width * 4);
        else for (int x = 0; x < gd_width; x++, d += 4) {
            if (bb_fmt == DXGI_FORMAT_R10G10B10A2_UNORM) { uint32_t v; memcpy(&v, s + x * 4, 4); d[0] = (unsigned char)((v >> 2) & 255); d[1] = (unsigned char)((v >> 12) & 255); d[2] = (unsigned char)((v >> 22) & 255); }
            else if (bb_fmt == DXGI_FORMAT_R16G16B16A16_FLOAT) { uint16_t v[3]; memcpy(v, s + x * 8, 6); for (int k = 0; k < 3; k++) d[k] = unit8(half_f(v[k])); }
            else { const unsigned char *p = s + x * 4; d[0] = p[2]; d[1] = p[1]; d[2] = p[0]; }   /* BGRA */
            d[3] = 255;
        }
    }
    shot_ok = 1;
}
static void read_screen(void) {
    size_t need = (size_t)gd_width * gd_height * 4;
    if (need > shot_cap) { free(shot); shot = malloc(need); shot_cap = shot ? need : 0; }
    if (!shot) return;
    if (gd_api == 11) {
        D3D11_TEXTURE2D_DESC d; ID3D11Texture2D_GetDesc(a.bb, &d);
        ID3D11Texture2D *st = 0, *res = 0, *src = a.ms ? a.ms : a.bb; D3D11_MAPPED_SUBRESOURCE m;
        D3D11_TEXTURE2D_DESC sd; ID3D11Texture2D_GetDesc(src, &sd);
        d.BindFlags = 0; d.MiscFlags = 0; d.SampleDesc.Count = 1; d.SampleDesc.Quality = 0; d.Format = bb_fmt;
        if (sd.SampleDesc.Count > 1) { d.Usage = D3D11_USAGE_DEFAULT; d.CPUAccessFlags = 0; if (FAILED(ID3D11Device_CreateTexture2D(a.dev, &d, 0, &res))) return; ID3D11DeviceContext_ResolveSubresource(a.ctx, (ID3D11Resource *)res, 0, (ID3D11Resource *)src, 0, bb_fmt); src = res; }
        d.Usage = D3D11_USAGE_STAGING; d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        if (SUCCEEDED(ID3D11Device_CreateTexture2D(a.dev, &d, 0, &st))) {
            ID3D11DeviceContext_CopyResource(a.ctx, (ID3D11Resource *)st, (ID3D11Resource *)src);
            if (SUCCEEDED(ID3D11DeviceContext_Map(a.ctx, (ID3D11Resource *)st, 0, D3D11_MAP_READ, 0, &m))) { shot_rows(m.pData, m.RowPitch); ID3D11DeviceContext_Unmap(a.ctx, (ID3D11Resource *)st, 0); }
        }
        REL(st); REL(res);
    } else if (gd_api == 12 && b.open) {
        D3D12_RESOURCE_DESC d; d = ID3D12Resource_GetDesc(b.bb[b.cur]);
        D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp; UINT64 total = 0; ID3D12Device_GetCopyableFootprints(b.dev, &d, 0, 1, 0, &fp, 0, 0, &total);
        ID3D12Resource *rb = 0; if (!d12_buffer((size_t)total, &rb, D3D12_HEAP_TYPE_READBACK, D3D12_RESOURCE_STATE_COPY_DEST)) return;
        D3D12_TEXTURE_COPY_LOCATION dst, src; memset(&dst, 0, sizeof dst); memset(&src, 0, sizeof src);
        dst.pResource = rb; dst.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT; dst.PlacedFootprint = fp; src.pResource = b.bb[b.cur]; src.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        d12_bb(D3D12_RESOURCE_STATE_COPY_SOURCE);
        ID3D12GraphicsCommandList_CopyTextureRegion(b.cl, &dst, 0, 0, 0, &src, 0);
        d12_bb(D3D12_RESOURCE_STATE_RENDER_TARGET);
        d12_sync();
        unsigned char *p = 0; D3D12_RANGE rr = {0, (SIZE_T)total}, none = {0, 0};
        if (SUCCEEDED(ID3D12Resource_Map(rb, 0, &rr, (void **)&p))) { shot_rows(p, fp.Footprint.RowPitch); ID3D12Resource_Unmap(rb, 0, &none); }
        REL(rb);
    }
}

/* ================================================================ the GL functions */
typedef unsigned GLenum; typedef unsigned GLuint; typedef int GLint; typedef int GLsizei; typedef unsigned char GLboolean;
static void e_enable(GLenum c) { if (c == 0x0BE2) blend_on = 1; else if (c == 0x0C11) scissor_on = 1; }
static void e_disable(GLenum c) { if (c == 0x0BE2) blend_on = 0; else if (c == 0x0C11) scissor_on = 0; }
static GLboolean e_isenabled(GLenum c) { return c == 0x0BE2 ? blend_on != 0 : c == 0x0C11 ? scissor_on != 0 : 0; }
static void e_getiv(GLenum n, GLint *v) {
    switch (n) {
    case 0x0BA2: v[0] = v[1] = 0; v[2] = gd_width; v[3] = gd_height; break;                  /* viewport */
    case 0x0C10: for (int i = 0; i < 4; i++) v[i] = sc_box[i]; break;                        /* scissor box */
    case 0x84E0: *v = 0x84C0; break;                                                         /* active texture: always unit 0 */
    case 0x0CF5: *v = 4; break;                                                              /* unpack alignment */
    case 0x80C9: *v = 0x0302; break; case 0x80C8: case 0x80CA: *v = 0x0303; break; case 0x80CB: *v = 1; break;
    case 0x8009: case 0x883D: *v = 0x8006; break;
    default: *v = 0;                                                                         /* bindings: there is no other GL user */
    }
}
static void e_getbv(GLenum n, GLboolean *v) { (void)n; v[0] = v[1] = v[2] = v[3] = 1; }
static const unsigned char *e_getstr(GLenum n) {
    static char ver[40]; snprintf(ver, sizeof ver, "OpenGL ES 3.0 (Direct3D %d)", gd_api);
    return (const unsigned char *)(n == 0x1F02 ? ver : n == 0x1F01 ? adapter : "");
}
static GLenum e_geterr(void) { return 0; }
static void e_blendf(GLenum x, GLenum y, GLenum z, GLenum w) { (void)x; (void)y; (void)z; (void)w; }   /* Ember only uses one blend mode */
static void e_2enum(GLenum x, GLenum y) { (void)x; (void)y; }
static void e_viewport(GLint x, GLint y, GLsizei w, GLsizei h) { (void)x; (void)y; (void)w; (void)h; }
static void e_scissor(GLint x, GLint y, GLsizei w, GLsizei h) { sc_box[0] = x; sc_box[1] = y; sc_box[2] = w; sc_box[3] = h; }
static void e_mask(GLboolean x, GLboolean y, GLboolean z, GLboolean w) { (void)x; (void)y; (void)z; (void)w; }
static void e_gentex(GLsizei n, GLuint *o) { for (int i = 0; i < n; i++) { o[i] = 0; for (int k = 1; k < NTEX; k++) if (!tx[k].used) { tx[k].used = 1; o[i] = (GLuint)k; break; } } }
static void e_bindtex(GLenum t, GLuint x) { (void)t; cur_tex = x < NTEX ? x : 0; }
static void e_enum(GLenum x) { (void)x; }
static void e_texpar(GLenum t, GLenum p, GLint v) { (void)t; (void)p; (void)v; }
static void e_store(GLenum p, GLint v) { (void)p; (void)v; }
static void e_teximage(GLenum t, GLint l, GLint f, GLsizei w, GLsizei h, GLint bd, GLenum fm, GLenum ty, const void *px) {
    (void)t; (void)l; (void)f; (void)bd; (void)fm; (void)ty;
    if (!cur_tex) return;
    Tex *x = &tx[cur_tex]; x->w = w; x->h = h; x->from_screen = !px;
    if (gd_api == 12) d12_tex(x, px); else if (gd_api == 11) d11_tex(x, px);
}
static void e_copytex(GLenum t, GLint l, GLint xo, GLint yo, GLint x, GLint y, GLsizei w, GLsizei h) {
    (void)t; (void)l; (void)xo; (void)yo; (void)x; (void)y; (void)w; (void)h;                /* always the whole screen */
    if (!cur_tex) return;
    Tex *k = &tx[cur_tex];
    if (k->w != gd_width || k->h != gd_height || k->fmt != bb_fmt || !(gd_api == 12 ? (void *)k->t12 : (void *)k->t11)) {
        k->w = gd_width; k->h = gd_height;
        if (gd_api == 12) d12_tex(k, 0); else d11_tex(k, 0);
    }
    k->from_screen = 1;
    if (gd_api == 12) d12_copy_screen(k); else d11_copy_screen(k);
}
static void e_deltex(GLsizei n, const GLuint *ids) {
    for (int i = 0; i < n; i++) if (ids[i] && ids[i] < NTEX) {
        Tex *t = &tx[ids[i]];
        if (t->t12 && b.open) d12_sync();
        REL(t->srv11); REL(t->t11); REL(t->t12); memset(t, 0, sizeof *t);
        if (cur_tex == ids[i]) cur_tex = 0;
    }
}
static void e_genbuf(GLsizei n, GLuint *o) { for (int i = 0; i < n; i++) o[i] = nbf + 1 < NBUF ? (GLuint)++nbf : 0; }
static void e_bindbuf(GLenum t, GLuint x) { if (t == 0x8892) cur_buf = x < NBUF ? x : 0; }
static void e_bufdata(GLenum t, intptr_t n, const void *d, GLenum u) {
    (void)u; if (t != 0x8892 || !cur_buf || n < 0) return;
    Buf *x = &bf[cur_buf];
    if ((size_t)n > x->cap) { size_t cap = (size_t)n * 3 / 2 + 4096; unsigned char *p = realloc(x->data, cap); if (!p) return; x->data = p; x->cap = cap; }
    if (d) memcpy(x->data, d, (size_t)n);
    x->size = (size_t)n; x->ver++;
}
static GLuint e_mkshader(GLenum t) { if (nsh + 1 >= NSH) return 0; nsh++; memset(&sh[nsh], 0, sizeof sh[0]); sh[nsh].vertex = t == 0x8B31; return (GLuint)nsh; }
static void e_shsrc(GLuint s, GLsizei n, const char *const *p, const GLint *len) {
    (void)len; if (!s || s >= NSH) return;
    size_t k = 1; for (int i = 0; i < n; i++) k += strlen(p[i]);
    char *o = malloc(k); if (!o) return;
    o[0] = 0; for (int i = 0; i < n; i++) strcat(o, p[i]);
    free(sh[s].src); sh[s].src = o;
}
static void e_compile(GLuint s) {
    if (!s || s >= NSH || !sh[s].src) return;
    Shader *x = &sh[s];
    if (x->vertex) { x->ok = vs_ready(); return; }            /* both programs use the same fixed vertex shader */
    char *h = to_hlsl(x->src);
    x->code = h ? hlsl_compile(h, "ps_5_0", x->log, sizeof x->log) : 0;
    x->ok = x->code != 0; free(h);
    if (!x->ok) snprintf(gd_error, sizeof gd_error, "pixel shader: %.220s", x->log);
}
static void e_shiv(GLuint s, GLenum p, GLint *v) { (void)p; *v = s && s < NSH && sh[s].ok; }
static void e_shlog(GLuint s, GLsizei n, GLsizei *l, char *o) { if (l) *l = 0; if (n > 0) snprintf(o, (size_t)n, "%s", s && s < NSH ? sh[s].log : ""); }
static GLuint e_mkprog(void) { if (npr + 1 >= NPR) return 0; npr++; memset(&pr[npr], 0, sizeof pr[0]); return (GLuint)npr; }
static void e_attach(GLuint p, GLuint s) { if (p && p < NPR && s && s < NSH && !sh[s].vertex) pr[p].shader = (int)s; }
static void e_bindattr(GLuint p, GLuint i, const char *n) { (void)p; (void)i; (void)n; }
static void e_link(GLuint p) {
    if (!p || p >= NPR || !pr[p].shader || !sh[pr[p].shader].code) return;
    if (gd_api == 11) {
        ID3DBlob *c = sh[pr[p].shader].code;
        HRESULT hr = ID3D11Device_CreatePixelShader(a.dev, ID3D10Blob_GetBufferPointer(c), ID3D10Blob_GetBufferSize(c), 0, &pr[p].ps);
        if (FAILED(hr)) { fail("CreatePixelShader", hr); return; }
    }
    pr[p].linked = 1;
}
static void e_priv(GLuint p, GLenum n, GLint *v) { (void)n; *v = p && p < NPR && pr[p].linked; }
static void e_useprog(GLuint p) { cur_prog = p < NPR ? p : 0; u_dirty = 1; }
static GLint e_uloc(GLuint p, const char *n) { (void)p; if (!strcmp(n, "utex")) return U_TEX; for (int i = 0; i < U_COUNT; i++) if (!strcmp(n, u_names[i])) return i; return -1; }
static void e_u1i(GLint l, GLint v) { (void)l; (void)v; }
static void e_u4f(GLint l, float x, float y, float z, float w) {
    if (l < 0 || l >= U_COUNT) return;
    float *u = pr[cur_prog].u[l]; u[0] = x; u[1] = y; u[2] = z; u[3] = w; u_dirty = 1;
}
static void e_u2f(GLint l, float x, float y) { if (l < 0 || l >= U_COUNT) return; float *u = pr[cur_prog].u[l]; u[0] = x; u[1] = y; u_dirty = 1; }
static void e_attr(GLuint i) { (void)i; }
static void e_attrp(GLuint i, GLint n, GLenum t, GLboolean k, GLsizei s, const void *p) { (void)i; (void)n; (void)t; (void)k; (void)s; (void)p; vao_buf[cur_vao] = cur_buf; }
static void e_draw(GLenum mode, GLint first, GLsizei count) {
    (void)mode;
    Prog *p = &pr[cur_prog]; Tex *t = &tx[cur_tex]; Buf *v = &bf[vao_buf[cur_vao]];
    if (!p->linked || !v->data || count <= 0 || first < 0 || (size_t)(first + count) * VSTRIDE > v->size) return;
    if (gd_api == 12 ? !t->t12 : !t->srv11) return;
    float flip = (float)t->from_screen, h = (float)gd_height, *u = p->u[U_SCR];
    if (u[2] != flip || u[3] != h) { u[2] = flip; u[3] = h; u_dirty = 1; }
    shot_ok = 0;
    if (gd_api == 12) d12_draw(p, t, v, first, count); else if (gd_api == 11) d11_draw(p, t, v, first, count);
}
static void e_bindfb(GLenum t, GLuint f) { (void)t; (void)f; }
static void e_read(GLint x, GLint y, GLsizei w, GLsizei h, GLenum f, GLenum t, void *out) {
    (void)f; (void)t;
    if (!shot_ok) read_screen();
    for (int r = 0; r < h; r++) for (int c = 0; c < w; c++) {
        unsigned char *o = (unsigned char *)out + ((size_t)r * w + c) * 4; int sx = x + c, sy = gd_height - 1 - (y + r);
        if (shot_ok && sx >= 0 && sy >= 0 && sx < gd_width && sy < gd_height) memcpy(o, shot + ((size_t)sy * gd_width + sx) * 4, 4); else memset(o, 0, 4);
    }
}
static void e_genvao(GLsizei n, GLuint *o) { for (int i = 0; i < n; i++) o[i] = nvao + 1 < NVAO ? (GLuint)++nvao : 0; }
static void e_bindvao(GLuint v) { cur_vao = v < NVAO ? v : 0; }
static void e_bindsmp(GLuint u, GLuint s) { (void)u; (void)s; }
static unsigned e_swapint(void *d, int i) { (void)d; gd_unlock_fps = i == 0; return 1; }

void *plat_gl_proc(const char *n) {
    static const struct { const char *n; void *f; } t[] = {
        {"glEnable", e_enable}, {"glDisable", e_disable}, {"glIsEnabled", e_isenabled}, {"glGetIntegerv", e_getiv}, {"glGetBooleanv", e_getbv}, {"glGetString", e_getstr},
        {"glGetError", e_geterr}, {"glBlendFuncSeparate", e_blendf}, {"glBlendEquationSeparate", e_2enum}, {"glViewport", e_viewport}, {"glScissor", e_scissor}, {"glColorMask", e_mask},
        {"glGenTextures", e_gentex}, {"glBindTexture", e_bindtex}, {"glActiveTexture", e_enum}, {"glTexParameteri", e_texpar}, {"glPixelStorei", e_store}, {"glTexImage2D", e_teximage},
        {"glCopyTexSubImage2D", e_copytex}, {"glGenBuffers", e_genbuf}, {"glBindBuffer", e_bindbuf}, {"glBufferData", e_bufdata}, {"glCreateShader", e_mkshader}, {"glShaderSource", e_shsrc},
        {"glCompileShader", e_compile}, {"glGetShaderiv", e_shiv}, {"glGetShaderInfoLog", e_shlog}, {"glCreateProgram", e_mkprog}, {"glAttachShader", e_attach}, {"glBindAttribLocation", e_bindattr},
        {"glLinkProgram", e_link}, {"glGetProgramiv", e_priv}, {"glUseProgram", e_useprog}, {"glGetUniformLocation", e_uloc}, {"glUniform1i", e_u1i}, {"glUniform2f", e_u2f}, {"glUniform4f", e_u4f},
        {"glEnableVertexAttribArray", e_attr}, {"glDisableVertexAttribArray", e_attr}, {"glVertexAttribPointer", e_attrp}, {"glDrawArrays", e_draw}, {"glBindFramebuffer", e_bindfb},
        {"glReadPixels", e_read}, {"glDeleteTextures", e_deltex}, {"glGenVertexArrays", e_genvao}, {"glBindVertexArray", e_bindvao}, {"glBindSampler", e_bindsmp}, {"eglSwapInterval", e_swapint}};
    for (unsigned i = 0; i < sizeof t / sizeof *t; i++) if (!strcmp(t[i].n, n)) return t[i].f;
    return 0;
}
unsigned plat_query_surface(void *d, void *s, int what, int *v) { (void)d; (void)s; *v = what == 0x3057 ? gd_width : gd_height; return 1; }

/* ================================================================ attaching to a swap chain */
static void *cur_dev, *cur_sc; static int dead;             /* dead: this device cannot be used, do not try every frame */
static void drop_all(void) {
    if (b.q) d12_idle();
    for (int i = 0; i < NPR; i++) { REL(pr[i].ps); REL(pr[i].pso[0]); REL(pr[i].pso[1]); }
    for (int i = 0; i < NSH; i++) { REL(sh[i].code); free(sh[i].src); }
    for (int i = 0; i < NTEX; i++) { REL(tx[i].srv11); REL(tx[i].t11); REL(tx[i].t12); }
    for (int i = 0; i < NBUF; i++) free(bf[i].data);
    memset(pr, 0, sizeof pr); memset(sh, 0, sizeof sh); memset(tx, 0, sizeof tx); memset(bf, 0, sizeof bf); memset(vao_buf, 0, sizeof vao_buf);
    nsh = npr = nbf = nvao = 0; cur_prog = cur_tex = cur_buf = cur_vao = 0; blend_on = scissor_on = 0; shot_ok = 0;
    d11_destroy(); d12_destroy(); gd_api = 0;
}
void gd_release_buffers(void) { if (gd_api == 11) d11_release_buffers(); else if (gd_api == 12) d12_release_buffers(); cur_sc = 0; }
int gd_begin(void *swapchain, void *queue) {
    IDXGISwapChain *sc = swapchain; ID3D11Device *d11 = 0; ID3D12Device *d12 = 0;
    if (FAILED(IDXGISwapChain_GetDevice(sc, &IID_ID3D11Device, (void **)&d11))) d11 = 0;
    if (!d11 && FAILED(IDXGISwapChain_GetDevice(sc, &IID_ID3D12Device, (void **)&d12))) d12 = 0;
    void *dev = d11 ? (void *)d11 : (void *)d12;
    if (!dev) return 0;
    if (dev != cur_dev || (d12 && b.q && queue && queue != b.q)) {
        if (d12 && !queue) { REL(d12); return 0; }          /* the game has not submitted anything yet */
        drop_all(); cur_dev = dev; dead = 0; gd_generation++;
        gd_api = d11 ? 11 : 12;
        IDXGIFactory *fac = 0; IDXGIAdapter *ad = 0; IDXGIFactory4 *f4 = 0; DXGI_ADAPTER_DESC ds; memset(&ds, 0, sizeof ds);
        if (d11) { IDXGIDevice *dx = 0; if (SUCCEEDED(ID3D11Device_QueryInterface(d11, &IID_IDXGIDevice, (void **)&dx))) { IDXGIDevice_GetAdapter(dx, &ad); REL(dx); } }
        else if (SUCCEEDED(IDXGISwapChain_GetParent(sc, &IID_IDXGIFactory4, (void **)&f4))) { LUID id; id = ID3D12Device_GetAdapterLuid(d12); IDXGIFactory4_EnumAdapterByLuid(f4, id, &IID_IDXGIAdapter, (void **)&ad); REL(f4); }
        if (ad) { IDXGIAdapter_GetDesc(ad, &ds); REL(ad); }
        REL(fac);
        WideCharToMultiByte(CP_UTF8, 0, ds.Description[0] ? ds.Description : L"unknown", -1, adapter, sizeof adapter, 0, 0);
        dead = !(d11 ? d11_create(d11) : d12_create(d12, queue));
        plat_log("graphics: Direct3D %d on %s%s", gd_api, adapter, dead ? ", not usable" : "");
    }
    REL(d11); REL(d12);
    if (dead) return 0;
    if (sc != cur_sc) { gd_release_buffers(); cur_sc = sc; }
    shot_ok = 0; blend_on = 0; scissor_on = 0; u_dirty = 1;
    return gd_api == 11 ? d11_begin(sc) : d12_begin(sc);
}
void gd_end(void) { if (gd_api == 11) d11_end(); else if (gd_api == 12) d12_end(); }

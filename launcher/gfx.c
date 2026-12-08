/* ================================================================ Ember Launcher graphics
 * Shapes come from src/base.c (the client's renderer). This file adds the GL setup, sharp text baked from the
 * embedded Inter fonts at the exact pixel size, vector icons and the animated backgrounds (a shader). */

static const char *VS =
    "attribute vec2 ap; attribute vec2 at; attribute vec4 ac;\n"
    "uniform vec2 uscr; varying vec2 vt; varying vec4 vc;\n"
    "void main(){ vt=at; vc=ac; gl_Position=vec4(ap.x/uscr.x*2.0-1.0, 1.0-ap.y/uscr.y*2.0, 0.0, 1.0); }\n";
static const char *FS =
    "uniform sampler2D utex; uniform vec4 upost; uniform vec4 ubox; uniform vec4 ubc; varying vec2 vt; varying vec4 vc;\n"
    "uniform vec4 ufx0; uniform vec4 ufx1; uniform vec4 ufx2; uniform vec4 ufx3;\n"
    "float h21(vec2 p){ return fract(sin(dot(p, vec2(127.1,311.7)))*43758.5453); }\n"
    "float vn(vec2 p){ vec2 i=floor(p), f=fract(p); f=f*f*(3.0-2.0*f);\n"
    "  return mix(mix(h21(i),h21(i+vec2(1.0,0.0)),f.x), mix(h21(i+vec2(0.0,1.0)),h21(i+vec2(1.0,1.0)),f.x), f.y); }\n"
    "float fbm(vec2 p){ float s=0.0, a=0.5; for(int i=0;i<5;i++){ s+=vn(p)*a; p=p*2.03+vec2(1.7,9.2); a*=0.5; } return s; }\n"
    "void main(){\n"
    "  if (upost.w > 4.5) {\n"     /* animated background: ufx0 = time, style, intensity, aspect; ufx1/2 accents; ufx3 base */
    "    vec2 uv = vt; float t = ufx0.x, k = ufx0.z; vec3 base = ufx3.rgb, a1 = ufx1.rgb, a2 = ufx2.rgb;\n"
    "    vec2 p = vec2((uv.x-0.5)*ufx0.w, uv.y-0.5);\n"
    "    vec3 c = base;\n"
    "    float glow = exp(-3.2*length(p-vec2(0.35*ufx0.w, 0.55)));\n"
    "    c += a1*glow*0.22*k;\n"
    "    if (ufx0.y < 0.5) {\n"       /* embers: warm haze rising from the bottom */
    "      float n = fbm(vec2(p.x*2.0, p.y*2.0 + t*0.12));\n"
    "      float rise = smoothstep(0.1, 1.0, uv.y);\n"
    "      c += mix(a1, a2, n)*rise*n*0.30*k;\n"
    "    } else if (ufx0.y < 1.5) {\n"  /* aurora: flowing curtains */
    "      float s = 0.0;\n"
    "      for (int i=0;i<3;i++){ float fi=float(i);\n"
    "        float y = 0.15*sin(p.x*(1.6+fi*0.7)+t*(0.25+fi*0.11)+fi*2.0) + 0.08*sin(p.x*4.0-t*0.4+fi) - 0.12 + fi*0.12;\n"
    "        float b = exp(-abs(p.y-y)*(9.0-fi*2.0));\n"
    "        c += mix(a1, a2, fi*0.5)*b*(0.30-fi*0.07)*k*(0.7+0.3*fbm(vec2(p.x*3.0+t*0.2, fi))); }\n"
    "    } else if (ufx0.y < 2.5) {\n"  /* waves: thin glowing lines */
    "      for (int i=0;i<6;i++){ float fi=float(i);\n"
    "        float y = 0.06*sin(p.x*3.0+t*0.6+fi*0.9) + 0.04*sin(p.x*7.0-t*0.8+fi*1.7) + 0.05 + fi*0.045;\n"
    "        float l = 0.0016/abs(p.y-y);\n"
    "        c += mix(a1, a2, fi/5.0)*min(l, 1.0)*0.55*k; }\n"
    "    } else if (ufx0.y < 3.5) {\n"  /* grid: synthwave floor */
    "      float hz = 0.12;\n"
    "      if (p.y > hz) { float d = (p.y-hz); vec2 g = vec2(p.x/d, 1.0/d + t*1.2)*0.35;\n"
    "        vec2 f = abs(fract(g)-0.5); float line = smoothstep(0.47, 0.5, max(f.x, f.y));\n"
    "        c += mix(a1, a2, 0.4)*line*smoothstep(0.0, 0.5, d)*0.55*k; }\n"
    "      c += a2*exp(-abs(p.y-hz)*28.0)*0.35*k;\n"
    "      float sun = length(p-vec2(0.0, -0.05)); if (sun < 0.22 && p.y < hz) { float s = step(0.5, fract((p.y+0.3)*24.0 - t*0.3)) + step(p.y, -0.05);\n"
    "        c = mix(c, mix(a2, a1, (p.y+0.27)/0.4), 0.55*k*min(s,1.0)); }\n"
    "    } else if (ufx0.y < 4.5) {\n"  /* nebula: soft clouds */
    "      vec2 q = vec2(fbm(p*1.6+t*0.03), fbm(p*1.6+vec2(5.2,1.3)-t*0.025));\n"
    "      float n = fbm(p*2.2+q*1.8);\n"
    "      c += mix(a1, a2, q.x)*pow(n, 2.2)*0.75*k;\n"
    "      float st = step(0.9965, h21(floor(uv*vec2(420.0*ufx0.w, 420.0)))); c += vec3(st)*0.5*k;\n"
    "    }\n"
    "    c *= 1.0 - 0.45*smoothstep(0.35, 1.0, length(vec2(p.x/ufx0.w, p.y))*1.3);\n"
    "    c += (h21(gl_FragCoord.xy+fract(t)*91.0)-0.5)/255.0*2.0;\n"   /* dither, no banding */
    "    gl_FragColor = vec4(c, 1.0); return; }\n"
    "  if (upost.w > 2.5) {\n"     /* hue track for the color picker */
    "    float h = vt.x*6.0; vec3 c = clamp(vec3(abs(h-3.0)-1.0, 2.0-abs(h-2.0), 2.0-abs(h-4.0)), 0.0, 1.0);\n"
    "    gl_FragColor = vec4(c, vc.a); return; }\n"
    "  if (upost.w > 1.5) {\n"     /* exact rounded box with border (src/base.c box_sdf) */
    "    vec2 hs = ubox.xy*0.5; vec2 q = abs(vt-hs) - hs + ubox.z;\n"
    "    float d = length(max(q,0.0)) + min(max(q.x,q.y),0.0) - ubox.z;\n"
    "    float a = clamp(0.5-d, 0.0, 1.0); float inner = clamp(0.5-(d+ubox.w), 0.0, 1.0);\n"
    "    vec4 c = vc; if (ubox.w > 0.0) c = mix(ubc, vc, inner);\n"
    "    gl_FragColor = vec4(c.rgb, c.a*a); return; }\n"
    "  gl_FragColor = texture2D(utex, vt)*vc; }\n";

static float S = 1;            /* UI scale: logical px -> physical px */
static float LW, LH;           /* window size in logical px */

static GLuint compile(GLenum type, const char *src) {
    GLuint s = glCreateShader(type);
    const char *parts[2] = {"#version 100\nprecision highp float;\n", src};
    glShaderSource(s, 2, parts, 0); glCompileShader(s);
    GLint ok = 0; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) { char log[2048]; glGetShaderInfoLog(s, sizeof log, 0, log); LOG("shader error: %s", log); return 0; }
    return s;
}
static GLuint tex_rgba(int w, int h, const unsigned char *px) {
    GLuint t; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
    cur_tex = t;
    return t;
}
static int gl_init(void) {
#define LOADFN(ret, name, args) name = (ret(*) args)eglGetProcAddress(#name); if (!name) { LOG("missing GL function %s", #name); return 0; }
    GL_FUNCS(LOADFN)
    GLuint vs = compile(GL_VERTEX_SHADER, VS), fs = compile(GL_FRAGMENT_SHADER, FS);
    if (!vs || !fs) return 0;
    prog = glCreateProgram();
    glAttachShader(prog, vs); glAttachShader(prog, fs);
    glBindAttribLocation(prog, 0, "ap"); glBindAttribLocation(prog, 1, "at"); glBindAttribLocation(prog, 2, "ac");
    glLinkProgram(prog);
    GLint ok = 0; glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) { LOG("shader link failed"); return 0; }
    u_scr = glGetUniformLocation(prog, "uscr"); u_tex = glGetUniformLocation(prog, "utex"); u_post = glGetUniformLocation(prog, "upost");
    u_box = glGetUniformLocation(prog, "ubox"); u_bc = glGetUniformLocation(prog, "ubc");
    u_fx0 = glGetUniformLocation(prog, "ufx0"); u_fx1 = glGetUniformLocation(prog, "ufx1"); u_fx2 = glGetUniformLocation(prog, "ufx2");
    u_fx3 = glGetUniformLocation(prog, "ufx3");
    glGenBuffers(1, &vbo);
    static unsigned char rgba[FONT_W * FONT_H * 4];
    for (int i = 0; i < FONT_W * FONT_H; i++) { rgba[i * 4] = rgba[i * 4 + 1] = rgba[i * 4 + 2] = 255; rgba[i * 4 + 3] = font_atlas[i]; }
    tex_atlas = tex_rgba(FONT_W, FONT_H, rgba);
    return 1;
}
static void flush(void) {
    if (!nv) return;
    glBufferData(GL_ARRAY_BUFFER, nv * (GLsizeiptr)sizeof(Vtx), vb, GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, nv);
    nv = 0;
}
static void frame_begin(void) {
    glViewport(0, 0, (GLsizei)SW, (GLsizei)SH);
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDisable(GL_SCISSOR_TEST);
    glEnable(GL_BLEND); glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(prog);
    glUniform2f(u_scr, SW, SH); glUniform1i(u_tex, 0); glUniform4f(u_post, 1, 1, 1, 0);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glEnableVertexAttribArray(0); glEnableVertexAttribArray(1); glEnableVertexAttribArray(2);
    glVertexAttribPointer(0, 2, GL_FLOAT, 0, sizeof(Vtx), (void *)0);
    glVertexAttribPointer(1, 2, GL_FLOAT, 0, sizeof(Vtx), (void *)8);
    glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, 1, sizeof(Vtx), (void *)16);
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, tex_atlas); cur_tex = tex_atlas;
    nv = 0; g_alpha = 1;
}

/* ---- transform: logical px -> physical, with an optional scale k about (cx, cy) and an offset (all logical) */
static void set_xf(float k, float cx, float cy, float ox, float oy) {
    flush();
    xf_s = S * k; xf_cx = cx; xf_cy = cy;
    xf_dx = cx * (S - 1) + ox * S; xf_dy = cy * (S - 1) + oy * S;
}
static void reset_xf(void) { set_xf(1, 0, 0, 0, 0); }

/* ---- clipping (nested). Stored in screen pixels, converted with the transform active at push time, so a clip
 * restored by clip_pop stays where it was even if the transform moved in between (scroll areas do that). */
static float clip_stack[8][4]; static int nclip;
static void apply_clip(void) {
    if (!nclip) { glDisable(GL_SCISSOR_TEST); return; }
    float *c = clip_stack[nclip - 1];
    int x = (int)c[0], y = (int)c[1], w = (int)(c[2] + 0.999f), h = (int)(c[3] + 0.999f);
    glEnable(GL_SCISSOR_TEST); glScissor(x, (int)SH - y - h, w < 0 ? 0 : w, h < 0 ? 0 : h);
}
static void clip_push(float x, float y, float w, float h) {
    flush();
    x = x * xf_s + xf_cx * (1 - xf_s) + xf_dx; y = y * xf_s + xf_cy * (1 - xf_s) + xf_dy; w *= xf_s; h *= xf_s;
    if (nclip) { float *p = clip_stack[nclip - 1]; float x1 = minf(x + w, p[0] + p[2]), y1 = minf(y + h, p[1] + p[3]);
        x = maxf(x, p[0]); y = maxf(y, p[1]); w = x1 - x; h = y1 - y; }
    float *c = clip_stack[nclip++]; c[0] = x; c[1] = y; c[2] = w; c[3] = h;
    apply_clip();
}
static void clip_pop(void) { flush(); if (nclip) nclip--; apply_clip(); }

/* ================================================================ text: Inter baked per weight and pixel size */
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wimplicit-fallthrough"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wmisleading-indentation"
#include "../third_party/stb_truetype.h"
#pragma GCC diagnostic pop

enum { W_MED, W_SEMI, W_BOLD, W_BLACK, NWEIGHT };
#ifdef _WIN32
#define EMBED(sym, file) __asm__(".section .rdata,\"dr\"\n.balign 16\n.global " #sym "\n" #sym ":\n.incbin \"" file "\"\n.text\n"); extern const unsigned char sym[];
#else
#define EMBED(sym, file) __asm__(".section .rodata\n.balign 16\n.global " #sym "\n" #sym ":\n.incbin \"" file "\"\n.global " #sym "_end\n" #sym "_end:\n.previous\n"); \
    extern const unsigned char sym[], sym##_end[];
#endif
EMBED(inter_med, "fonts/Inter-Medium.ttf")
EMBED(inter_semi, "fonts/Inter-SemiBold.ttf")
EMBED(inter_bold, "fonts/Inter-Bold.ttf")
EMBED(inter_black, "fonts/Inter-Black.ttf")
static const unsigned char *font_data[NWEIGHT];
static stbtt_fontinfo font_info[NWEIGHT];

typedef struct { int weight, px; GLuint tex; int tw, th; stbtt_bakedchar cd[224]; float asc; double used; } Baked;
#define MAXBAKED 28
static Baked baked[MAXBAKED]; static int nbaked;
static void fonts_init(void) {
    font_data[W_MED] = inter_med; font_data[W_SEMI] = inter_semi; font_data[W_BOLD] = inter_bold; font_data[W_BLACK] = inter_black;
    for (int i = 0; i < NWEIGHT; i++) stbtt_InitFont(&font_info[i], font_data[i], 0);
}
static Baked *bake(int weight, int px) {
    for (int i = 0; i < nbaked; i++) if (baked[i].weight == weight && baked[i].px == px) { baked[i].used = now_s(); return &baked[i]; }
    Baked *b;
    if (nbaked < MAXBAKED) b = &baked[nbaked++];
    else { b = &baked[0]; for (int i = 1; i < MAXBAKED; i++) if (baked[i].used < b->used) b = &baked[i]; flush(); glDeleteTextures(1, &b->tex); }
    int sz = px <= 18 ? 256 : px <= 36 ? 512 : px <= 76 ? 1024 : 2048;
    unsigned char *mono = calloc((size_t)sz * sz, 1), *rgba = malloc((size_t)sz * sz * 4);
    stbtt_BakeFontBitmap(font_data[weight], 0, (float)px, mono, sz, sz, 32, 224, b->cd);
    for (int i = 0; i < sz * sz; i++) { rgba[i * 4] = rgba[i * 4 + 1] = rgba[i * 4 + 2] = 255; rgba[i * 4 + 3] = mono[i]; }
    flush();
    b->tex = tex_rgba(sz, sz, rgba);
    free(mono); free(rgba);
    int asc, desc, gap; stbtt_GetFontVMetrics(&font_info[weight], &asc, &desc, &gap);
    b->asc = asc * stbtt_ScaleForPixelHeight(&font_info[weight], (float)px);
    b->weight = weight; b->px = px; b->tw = b->th = sz; b->used = now_s();
    return b;
}
static int text_px(float size) { int p = (int)(size * S + 0.5f); return p < 6 ? 6 : p > 160 ? 160 : p; }
static float tw_(const char *s, float size, int weight) {
    Baked *b = bake(weight, text_px(size)); float w = 0, k = size / b->px;
    for (; *s; s++) { int c = (unsigned char)*s; if (c < 32 || c > 255) c = '?'; w += b->cd[c - 32].xadvance; }
    return w * k;
}
/* draws with the top of the line at y; returns the x after the text */
static float tx(float x, float y, const char *s, float size, int weight, col_t c) {
    Baked *b = bake(weight, text_px(size)); float k = size / b->px;
    need_tex(b->tex);
    float px = x, base = y + b->asc * k;
    for (; *s; s++) {
        int ch = (unsigned char)*s; if (ch < 32 || ch > 255) ch = '?';
        stbtt_bakedchar *g = &b->cd[ch - 32];
        if (g->x1 > g->x0) {
            float x0 = px + g->xoff * k, y0 = base + g->yoff * k;
            /* snap to the physical pixel grid so small text stays crisp */
            float sx = (x0 * xf_s) - (float)(long)(x0 * xf_s), sy = (y0 * xf_s) - (float)(long)(y0 * xf_s);
            x0 -= sx / xf_s; y0 -= sy / xf_s;
            quad(x0, y0, x0 + (g->x1 - g->x0) * k, y0 + (g->y1 - g->y0) * k, g->x0 / (float)b->tw, g->y0 / (float)b->th,
                 g->x1 / (float)b->tw, g->y1 / (float)b->th, c);
        }
        px += g->xadvance * k;
    }
    return px;
}
static float tx_c(float cx, float y, const char *s, float size, int weight, col_t c) { return tx(cx - tw_(s, size, weight) / 2, y, s, size, weight, c); }
static float tx_r(float rx, float y, const char *s, float size, int weight, col_t c) { return tx(rx - tw_(s, size, weight), y, s, size, weight, c); }
/* vertically centered in a box of height h */
static float tx_v(float x, float y, float h, const char *s, float size, int weight, col_t c) { return tx(x, y + h / 2 - size * 0.62f, s, size, weight, c); }
/* gradient text, one color per glyph across the string */
static float tx_grad(float x, float y, const char *s, float size, int weight, col_t a, col_t b2) {
    float w = maxf(1, tw_(s, size, weight)), px = x; char one[2] = {0, 0};
    for (; *s; s++) { one[0] = *s; float cw = tw_(one, size, weight); px = tx(px, y, one, size, weight, lerpc(a, b2, (px - x + cw / 2) / w)); }
    return px;
}
/* word wrap; returns the height used */
static float tx_wrap(float x, float y, float w, const char *s, float size, int weight, col_t c, float lh, int maxlines) {
    char line[512]; int lines = 0; float yy = y;
    while (*s && lines < maxlines) {
        if (*s == '\n') { s++; yy += size * lh; lines++; continue; }
        int n = 0, last_sp = -1;
        while (s[n] && s[n] != '\n' && n < 500) {
            line[n] = s[n]; line[n + 1] = 0;
            if (tw_(line, size, weight) > w) break;
            if (s[n] == ' ') last_sp = n;
            n++;
        }
        int cut = n;
        if (s[n] && s[n] != '\n' && last_sp > 0) cut = last_sp;
        if (cut == 0) cut = n ? n : 1;
        memcpy(line, s, (size_t)cut); line[cut] = 0;
        if (lines == maxlines - 1 && s[cut] && s[cut] != '\n') { int m = cut; while (m > 0 && tw_(line, size, weight) + tw_("...", size, weight) > w) line[--m] = 0; strcat(line, "..."); }
        tx(x, yy, line, size, weight, c);
        s += cut; while (*s == ' ') s++;
        yy += size * lh; lines++;
    }
    return yy - y;
}

/* ================================================================ extra shapes and icons */
static void tri(float x0, float y0, float x1, float y1, float x2, float y2, col_t c) {
    SHAPE(); if (nv + 3 > MAXV) flush();
    uint32_t p = pack(c);
    vtx(x0, y0, WU, WV, p); vtx(x1, y1, WU, WV, p); vtx(x2, y2, WU, WV, p);
}
static void line(float x0, float y0, float x1, float y1, float th, col_t c) {
    float dx = x1 - x0, dy = y1 - y0, l = __builtin_sqrtf(dx * dx + dy * dy); if (l <= 0) return;
    float nx = -dy / l * th / 2, ny = dx / l * th / 2;
    tri(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, c); tri(x0 + nx, y0 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, c);
    circle(x0, y0, th / 2, c); circle(x1, y1, th / 2, c);
}
static void arc(float cx, float cy, float r, float th, float a0, float a1, col_t c) {
    int n = (int)(absf(a1 - a0) * 12) + 2;
    for (int i = 0; i < n; i++) {
        float t0 = a0 + (a1 - a0) * i / n, t1 = a0 + (a1 - a0) * (i + 1) / n;
        float ri = r - th / 2, ro = r + th / 2;
        float s0 = fsin(t0), c0 = fcos(t0), s1 = fsin(t1), c1 = fcos(t1);
        tri(cx + c0 * ri, cy + s0 * ri, cx + c0 * ro, cy + s0 * ro, cx + c1 * ro, cy + s1 * ro, c);
        tri(cx + c0 * ri, cy + s0 * ri, cx + c1 * ro, cy + s1 * ro, cx + c1 * ri, cy + s1 * ri, c);
    }
    circle(cx + fcos(a0) * r, cy + fsin(a0) * r, th / 2, c); circle(cx + fcos(a1) * r, cy + fsin(a1) * r, th / 2, c);
}
static void glow(float cx, float cy, float r, col_t c) { shadow(cx - r * 0.2f, cy - r * 0.2f, r * 0.4f, r * 0.4f, r * 0.2f, r * 0.8f, c); }
/* the Ember mark: disc with a glowing core */
static void ember_logo(float cx, float cy, float r, col_t a1, col_t a2, float pulse) {
    glow(cx, cy, r * (2.4f + 0.3f * pulse), alpha(a1, 0.35f + 0.15f * pulse));
    circle(cx, cy, r, a1);
    circle(cx, cy - r * 0.04f, r * 0.62f, lerpc(a1, a2, 0.6f));
    circle(cx, cy + r * 0.12f, r * 0.36f, lerpc(a2, 0xFFFFF4EC, 0.65f));
}
enum { IC_PLAY, IC_HOME, IC_CUBE, IC_FLAME, IC_BRUSH, IC_GEAR, IC_INFO, IC_CHECK, IC_DOWN, IC_REFRESH, IC_FOLDER, IC_TRASH, IC_LINK, IC_CHEVRON, IC_X, IC_STAR };
static void icon(int id, float cx, float cy, float s, col_t c) {
    float h = s / 2, t = maxf(1.4f, s * 0.11f);
    switch (id) {
    case IC_PLAY: tri(cx - h * 0.55f, cy - h * 0.8f, cx + h * 0.85f, cy, cx - h * 0.55f, cy + h * 0.8f, c); break;
    case IC_HOME:
        tri(cx - h, cy - h * 0.05f, cx, cy - h * 0.95f, cx + h, cy - h * 0.05f, c);
        rrect(cx - h * 0.72f, cy - h * 0.15f, h * 1.44f, h * 1.05f, 2, c);
        rrect(cx - h * 0.2f, cy + h * 0.3f, h * 0.4f, h * 0.6f, 1, alpha(0xFF000000, 0.55f)); break;
    case IC_CUBE:
        rrect(cx - h * 0.9f, cy - h * 0.9f, h * 0.8f, h * 0.8f, 2, c); rrect(cx + h * 0.1f, cy - h * 0.9f, h * 0.8f, h * 0.8f, 2, alpha(c, 0.6f));
        rrect(cx - h * 0.9f, cy + h * 0.1f, h * 0.8f, h * 0.8f, 2, alpha(c, 0.6f)); rrect(cx + h * 0.1f, cy + h * 0.1f, h * 0.8f, h * 0.8f, 2, c); break;
    case IC_FLAME:
        circle(cx, cy + h * 0.28f, h * 0.62f, c);
        tri(cx - h * 0.6f, cy + h * 0.2f, cx + h * 0.05f, cy - h * 1.0f, cx + h * 0.6f, cy + h * 0.2f, c);
        circle(cx, cy + h * 0.38f, h * 0.28f, alpha(0xFF000000, 0.45f)); break;
    case IC_BRUSH:
        circle(cx, cy, h * 0.95f, c); circle(cx - h * 0.35f, cy - h * 0.3f, h * 0.17f, alpha(0xFF000000, 0.5f));
        circle(cx + h * 0.25f, cy - h * 0.45f, h * 0.17f, alpha(0xFF000000, 0.5f)); circle(cx + h * 0.5f, cy + h * 0.05f, h * 0.17f, alpha(0xFF000000, 0.5f));
        circle(cx - h * 0.15f, cy + h * 0.45f, h * 0.26f, alpha(0xFF000000, 0.5f)); break;
    case IC_GEAR:
        for (int i = 0; i < 8; i++) { float a = i * 0.785398f; line(cx + fcos(a) * h * 0.55f, cy + fsin(a) * h * 0.55f, cx + fcos(a) * h * 0.88f, cy + fsin(a) * h * 0.88f, t * 1.7f, c); }
        circle(cx, cy, h * 0.62f, c); circle(cx, cy, h * 0.26f, alpha(0xFF000000, 0.6f)); break;
    case IC_INFO:
        ring(cx, cy, h * 0.85f, t, c); rect(cx - t / 2, cy - h * 0.1f, t, h * 0.55f, c); circle(cx, cy - h * 0.38f, t * 0.6f, c); break;
    case IC_CHECK: line(cx - h * 0.6f, cy, cx - h * 0.15f, cy + h * 0.45f, t * 1.3f, c); line(cx - h * 0.15f, cy + h * 0.45f, cx + h * 0.65f, cy - h * 0.45f, t * 1.3f, c); break;
    case IC_DOWN: line(cx, cy - h * 0.8f, cx, cy + h * 0.35f, t * 1.2f, c); line(cx - h * 0.45f, cy - h * 0.05f, cx, cy + h * 0.4f, t * 1.2f, c);
        line(cx + h * 0.45f, cy - h * 0.05f, cx, cy + h * 0.4f, t * 1.2f, c); line(cx - h * 0.75f, cy + h * 0.85f, cx + h * 0.75f, cy + h * 0.85f, t * 1.2f, c); break;
    case IC_REFRESH: arc(cx, cy, h * 0.7f, t * 1.2f, -2.6f, 2.2f, c); tri(cx + h * 0.15f, cy - h * 0.95f, cx + h * 0.75f, cy - h * 0.6f, cx + h * 0.15f, cy - h * 0.25f, c); break;
    case IC_FOLDER: rrect(cx - h * 0.9f, cy - h * 0.65f, h * 0.8f, h * 0.4f, 2, c); rrect(cx - h * 0.9f, cy - h * 0.45f, h * 1.8f, h * 1.2f, 3, c); break;
    case IC_TRASH: rrect(cx - h * 0.6f, cy - h * 0.45f, h * 1.2f, h * 1.35f, 2, c); rect(cx - h * 0.85f, cy - h * 0.72f, h * 1.7f, t * 1.2f, c);
        rect(cx - h * 0.25f, cy - h * 0.95f, h * 0.5f, t * 1.2f, c); break;
    case IC_LINK: line(cx - h * 0.5f, cy + h * 0.5f, cx + h * 0.6f, cy - h * 0.6f, t * 1.2f, c); line(cx + h * 0.6f, cy - h * 0.6f, cx + h * 0.05f, cy - h * 0.6f, t * 1.2f, c);
        line(cx + h * 0.6f, cy - h * 0.6f, cx + h * 0.6f, cy - h * 0.05f, t * 1.2f, c); break;
    case IC_CHEVRON: line(cx - h * 0.45f, cy - h * 0.2f, cx, cy + h * 0.25f, t * 1.2f, c); line(cx + h * 0.45f, cy - h * 0.2f, cx, cy + h * 0.25f, t * 1.2f, c); break;
    case IC_X: line(cx - h * 0.5f, cy - h * 0.5f, cx + h * 0.5f, cy + h * 0.5f, t * 1.2f, c); line(cx + h * 0.5f, cy - h * 0.5f, cx - h * 0.5f, cy + h * 0.5f, t * 1.2f, c); break;
    case IC_STAR: for (int i = 0; i < 5; i++) { float a = -1.5708f + i * 1.2566f, b = a + 0.6283f, b2 = a - 0.6283f;
            tri(cx, cy, cx + fcos(a) * h, cy + fsin(a) * h, cx + fcos(b) * h * 0.42f, cy + fsin(b) * h * 0.42f, c);
            tri(cx, cy, cx + fcos(b2) * h * 0.42f, cy + fsin(b2) * h * 0.42f, cx + fcos(a) * h, cy + fsin(a) * h, c); } break;
    }
}
static void hue_track(float x, float y, float w, float h) {
    SHAPE(); flush(); glUniform4f(u_post, 0, 0, 0, 3);
    quad(x, y, x + w, y + h, 0, 0, 1, 1, 0xFFFFFFFF); flush(); glUniform4f(u_post, 1, 1, 1, 0);
}
static void rgbf(col_t c, float *r, float *g, float *b) { *r = ((c >> 16) & 255) / 255.f; *g = ((c >> 8) & 255) / 255.f; *b = (c & 255) / 255.f; }
static void background_shader(float t, int style, float intensity, col_t base, col_t a1, col_t a2) {
    float r, g, b;
    SHAPE(); flush();
    glUniform4f(u_post, 0, 0, 0, 5);
    glUniform4f(u_fx0, t, (float)style, intensity, LW / maxf(1, LH));
    rgbf(a1, &r, &g, &b); glUniform4f(u_fx1, r, g, b, 1);
    rgbf(a2, &r, &g, &b); glUniform4f(u_fx2, r, g, b, 1);
    rgbf(base, &r, &g, &b); glUniform4f(u_fx3, r, g, b, 1);
    quad(0, 0, LW, LH, 0, 0, 1, 1, 0xFFFFFFFF);
    flush(); glUniform4f(u_post, 1, 1, 1, 0);
}

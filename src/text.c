/* ================================================================ fonts
 * Font 0 is the built-in Inter atlas (always available). Any .ttf/.otf found in the font folders can be
 * loaded at runtime with stb_truetype; it is baked once into its own texture at the same pixel sizes as the
 * built-in sets. If a font fails to load we fall back to Inter and remember the failure. */
static int my_ifloor(double x) { int i = (int)x; return i - (x < i); }
static int my_iceil(double x) { int i = (int)x; return i + (x > i); }
static double my_fmod(double x, double y) { return y ? x - y * (double)(long)(x / y) : 0; }
static double my_pow(double x, double y) { /* only reachable from unused SDF code */ return y == 2 ? x * x : x; }
static double my_acos(double x) { return 1.5707963 - x - x * x * x / 6; }
static unsigned char arena[1 << 20]; static size_t arena_pos;
static void *arena_alloc(size_t n) { n = (n + 15) & ~(size_t)15; if (arena_pos + n > sizeof arena) return 0; void *p = arena + arena_pos; arena_pos += n; return p; }
#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_ifloor(x) my_ifloor(x)
#define STBTT_iceil(x) my_iceil(x)
#define STBTT_sqrt(x) __builtin_sqrt(x)
#define STBTT_pow(x, y) my_pow(x, y)
#define STBTT_fmod(x, y) my_fmod(x, y)
#define STBTT_cos(x) fcos((float)(x))
#define STBTT_acos(x) my_acos(x)
#define STBTT_fabs(x) __builtin_fabs(x)
#define STBTT_malloc(x, u) ((void)(u), arena_alloc(x))
#define STBTT_free(x, u) ((void)(x), (void)(u))
#define STBTT_assert(x) ((void)0)
#define STBTT_strlen(x) s_len(x)
#define STBTT_memcpy __builtin_memcpy
#define STBTT_memset __builtin_memset
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wimplicit-fallthrough"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wmisleading-indentation"
#include "../third_party/stb_truetype.h"
#pragma GCC diagnostic pop

typedef struct { char name[48]; GLuint tex; int tw, th, state; double used; FontSet sets[FONT_SETS]; } Font;
#define MAXFONTS 6
static Font fonts[MAXFONTS];
#define MAXFONTFILES 96
static char font_names[MAXFONTFILES][48], font_paths[MAXFONTFILES][200];
static int nfont_files, fonts_scanned;
static char font_failed[8][48]; static int nfont_failed;
static char fonts_dir[460];

static void scan_dir(const char *dir, int depth) {
    DIR *d = opendir(dir); if (!d) return;
    struct dirent *e;
    while ((e = readdir(d)) && nfont_files < MAXFONTFILES) {
        if (e->d_name[0] == '.') continue;
        char p[400]; snprintf(p, sizeof p, "%s/%s", dir, e->d_name);
        int n = s_len(e->d_name);
        if (e->d_type == 4) { if (depth < 2) scan_dir(p, depth + 1); continue; }
        if (n < 5) continue;
        const char *ext = e->d_name + n - 4;
        if (!(s_eq(ext, ".ttf") || s_eq(ext, ".TTF") || s_eq(ext, ".otf") || s_eq(ext, ".OTF"))) continue;
        if (s_len(p) >= 200) continue;
        char nm[48]; s_cpy(nm, e->d_name, sizeof nm); if (n - 4 < 47) nm[n - 4] = 0;
        int dup = 0; for (int i = 0; i < nfont_files; i++) if (s_eq(font_names[i], nm)) dup = 1;
        if (dup) continue;
        s_cpy(font_names[nfont_files], nm, 48); s_cpy(font_paths[nfont_files], p, 200); nfont_files++;
    }
    closedir(d);
}
static void fonts_scan(void) {
    nfont_files = 0;
    if (fonts_dir[0]) scan_dir(fonts_dir, 0);
#ifdef _WIN32
    char user_fonts[300]; const char *la = getenv("LOCALAPPDATA");
    snprintf(user_fonts, sizeof user_fonts, "%s/Microsoft/Windows/Fonts", la ? la : "C:");
    const char *const dirs[] = {"C:/Windows/Fonts", user_fonts};
#else
#ifdef EMBER_ANDROID
    static const char *const dirs[] = {"/system/fonts"};
#else
    static const char *const dirs[] = {"/run/host/user-fonts", "/run/host/fonts/TTF", "/run/host/fonts/truetype", "/run/host/fonts/inter",
                                       "/run/host/fonts/liberation", "/usr/share/fonts/TTF", "/usr/share/fonts/dejavu", "/usr/share/fonts/liberation-fonts"};
#endif
#endif
    for (unsigned i = 0; i < sizeof dirs / sizeof *dirs; i++) scan_dir(dirs[i], 1);
    /* simple sort by name so the list is stable */
    for (int i = 1; i < nfont_files; i++)
        for (int j = i; j > 0; j--) {
            const char *a = font_names[j], *b = font_names[j - 1]; while (*a && *a == *b) a++, b++;
            if ((unsigned char)*a >= (unsigned char)*b) break;
            char t[200]; s_cpy(t, font_names[j], 48); s_cpy(font_names[j], font_names[j - 1], 48); s_cpy(font_names[j - 1], t, 48);
            s_cpy(t, font_paths[j], 200); s_cpy(font_paths[j], font_paths[j - 1], 200); s_cpy(font_paths[j - 1], t, 200);
        }
    fonts_scanned = 1;
}
static void notify_font_error(const char *name);
static int hud_dirty;   /* state.c: the cached HUD must be rebuilt */
static int bake_font(Font *f, const char *path) {
    static unsigned char file[6 << 20], bmp[512 * 512], rgba[512 * 512 * 4];
    FILE *fp = fopen(path, "r"); if (!fp) return 0;
    size_t n = 0, r;
    while (n < sizeof file && (r = fread(file + n, 1, sizeof file - n, fp)) > 0) n += r;
    fclose(fp);
    if (n == sizeof file || n < 1000) return 0;
    stbtt_fontinfo info;
    if (!stbtt_InitFont(&info, file, stbtt_GetFontOffsetForIndex(file, 0))) return 0;
    arena_pos = 0;
    stbtt_pack_context pc;
    __builtin_memset(bmp, 0, sizeof bmp);
    if (!stbtt_PackBegin(&pc, bmp, 512, 512, 0, 1, 0)) return 0;
    stbtt_PackSetOversampling(&pc, 1, 1);
    static stbtt_packedchar pcs[FONT_SETS][95];
    int asc, desc, gap; stbtt_GetFontVMetrics(&info, &asc, &desc, &gap);
    for (int s = 0; s < FONT_SETS; s++) {
        float px = font_sets[s].px;
        if (!stbtt_PackFontRange(&pc, file, 0, STBTT_POINT_SIZE(px), 32, 95, pcs[s])) { stbtt_PackEnd(&pc); return 0; }
        float sc = stbtt_ScaleForMappingEmToPixels(&info, px);
        FontSet *fs = &f->sets[s];
        fs->px = px; fs->asc = roundf_(asc * sc); fs->desc = roundf_(-desc * sc);
        for (int g = 0; g < 95; g++) {
            stbtt_packedchar *c = &pcs[s][g]; Glyph *o = &fs->g[g];
            o->x = (short)c->x0; o->y = (short)c->y0; o->w = (short)(c->x1 - c->x0); o->h = (short)(c->y1 - c->y0);
            o->ox = (short)roundf_(c->xoff); o->oy = (short)roundf_(fs->asc + c->yoff); o->adv = c->xadvance;
        }
    }
    stbtt_PackEnd(&pc);
    for (int i = 0; i < 512 * 512; i++) { rgba[i * 4] = rgba[i * 4 + 1] = rgba[i * 4 + 2] = 255; rgba[i * 4 + 3] = bmp[i]; }
    flush();
    GLint old_al; glGetIntegerv(GL_UNPACK_ALIGNMENT, &old_al); glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    if (!f->tex) glGenTextures(1, &f->tex);
    glBindTexture(GL_TEXTURE_2D, f->tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 512, 512, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    glPixelStorei(GL_UNPACK_ALIGNMENT, old_al);
    cur_tex = f->tex; hud_dirty = 1;
    f->tw = f->th = 512;
    return 1;
}
static void fonts_init(void) {
    s_cpy(fonts[0].name, "Inter", 48);
    for (int i = 0; i < FONT_SETS; i++) fonts[0].sets[i] = font_sets[i];
    fonts[0].tex = tex_atlas; fonts[0].tw = FONT_W; fonts[0].th = FONT_H; fonts[0].state = 1;
}
static double t_now;
/* name "" or "Inter" = built-in. Loads on first use (once); returns the built-in font on failure. */
static Font *font_get(const char *name) {
    if (!name[0] || s_eq(name, "Inter") || s_eq(name, "Inter (built-in)")) return &fonts[0];
    for (int i = 1; i < MAXFONTS; i++) if (fonts[i].state == 1 && s_eq(fonts[i].name, name)) { fonts[i].used = t_now; return &fonts[i]; }
    for (int i = 0; i < nfont_failed; i++) if (s_eq(font_failed[i], name)) return &fonts[0];
    if (!fonts_scanned) fonts_scan();
    const char *path = 0;
    for (int i = 0; i < nfont_files; i++) if (s_eq(font_names[i], name)) path = font_paths[i];
    int slot = 1;
    for (int i = 1; i < MAXFONTS; i++) { if (fonts[i].state != 1) { slot = i; break; } if (fonts[i].used < fonts[slot].used) slot = i; }
    Font *f = &fonts[slot];
    if (path && bake_font(f, path)) {
        s_cpy(f->name, name, 48); f->state = 1; f->used = t_now;
        LOG("loaded font %s", path);
        return f;
    }
    f->state = 0;
    if (nfont_failed < 8) s_cpy(font_failed[nfont_failed++], name, 48);
    LOG("font %s could not be loaded, using Inter", name);
    notify_font_error(name);
    return &fonts[0];
}

/* ================================================================ text */
typedef struct { Font *f; float size_mul, spacing; int italic, bold, shadow, outline; col_t outline_c; float shadow_a; } TStyle;
static TStyle ts_gui, ts_hud, *tst = &ts_gui;
static int g_shadow = 1;
static float chroma_t;
static col_t grad_at(float t);   /* theme gradient, defined with the theme */

static const FontSet *pick_set(float size, float *scale) {
    const Font *f = tst->f ? tst->f : &fonts[0];
    int i = 0;
    while (i < FONT_SETS - 1 && f->sets[i].px < size - 0.01f) i++;
    *scale = size / f->sets[i].px;
    return &f->sets[i];
}
static float text_w(const char *s, float size) {
    size *= tst->size_mul;
    float sc; const FontSet *f = pick_set(size, &sc); float w = 0; int n = 0;
    for (; *s; s++, n++) { int c = (unsigned char)*s; if (c < 32 || c > 126) c = '?'; w += f->g[c - 32].adv; }
    return w * sc + (n ? (n - 1) * tst->spacing * size / 14 : 0) + (tst->bold ? size / 20 : 0);
}
static float tcy(float y, float h, float size) { return y + h * 0.5f - size * tst->size_mul * 0.62f; }
/* grad: 0 solid, 1 gradient c->c2 across the string, 2 rainbow (c2 = speed), 3 theme gradient */
static float text_raw(float x, float y, const char *s, float size, col_t c, col_t c2, int grad) {
    size *= tst->size_mul;
    Font *font = tst->f ? tst->f : &fonts[0];
    float sc; const FontSet *f = pick_set(size, &sc);
    need_tex(font->tex);
    float fw = (float)font->tw, fh = (float)font->th;
    float sp = tst->spacing * size / 14, bold = tst->bold ? maxf(0.6f, size / 22) : 0;
    float total = 1, x0 = x;
    if (grad) { float m = tst->size_mul; tst->size_mul = 1; total = maxf(1, text_w(s, size)); tst->size_mul = m; }
    x = roundf_(x); y = roundf_(y);
    italic_k = tst->italic ? 0.2f : 0; glyph_base = y + f->asc * sc;
    for (; *s; s++) {
        int ch = (unsigned char)*s; if (ch < 32 || ch > 126) ch = '?';
        const Glyph *g = &f->g[ch - 32];
        if (g->w) {
            float gx = x + g->ox * sc, gy = y + g->oy * sc;
            if (sc > 0.98f && sc < 1.02f) { gx = roundf_(gx); gy = roundf_(gy); }
            col_t cc = c;
            float fr = (x - x0 + g->w * sc * 0.5f) / total;
            if (grad == 1) cc = lerpc(c, c2, fr);
            else if (grad == 2) cc = hsv(chroma_t * (float)c2 / 40.f - fr * 0.35f, 0.65f, 1, ((c >> 24) & 255) / 255.f);
            else if (grad == 3) cc = alpha(grad_at(fr), ((c >> 24) & 255) / 255.f);
            float u0 = g->x / fw, v0 = g->y / fh, u1 = (g->x + g->w) / fw, v1 = (g->y + g->h) / fh, gw = g->w * sc, gh = g->h * sc;
            quad(gx, gy, gx + gw, gy + gh, u0, v0, u1, v1, cc);
            if (bold) quad(gx + bold, gy, gx + gw + bold, gy + gh, u0, v0, u1, v1, cc);
        }
        x += g->adv * sc + sp;
    }
    italic_k = 0;
    return x - sp + bold;
}
static float text_g(float x, float y, const char *s, float size, col_t c, col_t c2, int grad) {
    float a = ((c >> 24) & 255) / 255.f;
    if (tst->outline) {
        float o = maxf(1, size / 16);
        col_t oc = alpha(tst->outline_c, a);
        for (int i = 0; i < 4; i++) text_raw(x + (i == 0 ? -o : i == 1 ? o : 0), y + (i == 2 ? -o : i == 3 ? o : 0), s, size, oc, 0, 0);
    } else if (g_shadow && tst->shadow) {
        float o = maxf(1, size / 14);
        text_raw(x + o, y + o, s, size, alpha(0xFF000000, tst->shadow_a * a), 0, 0);
    }
    return text_raw(x, y, s, size, c, c2, grad);
}
static float text(float x, float y, const char *s, float size, col_t c) { return text_g(x, y, s, size, c, 0, 0); }
/* GUI text: no shadow unless the GUI font style asks for one */
static float text_ns(float x, float y, const char *s, float size, col_t c) {
    if (tst->shadow || tst->outline) return text_g(x, y, s, size, c, 0, 0);
    return text_raw(x, y, s, size, c, 0, 0);
}
static void text_fit(char *out, int cap, const char *s, float size, float maxw) {
    s_cpy(out, s, cap);
    if (text_w(out, size) <= maxw) return;
    int n = s_len(out);
    while (n > 0) { out[--n] = 0; char tmp[256]; snprintf(tmp, sizeof tmp, "%s...", out); if (text_w(tmp, size) <= maxw) { s_cpy(out, tmp, cap); return; } }
}

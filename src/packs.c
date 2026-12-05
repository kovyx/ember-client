/* ================================================================ game resource pack tweaks
 * Ember cannot change how the game renders, but the game itself loads resource packs. These modules write a small
 * global resource pack, "Ember Tweaks", into the game's resource_packs folder when the game starts (before the game
 * loads its packs) and add it to global_resource_packs.json; with both modules off the pack is taken out again.
 * The pack is built from the game's own vanilla files, read from the installed version, so it matches it:
 *   - Clear Water & Lava: the vanilla fog definitions with longer underwater/in-lava view distances and without
 *     the thick fog that fades in as you go under water.
 *   - Hurt Color: the vanilla player render controllers with an is_hurt_color, so players flash in your color. */

#define PACK_UUID "6f1e3c2a-9b4d-4e8f-a1c7-3d5e7b9f0e21"
#define PACK_MOD_UUID "b2d4f6a8-1c3e-4a5b-8d7f-9e0a2c4b6d8f"
static char pk_buf[1 << 20], pk_out[1 << 20];

/* the installed game version's assets: libminecraftpe.so is at <version>/lib/<abi>/, the packs at <version>/assets/assets */
static int game_assets(char *out, int cap) {
    FILE *f = fopen("/proc/self/maps", "r"); if (!f) return 0;
    char line[700]; int ok = 0;
    while (fgets(line, sizeof line, f)) {
        const char *p = s_find(line, "/"), *l = s_find(line, "/lib/");
        if (!p || !l || !s_find(line, "libminecraftpe.so")) continue;
        int n = (int)(l - p); if (n + 40 >= cap) break;
        s_cpy(out, p, n + 1); s_cpy(out + n, "/assets/assets/resource_packs", cap - n); ok = 1; break;
    }
    fclose(f);
    return ok;
}
/* vanilla_1.21.90 -> comparable number; "vanilla" (the base pack) sorts first */
static long pack_ver(const char *name) {
    if (s_eq(name, "vanilla")) return 0;
    if (!s_starts(name, "vanilla_")) return -1;
    long v = 0; int parts = 0; const char *p = name + 8;
    while (parts < 4) {
        if (*p < '0' || *p > '9') return -1;
        long x = 0; while (*p >= '0' && *p <= '9') x = x * 10 + (*p++ - '0');
        v = v * 1000 + x; parts++;
        if (*p == '.') { p++; continue; }
        if (*p) return -1;
        break;
    }
    while (parts++ < 4) v *= 1000;
    return v;
}
static int read_bin(const char *path, char *buf, int cap) {
    FILE *f = fopen(path, "rb"); if (!f) return -1;
    int n = (int)fread(buf, 1, cap - 1, f); fclose(f);
    if (n < 0) n = 0;
    buf[n] = 0; return n;
}
static int write_file(const char *path, const char *data, int n) {
    FILE *f = fopen(path, "wb"); if (!f) return 0;
    int ok = (int)fwrite(data, 1, n, f) == n; fclose(f); return ok;
}
static unsigned rd32(const unsigned char *p) { return p[0] | p[1] << 8 | p[2] << 16 | (unsigned)p[3] << 24; }

/* Visit every file in <pack>/__brarchive/<arch>.brarchive. The format: 16-byte header (u32 count at 8), then count
 * entries of 256 bytes (name length, name, ..., u32 offset and size at 248), then the data. */
typedef void (*arch_fn)(const char *pack, const char *name, const char *data, int len);
static void each_in_archive(const char *root, const char *pack, const char *arch, arch_fn fn) {
    char path[700]; snprintf(path, sizeof path, "%s/%s/__brarchive/%s.brarchive", root, pack, arch);
    int n = read_bin(path, pk_buf, sizeof pk_buf);
    if (n < 16) return;
    const unsigned char *d = (const unsigned char *)pk_buf;
    unsigned cnt = rd32(d + 8), base = 16 + cnt * 256;
    if (cnt > 4000 || base > (unsigned)n) return;
    for (unsigned i = 0; i < cnt; i++) {
        const unsigned char *e = d + 16 + i * 256;
        char name[248]; int nl = e[0] < 246 ? e[0] : 246; s_cpy(name, (const char *)e + 1, nl + 1);
        unsigned off = rd32(e + 248), sz = rd32(e + 252);
        if (base + off + sz > (unsigned)n) continue;
        fn(pack, name, pk_buf + base + off, (int)sz);
    }
}

/* ---------------------------------------------------------------- JSON text helpers (enough for the vanilla files) */
static const char *js_close(const char *p) {        /* p at '{' or '[': return the matching closing bracket */
    int depth = 0, str = 0;
    for (; *p; p++) {
        if (str) { if (*p == '\\' && p[1]) p++; else if (*p == '"') str = 0; continue; }
        if (*p == '"') str = 1;
        else if (*p == '{' || *p == '[') depth++;
        else if (*p == '}' || *p == ']') { if (--depth == 0) return p; }
    }
    return 0;
}
/* inside [from, to): find "key" followed by ':' and return the start of its value */
static const char *js_key(const char *from, const char *to, const char *key) {
    char q[64]; snprintf(q, sizeof q, "\"%s\"", key);
    int ql = s_len(q);
    for (const char *p = from; p + ql < to; p++) {
        if (s_starts(p, q)) {
            const char *v = p + ql; while (v < to && (*v == ' ' || *v == '\n' || *v == '\r' || *v == '\t')) v++;
            if (v < to && *v == ':') { v++; while (v < to && (*v == ' ' || *v == '\n' || *v == '\r' || *v == '\t')) v++; return v; }
        }
    }
    return 0;
}

/* ---------------------------------------------------------------- collected vanilla files (newest version wins) */
#define PK_FOGS 160
static struct { char name[96]; long ver; int len; char *data; } fog[PK_FOGS];
static int nfog;
static char fog_store[3 << 18]; static int fog_used;
static char rc_player[1 << 17]; static int rc_player_len; static long rc_player_ver = -1;
static long cur_pack_ver;
static void take_fog(const char *pack, const char *name, const char *data, int len) {
    (void)pack;
    int i = 0; while (i < nfog && !s_eq(fog[i].name, name)) i++;
    if (i < nfog && fog[i].ver > cur_pack_ver) return;
    if (i == nfog) { if (nfog >= PK_FOGS) return; nfog++; s_cpy(fog[i].name, name, sizeof fog[i].name); fog[i].len = 0; fog[i].data = 0; }
    if (len + 1 <= fog[i].len) { memcpy(fog[i].data, data, len); }
    else { if (fog_used + len + 1 > (int)sizeof fog_store) return; fog[i].data = fog_store + fog_used; fog_used += len + 1; memcpy(fog[i].data, data, len); }
    fog[i].data[len] = 0; fog[i].len = len; fog[i].ver = cur_pack_ver;
}
static void take_rc(const char *pack, const char *name, const char *data, int len) {
    (void)pack;
    if (!s_eq(name, "player.render_controllers.json") || cur_pack_ver < rc_player_ver || len >= (int)sizeof rc_player) return;
    memcpy(rc_player, data, len); rc_player[len] = 0; rc_player_len = len; rc_player_ver = cur_pack_ver;
}
static int collect_vanilla(void) {
    char root[600]; if (!game_assets(root, sizeof root)) { LOG("tweaks: game assets not found"); return 0; }
    DIR *dir = opendir(root); if (!dir) { LOG("tweaks: cannot open %s", root); return 0; }
    struct dirent *e;
    nfog = 0; fog_used = 0; rc_player_len = 0; rc_player_ver = -1;
    while ((e = readdir(dir))) {
        long v = pack_ver(e->d_name); if (v < 0) continue;
        cur_pack_ver = v;
        each_in_archive(root, e->d_name, "fogs", take_fog);
        each_in_archive(root, e->d_name, "render_controllers", take_rc);
    }
    closedir(dir);
    LOG("tweaks: %d vanilla fog files, player render controllers %s", nfog, rc_player_len ? "found" : "missing");
    return 1;
}

/* ---------------------------------------------------------------- builders */
static int out_n;
static void out_put(const char *s, int n) { if (out_n + n < (int)sizeof pk_out) { memcpy(pk_out + out_n, s, n); out_n += n; } }
static void out_str(const char *s) { out_put(s, s_len(s)); }

/* replace the value of distance.<medium> with a plain, far fog in the same color */
static const char *fog_medium(const char *src, const char *dist, const char *dist_end, const char *medium, float start, float end, const char **vs, const char **ve) {
    const char *v = js_key(dist + 1, dist_end, medium);
    if (!v || *v != '{') return 0;
    const char *c = js_close(v); if (!c || c > dist_end) return 0;
    *vs = v; *ve = c + 1;
    static char obj[200]; char color[16] = "#000000";
    const char *col = js_key(v, c, "fog_color");
    if (col && *col == '"') { int k = 0; col++; while (*col && *col != '"' && k < 15) color[k++] = *col++; color[k] = 0; }
    snprintf(obj, sizeof obj, "{\"fog_start\":%.2f,\"fog_end\":%.2f,\"fog_color\":\"%s\",\"render_distance_type\":\"fixed\"}", start, end, color);
    (void)src;
    return obj;
}
static int build_fog(const char *src, float w_end, int water, float l_end, int lava) {
    out_n = 0;
    const char *dist = js_key(src, src + s_len(src), "distance");
    if (!dist || *dist != '{') return 0;
    const char *dist_end = js_close(dist); if (!dist_end) return 0;
    const char *ws = 0, *we = 0, *ls = 0, *le = 0, *wobj = 0, *lobj = 0, *lrs = 0, *lre = 0, *lrobj = 0;
    char wcopy[200] = "", lcopy[200] = "", lrcopy[200] = "";
    if (water && (wobj = fog_medium(src, dist, dist_end, "water", w_end * 0.35f, w_end, &ws, &we))) s_cpy(wcopy, wobj, sizeof wcopy);
    if (lava && (lobj = fog_medium(src, dist, dist_end, "lava", 0, l_end, &ls, &le))) s_cpy(lcopy, lobj, sizeof lcopy);
    if (lava && (lrobj = fog_medium(src, dist, dist_end, "lava_resistance", 0, l_end * 2.5f, &lrs, &lre))) s_cpy(lrcopy, lrobj, sizeof lrcopy);
    if (!wcopy[0] && !lcopy[0] && !lrcopy[0]) return 0;
    /* splice the replacements in, in file order */
    const char *span_s[3] = {wcopy[0] ? ws : 0, lcopy[0] ? ls : 0, lrcopy[0] ? lrs : 0}, *span_e[3] = {we, le, lre};
    const char *rep[3] = {wcopy, lcopy, lrcopy};
    const char *p = src;
    for (;;) {
        int k = -1;
        for (int i = 0; i < 3; i++) if (span_s[i] && span_s[i] >= p && (k < 0 || span_s[i] < span_s[k])) k = i;
        if (k < 0) break;
        out_put(p, (int)(span_s[k] - p)); out_str(rep[k]); p = span_e[k]; span_s[k] = 0;
    }
    out_str(p);
    return out_n;
}
static int build_hurt(col_t c) {
    out_n = 0;
    char hc[200];
    snprintf(hc, sizeof hc, "\"is_hurt_color\":{\"r\":%.3f,\"g\":%.3f,\"b\":%.3f,\"a\":%.3f},",
             ((c >> 16) & 255) / 255.0f, ((c >> 8) & 255) / 255.0f, (c & 255) / 255.0f, ((c >> 24) & 255) / 255.0f);
    const char *p = rc_player; int added = 0;
    static const char *const ctl[] = {"controller.render.player.first_person", "controller.render.player.third_person"};
    const char *at[2]; for (int i = 0; i < 2; i++) { const char *v = js_key(rc_player, rc_player + rc_player_len, ctl[i]); at[i] = v && *v == '{' ? v + 1 : 0; }
    for (int i = 0; i < 2; i++) for (int j = i + 1; j < 2; j++) if (at[j] && (!at[i] || at[j] < at[i])) { const char *t = at[i]; at[i] = at[j]; at[j] = t; }
    for (int i = 0; i < 2; i++) if (at[i]) { out_put(p, (int)(at[i] - p)); out_str(hc); p = at[i]; added++; }
    out_str(p);
    return added ? out_n : 0;
}

/* ---------------------------------------------------------------- the pack itself */
static void rm_dir_files(const char *dirpath) {
    DIR *d = opendir(dirpath); if (!d) return;
    struct dirent *e; char p[800];
    while ((e = readdir(d))) { if (e->d_name[0] == '.') continue; snprintf(p, sizeof p, "%s/%s", dirpath, e->d_name); remove(p); }
    closedir(d);
}
/* add or remove our entry in global_resource_packs.json, keeping everything else */
static void pack_register(const char *games, int on) {
    char path[700]; snprintf(path, sizeof path, "%s/minecraftpe/global_resource_packs.json", games);
    int n = read_bin(path, pk_buf, sizeof pk_buf);
    if (n < 0) { n = 0; pk_buf[0] = 0; }
    const char *have = s_find(pk_buf, PACK_UUID);
    if (on == (have != 0)) return;
    out_n = 0;
    if (on) {
        const char *b = s_find(pk_buf, "[");
        const char *entry = "{\"pack_id\":\"" PACK_UUID "\",\"version\":[1,0,0]}";
        if (!b) { out_str("["); out_str(entry); out_str("]\n"); }
        else {
            const char *q = b + 1; while (*q == ' ' || *q == '\n' || *q == '\r' || *q == '\t') q++;
            out_put(pk_buf, (int)(b + 1 - pk_buf)); out_str(entry); if (*q != ']') out_str(","); out_str(b + 1);
        }
    } else {
        /* the object that contains our id */
        const char *s = have; while (s > pk_buf && *s != '{') s--;
        const char *e = js_close(s); if (!e) return; e++;
        while (*e == ' ' || *e == '\n' || *e == '\r' || *e == '\t') e++;
        if (*e == ',') e++;
        else { const char *t = s - 1; while (t > pk_buf && (*t == ' ' || *t == '\n' || *t == '\r' || *t == '\t')) t--; if (*t == ',') s = t; }
        out_put(pk_buf, (int)(s - pk_buf)); out_str(e);
    }
    char tmp[720]; snprintf(tmp, sizeof tmp, "%s.ember_tmp", path);
    if (write_file(tmp, pk_out, out_n) && rename(tmp, path) == 0) LOG("tweaks: pack %s global resource packs", on ? "added to" : "removed from");
    else remove(tmp);
}
static int pack_start_on[2];
static void packs_init(void) {
    int clear = mods[M_CLEARWATER].on, hurt = mods[M_HURTCOL].on;
    pack_start_on[0] = clear; pack_start_on[1] = hurt;
    char games[600], pack[700], p[800];
    snprintf(games, sizeof games, "%s/games/com.mojang", base_dir);
    snprintf(pack, sizeof pack, "%s/resource_packs/ember_tweaks", games);
    if (!clear && !hurt) {
        pack_register(games, 0);
        snprintf(p, sizeof p, "%s/fogs", pack); rm_dir_files(p);
        snprintf(p, sizeof p, "%s/render_controllers", pack); rm_dir_files(p);
        return;
    }
    if (!collect_vanilla()) return;
    mkdir(pack, 0755);
    snprintf(p, sizeof p, "%s/manifest.json", pack);
    const char *manifest =
        "{\"format_version\":2,\"header\":{\"name\":\"Ember Tweaks\",\"description\":\"Made by Ember Client: clear water/lava and hurt color.\","
        "\"uuid\":\"" PACK_UUID "\",\"version\":[1,0,0],\"min_engine_version\":[1,21,0]},"
        "\"modules\":[{\"type\":\"resources\",\"uuid\":\"" PACK_MOD_UUID "\",\"version\":[1,0,0]}]}\n";
    write_file(p, manifest, s_len(manifest));
    /* fogs */
    snprintf(p, sizeof p, "%s/fogs", pack); mkdir(p, 0755); rm_dir_files(p);
    int nf = 0;
    if (clear) {
        int water = SB(M_CLEARWATER, 0), lava = SB(M_CLEARWATER, 2);
        for (int i = 0; i < nfog; i++) {
            int n = build_fog(fog[i].data, SV(M_CLEARWATER, 1), water, SV(M_CLEARWATER, 3), lava);
            if (!n) continue;
            snprintf(p, sizeof p, "%s/fogs/%s", pack, fog[i].name);
            nf += write_file(p, pk_out, n);
        }
    }
    /* player render controllers */
    snprintf(p, sizeof p, "%s/render_controllers", pack); mkdir(p, 0755); rm_dir_files(p);
    int rc = 0;
    if (hurt && rc_player_len) {
        int n = build_hurt(alpha(SC(M_HURTCOL, 0), SV(M_HURTCOL, 1)));
        snprintf(p, sizeof p, "%s/render_controllers/player.render_controllers.json", pack);
        if (n) rc = write_file(p, pk_out, n);
    }
    pack_register(games, 1);
    LOG("tweaks: wrote %d fog files, hurt color %s", nf, rc ? "on" : "off");
}
static int pack_hint;
static void packs_update(void) {
    int on[2] = {mods[M_CLEARWATER].on, mods[M_HURTCOL].on}, m[2] = {M_CLEARWATER, M_HURTCOL};
    for (int i = 0; i < 2; i++) if (on[i] != pack_start_on[i] && !(pack_hint & (1 << i))) {
        char b[96]; snprintf(b, sizeof b, "%s: restart Minecraft to apply", mods[m[i]].name);
        notify_c(NT_ALERT, b, ACC); pack_hint |= 1 << i;
    }
}

/* ================================================================ config, profiles, themes, layouts, backups
 * Folder layout (inside the launcher's data dir):
 *   ember/index.cfg            profile names, active profile, profile switch keys
 *   ember/profile_N.cfg        one profile: every module, setting, HUD position, theme, font, animation, keybind
 *   ember/global.cfg           things shared by all profiles: favorites, recent settings/colors/themes, backup slot
 *   ember/themes/<name>.json   saved themes        ember/layouts/<name>.json   saved HUD layouts
 *   ember/fonts/               extra .ttf/.otf     ember/backups/slot_N/       automatic backups
 * Profile lines:  <module>.on=1  <module>.x=0.5  <module>.z=3  <module>.lock=0  <module>:<Setting name>=<value>
 * (colors are #AARRGGBB, keys are key codes, text is raw). Files from v1.x used index-based keys and are migrated. */
#define MAXPROF 8
enum { NT_INFO, NT_MODULE, NT_PROFILE, NT_THEME, NT_SAVE, NT_IO, NT_ERROR, NT_ALERT };
static void notify(int kind, const char *msg);
static char base_dir[400], prof_dir[440], theme_dir[460], layout_dir[460], backup_dir[460];
static char prof_names[MAXPROF][24];
static Setting prof_keys[MAXPROF];
static int nprof, active_prof;
static int migrating;
static int legacy_theme = -1;

static void prof_path(int i, char *out, int cap) { snprintf(out, (size_t)cap, "%s/profile_%d.cfg", prof_dir, i); }
static int copy_file(const char *src, const char *dst) {
    FILE *in = fopen(src, "r"); if (!in) return 0;
    FILE *out = fopen(dst, "w"); if (!out) { fclose(in); return 0; }
    char line[512]; while (fgets(line, sizeof line, in)) fputs(line, out);
    fclose(in); fclose(out); return 1;
}
static int file_exists(const char *p) { FILE *f = fopen(p, "r"); if (f) fclose(f); return f != 0; }
/* lists "<name>.<ext>" files in dir, returns names without the extension */
static int list_dir(const char *dir, const char *ext, char names[][40], int max) {
    DIR *d = opendir(dir); if (!d) return 0;
    int n = 0, el = s_len(ext); struct dirent *e;
    while ((e = readdir(d)) && n < max) {
        int l = s_len(e->d_name);
        if (e->d_name[0] == '.' || l <= el || !s_eq(e->d_name + l - el, ext) || l - el >= 40) continue;
        s_cpy(names[n], e->d_name, 40); names[n][l - el] = 0; n++;
    }
    closedir(d);
    for (int i = 1; i < n; i++)
        for (int j = i; j > 0; j--) {
            const char *a = names[j], *b = names[j - 1]; while (*a && *a == *b) a++, b++;
            if ((unsigned char)*a >= (unsigned char)*b) break;
            char t[40]; s_cpy(t, names[j], 40); s_cpy(names[j], names[j - 1], 40); s_cpy(names[j - 1], t, 40);
        }
    return n;
}
static void safe_name(char *out, const char *in, int cap) {
    int n = 0;
    for (; *in && n < cap - 1; in++) { char c = *in; if (c == '/' || c == '\\' || c == ':' || c == '"' || (c == '.' && n == 0)) c = '_'; out[n++] = c; }
    out[n] = 0; if (!n) s_cpy(out, "untitled", cap);
}

/* ---------------------------------------------------------------- profile files */
static void write_setting_val(char *b, int cap, const Setting *s) {
    if (s->type == ST_COLOR) snprintf(b, (size_t)cap, "#%08X", (unsigned)s->c);
    else if (s->type == ST_TEXT || s->type == ST_FONT) snprintf(b, (size_t)cap, "%s", s->str);
    else snprintf(b, (size_t)cap, "%.4f", s->v);
}
static void read_setting_val(Setting *s, const char *val) {
    if (s->type == ST_COLOR) s->c = parse_hex(val);
    else if (s->type == ST_TEXT || s->type == ST_FONT) s_cpy(s->str, val, 48);
    else if (s->type != ST_HEADER) s->v = clampf(parse_f(val), s->mn, s->mx);
}
static void write_cfg(FILE *f) {
    char line[200], v[64];
    fputs("# Ember Client profile v2\n", f);
    for (int m = 0; m < M_COUNT; m++) {
        Module *md = &mods[m];
        snprintf(line, sizeof line, "%s.on=%d\n%s.z=%d\n", md->id, SAVED_ON(m), md->id, md->z); fputs(line, f);
        if (md->hud) { snprintf(line, sizeof line, "%s.x=%.4f\n%s.y=%.4f\n%s.lock=%d\n", md->id, md->x, md->id, md->y, md->id, md->lock); fputs(line, f); }
        for (int i = 0; i < md->ns; i++) {
            Setting *s = &md->s[i];
            if (s->type == ST_HEADER) continue;
            write_setting_val(v, sizeof v, s);
            snprintf(line, sizeof line, "%s:%s=%s\n", md->id, s->name, v); fputs(line, f);
        }
    }
}
static int apply_kv(const char *mod, int named, const char *k, const char *val) {
    if (migrating && s_eq(mod, "client")) {   /* v1.x "Client" module: keep the menu key and theme */
        if (s_eq(k, "s0")) mods[M_GENERAL].s[G_MENUKEY].v = parse_f(val);
        if (s_eq(k, "s1")) { static const int map[] = {0, 2, 4, 5, 3, 10, 11}; int t = (int)parse_f(val); if (t >= 0 && t < 7) legacy_theme = map[t]; }
        return 1;
    }
    for (int m = 0; m < M_COUNT; m++) {
        Module *md = &mods[m];
        if (!s_eq(md->id, mod)) continue;
        float v = parse_f(val);
        if (named) { Setting *s = find_setting(md, k); if (!s) return 0; read_setting_val(s, val); return 1; }
        if (s_eq(k, "on")) { md->on = md->toggleable ? v > 0.5f : 1; return 1; }
        if (s_eq(k, "x")) { md->x = clampf(v, 0, 1); return 1; }
        if (s_eq(k, "y")) { md->y = clampf(v, 0, 1); return 1; }
        if (migrating) return 1;
        if (s_eq(k, "z")) { md->z = (int)v; return 1; }
        if (s_eq(k, "lock")) { md->lock = v > 0.5f; return 1; }
        return 0;
    }
    return 0;
}
/* returns the number of lines applied, -1 if the file does not exist */
static int read_cfg(const char *path) {
    FILE *f = fopen(path, "r"); if (!f) return -1;
    char line[256]; int n_ok = 0, first = 1;
    while (fgets(line, sizeof line, f)) {
        int n = s_len(line); while (n && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
        if (first) { first = 0; if (!s_starts(line, "# Ember Client profile v2")) migrating = 1; }
        if (line[0] == '#') continue;
        char *sep = 0, *eq = 0;
        for (char *p = line; *p; p++) { if ((*p == '.' || *p == ':') && !sep) sep = p; if (*p == '=') { eq = p; break; } }
        if (!sep || !eq || sep > eq) continue;
        int named = *sep == ':';
        *sep = 0; *eq = 0;
        n_ok += apply_kv(line, named, sep + 1, eq + 1);
    }
    fclose(f);
    if (migrating) LOG("migrated old profile %s", path);
    migrating = 0;
    return n_ok;
}
static void index_save(void) {
    char p[480]; snprintf(p, sizeof p, "%s/index.cfg", prof_dir);
    FILE *f = fopen(p, "w"); if (!f) return;
    char line[80]; snprintf(line, sizeof line, "active=%d\ncount=%d\n", active_prof, nprof); fputs(line, f);
    for (int i = 0; i < nprof; i++) { snprintf(line, sizeof line, "name%d=%s\nkey%d=%d\n", i, prof_names[i], i, (int)prof_keys[i].v); fputs(line, f); }
    fclose(f);
}
static int dirty; static double dirty_t, saved_t;
static void cfg_save(void) {
    char p[480]; prof_path(active_prof, p, sizeof p);
    FILE *f = fopen(p, "w"); if (!f) { LOG("cannot write %s", p); notify(NT_ERROR, "Could not save the profile"); return; }
    write_cfg(f); fclose(f);
    index_save();
    dirty = 0; saved_t = now_s();
}
static void sync_anims(void) { for (int m = 0; m < M_COUNT; m++) { mods[m].t_on = mods[m].on; mods[m].t_list = mods[m].on; mods[m].t_vis = mods[m].on; } }
static int restore_from_backup(int i);
static void load_profile(int i) {
    for (int m = 0; m < M_COUNT; m++) module_defaults(&mods[m]);
    char p[480]; prof_path(i, p, sizeof p);
    legacy_theme = -1;
    int r = read_cfg(p);
    if (r == 0) {
        /* the file exists but nothing in it could be read: it is damaged */
        char m[96];
        if (restore_from_backup(i)) { for (int k = 0; k < M_COUNT; k++) module_defaults(&mods[k]); read_cfg(p); snprintf(m, sizeof m, "Profile %s was damaged and restored from a backup", prof_names[i]); }
        else snprintf(m, sizeof m, "Profile %s was damaged, defaults were loaded", prof_names[i]);
        notify(NT_ERROR, m);
    }
    if (legacy_theme >= 0) theme_apply_preset(legacy_theme);
    active_prof = i;
    sync_anims();
}

/* ---------------------------------------------------------------- global (not per profile) */
typedef struct { short m, i; } Ref;
#define NRECENT 12
static Ref recent_set[NRECENT]; static int nrecent_set;
static col_t recent_cols[10], fav_cols[12]; static int nrecent_cols, nfav_cols;
static char recent_themes[6][40]; static int nrecent_themes;
static int backup_slot;
static Ref ref_by_name(const char *s) {
    Ref r = {-1, -1};
    const char *c = s_find(s, ":"); if (!c) return r;
    char id[24]; int n = (int)(c - s); if (n >= 24) return r;
    for (int i = 0; i < n; i++) id[i] = s[i];
    id[n] = 0;
    for (int m = 0; m < M_COUNT; m++) if (s_eq(mods[m].id, id)) { Setting *st = find_setting(&mods[m], c + 1); if (st) { r.m = (short)m; r.i = (short)(st - mods[m].s); } }
    return r;
}
static void global_save(void) {
    char p[480]; snprintf(p, sizeof p, "%s/global.cfg", prof_dir);
    FILE *f = fopen(p, "w"); if (!f) return;
    char line[160];
    fputs("# Ember Client global settings\n", f);
    for (int m = 0; m < M_COUNT; m++) for (int i = 0; i < mods[m].ns; i++) if (mods[m].s[i].fav) { snprintf(line, sizeof line, "fav=%s:%s\n", mods[m].id, mods[m].s[i].name); fputs(line, f); }
    for (int i = 0; i < nrecent_set; i++) { snprintf(line, sizeof line, "recent=%s:%s\n", mods[recent_set[i].m].id, mods[recent_set[i].m].s[recent_set[i].i].name); fputs(line, f); }
    for (int i = 0; i < nrecent_cols; i++) { snprintf(line, sizeof line, "rcol=%08X\n", (unsigned)recent_cols[i]); fputs(line, f); }
    for (int i = 0; i < nfav_cols; i++) { snprintf(line, sizeof line, "fcol=%08X\n", (unsigned)fav_cols[i]); fputs(line, f); }
    for (int i = 0; i < nrecent_themes; i++) { snprintf(line, sizeof line, "rtheme=%s\n", recent_themes[i]); fputs(line, f); }
    snprintf(line, sizeof line, "bslot=%d\n", backup_slot); fputs(line, f);
    fclose(f);
}
static void global_load(void) {
    char p[480]; snprintf(p, sizeof p, "%s/global.cfg", prof_dir);
    FILE *f = fopen(p, "r"); if (!f) return;
    char line[200];
    while (fgets(line, sizeof line, f)) {
        int n = s_len(line); while (n && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
        if (s_starts(line, "fav=")) { Ref r = ref_by_name(line + 4); if (r.m >= 0) mods[r.m].s[r.i].fav = 1; }
        else if (s_starts(line, "recent=") && nrecent_set < NRECENT) { Ref r = ref_by_name(line + 7); if (r.m >= 0) recent_set[nrecent_set++] = r; }
        else if (s_starts(line, "rcol=") && nrecent_cols < 10) recent_cols[nrecent_cols++] = parse_hex(line + 5);
        else if (s_starts(line, "fcol=") && nfav_cols < 12) fav_cols[nfav_cols++] = parse_hex(line + 5);
        else if (s_starts(line, "rtheme=") && nrecent_themes < 6) s_cpy(recent_themes[nrecent_themes++], line + 7, 40);
        else if (s_starts(line, "bslot=")) backup_slot = (int)parse_f(line + 6);
    }
    fclose(f);
}
static void push_recent_setting(int m, int i) {
    int k = 0;
    for (int j = 0; j < nrecent_set; j++) if (recent_set[j].m != m || recent_set[j].i != i) recent_set[k++] = recent_set[j];
    nrecent_set = k;
    if (nrecent_set == NRECENT) nrecent_set--;
    for (int j = nrecent_set; j > 0; j--) recent_set[j] = recent_set[j - 1];
    recent_set[0].m = (short)m; recent_set[0].i = (short)i; nrecent_set++;
}
static void push_recent_color(col_t c) {
    int k = 0;
    for (int j = 0; j < nrecent_cols; j++) if (recent_cols[j] != c) recent_cols[k++] = recent_cols[j];
    nrecent_cols = k < 10 ? k : 9;
    for (int j = nrecent_cols; j > 0; j--) recent_cols[j] = recent_cols[j - 1];
    recent_cols[0] = c; nrecent_cols++;
}
static void push_recent_theme(const char *name) {
    int k = 0;
    for (int j = 0; j < nrecent_themes; j++) if (!s_eq(recent_themes[j], name)) s_cpy(recent_themes[k++], recent_themes[j], 40);
    nrecent_themes = k < 6 ? k : 5;
    for (int j = nrecent_themes; j > 0; j--) s_cpy(recent_themes[j], recent_themes[j - 1], 40);
    s_cpy(recent_themes[0], name, 40); nrecent_themes++;
}

/* ---------------------------------------------------------------- backups */
static void backup_slot_dir(int slot, char *out, int cap) { snprintf(out, (size_t)cap, "%s/slot_%d", backup_dir, slot); }
static void make_backup(void) {
    int keep = SI(M_ADV, V_KEEP);
    backup_slot = backup_slot % keep + 1;
    char d[500], a[520], b[540];
    backup_slot_dir(backup_slot, d, sizeof d);
    mkdir(backup_dir, 0755); mkdir(d, 0755);
    snprintf(a, sizeof a, "%s/index.cfg", prof_dir); snprintf(b, sizeof b, "%s/index.cfg", d); copy_file(a, b);
    for (int i = 0; i < MAXPROF; i++) {
        snprintf(b, sizeof b, "%s/profile_%d.cfg", d, i);
        if (i < nprof) { prof_path(i, a, sizeof a); copy_file(a, b); } else remove(b);
    }
    snprintf(b, sizeof b, "%s/stamp.txt", d);
    FILE *f = fopen(b, "w");
    if (f) { time_t t = time(0); struct tm tm; localtime_r(&t, &tm); char s[64]; snprintf(s, sizeof s, "%04d-%02d-%02d %02d:%02d\n%d\n", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, nprof); fputs(s, f); fclose(f); }
    global_save();
}
/* "YYYY-MM-DD hh:mm" of a backup slot, or "" if empty */
static void backup_info(int slot, char *out, int cap, int *count) {
    char d[500], p[520]; backup_slot_dir(slot, d, sizeof d); snprintf(p, sizeof p, "%s/stamp.txt", d);
    FILE *f = fopen(p, "r"); out[0] = 0; *count = 0; if (!f) return;
    char line[64];
    if (fgets(line, sizeof line, f)) { int n = s_len(line); while (n && line[n - 1] == '\n') line[--n] = 0; s_cpy(out, line, cap); }
    if (fgets(line, sizeof line, f)) *count = (int)parse_f(line);
    fclose(f);
}
/* restore one damaged profile from the newest backup that has it */
static int restore_from_backup(int i) {
    for (int k = 0; k < 10; k++) {
        int slot = (backup_slot - 1 - k + 20) % 10 + 1;
        char d[500], a[520], b[480]; backup_slot_dir(slot, d, sizeof d); snprintf(a, sizeof a, "%s/profile_%d.cfg", d, i);
        FILE *f = fopen(a, "r"); if (!f) continue;
        char line[64]; int ok = fgets(line, sizeof line, f) && s_starts(line, "# Ember"); fclose(f);
        if (!ok) continue;
        prof_path(i, b, sizeof b);
        if (copy_file(a, b)) return 1;
    }
    return 0;
}
static void index_load(void);
static int restore_backup(int slot) {
    char d[500], a[520], b[480];
    backup_slot_dir(slot, d, sizeof d);
    snprintf(a, sizeof a, "%s/index.cfg", d);
    if (!file_exists(a)) return 0;
    snprintf(b, sizeof b, "%s/index.cfg", prof_dir); copy_file(a, b);
    for (int i = 0; i < MAXPROF; i++) { snprintf(a, sizeof a, "%s/profile_%d.cfg", d, i); prof_path(i, b, sizeof b); if (!copy_file(a, b)) remove(b); }
    index_load();
    load_profile(active_prof);
    return 1;
}

/* ---------------------------------------------------------------- profiles */
static void index_load(void) {
    char p[480]; snprintf(p, sizeof p, "%s/index.cfg", prof_dir);
    nprof = 0; active_prof = 0;
    for (int i = 0; i < MAXPROF; i++) { Setting k = S_KEY("Profile key", 0, "Switches to this profile while playing"); prof_keys[i] = k; }
    FILE *f = fopen(p, "r"); if (!f) return;
    char line[128];
    while (fgets(line, sizeof line, f)) {
        int n = s_len(line); while (n && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
        const char *e = s_find(line, "="); if (!e) continue;
        if (s_starts(line, "active=")) active_prof = (int)parse_f(e + 1);
        else if (s_starts(line, "count=")) nprof = (int)parse_f(e + 1);
        else if (s_starts(line, "name")) { int i = (int)parse_f(line + 4); if (i >= 0 && i < MAXPROF) s_cpy(prof_names[i], e + 1, 24); }
        else if (s_starts(line, "key")) { int i = (int)parse_f(line + 3); if (i >= 0 && i < MAXPROF) prof_keys[i].v = parse_f(e + 1); }
    }
    fclose(f);
    if (nprof < 0 || nprof > MAXPROF) nprof = 0;
    if (active_prof < 0 || active_prof >= nprof) active_prof = 0;
}
static void cfg_init(void) {
#ifdef _WIN32
    s_cpy(base_dir, plat_data_dir(), sizeof base_dir);
    s_cpy(prof_dir, base_dir, sizeof prof_dir);          /* %APPDATA%/Ember */
#elif defined(EMBER_ANDROID)
    s_cpy(base_dir, and_dir, sizeof base_dir);           /* <package folder>/data */
    snprintf(prof_dir, sizeof prof_dir, "%s/ember", base_dir);
#else
    const char *d = getenv("XDG_DATA_HOME");
    if (d && *d) snprintf(base_dir, sizeof base_dir, "%s/mcpelauncher", d);
    else {
        /* AppImage / native launcher: ~/.local/share/mcpelauncher (fall back to a private folder if it is missing) */
        const char *h = getenv("HOME"); if (!h) h = ".";
        snprintf(base_dir, sizeof base_dir, "%s/.local/share/mcpelauncher", h);
        DIR *dd = opendir(base_dir);
        if (dd) closedir(dd);
        else { snprintf(base_dir, sizeof base_dir, "%s/.ember_client", h); mkdir(base_dir, 0755); }
    }
    snprintf(prof_dir, sizeof prof_dir, "%s/ember", base_dir);
#endif
    snprintf(theme_dir, sizeof theme_dir, "%s/themes", prof_dir);
    snprintf(layout_dir, sizeof layout_dir, "%s/layouts", prof_dir);
    snprintf(backup_dir, sizeof backup_dir, "%s/backups", prof_dir);
    snprintf(fonts_dir, sizeof fonts_dir, "%s/fonts", prof_dir);
    mkdir(prof_dir, 0755); mkdir(theme_dir, 0755); mkdir(layout_dir, 0755); mkdir(fonts_dir, 0755);
    global_load();
    index_load();
    if (nprof <= 0) {
        /* very first run: Default (keeps a v1.0 setup if there is one), PvP and Survival */
        nprof = 3;
        s_cpy(prof_names[0], "Default", 24); s_cpy(prof_names[1], "PvP", 24); s_cpy(prof_names[2], "Survival", 24);
        char old[480]; snprintf(old, sizeof old, "%s/ember_client.cfg", base_dir);
        migrating = 1; read_cfg(old); migrating = 0;
        active_prof = 0; cfg_save();
        for (int m = 0; m < M_COUNT; m++) module_defaults(&mods[m]);
        mods[M_CROSS].on = 1; mods[M_KEYS].on = 1; mods[M_CPS].on = 1;
        active_prof = 1; cfg_save();
        for (int m = 0; m < M_COUNT; m++) module_defaults(&mods[m]);
        mods[M_KEYS].on = 0; mods[M_CPS].on = 0; mods[M_CLOCK].on = 1; mods[M_SESSION].on = 1; mods[M_BATTERY].on = 1;
        active_prof = 2; cfg_save();
        active_prof = 0; index_save();
    }
    load_profile(active_prof);
    if (SB(M_ADV, V_BACKUP)) make_backup();
}
static int new_profile(const char *name) {
    if (nprof >= MAXPROF) { notify(NT_ERROR, "You can have up to 8 profiles"); return -1; }
    cfg_save();
    s_cpy(prof_names[nprof], name[0] ? name : "New profile", 24);
    prof_keys[nprof].v = 0;
    active_prof = nprof++;
    cfg_save();
    return active_prof;
}
static int duplicate_profile(int i) {
    if (nprof >= MAXPROF) { notify(NT_ERROR, "You can have up to 8 profiles"); return -1; }
    cfg_save();
    char a[480], b[480]; prof_path(i, a, sizeof a); prof_path(nprof, b, sizeof b);
    if (!copy_file(a, b)) return -1;
    char nm[24]; snprintf(nm, sizeof nm, "%.17s copy", prof_names[i]);
    s_cpy(prof_names[nprof], nm, 24); prof_keys[nprof].v = 0; nprof++;
    index_save();
    return nprof - 1;
}
static void delete_profile(int i) {
    if (nprof <= 1) { notify(NT_ERROR, "You need at least one profile"); return; }
    if (i == active_prof) cfg_save();
    char a[480], b[480];
    for (int j = i; j < nprof - 1; j++) {
        prof_path(j + 1, a, sizeof a); prof_path(j, b, sizeof b); copy_file(a, b);
        s_cpy(prof_names[j], prof_names[j + 1], 24); prof_keys[j].v = prof_keys[j + 1].v;
    }
    nprof--; prof_path(nprof, a, sizeof a); remove(a); prof_keys[nprof].v = 0;
    if (active_prof == i) load_profile(0);
    else if (active_prof > i) active_prof--;
    index_save();
}
static void switch_profile(int i) {
    if (i < 0 || i >= nprof || i == active_prof) return;
    cfg_save(); load_profile(i); index_save();
    char m[64]; snprintf(m, sizeof m, "Loaded profile %s", prof_names[i]); notify(NT_PROFILE, m);
}

/* ---------------------------------------------------------------- JSON */
static void json_str(FILE *f, const char *s) {
    char b[120]; int n = 0; b[n++] = '"';
    for (; *s && n < 112; s++) { if (*s == '"' || *s == '\\') b[n++] = '\\'; b[n++] = *s; }
    b[n++] = '"'; b[n] = 0; fputs(b, f);
}
static void json_setting(FILE *f, const Setting *s) {
    char b[64];
    if (s->type == ST_COLOR) { snprintf(b, sizeof b, "\"#%08X\"", (unsigned)s->c); fputs(b, f); }
    else if (s->type == ST_TEXT || s->type == ST_FONT) json_str(f, s->str);
    else if (s->type == ST_BOOL) fputs(s->v > 0.5f ? "true" : "false", f);
    else { snprintf(b, sizeof b, "%g", (double)s->v); fputs(b, f); }
}
static int is_layout_setting(const Module *md, int i) {
    return md->style >= 0 && (i == md->style + SS_SCALE || i == md->style + SS_ANCHX || i == md->style + SS_ANCHY);
}
/* layout_only: just HUD placement (enabled, x, y, z, lock, scale, anchors) */
static int export_json(const char *path, const char *name, int layout_only) {
    FILE *f = fopen(path, "w"); if (!f) return 0;
    char b[160];
    fputs(layout_only ? "{\n  \"ember_layout\": \"" EMBER_VERSION "\",\n  \"name\": " : "{\n  \"client\": \"Ember\",\n  \"version\": \"" EMBER_VERSION "\",\n  \"profile\": ", f);
    json_str(f, name);
    fputs(",\n  \"modules\": {\n", f);
    int firstm = 1;
    for (int m = 0; m < M_COUNT; m++) {
        Module *md = &mods[m];
        if (layout_only && !md->hud) continue;
        if (!firstm) fputs(",\n", f);
        firstm = 0;
        fputs("    ", f); json_str(f, md->id); snprintf(b, sizeof b, ": {\n      \"enabled\": %s,\n      \"z\": %d,\n", SAVED_ON(m) ? "true" : "false", md->z); fputs(b, f);
        if (md->hud) { snprintf(b, sizeof b, "      \"x\": %.4f,\n      \"y\": %.4f,\n      \"lock\": %s,\n", md->x, md->y, md->lock ? "true" : "false"); fputs(b, f); }
        fputs("      \"settings\": {", f);
        int first = 1;
        for (int i = 0; i < md->ns; i++) {
            Setting *s = &md->s[i];
            if (s->type == ST_HEADER || (layout_only && !is_layout_setting(md, i))) continue;
            fputs(first ? "\n        " : ",\n        ", f); first = 0;
            json_str(f, s->name); fputs(": ", f); json_setting(f, s);
        }
        fputs("\n      }\n    }", f);
    }
    fputs("\n  }\n}\n", f);
    fclose(f); return 1;
}
static int export_theme(const char *path, const char *name) {
    FILE *f = fopen(path, "w"); if (!f) return 0;
    fputs("{\n  \"ember_theme\": \"" EMBER_VERSION "\",\n  \"name\": ", f); json_str(f, name);
    fputs(",\n  \"settings\": {", f);
    Module *t = &mods[M_THEME]; int first = 1;
    for (int i = 0; i < t->ns; i++) {
        Setting *s = &t->s[i];
        if (s->type == ST_HEADER || i == th_name) continue;
        fputs(first ? "\n    " : ",\n    ", f); first = 0;
        json_str(f, s->name); fputs(": ", f); json_setting(f, s);
    }
    fputs("\n  }\n}\n", f);
    fclose(f); return 1;
}
/* tolerant JSON reader. Modes: profile (everything), layout (placement only), theme (settings -> Colors page) */
enum { JM_PROFILE, JM_LAYOUT, JM_THEME };
static const char *jp; static char imported_name[40]; static int jmode, japplied;
static void j_ws(void) { while (*jp == ' ' || *jp == '\n' || *jp == '\r' || *jp == '\t' || *jp == ',' || *jp == ':') jp++; }
static void j_string(char *out, int cap) {
    int n = 0; jp++;
    while (*jp && *jp != '"') { if (*jp == '\\' && jp[1]) jp++; if (n < cap - 1) out[n++] = *jp; jp++; }
    if (*jp == '"') jp++;
    out[n] = 0;
}
static void j_value(char path[4][48], int depth);
static void j_object(char path[4][48], int depth) {
    jp++;
    for (;;) {
        j_ws();
        if (!*jp) return;
        if (*jp == '}') { jp++; return; }
        if (*jp != '"') { jp++; continue; }
        char key[48]; j_string(key, sizeof key);
        j_ws();
        if (depth < 4) s_cpy(path[depth], key, 48);
        j_value(path, depth + 1);
    }
}
static void j_value(char path[4][48], int depth) {
    j_ws();
    char val[64]; val[0] = 0;
    if (*jp == '{') { j_object(path, depth); return; }
    if (*jp == '[') { int d = 0; do { if (*jp == '[') d++; if (*jp == ']') d--; jp++; } while (*jp && d); return; }
    if (*jp == '"') j_string(val, sizeof val);
    else { int n = 0; while (*jp && *jp != ',' && *jp != '}' && *jp != '\n' && n < 63) val[n++] = *jp++; val[n] = 0; }
    if (s_eq(val, "true")) s_cpy(val, "1", 64);
    if (s_eq(val, "false")) s_cpy(val, "0", 64);
    if (depth == 1 && (s_eq(path[0], "profile") || s_eq(path[0], "name"))) s_cpy(imported_name, val, 40);
    if (jmode == JM_THEME) {
        if (depth == 2 && s_eq(path[0], "settings")) {
            Setting *s = find_setting(&mods[M_THEME], path[1]);
            if (s && s != &mods[M_THEME].s[th_name]) { read_setting_val(s, val); japplied++; }
        }
        return;
    }
    if (depth < 3 || !s_eq(path[0], "modules")) return;
    for (int m = 0; m < M_COUNT; m++) {
        Module *md = &mods[m];
        if (!s_eq(md->id, path[1])) continue;
        if (depth == 3) {
            japplied++;
            if (s_eq(path[2], "enabled")) md->on = md->toggleable ? parse_f(val) > 0.5f : 1;
            else if (s_eq(path[2], "x")) md->x = clampf(parse_f(val), 0, 1);
            else if (s_eq(path[2], "y")) md->y = clampf(parse_f(val), 0, 1);
            else if (s_eq(path[2], "z")) md->z = (int)parse_f(val);
            else if (s_eq(path[2], "lock")) md->lock = parse_f(val) > 0.5f;
        } else if (depth == 4 && s_eq(path[2], "settings")) {
            Setting *s = find_setting(md, path[3]);
            if (!s || (jmode == JM_LAYOUT && !is_layout_setting(md, (int)(s - md->s)))) return;
            read_setting_val(s, val); japplied++;
        }
    }
}
static int json_load(const char *path, int mode) {
    static char buf[131072];
    FILE *f = fopen(path, "r"); if (!f) return -1;
    int n = 0; buf[0] = 0;
    while (n < (int)sizeof buf - 1 && fgets(buf + n, (int)sizeof buf - n, f)) n += s_len(buf + n);
    fclose(f);
    imported_name[0] = 0; jmode = mode; japplied = 0;
    if (!s_find(buf, mode == JM_THEME ? "\"settings\"" : "\"modules\"")) return 0;
    char p[4][48] = {{0}};
    jp = buf; j_ws();
    if (*jp == '{') j_object(p, 0);
    return japplied;
}
static int import_profile_json(const char *path) {
    FILE *f = fopen(path, "r"); if (!f) return 0;
    fclose(f);
    if (new_profile("Imported") < 0) return 0;
    for (int m = 0; m < M_COUNT; m++) module_defaults(&mods[m]);
    if (json_load(path, JM_PROFILE) <= 0) { delete_profile(active_prof); return 0; }
    if (imported_name[0]) s_cpy(prof_names[active_prof], imported_name, 24);
    sync_anims();
    cfg_save();
    return 1;
}
static void home_path(const char *file, char *out, int cap) {
    if (file[0] == '/' || (file[0] && file[1] == ':')) { s_cpy(out, file, cap); return; }
#ifdef _WIN32
    const char *h = plat_home_dir();
#elif defined(EMBER_ANDROID)
    const char *h = base_dir;
#else
    const char *h = getenv("HOME");
#endif
    snprintf(out, (size_t)cap, "%s/%s", h ? h : ".", file);
}

/* ---------------------------------------------------------------- themes & layouts on disk */
static void named_path(const char *dir, const char *name, char *out, int cap) {
    char sn[40]; safe_name(sn, name, sizeof sn); snprintf(out, (size_t)cap, "%s/%s.json", dir, sn);
}
static int save_theme(const char *name) { char p[520]; named_path(theme_dir, name, p, sizeof p); s_cpy(mods[M_THEME].s[th_name].str, name, 48); return export_theme(p, name); }
static int load_theme_file(const char *path) {
    int r = json_load(path, JM_THEME);
    if (r > 0) s_cpy(mods[M_THEME].s[th_name].str, imported_name[0] ? imported_name : "Custom", 48);
    return r > 0;
}
static int save_layout(const char *name) { char p[520]; named_path(layout_dir, name, p, sizeof p); return export_json(p, name, 1); }
static int load_layout_file(const char *path) { return json_load(path, JM_LAYOUT) > 0; }
/* export everything: every profile as JSON plus all saved themes and layouts, into ~/ember_export */
static int export_all(char *where, int cap) {
    char dir[480], p[560]; home_path("ember_export", dir, sizeof dir); mkdir(dir, 0755);
    s_cpy(where, dir, cap);
    cfg_save();
    int cur = active_prof, n = 0;
    for (int i = 0; i < nprof; i++) {
        load_profile(i);
        char sn[40]; safe_name(sn, prof_names[i], sizeof sn);
        snprintf(p, sizeof p, "%s/profile_%s.json", dir, sn);
        n += export_json(p, prof_names[i], 0);
    }
    load_profile(cur);
    char names[32][40]; int k = list_dir(theme_dir, ".json", names, 32);
    for (int i = 0; i < k; i++) { char a[520]; snprintf(a, sizeof a, "%s/%s.json", theme_dir, names[i]); snprintf(p, sizeof p, "%s/theme_%s.json", dir, names[i]); copy_file(a, p); }
    k = list_dir(layout_dir, ".json", names, 32);
    for (int i = 0; i < k; i++) { char a[520]; snprintf(a, sizeof a, "%s/%s.json", layout_dir, names[i]); snprintf(p, sizeof p, "%s/layout_%s.json", dir, names[i]); copy_file(a, p); }
    return n;
}
static int import_all(void) {
    char dir[480], p[560]; home_path("ember_export", dir, sizeof dir);
    char names[48][40]; int k = list_dir(dir, ".json", names, 48), n = 0;
    for (int i = 0; i < k; i++) {
        snprintf(p, sizeof p, "%s/%s.json", dir, names[i]);
        if (s_starts(names[i], "profile_")) n += import_profile_json(p);
        else if (s_starts(names[i], "theme_")) { char d[520]; named_path(theme_dir, names[i] + 6, d, sizeof d); n += copy_file(p, d); }
        else if (s_starts(names[i], "layout_")) { char d[520]; named_path(layout_dir, names[i] + 7, d, sizeof d); n += copy_file(p, d); }
    }
    return n;
}

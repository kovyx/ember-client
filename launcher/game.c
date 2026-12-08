/* ================================================================ Ember Launcher: the game side
 * Finds the Minecraft Bedrock Launcher install (Flatpak or native) and the versions you already downloaded with it,
 * starts the game the same way the official launcher does (so ownership and login stay exactly as they are),
 * and talks to GitHub for news and Ember updates. Nothing here downloads Minecraft itself. */

#define REPO "kovyx/ember-client"
typedef struct { char name[64], path[600]; long long bytes; } Version;
static Version versions[32]; static int nversions;
enum { INST_NONE, INST_FLATPAK, INST_NATIVE };
static int inst_kind; static char data_dir[512], home[256];
static char mod_args[8][600]; static int nmod_args;
static char eprof[16][48]; static int neprof, eprof_active;
static int ember_installed;
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;

#ifndef _WIN32
static int exists(const char *p) { struct stat st; return stat(p, &st) == 0; }
static int is_dir(const char *p) { struct stat st; return stat(p, &st) == 0 && S_ISDIR(st.st_mode); }
static int which(const char *exe) {
    const char *path = getenv("PATH"); if (!path) path = "/usr/bin:/bin";
    char dir[512];
    while (*path) {
        int n = 0; while (path[n] && path[n] != ':' && n < 400) n++;
        snprintf(dir, sizeof dir, "%.*s/%s", n, path, exe);
        if (access(dir, X_OK) == 0) return 1;
        path += n; if (*path == ':') path++;
    }
    return 0;
}
static void mkdirs(const char *p) {
    char b[600]; snprintf(b, sizeof b, "%s", p);
    for (char *c = b + 1; *c; c++) if (*c == '/') { *c = 0; mkdir(b, 0755); *c = '/'; }
    mkdir(b, 0755);
}
#endif
static int ver_cmp(const char *a, const char *b) {   /* numeric compare of dotted versions */
    while (*a || *b) {
        long x = strtol(a, (char **)&a, 10), y = strtol(b, (char **)&b, 10);
        if (x != y) return x < y ? -1 : 1;
        if (*a == '.') a++;
        if (*b == '.') b++;
        if (!*a && !*b) break;
        if ((*a && (*a < '0' || *a > '9')) || (*b && (*b < '0' || *b > '9'))) return strcmp(a, b);
    }
    return 0;
}
static int cmp_versions(const void *a, const void *b) { return -ver_cmp(((const Version *)a)->name, ((const Version *)b)->name); }

static void read_ember_profiles(void) {
    char p[700], buf[4096]; snprintf(p, sizeof p, "%s/ember/index.cfg", data_dir);
    neprof = 0; eprof_active = 0;
    FILE *f = fopen(p, "r"); if (!f) return;
    while (fgets(buf, sizeof buf, f)) {
        buf[strcspn(buf, "\r\n")] = 0;
        int n;
        if (sscanf(buf, "name%d=", &n) == 1 && n >= 0 && n < 16) { char *v = strchr(buf, '=') + 1; snprintf(eprof[n], 48, "%s", v); if (n + 1 > neprof) neprof = n + 1; }
        else if (!strncmp(buf, "active=", 7)) eprof_active = atoi(buf + 7);
    }
    fclose(f);
}
/* a color from an Ember profile's theme, e.g. "Primary accent" */
static int ember_theme_color(int prof, const char *key, col_t *out) {
    char p[700], buf[512], want[96]; snprintf(p, sizeof p, "%s/ember/profile_%d.cfg", data_dir, prof);
    snprintf(want, sizeof want, "theme:%s=", key);
    FILE *f = fopen(p, "r"); if (!f) return 0;
    int ok = 0;
    while (fgets(buf, sizeof buf, f)) if (!strncmp(buf, want, strlen(want))) { *out = parse_hex(buf + strlen(want)); ok = 1; break; }
    fclose(f); return ok;
}
static int json_str(const char *js, const char *key, char *out, int cap) {
    char k[64]; snprintf(k, sizeof k, "\"%s\"", key);
    const char *p = strstr(js, k); if (!p) return 0;
    p += strlen(k); while (*p == ' ' || *p == ':') p++;
    if (*p != '"') return 0;
    p++; int o = 0;
    while (*p && *p != '"' && o < cap - 1) {
        if (*p == '\\' && p[1]) { p++;
            char c = *p == 'n' ? '\n' : *p == 't' ? ' ' : *p == 'r' ? 0 : *p == 'u' ? '?' : *p;
            if (*p == 'u') p += 4;
            if (c) out[o++] = c; p++; continue; }
        out[o++] = *p++;
    }
    out[o] = 0; return 1;
}
#ifdef _WIN32
#include "account.c"
#include "game_win.c"
#else
static void detect_game(void) {
    const char *h = getenv("HOME"); snprintf(home, sizeof home, "%s", h ? h : "/tmp");
    char fp[512], np[512]; const char *xdg = getenv("XDG_DATA_HOME");
    snprintf(fp, sizeof fp, "%s/.var/app/io.mrarm.mcpelauncher/data/mcpelauncher", home);
    if (xdg && *xdg) snprintf(np, sizeof np, "%s/mcpelauncher", xdg); else snprintf(np, sizeof np, "%s/.local/share/mcpelauncher", home);
    inst_kind = INST_NONE; data_dir[0] = 0;
    if (is_dir(fp) && which("flatpak")) { inst_kind = INST_FLATPAK; snprintf(data_dir, sizeof data_dir, "%s", fp); }
    else if (is_dir(np) && which("mcpelauncher-client")) { inst_kind = INST_NATIVE; snprintf(data_dir, sizeof data_dir, "%s", np); }
    else if (is_dir(fp)) { inst_kind = INST_FLATPAK; snprintf(data_dir, sizeof data_dir, "%s", fp); }
    nversions = 0; nmod_args = 0; neprof = 0; ember_installed = 0;
    if (!data_dir[0]) return;
    char p[700]; snprintf(p, sizeof p, "%s/versions", data_dir);
    DIR *d = opendir(p);
    if (d) { struct dirent *e;
        while ((e = readdir(d)) && nversions < 32) {
            if (e->d_name[0] == '.') continue;
            Version *v = &versions[nversions]; snprintf(v->path, sizeof v->path, "%s/%s", p, e->d_name);
            char lib[700]; snprintf(lib, sizeof lib, "%s/lib", v->path);
            if (!is_dir(lib)) continue;
            snprintf(v->name, sizeof v->name, "%s", e->d_name); v->bytes = -1; nversions++;
        }
        closedir(d); }
    qsort(versions, (size_t)nversions, sizeof(Version), cmp_versions);
    /* the official launcher's Default profile lists helper mods (e.g. mcpelauncher-updates) to pass with -m */
    snprintf(p, sizeof p, "%s/profiles/profiles.ini", data_dir);
    FILE *f = fopen(p, "r");
    if (f) { char buf[1024]; int in_def = 0;
        while (fgets(buf, sizeof buf, f)) {
            buf[strcspn(buf, "\r\n")] = 0;
            if (buf[0] == '[') { in_def = !strcmp(buf, "[Default]"); continue; }
            char *q = strstr(buf, "\\path=");
            if (in_def && !strncmp(buf, "mods\\", 5) && q && nmod_args < 8 && is_dir(q + 6)) snprintf(mod_args[nmod_args++], 600, "%s", q + 6);
        }
        fclose(f); }
    snprintf(p, sizeof p, "%s/mods/libember_client.so", data_dir); ember_installed = exists(p);
    read_ember_profiles();
}
static long long dir_size(const char *p, int depth) {
    long long s = 0; DIR *d = opendir(p); if (!d || depth > 12) { if (d) closedir(d); return 0; }
    struct dirent *e; char c[1200];
    while ((e = readdir(d))) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        snprintf(c, sizeof c, "%s/%s", p, e->d_name);
        struct stat st; if (lstat(c, &st)) continue;
        if (S_ISDIR(st.st_mode)) s += dir_size(c, depth + 1); else s += st.st_size;
    }
    closedir(d); return s;
}
static void *sizes_thread(void *u) {
    (void)u;
    for (int i = 0; i < nversions; i++) { long long b = dir_size(versions[i].path, 0); pthread_mutex_lock(&mu); versions[i].bytes = b; pthread_mutex_unlock(&mu); }
    return 0;
}

/* ---- launching */
enum { G_IDLE, G_STARTING, G_RUNNING };
static pid_t game_pid; static int game_state; static double game_t0; static char log_path[600];
static int game_exit_code, launch_dry_run; static int game_just_exited;
#endif
static void set_ember_profile(int idx) {
    char p[700], buf[8192]; snprintf(p, sizeof p, "%s/ember/index.cfg", data_dir);
    int n = read_file(p, buf, sizeof buf); if (n <= 0) return;
    char out[8400]; int o = 0; char *line = buf;
    while (*line) {
        char *e = strchr(line, '\n'); int len = e ? (int)(e - line) : (int)strlen(line);
        if (!strncmp(line, "active=", 7)) o += snprintf(out + o, sizeof out - o, "active=%d\n", idx);
        else o += snprintf(out + o, sizeof out - o, "%.*s\n", len, line);
        line += len + (e ? 1 : 0);
    }
    char tmp[720]; snprintf(tmp, sizeof tmp, "%s.tmp", p);
    FILE *f = fopen(tmp, "w"); if (!f) return; fputs(out, f); fclose(f); rename(tmp, p);
}
#ifndef _WIN32
static int launch_game(int vi, int eprofile, int win_w, int win_h) {
    if (vi < 0 || vi >= nversions || game_state != G_IDLE) return 0;
    if (eprofile >= 0 && eprofile < neprof) set_ember_profile(eprofile);
    char *argv[40]; int a = 0; static char sw[16], sh[16];
    if (inst_kind == INST_FLATPAK) { argv[a++] = "flatpak"; argv[a++] = "run"; argv[a++] = "--command=mcpelauncher-client"; argv[a++] = "io.mrarm.mcpelauncher"; }
    else argv[a++] = "mcpelauncher-client";
    argv[a++] = "-dg"; argv[a++] = versions[vi].path;
    for (int i = 0; i < nmod_args; i++) { argv[a++] = "-m"; argv[a++] = mod_args[i]; }
    if (win_w > 0 && win_h > 0) { snprintf(sw, sizeof sw, "%d", win_w); snprintf(sh, sizeof sh, "%d", win_h);
        argv[a++] = "-ww"; argv[a++] = sw; argv[a++] = "-wh"; argv[a++] = sh; }
    argv[a] = 0;
    if (launch_dry_run) { for (int i = 0; i < a; i++) printf("%s%s", i ? " " : "", argv[i]); printf("\n"); return 1; }
    char dir[600]; snprintf(dir, sizeof dir, "%s/.cache/ember-launcher", home); mkdirs(dir);
    snprintf(log_path, sizeof log_path, "%s/game.log", dir);
    pid_t pid = fork();
    if (pid < 0) return 0;
    if (pid == 0) {
        setsid();
        int fd = open(log_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd >= 0) { dup2(fd, 1); dup2(fd, 2); close(fd); }
        execvp(argv[0], argv); _exit(127);
    }
    game_pid = pid; game_state = G_STARTING; game_t0 = now_s();
    LOG("started Minecraft %s (pid %d)", versions[vi].name, (int)pid);
    return 1;
}
static void poll_game(void) {
    if (game_state == G_IDLE) return;
    int st = 0; pid_t r = waitpid(game_pid, &st, WNOHANG);
    if (r == game_pid) { game_state = G_IDLE; game_exit_code = WIFEXITED(st) ? WEXITSTATUS(st) : 128 + WTERMSIG(st); game_just_exited = 1; return; }
    if (game_state == G_STARTING) {
        static double last; if (now_s() - last < 0.5) return; last = now_s();
        FILE *f = fopen(log_path, "r");
        if (f) { char buf[2048]; while (fgets(buf, sizeof buf, f)) if (strstr(buf, "EmberClient] GL:") || strstr(buf, "Game initialized")) { game_state = G_RUNNING; break; } fclose(f); }
        if (now_s() - game_t0 > 25) game_state = G_RUNNING;
    }
}
static void spawn_detached(char *const argv[]) {
    pid_t p = fork();
    if (p == 0) { setsid(); int fd = open("/dev/null", O_WRONLY); if (fd >= 0) { dup2(fd, 1); dup2(fd, 2); } execvp(argv[0], argv); _exit(127); }
}
static void open_path(const char *p) { char *argv[] = {"xdg-open", (char *)p, 0}; spawn_detached(argv); }
static void open_official_launcher(void) {
    if (inst_kind == INST_FLATPAK) { char *argv[] = {"flatpak", "run", "io.mrarm.mcpelauncher", 0}; spawn_detached(argv); }
    else { char *argv[] = {"mcpelauncher-ui-qt", 0}; spawn_detached(argv); }
}

#endif

/* ---- GitHub: latest release (news + update check) and Ember install/update/uninstall */
enum { NET_IDLE, NET_LOADING, NET_OK, NET_FAIL };
static int net_state; static char rel_tag[32], rel_name[128], rel_date[32]; static char rel_body[6000];
static void *release_thread(void *u) {
    (void)u;
    static char js[65536]; int n = 0;
#ifdef _WIN32
    if (w_http("GET", "https://api.github.com/repos/" REPO "/releases/latest", "Accept: application/vnd.github+json\r\n", 0, js, sizeof js) == 200) n = (int)strlen(js);
#else
    FILE *f = popen("curl -fsSL -m 15 -H 'Accept: application/vnd.github+json' https://api.github.com/repos/" REPO "/releases/latest 2>/dev/null", "r");
    if (f) { int r; while ((r = (int)fread(js + n, 1, sizeof js - 1 - n, f)) > 0) n += r; pclose(f); }
#endif
    js[n] = 0;
    pthread_mutex_lock(&mu);
    if (n > 0 && json_str(js, "tag_name", rel_tag, sizeof rel_tag)) {
        json_str(js, "name", rel_name, sizeof rel_name); json_str(js, "body", rel_body, sizeof rel_body);
        json_str(js, "published_at", rel_date, sizeof rel_date); rel_date[10] = 0;
        /* drop markdown symbols for display */
        char *w = rel_body; for (char *r = rel_body; *r; r++) if (*r != '`' && *r != '*' && *r != '#') *w++ = *r; *w = 0;
        net_state = NET_OK;
    } else net_state = NET_FAIL;
    pthread_mutex_unlock(&mu);
    return 0;
}
static void fetch_release(void) { if (net_state == NET_LOADING) return; net_state = NET_LOADING; pthread_t t; pthread_create(&t, 0, release_thread, 0); pthread_detach(t); }

enum { JOB_IDLE, JOB_RUN, JOB_OK, JOB_FAIL };
static int job_state, job_kind; static char job_msg[200]; static double job_t;
static void *job_thread(void *u) {
    int uninstall = (int)(intptr_t)u;
    char ver[32]; pthread_mutex_lock(&mu); snprintf(ver, sizeof ver, "%s", rel_tag[0] ? rel_tag + (rel_tag[0] == 'v') : EMBER_VERSION); pthread_mutex_unlock(&mu);
#ifdef _WIN32                                            /* the new setup replaces this launcher and starts it again */
    char setup[700]; snprintf(setup, sizeof setup, "%s/EmberSetup.exe", plat_data_dir());
    int r = !uninstall && w_download("https://github.com/" REPO "/releases/latest/download/EmberSetup.exe", setup) && w_run(setup, "--update") ? 0 : 1;
#define JOB_LOG "The update could not be downloaded"
#else
    char cmd[1600];
    snprintf(cmd, sizeof cmd, "set -e; T=$(mktemp -d); cd \"$T\"; "
             "curl -fsSL -m 180 https://github.com/" REPO "/releases/latest/download/ember-client-%s-linux-x86_64.tar.gz | tar xz; "
             "sh ember-client-*/%s; cd /; rm -rf \"$T\"", ver, uninstall ? "uninstall.sh" : "install.sh");
    char dir[600]; snprintf(dir, sizeof dir, "%s/.cache/ember-launcher", home); mkdirs(dir);
    char full[2400]; snprintf(full, sizeof full, "sh -c '%s' > '%s/install.log' 2>&1", cmd, dir);
    int r = system(full);
#define JOB_LOG "Failed, see ~/.cache/ember-launcher/install.log"
#endif
    pthread_mutex_lock(&mu);
    job_state = r == 0 ? JOB_OK : JOB_FAIL;
    snprintf(job_msg, sizeof job_msg, r == 0 ? (uninstall ? "Ember was uninstalled" : "Ember %s is installed") : JOB_LOG, ver);
    pthread_mutex_unlock(&mu);
    return 0;
}
static void start_job(int uninstall) {
    if (job_state == JOB_RUN) return;
    job_state = JOB_RUN; job_kind = uninstall; job_t = now_s();
    pthread_t t; pthread_create(&t, 0, job_thread, (void *)(intptr_t)uninstall); pthread_detach(t);
}

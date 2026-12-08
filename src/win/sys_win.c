/* ================================================================ Windows system functions (see plat_win.h)
 * Files, time, the log and system statistics. Used by the client and the launcher. */
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2ipdef.h>
#include <windows.h>
#include <psapi.h>
#include <iphlpapi.h>
#include <netioapi.h>
#include <tlhelp32.h>
#include <shlobj.h>
#include <stdio.h>
#include <stdarg.h>
#include <io.h>

static void to_w(const char *s, wchar_t *o, int cap) { if (!MultiByteToWideChar(CP_UTF8, 0, s, -1, o, cap)) o[0] = 0; }
static void to_u(const wchar_t *s, char *o, int cap) { if (!WideCharToMultiByte(CP_UTF8, 0, s, -1, o, cap, 0, 0)) o[0] = 0; }
static void slashes(char *s) { for (; *s; s++) if (*s == '\\') *s = '/'; }

/* paths are UTF-8 everywhere in Ember: user names are not always plain English letters */
FILE *plat_fopen(const char *path, const char *mode) {   /* always binary: the same files as on Linux, and fonts stay intact */
    wchar_t p[600], m[8]; to_w(path, p, 600); swprintf(m, 8, L"%hs%s", mode, strchr(mode, 'b') ? L"" : L"b");
    return p[0] ? _wfopen(p, m) : 0;
}
int plat_remove(const char *path) { wchar_t p[600]; to_w(path, p, 600); return DeleteFileW(p) ? 0 : -1; }
int plat_rename(const char *from, const char *to) {      /* replaces an existing file, as on Linux */
    wchar_t a[600], b[600]; to_w(from, a, 600); to_w(to, b, 600);
    return MoveFileExW(a, b, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) ? 0 : -1;
}
int plat_mkdir(const char *path) { wchar_t p[600]; to_w(path, p, 600); return CreateDirectoryW(p, 0) || GetLastError() == ERROR_ALREADY_EXISTS ? 0 : -1; }

struct dirent { unsigned char d_type; char d_name[260]; };
typedef struct DIR { HANDLE h; WIN32_FIND_DATAW fd; int first; struct dirent e; } DIR;
DIR *plat_opendir(const char *path) {
    char q[620]; snprintf(q, sizeof q, "%s/*", path);
    wchar_t w[620]; to_w(q, w, 620);
    DIR *d = calloc(1, sizeof *d); if (!d) return 0;
    d->h = FindFirstFileW(w, &d->fd); d->first = 1;
    if (d->h == INVALID_HANDLE_VALUE) { free(d); return 0; }
    return d;
}
struct dirent *plat_readdir(DIR *d) {
    if (!d->first && !FindNextFileW(d->h, &d->fd)) return 0;
    d->first = 0;
    to_u(d->fd.cFileName, d->e.d_name, sizeof d->e.d_name);
    d->e.d_type = d->fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY ? 4 : 8;
    return &d->e;
}
int plat_closedir(DIR *d) { if (d) { FindClose(d->h); free(d); } return 0; }

double plat_now(void) {
    static LARGE_INTEGER f, t0; LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    if (!f.QuadPart) { t0 = t; QueryPerformanceFrequency(&f); }
    return 100 + (double)(t.QuadPart - t0.QuadPart) / (double)f.QuadPart;   /* from the start of the program: long is 32 bits here */
}
void plat_sleep_ns(long long ns) {                       /* precise timer (Windows 10 1803+), else a normal one */
    static __thread HANDLE t;
    if (!t) { t = CreateWaitableTimerExW(0, 0, 0x2 /* high resolution */, TIMER_ALL_ACCESS); if (!t) t = CreateWaitableTimerExW(0, 0, 0, TIMER_ALL_ACCESS); }
    LARGE_INTEGER due; due.QuadPart = -(ns / 100); if (due.QuadPart >= 0) return;
    if (t && SetWaitableTimer(t, &due, 0, 0, 0, 0)) WaitForSingleObject(t, (DWORD)(ns / 1000000) + 50); else Sleep((DWORD)(ns / 1000000));
}
static const char *known(const KNOWNFOLDERID *id, const char *add, char *out, int cap) {
    if (!out[0]) {
        PWSTR p = 0; char b[500] = "C:";
        if (SUCCEEDED(SHGetKnownFolderPath(id, 0, 0, &p))) to_u(p, b, sizeof b);
        CoTaskMemFree(p); slashes(b);
        snprintf(out, (size_t)cap, "%s%s", b, add);
    }
    return out;
}
const char *plat_data_dir(void) {
    static char p[520]; static const KNOWNFOLDERID roaming = {0x3EB685DB, 0x65F9, 0x4CF6, {0xA0, 0x3A, 0xE3, 0xEF, 0x65, 0x72, 0x9F, 0x3D}};
    int first = !p[0]; known(&roaming, "/Ember", p, sizeof p); if (first) plat_mkdir(p);
    return p;
}
const char *plat_home_dir(void) { static char p[520]; static const KNOWNFOLDERID prof = {0x5E6C858F, 0x0E22, 0x4760, {0x9A, 0xFE, 0xEA, 0x33, 0x17, 0xB6, 0x71, 0x73}}; return known(&prof, "", p, sizeof p); }

const char *plat_log_name = "client.log";
void plat_log(const char *fmt, ...) {
    static CRITICAL_SECTION cs; static LONG init; static FILE *f;
    if (InterlockedCompareExchange(&init, 1, 0) == 0) { InitializeCriticalSection(&cs); InterlockedExchange(&init, 2); }
    while (init != 2) Sleep(0);
    EnterCriticalSection(&cs);
    if (!f) { char p[560]; snprintf(p, sizeof p, "%s/%s", plat_data_dir(), plat_log_name); f = plat_fopen(p, "w"); }
    if (f) {
        SYSTEMTIME t; GetLocalTime(&t); fprintf(f, "%02d:%02d:%02d.%03d ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
        va_list a; va_start(a, fmt); vfprintf(f, fmt, a); va_end(a); fputc('\n', f); fflush(f);
    }
    LeaveCriticalSection(&cs);
}

/* ---------------------------------------------------------------- clock */
static int tz_info(TIME_ZONE_INFORMATION *z) { return GetTimeZoneInformation(z) == TIME_ZONE_ID_DAYLIGHT; }
long plat_tz_offset_seconds(void) { TIME_ZONE_INFORMATION z; int d = tz_info(&z); return -60L * (z.Bias + (d ? z.DaylightBias : z.StandardBias)); }
const char *plat_tz_name(void) { return ""; }            /* Windows only has long, translated names: Ember shows UTC+x */

/* ---------------------------------------------------------------- statistics */
static long long ft(FILETIME f) { return ((long long)f.dwHighDateTime << 32) | f.dwLowDateTime; }
int plat_cpu_times(long long *idle, long long *total) { FILETIME i, k, u; if (!GetSystemTimes(&i, &k, &u)) return 0; *idle = ft(i); *total = ft(k) + ft(u); return 1; }   /* kernel time includes idle */
float plat_proc_mem_mb(void) { PROCESS_MEMORY_COUNTERS m; return GetProcessMemoryInfo(GetCurrentProcess(), &m, sizeof m) ? (float)m.WorkingSetSize / 1048576.f : 0; }
int plat_proc_cpu_ticks(long long *t) { FILETIME c, e, k, u; if (!GetProcessTimes(GetCurrentProcess(), &c, &e, &k, &u)) return 0; *t = (ft(k) + ft(u)) / 100000; return 1; }
int plat_battery(float *pct, int *chg) {
    SYSTEM_POWER_STATUS s; if (!GetSystemPowerStatus(&s) || s.BatteryFlag == 128 || s.BatteryLifePercent == 255) return 0;
    *pct = s.BatteryLifePercent; *chg = s.ACLineStatus == 1; return 1;
}
int plat_net_bytes(long long *rx, long long *tx) {       /* real network cards only: virtual ones count the same bytes again */
    MIB_IF_TABLE2 *t = 0; if (GetIfTable2(&t) != NO_ERROR) return 0;
    *rx = *tx = 0;
    for (ULONG i = 0; i < t->NumEntries; i++) {
        MIB_IF_ROW2 *r = &t->Table[i];
        if (!r->InterfaceAndOperStatusFlags.HardwareInterface || r->InterfaceAndOperStatusFlags.FilterInterface || r->OperStatus != IfOperStatusUp) continue;
        *rx += (long long)r->InOctets; *tx += (long long)r->OutOctets;
    }
    FreeMibTable(t); return 1;
}
void plat_cpu_name(char *out, int cap) {
    wchar_t w[128] = L""; DWORD n = sizeof w;
    RegGetValueW(HKEY_LOCAL_MACHINE, L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", L"ProcessorNameString", RRF_RT_REG_SZ, 0, w, &n);
    wchar_t *p = w; while (*p == ' ') p++;
    to_u(p, out, cap);
}
int plat_cpu_threads(void) { return (int)GetActiveProcessorCount(ALL_PROCESSOR_GROUPS); }
float plat_uptime(void) { return (float)(GetTickCount64() / 1000); }
int plat_proc_threads(void) {                            /* walking all threads is slow: once every 2 seconds is enough */
    static int n; static ULONGLONG last; ULONGLONG now = GetTickCount64();
    if (n && now - last < 2000) return n;
    last = now;
    HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0); if (s == INVALID_HANDLE_VALUE) return n;
    PROCESSENTRY32W e; e.dwSize = sizeof e; DWORD me = GetCurrentProcessId();
    for (BOOL ok = Process32FirstW(s, &e); ok; ok = Process32NextW(s, &e)) if (e.th32ProcessID == me) { n = (int)e.cntThreads; break; }
    CloseHandle(s); return n;
}
void plat_os_version(char *out, int cap) {
    DWORD build = 0, n = sizeof build; wchar_t b[16] = L"", v[32] = L""; DWORD bn = sizeof b, vn = sizeof v;
    static const wchar_t key[] = L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion"; (void)n;
    RegGetValueW(HKEY_LOCAL_MACHINE, key, L"CurrentBuildNumber", RRF_RT_REG_SZ, 0, b, &bn);
    RegGetValueW(HKEY_LOCAL_MACHINE, key, L"DisplayVersion", RRF_RT_REG_SZ, 0, v, &vn);
    build = (DWORD)_wtoi(b); char ver[32]; to_u(v, ver, sizeof ver);
    snprintf(out, (size_t)cap, "Windows %s%s%s (%lu)", build >= 22000 ? "11" : "10", ver[0] ? " " : "", ver, (unsigned long)build);
}

/* Test helper: loads a DLL into a running program, the way Ember Launcher does.   inject.exe <program.exe> <full dll path> */
#include <windows.h>
#include <tlhelp32.h>
#include <stdio.h>
int wmain(int c, wchar_t **v) {
    if (c < 3) return 2;
    HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0); PROCESSENTRY32W e; e.dwSize = sizeof e; DWORD pid = 0;
    for (BOOL ok = Process32FirstW(s, &e); ok; ok = Process32NextW(s, &e)) if (!_wcsicmp(e.szExeFile, v[1])) pid = e.th32ProcessID;
    HANDLE p = OpenProcess(PROCESS_ALL_ACCESS, 0, pid); if (!p) { printf("no process\n"); return 1; }
    SIZE_T n = (wcslen(v[2]) + 1) * 2; void *m = VirtualAllocEx(p, 0, n, MEM_COMMIT, PAGE_READWRITE); WriteProcessMemory(p, m, v[2], n, 0);
    HANDLE t = CreateRemoteThread(p, 0, 0, (LPTHREAD_START_ROUTINE)(void *)LoadLibraryW, m, 0, 0); WaitForSingleObject(t, 20000); DWORD r = 0; GetExitCodeThread(t, &r); printf("loaded: %s\n", r ? "yes" : "no"); return !r;
}

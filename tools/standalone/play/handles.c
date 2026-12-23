/* handles.c — the game's handle, thread and GDI / user object counts as Windows sees them (Linux sees only the file descriptors).
 * i686-w64-mingw32-gcc -O1 handles.c -o handles.exe -lpsapi ; wine handles.exe SECONDS  → a line a period for every chantelise*.exe in this prefix:
 * "pid name handles=N threads=N gdi=N user=N private_kb=N" */
#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    const DWORD period = (argc > 1 ? atoi(argv[1]) : 60) * 1000;
    int seen = 0;
    for (;;) {
        HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        PROCESSENTRY32 e = { .dwSize = sizeof e };
        int found = 0;
        for (BOOL more = Process32First(s, &e); more; more = Process32Next(s, &e)) {
            if (_strnicmp(e.szExeFile, "chantelise", 10)) continue;
            HANDLE p = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, e.th32ProcessID);
            if (!p) continue;
            DWORD n = 0;
            PROCESS_MEMORY_COUNTERS_EX m = { .cb = sizeof m };
            const BOOL ok = GetProcessHandleCount(p, &n);
            GetProcessMemoryInfo(p, (PROCESS_MEMORY_COUNTERS *)&m, sizeof m);
            printf("%lu %s handles=%ld threads=%lu gdi=%lu user=%lu private_kb=%lu\n", e.th32ProcessID, e.szExeFile, ok ? (long)n : -1L, e.cntThreads,
                   GetGuiResources(p, GR_GDIOBJECTS), GetGuiResources(p, GR_USEROBJECTS), (unsigned long)(m.PrivateUsage / 1024));
            fflush(stdout);
            CloseHandle(p);
            found = seen = 1;
        }
        CloseHandle(s);
        if (seen && !found) return 0;
        Sleep(found ? period : 500);
    }
}

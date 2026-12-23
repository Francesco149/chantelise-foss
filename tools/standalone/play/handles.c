/* handles.c — the game's handle, thread and GDI / user object counts as Windows sees them (Linux sees only the file descriptors).
 * i686-w64-mingw32-gcc -O1 handles.c -o handles.exe ; wine handles.exe SECONDS  → a line a period for every chantelise*.exe in this prefix:
 * "pid name handles=N threads=N"
 * Wine answers 0 to GetProcessHandleCount, GetGuiResources and the memory counters: the handles are counted in the system's handle list. */
#include <windows.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { void *object; ULONG_PTR pid, handle; ULONG access; USHORT trace, type; ULONG attributes, reserved; } handle_ex;
typedef LONG (WINAPI *query_t)(int, void *, ULONG, ULONG *);

/* the handles of one process: SystemExtendedHandleInformation (64) */
static long handles(query_t query, DWORD pid)
{
    static void *buf; static ULONG size = 1 << 20;
    ULONG need = 0; LONG st;
    for (;;) {
        buf = realloc(buf, size);
        if (!buf) return -1;
        st = query(64, buf, size, &need);
        if (st != (LONG)0xc0000004) break;            /* STATUS_INFO_LENGTH_MISMATCH */
        size = need > size ? need + 65536 : size * 2;
    }
    if (st) return -1;
    const ULONG_PTR n = *(ULONG_PTR *)buf;
    const handle_ex *h = (const handle_ex *)((ULONG_PTR *)buf + 2);
    long mine = 0;
    for (ULONG_PTR i = 0; i < n; i++) mine += h[i].pid == pid;
    return mine;
}

int main(int argc, char **argv)
{
    const DWORD period = (argc > 1 ? atoi(argv[1]) : 60) * 1000;
    int seen = 0;
    const query_t query = (query_t)(void *)GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtQuerySystemInformation");
    for (;;) {
        HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        PROCESSENTRY32 e = { .dwSize = sizeof e };
        int found = 0;
        for (BOOL more = Process32First(s, &e); more; more = Process32Next(s, &e)) {
            if (_strnicmp(e.szExeFile, "chantelise", 10)) continue;
            printf("%lu %s handles=%ld threads=%lu\n", e.th32ProcessID, e.szExeFile, handles(query, e.th32ProcessID), e.cntThreads);
            fflush(stdout);
            found = seen = 1;
        }
        CloseHandle(s);
        if (seen && !found) return 0;
        Sleep(found ? period : 500);
    }
}

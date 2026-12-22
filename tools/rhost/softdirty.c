/* Does the kernel lose a written page? clear_refs 4, write some pages, look at the page map's bit 55. A Linux program of its own, no part of rhost:
 *   gcc -O2 -o /tmp/softdirty tools/rhost/softdirty.c && cap-run.sh -m 500 -- /tmp/softdirty 60 200 0      (seconds, MB, 1 = no huge pages)
 * 2026-12-22, Linux 7.3.6 while it was compacting memory: 15 of 49.6 million writes lost with huge pages, 9 of 49.9 million without; every lost page stayed
 * unmarked at a second write too, until the next clearing. Why rh_state.c does not trust the bits alone (g_pb_ever). */
#define _GNU_SOURCE
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
static long vmstat(const char *k) { char n[64]; long v, r = -1; FILE *f = fopen("/proc/vmstat", "r"); while (fscanf(f, "%63s %ld", n, &v) == 2) { int i = 0; while (k[i] && k[i] == n[i]) i++; if (!k[i] && !n[i]) r = v; } fclose(f); return r; }
int main(int c, char **v)
{
    const int secs = atoi(v[1]); const size_t pages = (size_t)atoi(v[2]) * 256, hot = 4096;
    volatile uint8_t *m = mmap(0, pages * 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (c > 3 && atoi(v[3])) madvise((void *)m, pages * 4096, MADV_NOHUGEPAGE);
    for (size_t i = 0; i < pages; i++) m[i * 4096] = 1;
    const int cl = open("/proc/self/clear_refs", O_WRONLY), pm = open("/proc/self/pagemap", O_RDONLY);
    static uint64_t map[4096]; uint32_t at[4096]; long rounds = 0, lost = 0, again = 0; const time_t end = time(0) + secs;
    const long m0 = vmstat("pgmigrate_success"), f0 = vmstat("pgmigrate_fail");
    while (time(0) < end) {
        const size_t base = (size_t)(rand() % (int)(pages / hot)) * hot;
        if (write(cl, "4", 1) != 1) { perror("clear"); return 1; }
        for (size_t i = 0; i < hot; i++) m[(base + i) * 4096]++;
        if (pread(pm, map, sizeof map, (off_t)((((uintptr_t)m >> 12) + base) * 8)) != sizeof map) { perror("map"); return 1; }
        for (size_t i = 0; i < hot; i++) if (!(map[i] >> 55 & 1)) { lost++; at[0] = (uint32_t)(base + i);
            uint64_t e; m[at[0] * (size_t)4096]++; pread(pm, &e, 8, (off_t)((((uintptr_t)m >> 12) + at[0]) * 8)); if (!(e >> 55 & 1)) again++;
            if (lost <= 5) printf("lost: page %u, entry %016llx, written again: %s\n", at[0], (unsigned long long)map[i], e >> 55 & 1 ? "seen" : "still unseen"); }
        rounds++;
    }
    printf("%s: %ld rounds, %ld page writes, %ld LOST (%ld still unseen after another write); migrations meanwhile: %ld ok, %ld failed\n", c > 3 && atoi(v[3]) ? "4 KB pages" : "default pages",
           rounds, rounds * (long)hot, lost, again, vmstat("pgmigrate_success") - m0, vmstat("pgmigrate_fail") - f0);
    return 0;
}

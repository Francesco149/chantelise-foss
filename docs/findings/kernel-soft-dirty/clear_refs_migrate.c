/* clear_refs loses soft-dirty tracking of a page that is under migration.
 *
 *   gcc -O2 -pthread -static -o clear_refs_migrate clear_refs_migrate.c
 *   ./clear_refs_migrate [seconds [move [huge]]]
 *
 * Needs two NUMA nodes; a VM will do: qemu -smp 4 -m 1024 -object memory-backend-ram,id=a,size=512M -object memory-backend-ram,id=b,size=512M
 *   -numa node,cpus=0-1,memdev=a -numa node,cpus=2-3,memdev=b ..
 *
 * One thread moves the pages of a buffer between node 0 and node 1 with move_pages(2). The other repeats: write 4 to /proc/self/clear_refs, write to
 * every page, look at bit 55 of /proc/self/pagemap. The bit has to be set for every page, each was written after the clear.
 * Without the moving thread (move = 0) none is lost. huge = 1: the same on transparent huge pages (the PMD path). */
#define _GNU_SOURCE
#include <fcntl.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>
#define PAGES 4096
static volatile uint8_t *m; static volatile int stop; static volatile long moved;
static void *mover(void *u)
{
    static void *p[PAGES]; static int node[PAGES], st[PAGES];
    for (int i = 0; i < PAGES; i++) p[i] = (void *)(m + i * 4096L);
    for (int to = 1; !stop; to ^= 1) {
        for (int i = 0; i < PAGES; i++) node[i] = to;
        if (syscall(SYS_move_pages, 0, PAGES, p, node, st, 2 /* MPOL_MF_MOVE */) < 0) { perror("move_pages"); exit(2); }
        for (int i = 0; i < PAGES; i++) moved += st[i] == to;
    }
    return u;
}
int main(int c, char **v)
{
    const int secs = c > 1 ? atoi(v[1]) : 10, move = c > 2 ? atoi(v[2]) : 1, huge = c > 3 && atoi(v[3]); pthread_t t; static uint64_t map[PAGES];
    long rounds = 0, lost = 0, still = 0; const time_t end = time(0) + secs;
    m = mmap(0, PAGES * 4096L + (2 << 20), PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    m = (void *)(((uintptr_t)m + (2 << 20) - 1) & ~(uintptr_t)((2 << 20) - 1));
    madvise((void *)m, PAGES * 4096L, huge ? MADV_HUGEPAGE : MADV_NOHUGEPAGE);
    for (int i = 0; i < PAGES; i++) m[i * 4096L] = 1;
    const int cl = open("/proc/self/clear_refs", O_WRONLY), pm = open("/proc/self/pagemap", O_RDONLY); const off_t at = (off_t)((uintptr_t)m >> 12) * 8;
    if (move) pthread_create(&t, 0, mover, 0);
    for (; time(0) < end; rounds++) {
        if (write(cl, "4", 1) != 1) { perror("clear_refs"); return 2; }
        for (int i = 0; i < PAGES; i++) m[i * 4096L]++;
        if (pread(pm, map, sizeof map, at) != sizeof map) { perror("pagemap"); return 2; }
        for (int i = 0; i < PAGES; i++) if (!(map[i] >> 55 & 1)) {
            uint64_t e; lost++; m[i * 4096L]++;                      /* and once more: still no fault, still no mark */
            if (pread(pm, &e, 8, at + i * 8L) == 8 && !(e >> 55 & 1)) still++;
        }
    }
    stop = 1; if (move) pthread_join(t, 0);
    printf("%s, %s: %ld page writes, %ld not marked soft-dirty (%ld of them not after a second write either); %ld page moves\n", huge ? "huge pages" : "4 KB pages", move ? "moving" : "not moving", rounds * PAGES, lost, still, moved);
    return lost != 0;
}

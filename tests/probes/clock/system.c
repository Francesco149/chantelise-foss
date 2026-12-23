/* the two counters and the timer as the probes make them: what they are asked into the hash, the answers from FS */
typedef unsigned int u;
#define H (*(volatile u *)HASH)
#define A(i) (((volatile u *)FS)[i])
#define API __attribute__((stdcall, used))
static __attribute__((noinline)) void h(u v) { u x = H; H = (x << 5 | x >> 27) + v; }
/* A(0): bit 0 the frequency is written, bit 1 the counter is; both calls answer A(5) */
API u f_Frequency(u *to) { h(1); h(to[0]); h(to[1]); if (A(0) & 1) { to[0] = A(1); to[1] = A(2); } return A(5); }
API u f_Counter(u *to) { h(2); h(to[0]); h(to[1]); if (A(0) & 2) { to[0] = A(3); to[1] = A(4); } return A(5); }
API u f_Timer(void) { h(3); return A(6); }

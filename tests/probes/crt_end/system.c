/* stand-ins for crt_end's probes: state at FS (F(k), named where they are used in probes.py), every argument into the hash H (tools/port/probelib.py) */
typedef unsigned int u; typedef unsigned char b;
#define H (*(volatile u *)HASH)
#define F(k) (((volatile u *)FS)[k])
#define W(a) (*(volatile u *)(a))
#define API __attribute__((stdcall, used))
#define C __attribute__((used))
#define NI static __attribute__((noinline))
enum { PTR, CNT, BASE, FLAG, FILENO, CHARBUF, BUFSIZ, TMP };
NI void h(u v) { u x = H; H = (x << 5 | x >> 27) + v; }
/* a FILE's own answer is its bufsiz; at one FILE the table changes under the loop: its size, its place */
NI u of_file(u tag, volatile u *f) { h(tag); h((u)f); if (F(0) == (u)f) W(0x9ea12a0) = F(1); if (F(2) == (u)f) W(0x9ea0284) = F(3); f[FLAG] ^= F(4); return f[BUFSIZ]; }
C u c_fflush(volatile u *f) { return of_file(1, f); }
C u c_fclose(volatile u *f) { return of_file(2, f); }
C u c_flush(volatile u *f) { return of_file(3, f); }
C void c_free(u p) { h(4); h(p); if (F(5) == p) W(0x9ea0284) = F(6); }
C u c_commit(u fd) { h(5); h(fd); return F(7); }
C u c_osfhandle(u fd) { h(6); h(fd); return F(8); }
API u f_FlushFileBuffers(u p) { h(7); h(p); return F(9); }
API u f_GetLastError(void) { h(8); return F(10); }
API u f_SetUnhandledExceptionFilter(u f) { h(9); h(f); return 0x1234; }
C u c_strgtold12(volatile u *x, volatile u *end, u s, u p, u q, u r, u t) { h(10); h(s); h(p); h(q); h(r); h(t); x[0] = F(11); x[1] = F(12); x[2] = F(13); *end = s + 1; return 0x40; }
C u c_ld12tod(const volatile u *x, volatile u *to) { h(11); h(x[0]); h(x[1]); h(x[2]); to[0] = F(14); to[1] = F(15); return F(16); }
C u c_ld12tof(const volatile u *x, volatile u *to) { h(12); h(x[0]); h(x[1]); h(x[2]); to[0] = F(14); return F(16); }
C u c_output(volatile u *f, u format, const volatile u *args) { h(13); h(f[PTR]); h(f[CNT]); h(f[BASE]); h(f[FLAG]); h(format); h(args[0]); h(args[1]); f[PTR] += F(17); f[CNT] -= F(17); return F(18); }
C u c_flsbuf(u c, const volatile u *f) { h(14); h(c); h(f[PTR]); h(f[CNT]); h(f[BASE]); h(f[FLAG]); return 0xffffffff; }

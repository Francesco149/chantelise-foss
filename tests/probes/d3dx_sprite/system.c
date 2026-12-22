/* the device, the texture, the sprite's own vtable and the heap as d3dx_sprite's probes make them, and stand-ins for the two math functions.
 * State at FS, set by probes.py; every call and argument goes into the hash H (tools/port/probelib.py), a pointer to a caller's local by what
 * is there. The FAIL_ATth device call answers FAIL_WITH; with FLIP_AT the sprite's dword at FLIP_OFF is xor-ed during that call. */
typedef unsigned int u;
#define H (*(volatile u *)HASH)
#define F(k) (((volatile u *)FS)[k])
enum { COUNT, FAIL_AT, FAIL_WITH, ANSWER, FLIP_AT, FLIP_OFF, FLIP_XOR, SPRITE, NEWS, NEW_FAILS_AT, NEW_AT, TOKEN, BLOCK_WRITES, CAPS_BG, PRIM, SRC, DST, HOW_BG, BEHAVIOR,
       VIEW, FORMAT = VIEW + 6, WIDTH, HEIGHT, SBEGIN, SEND, SDRAW, SETS_BEGUN, MATRIX, MOVED };
#define API __attribute__((stdcall, used))
#define OWN __attribute__((used))
static __attribute__((noinline)) void h(u v) { u x = H; H = (x << 5 | x >> 27) + v; }
static __attribute__((noinline)) void hs(u n, const u *a) { while (n--) h(*a++); }
#define HASHED(...) do { const u a_[] = { __VA_ARGS__ }; hs(sizeof a_ / 4, a_); } while (0)
static __attribute__((noinline)) int answer(void)
{
    u n = ++F(COUNT);
    if (n == F(FLIP_AT)) *(volatile u *)(F(SPRITE) + F(FLIP_OFF)) ^= F(FLIP_XOR);
    return n == F(FAIL_AT) ? F(FAIL_WITH) : F(ANSWER);
}
/* any object: vtable, references */
API u f_AddRef(u *o) { HASHED(0x21, (u)o); return ++o[1]; }
API u f_Release(u *o) { HASHED(0x22, (u)o); return --o[1]; }
/* the device */
API int f_GetDeviceCaps(u *d, u *caps)
{
    HASHED(0x23, (u)d);
    for (u i = 0; i < 53; i++) caps[i] = F(CAPS_BG);
    caps[8] = F(PRIM); caps[11] = F(SRC); caps[12] = F(DST);
    return answer();
}
API int f_GetCreationParameters(u *d, u *to)
{
    HASHED(0x24, (u)d);
    for (u i = 0; i < 3; i++) to[i] = F(HOW_BG);
    to[3] = F(BEHAVIOR);
    return answer();
}
API int f_BeginStateBlock(u *d) { HASHED(0x25, (u)d); return answer(); }
API int f_EndStateBlock(u *d, u *token)
{
    HASHED(0x26, (u)d, (u)token, *token);
    int r = answer();
    if (r >= 0 || F(BLOCK_WRITES)) *token = ++F(TOKEN);
    return r;
}
API int f_ApplyStateBlock(u *d, u t) { HASHED(0x27, (u)d, t); return answer(); }
API int f_CaptureStateBlock(u *d, u t) { HASHED(0x28, (u)d, t); return answer(); }
API int f_DeleteStateBlock(u *d, u t) { HASHED(0x29, (u)d, t); return answer(); }
API int f_SetRenderState(u *d, u s, u v) { HASHED(0x2a, (u)d, s, v); return answer(); }
API int f_SetTextureStageState(u *d, u stage, u s, u v) { HASHED(0x2b, (u)d, stage, s, v); return answer(); }
API int f_SetTransform(u *d, u which, const u *m) { HASHED(0x2c, (u)d, which); hs(16, m); return answer(); }
API int f_GetViewport(u *d, u *to)
{
    HASHED(0x2d, (u)d);
    for (u i = 0; i < 6; i++) to[i] = F(VIEW + i);
    return answer();
}
API int f_SetTexture(u *d, u stage, u t) { HASHED(0x2e, (u)d, stage, t); return answer(); }
API int f_SetStreamSource(u *d, u n, u vb, u stride) { HASHED(0x2f, (u)d, n, vb, stride); return answer(); }
API int f_SetVertexShader(u *d, u s) { HASHED(0x30, (u)d, s); return answer(); }
API int f_DrawPrimitiveUP(u *d, u kind, u n, const u *q, u stride)
{
    HASHED(0x31, (u)d, kind, n, stride);
    hs(stride > 0x40 ? 0x40 : stride, q);                    /* 4 vertices: as many dwords as a vertex has bytes */
    return answer();
}
/* the texture */
API int f_GetLevelDesc(u *t, u level, u *to)
{
    HASHED(0x32, (u)t, level);
    for (u i = 0; i < 8; i++) to[i] = 0x77770000 + i;
    to[0] = F(FORMAT); to[6] = F(WIDTH); to[7] = F(HEIGHT);
    return answer();
}
/* a sprite whose vtable is the probe's own */
API u f_SAddRef(u *s) { HASHED(0x33, (u)s); return ++s[1]; }
API int f_SBegin(u *s) { HASHED(0x34, (u)s, s[3]); if (F(SETS_BEGUN)) s[3] = 1; return F(SBEGIN); }
API int f_SEnd(u *s) { HASHED(0x35, (u)s, s[3]); return F(SEND); }
API int f_SDraw(u *s, u t, u rect, const u *m, u colour) { HASHED(0x36, (u)s, t, rect, colour); hs(16, m); return F(SDRAW); }
/* D3DXMatrixTransformation: each pointer given or not, what is there; a matrix that says it was here */
static void vector(u n, const u *v) { h(v != 0); if (v) hs(n, v); }
API u f_Transformation(u *out, const u *sc, const u *sr, const u *s, const u *rc, const u *r, const u *t)
{
    h(0x37);
    vector(3, sc); vector(4, sr); vector(3, s); vector(3, rc); vector(4, r); vector(3, t);
    for (u i = 0; i < 16; i++) out[i] = F(MATRIX) + i * 0x01010101;
    return (u)out;
}
/* D3DXVec3TransformCoord: the three floats are what FS says, turned by their place */
API u f_TransformCoord(u *out, const u *v, const u *m)
{
    HASHED(0x38, v[0], v[1], v[2], (u)m, out == v);
    hs(16, m);
    for (u i = 0; i < 3; i++) out[i] = F(MOVED) ? F(MOVED) + i : v[i] + 0x00800000;
    return (u)out;
}
/* the heap */
OWN u c_new(u n)
{
    HASHED(0x39, n);
    if (++F(NEWS) == F(NEW_FAILS_AT)) return 0;
    for (u i = 0; i < 16; i++) ((volatile u *)F(NEW_AT))[i] = 0xcdcd0000 + i;
    return F(NEW_AT);
}
OWN void c_delete(u p) { HASHED(0x3a, p); }

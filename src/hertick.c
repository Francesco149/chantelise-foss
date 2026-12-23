/* hertick.c — src/hertick.h. Names: leads. */
#include "hertick.h"
#include "crt.h"
#include "gate.h"
#include "pacer.h"
#include "rng.h"
#include "x87.h"

#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define U16(a) (*(uint16_t *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define H(a) I(0x9c48##a##u)                         /* her block */
#define HF(a) F(0x9c48##a##u)
#define HW(a) W(0x9c48##a##u)
#define HB(a) B(0x9c48##a##u)
#define HER 0x9c48b88u                               /* the animated things: she, her sister, the sister's other shape */
#define FAIRY 0x9c48bb0u
#define X HF(d90)
#define Y HF(d94)
#define Z HF(d98)
#define VX HF(d9c)
#define VY HF(da0)
#define VZ HF(da4)
#define FX HF(c1c)
#define FY HF(c20)
#define FZ HF(c24)
#define FLOOR HF(c10)
#define GROUNDED (Y == FLOOR)
#define HP HF(f44)
#define DOING H(ed0)
#define SINCE H(ed4)
#define SAFE H(f4c)                                  /* ticks nothing can hit her */
#define DODGE H(c04)
#define JUMP H(c08)
#define FACING HF(ee4)
#define LOOK HF(ee8)
#define AIM H(ee0)
#define TICK H(edc)
#define WET H(e48)                                   /* 1: in water, its height below; 2: on snow */
#define WATER 0x9c48e4cu
#define LINKS H(c00)
#define CHARGE H(ebc)
#define SISTER H(c18)                                /* 2, 3, 4: something else moves her */
#define PAD W(0x9c48eb0u)
#define HELD B(PAD)
#define PRESSED B(PAD + 4)
#define OK_PRESSED (B(0x9e6d7fcu) & 0x10)
#define VIEW F(0x9e6dd7cu)
#define VIEW_SET I(0x9b272e4u)
#define SCENE W(0x9c5af10u)                          /* the map's model record: +0x1b24 ice, +0x1b34 still water */
#define KIND I(0x9c5b01cu + 6968u * W(0x9b272dcu))
#define TICKS I(0x9b27398u)
#define PHASE I(0x9b27394u)
#define SCRIPT_PAD I(0x9b273a4u)                     /* the buttons a script holds her pad to; -1: the player's */
#define CLOCK I(0x9b273acu)
#define ALONE_A I(0x9b27350u)                        /* which of the two plays, how she sounds */
#define ALONE_B I(0x9b2734cu)
#define MODE I(0x9b27358u)
#define OVER I(0x9b273e8u)
#define HIT_STOP I(0x9b27420u)
#define LIGHT I(0x9b27360u)
#define THROW I(0x9b27364u)
#define STONES(i) I(0x9c48dc4u + 4 * (uint32_t)(i))  /* the row of six */
#define CHOSEN(i) I(0x9c48ddcu + 4 * (uint32_t)(i))
#define ACTOR(i) (0x57fd30u + 2848u * (uint32_t)(i))
#define FISH (0x9ce2808u + 484u * HW(d4c))
#define CARD(k) (0x5109a8u + 820u * (k))
#define PI 3.1415927410125732f
typedef long double ld;

static uint32_t bits(ld v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static int32_t ftol(ld v) { return (int32_t)(int64_t)v; }
static ld absl_(ld v) { return v < 0.0f ? -v : v; }
static void se(uint32_t site, uint32_t id) { gc1(site, 0x47b710u, id); }
static void puff(uint32_t site, uint32_t of, uint32_t x, uint32_t y, uint32_t z, uint32_t kind, uint32_t size, uint32_t n)
{
    const uint32_t a[7] = { of, x, y, z, kind, size, n };
    gcn(site, 0x443b50u, 7, a);
}
static void at_her(uint32_t site, uint32_t kind, uint32_t size, uint32_t n) { puff(site, 0, HW(d90), HW(d94), HW(d98), kind, size, n); }
static void scattered(uint32_t site, float wide, uint32_t y, uint32_t kind, uint32_t size)   /* somewhere about her */
{
    const uint32_t z = bits(((ld)rand01() - 0.5f) * wide + Z);
    puff(site, 0, bits(((ld)rand01() - 0.5f) * wide + X), y, z, kind, size, 1);
}
static void pose(uint32_t site, uint32_t who, uint32_t n) { gc2(site, 0x46c7d0u, who, n); }
static void shot(uint32_t site, uint32_t kind) { gc3(site, 0x441450u, HER, kind, ~0u); }
static float turned(uint32_t site, float a, float want, uint32_t step)
{
    const uint32_t v[3] = { bits(a), bits(want), step };
    return (float)g_gate.callf(site, 0x46c890u, 3, v);
}
static void pushed(float k) { VX = (float)(x87_fsin(FACING) * k); VZ = (float)(x87_fcos(FACING) * k); }
static void pushed_more(ld k) { VX = (float)(x87_fsin(FACING) * k + VX); VZ = (float)(x87_fcos(FACING) * k + VZ); }
static void rests(void) { SINCE = 0; DOING = 0; }
static int32_t rolls(void)                           /* a direction and the jump button: whatever she does gives way to a dodge */
{
    if ((HELD & 0xf) == 0 || (PRESSED & 0x20) == 0) return 0;
    DODGE = 1;
    rests();
    return 1;
}
static void splash(uint32_t ring, uint32_t sound, uint32_t drops)
{
    at_her(ring, 145, 0x3e99999au, 12);
    se(sound, 0x142);
    if (I(SCENE + 0x1b34) != 0) return;
    for (int32_t i = 0; i != 4; i++) scattered(drops, 1.0f, W(WATER), 17, bits((ld)i * 0.30000001192092896f + 0.5f));
}
#define SPLASH(a, b, c) do { if (SINCE == 1 && WET == 1) splash(a, b, c); } while (0)
static void faces(void)                              /* where the held direction points, seen from the camera */
{
    const uint8_t k = HELD;
    float a;
    if (k & 4) { if (k & 2) a = 0.7853981852531433f; else if (k & 1) a = 5.4977874755859375f; else { FACING = -VIEW; return; } }
    else if (k & 8) a = k & 2 ? 2.356194496154785f : k & 1 ? 3.9269909858703613f : PI;
    else if (k & 2) a = 1.5707963705062866f;
    else if (k & 1) a = 4.71238899230957f;
    else return;
    FACING = (float)((ld)a - VIEW);
}

static void cries(void)                              /* what she says as a map starts */
{
    uint32_t id = 0;
    switch (KIND) {
    case 8: if (TICKS == 1280) id = 0x1e0; break;
    case 47: if (TICKS == 500) id = 0x1e0; break;
    case 37: if (PHASE == 2 && TICKS == 100) id = 0x1e0; break;
    case 38: if (PHASE == 5 && TICKS == 100) id = 0x26b; break;
    default:
        if (I(0x9b272b0u) == 0 || PHASE != 0) return;
        if (TICKS == 10) {
            const int32_t r = CLOCK % 3;
            if (ALONE_A != 0) id = 0x26b;
            else if (ALONE_B != 0) id = CLOCK % 2 == 0 ? 0x261 : 0x262;
            else if (r == 0) id = 0x1e2;
            else if (r == 1) id = 0x1e3;
            else if (r == 2) id = 0x1e4;
            else return;
            se(0x4713e5, id);
            id = 0;
        }
        if (ALONE_B != 0) { if (TICKS == 70) id = CLOCK % 2 == 1 ? 0x23d : 0x23e; }
        else if (TICKS == 100) id = ALONE_A != 0 ? 0x25d : 0x20f;
    }
    if (id != 0) se(0x471446, id);
}
static void poisoned(uint32_t s)
{
    H(ba8) = 0;
    if (H(f50) <= 0) return;
    H(ba8) = 1;
    if (SAFE != 0) return;
    if (--H(f50) % 20 == 0) scattered(0x4715d7, 0.5f, bits((ld)Y + 2.0f), 59, 0x3e19999au);
    if (H(f50) % 60 != 0 || !(HP > 0.0f)) return;
    ld v = (ld)I(s + 12) * 0.10000000149011612f;
    if (v < 1.0f) v = 1.0f; else if (v > 20.0f) v = 20.0f;
    const uint32_t n = (uint32_t)ftol(v);
    gc1(0x47164b, 0x46f950u, n);
    if (!(HP > 0.0f)) { HP = 0.0f; OVER = 1; H(e28) = 30; DOING = 1; pose(0x47168c, HER, 1); }
    gc5(0x4716ab, 0x4469b0u, HW(d90), HW(d94), HW(d98), n, 5);
}
static void counters(uint32_t s)
{
    const int32_t held = SCRIPT_PAD;
    HW(eb0) = 0x9e6d7f8u;
    if (held != -1) { U16(0x9e6d7f8u) = (uint16_t)held; U16(0x9e6d7fcu) = 0; U16(0x9e6d7feu) = 0; }
    if (H(e2c) > 0) H(e2c)--;
    if (H(ba4) > 0) H(ba4)--;
    if (H(e28) == 0 && HP > 0.0f && SAFE > 0) SAFE--;
    if (H(eb8) > 0 && --H(eb8) == 0) { H(e2c) = 20; gc2(0x4714e1, 0x46e510u, HW(eb4), 1); }
    if (H(f58) > 0) {                                /* held fast: every button helps */
        H(f58)--;
        if (U16(PAD + 4) != 0) H(f58) -= 5;
        if (H(f58) <= 0) {
            const uint32_t q = 0x9cb0008u + 276u * HW(f5c);
            H(f58) = 0;
            if (I(q) == 31) I(q + 0x98) = 2;
        }
    }
    if (H(f54) > 0) H(f54)--;
    poisoned(s);
}
static void pickups(uint32_t s)
{
    float nearest = 10.0f;
    HW(ef4) = 0x3f800000u;
    H(dc0) = -1;
    if (W(0x57fd08u) == 0) return;
    for (uint32_t i = 0; i != W(0x57fd08u); i++) {
        const uint32_t it = 0x9cd2808u + 128 * i, kind = W(it + 0x28);
        if (kind == ~0u || I(it + 0x38) == 2 || (kind <= 3 && STONES(5) != -1)) continue;
        const ld dx = (ld)F(it) - X, dy = (ld)F(it + 4) - Y, dz = (ld)F(it + 8) - Z, d = x87_fsqrt(dz * dz + dy * dy + dx * dx);
        const float d_ = (float)d;
        if (!(d < 2.5f) || !(d_ < nearest)) continue;
        if (kind < 4 || kind > 6) { H(dc0) = (int32_t)i; nearest = d_; continue; }
        const int32_t money = kind == 4 ? 100 : kind == 5 ? 50 : 10;
        I(s + 0x20) += money;
        if (I(s + 0x20) > 9999999) I(s + 0x20) = 9999999;
        gc5(0x4717e9, 0x446a20u, HW(d90), HW(d94), HW(d98), (uint32_t)money, 2);
        se(0x4717f3, 0x14c);
        I(it + 0x28) = -1;
    }
    if (H(dc0) != -1 && H(f0c) != 0) { gc0(0x471826, 0x46e9d0u); H(dc0) = -1; }
}

/* ---- by what she does ---- */
static int32_t any_weapon(void) { return HB(f1b) || HB(f1c) || HB(f1d) || HB(f1f) || HB(f20) || HB(f1a) || HB(f19); }
static void charging(void)                           /* the button held: after a second the blow of what she wears */
{
    char b[256];
    if (HELD & 0x10) {
        if (!any_weapon()) return;
        if (++CHARGE == 10) se(0x471c7f, 0x173);
        if (CHARGE >= 10) puff(0x471cbc, 0, HW(d90), bits((ld)Y + 2.0f), HW(d98), 99, 0x3d4ccccdu, 1);
        if (CHARGE == 60) { se(0x471cd8, 0x161); puff(0x471cfb, 0, HW(d90), HW(c10), HW(d98), 98, 0x3f800000u, 3); }
        H(ec0) = 1;
        return;
    }
    if (H(ec0) != 0 && CHARGE >= 60) {
        gc3(0x471d9d, 0x4c238fu, P(b), 0x52d3b8u, (uint32_t)CHARGE);   /* "GOOOO:%d  " */
        dbg_text_put(40, 27, b);
        SINCE = 0;
        H(eec) = 0;
        if (HB(f1b)) DOING = 20;
        if (HB(f1c)) DOING = 21;
        if (HB(f1d)) DOING = 22;
        if (HB(f20)) DOING = 27;
        if (HB(f1a)) DOING = 25;
        if (HB(f19)) DOING = 24;
        if (HB(f1f)) DOING = 26;
        SAFE = 8;
    }
    H(ec0) = 0;
    CHARGE = 0;
}
static uint32_t walks(void)                          /* -> her pose */
{
    uint32_t n = CHARGE > 60 || (DOING >= 20 && DOING <= 27) ? 17 : 0;
    if (HELD & 0xf) {
        gc0(0x471f4b, 0x44b6a0u);
        float k = 0.10000000149011612f;
        if (I(SCENE + 0x1b24) != 0 && H(f08) == 0) k = 0.019999999552965164f;
        if (Y > FLOOR) k = 0.029999999329447746f;
        else if (absl_(HF(e34)) < 0.5f) k = 0.0010000000474974513f;                     /* too steep */
        pushed_more(k);
        n = 2;
    }
    if (Y > FLOOR) return VY < 0.0f ? 5 : 3;
    if (HF(e3c) != -100.0f) {
        const int32_t how = I(0x5e1520u + 152u * HW(e40) + 3112992u * HW(e44));
        if (how == 1 || how == 2) n = 5;
        if (how == 0 && absl_(HF(e34)) < 0.05000000074505806f) n = 5;
    }
    return n;
}
static int32_t sister_free(void)                     /* her sister can be sent: nobody to fight is near */
{
    const int32_t m = I(0x9b272a8u), town = m == 0 || m == 1;
    H(eec) = 0;
    I(0x9e88798u) = town;
    if (HB(f21) == 0 || MODE != 0 || town) return 0;
    int32_t free_ = 1;
    for (int32_t i = 0; i != 128; i++) {
        const uint32_t e = ACTOR(i);
        if (I(e + 0x424) == 0 || I(e + 0xab4) != 0 || I(e + 0xab8) != 0 || I(e + 0xabc) != 0) continue;
        const ld dx = (ld)F(e + 0x3ec) - X, dy = (ld)F(e + 0x3f0) - Y, dz = (ld)F(e + 0x3f4) - Z;
        if (x87_fsqrt(dz * dz + dy * dy + dx * dx) < 20.0f) free_ = 0;
    }
    return free_;
}
static void idle(void)
{
    char b[256];
    if (I(0x9b273ecu) > 0) {
        if (DODGE < 1) pose(0x471a8e, HER, Y > FLOOR ? (VY < 0.0f ? 5 : 3) : 0);
        return;
    }
    gc3(0x471be3, 0x4c238fu, P(b), 0x52d3c4u, (uint32_t)CHARGE);   /* "CG:%d  " */
    dbg_text_put(40, 26, b);
    charging();
    if (DODGE != 0) { if (DODGE >= 1) return; }
    else if ((GROUNDED || H(f00) != 0) && H(f58) == 0 && (HELD & 0xf) != 0 && (PRESSED & 0x30) == 0x30) { DODGE = 1; return; }
    faces();
    pose(0x4720ad, HER, walks());
    if (GROUNDED) JUMP = 0; else if (JUMP > 0) JUMP++;
    if (PRESSED & 0x20) {
        if (GROUNDED) {
            if (H(f58) == 0) {
                JUMP = 1;
                se(0x47210e, 0x158);
                VY = 0.6000000238418579f;
                pose(0x472124, HER, 3);
                gc0(0x47212c, 0x44b640u);
            }
        } else if (H(f00) != 0) JUMP = 1;
    }
    if ((PRESSED & 0x10) == 0 || H(f58) != 0) return;
    if (JUMP > 0 && JUMP < 5) { DODGE = 1; return; }
    if (H(dc0) != -1) {                              /* what lies there first */
        if (I(0x9cd2830u + 128 * HW(dc0)) == -1) return;
        pose(0x47219b, HER, 14);
        DOING = 11; SINCE = 0;
        return;
    }
    const int32_t send = sister_free();
    if (LIGHT >= 60) {
        if (THROW != 0) return;
        FACING = -VIEW;
        THROW = 30;
        SINCE = 0; DOING = 4;
    } else if (send) { DOING = 12; SINCE = 0; H(ed8) = 0; AIM = -1; }
    else if (HB(f1d)) DOING = GROUNDED ? 7 : 8;
    else { DOING = GROUNDED ? (HB(f1e) ? 5 : 2) : (HB(f1e) ? 5 : 4); SINCE = 0; LINKS = 0; }
}
static void spin_up(void)                            /* 20 */
{
    SINCE++;
    SPLASH(0x4723d7, 0x4723e1, 0x472445);
    pose(0x47245e, HER, 8);
    if (SINCE == 5) { gc0(0x472470, 0x471210u); se(0x47247a, 0x157); shot(0x472488, 62); se(0x472492, 0x175); }
    if (SINCE < 30) {
        const ld sn = x87_fsin(FACING), cs = x87_fcos(FACING);
        const float cs_ = (float)cs;
        VX = (float)(sn * 0.5f); VZ = (float)(cs * 0.5f);
        const uint32_t x = bits(sn * 3.0f + X), y = bits((ld)Y + 1.5f), z = bits((ld)cs_ * 3.0f + Z);
        if (SINCE & 1) puff(0x472527, 0, x, y, z, 5, 0x3f000000u, 1);
        puff(0x472540, HER, x, y, z, 115, 0x3e99999au, 2);
    }
    if (SINCE >= 35) rests();
}
static void leap_blow(void)                          /* 22 */
{
    if (++SINCE == 1 && WET == 1) splash(0x4725b6, 0x4725c0, 0x472625);
    if (SINCE < 10) {
        if (SINCE == 1) { VY = 0.5f; gc0(0x47265e, 0x471210u); se(0x472668, 0x157); se(0x472672, 0x175); }
        pushed(0.30000001192092896f);
    }
    if (SINCE < 15) { pose(0x4726b9, HER, 0); pose(0x4726c5, HER, 8); }
    if (SINCE >= 10 && GROUNDED) { shot(0x4726fa, 65); DOING = 9; SINCE = 20; return; }
    if (SINCE >= 50) rests();
}
static int32_t struck_down(int32_t k)                /* the actors' shots the thrust puts out */
{
    switch (k) { case 0x01: case 0x0a: case 0x0e: case 0x14: case 0x1c: case 0x1d: case 0x1e: case 0x21: case 0x24: case 0x25: case 0x28: case 0x2a: case 0x2b: case 0x2e: case 0x2f: case 0x30: case 0x31: case 0x32: case 0x36: case 0x37: case 0x38: case 0x39: case 0x3a: case 0x3b: case 0x3d: return 1; }
    return 0;
}
static void thrust(void)                             /* 24 .. 27 */
{
    const int32_t k = DOING;
    if (++SINCE == 1) {
        if (WET == 1) splash(0x473e14, 0x473e1e, 0x473e82);
        if (GROUNDED) VY = 0.20000000298023224f;
        gc0(0x473eb9, 0x471210u); se(0x473ec3, 0x157); se(0x473ecd, 0x175);
    }
    if (k == 26) {
        if (SINCE < 20) {
            const uint32_t z = bits(x87_fcos(FACING) * 3.0f + Z), y = bits((ld)Y + 1.5f);
            puff(0x473f40, HER, bits(x87_fsin(FACING) * 3.0f + X), y, z, 119, 0x3e99999au, 2);
            pushed(0.5f);
            for (uint32_t q = 0x9cb0008u; q != 0x9cd2808u; q += 276) {
                if (!struck_down(I(q))) continue;
                const uint32_t qx = W(q + 0x58), qy = W(q + 0x5c), qz = W(q + 0x60);
                const ld dx = (ld)X - F(q + 0x58), dy = (ld)Y + 1.5f - F(q + 0x5c), dz = (ld)Z - F(q + 0x60);
                if (!(x87_fsqrt(dz * dz + dy * dy + dx * dx) < 6.0f)) continue;
                I(q) = 0;
                puff(0x47400a, 0, qx, qy, qz, 1, 0x3dcccccdu, 1);
            }
        }
    } else if (SINCE < 10) pushed(0.30000001192092896f);
    if (SINCE < 5) { pose(0x47406d, HER, 0); pose(0x474079, HER, 8); }
    if (SINCE == 5) shot(0x4740b8, DOING == 25 ? 66 : DOING == 26 ? 68 : DOING == 24 ? 67 : 69);
    if (SINCE >= 40) rests();
}
static void whirl(void)                              /* 21 */
{
    SINCE++;
    SPLASH(0x472791, 0x47279b, 0x4727ff);
    pose(0x472818, HER, 6);
    if (SINCE == 5) {
        gc0(0x47282a, 0x471210u); se(0x472834, 0x157); shot(0x472842, 63); se(0x47284c, 0x175);
        VY = 0.30000001192092896f;
        pushed(0.30000001192092896f);
    }
    if (SINCE >= 5 && SINCE < 20) FACING = (float)((ld)FACING + 0.41887903213500977f);
    if (SINCE >= 35) rests();
}
static void casts_line(void)                         /* 12: her sister comes before her, the view turns to the water */
{
    if (++H(ed8) < 4) { if (GROUNDED || H(f00) != 0) rolls(); return; }
    ld a = -(ld)FACING;
    LOOK = (float)a;
    if (a < -PI) { while (a < -PI) a += 6.2831854820251465f; LOOK = (float)a; }
    if (a > PI) { while (a > PI) a -= 6.2831854820251465f; LOOK = (float)a; }
    const float low = (float)((ld)Y - 5.0f), y = FLOOR < low ? low : FLOOR, b = -VIEW;
    int32_t t = SINCE;
    const float dx = (float)((ld)X - x87_fcos(b) - FX), dy = (float)(x87_fsin((ld)TICK * 0.03999999910593033f) * 0.20000000298023224f + y + 3.0f - FY);
    const float dz = (float)(x87_fsin(b) + Z - FZ);
    if (x87_fsqrt((ld)dz * dz + (ld)dy * dy + (ld)dx * dx) > 1.0f && t <= 0) {
        SINCE = --t;
        if (t < -10) rests();
        FX = (float)((ld)dx * 0.20000000298023224f + FX); FY = (float)((ld)dy * 0.20000000298023224f + FY); FZ = (float)((ld)dz * 0.20000000298023224f + FZ);
        return;
    }
    const ld off = absl_((ld)VIEW - a);
    if (off > 0.03141592815518379f && off < 6.251769542694092f) { VIEW = turned(0x472af3, VIEW, LOOK, 0x3e00adfdu); return; }
    SINCE = (t < 0 ? 0 : t) + 1;
    pose(0x472b1c, FAIRY, 8);
    gc1(0x472b28, 0x46f060u, (uint32_t)SINCE);
}
/* the line: ten points from the rod (0) to the float (9), where they are and how they move */
#define ROPE(i) (0x9c48c50u + 12u * (uint32_t)(i))
#define ROPE_V(i) (0x9c48cc8u + 12u * (uint32_t)(i))
static float along(uint32_t end, uint32_t from, int32_t i) { return (float)(((ld)F(end) - F(from)) * i * 0.1111111119389534f + F(from)); }
static void line_straight(void)
{
    for (int32_t i = 1; i != 10; i++) for (uint32_t k = 0; k != 12; k += 4) F(ROPE(i) + k) = along(ROPE(9) + k, ROPE(0) + k, i);
}
static void line_end(float high) { HW(cbc) = HW(c1c); HF(cc0) = (float)((ld)FY + high); HW(cc4) = HW(c24); }
static void bite_speed(uint32_t from)                /* the fish's strength; a late answer (fewer than 10 ticks left) eases it */
{
    W(0x9c48d54u) = W(from);
    if (HB(d49) < 10) HF(d54) = (float)(((ld)HB(d49) * 0.019999999552965164f + 0.800000011920929f) * HF(d54));
}
static void fish_called(void)                        /* what lives in this water */
{
    const int32_t u = ftol(256.0f - (ld)FX * 0.5f), v = ftol(256.0f - (ld)FZ * 0.5f);
    if (u < 0 || u >= 512 || v < 0 || v >= 512) return;
    const int32_t m = B(0x9e0f1a8u + (uint32_t)(512 * v + u)) - 1;
    if (m < 0) return;
    for (int32_t i = 0; i != 5; i++) {
        const int32_t fish = I(0x5dfcccu + 4 * (uint32_t)(5 * (3 * KIND + m) + i));
        if (fish != -1) gc4(0x472bfc, 0x443960u, HW(c1c), HW(c20), HW(c24), (uint32_t)fish);
    }
}
static void waits_bite(void)                         /* 14 */
{
    SISTER = 2;
    if (++SINCE == 1) fish_called();
    if (H(d44) > 0) H(d44)--;
    if (HB(d48) == 0) { if (H(d40) > 0) { H(d40)--; H(d44) = 10; } }
    else if (H(d40) > 8) { H(d40)--; H(d44) = 10; }
    else if (HB(d49) > 0) {
        HB(d49)--;
        H(d44) = 30;
        if (OK_PRESSED) {
            SINCE = 0; DOING = 15;
            se(0x472cb0, 0x161);
            const uint32_t r = FISH, card = CARD(W(r + 0x2c));
            I(r + 0x44) = 3;
            HW(d68) = W(card + 0x18);
            bite_speed(card + 0x1c);
        }
    } else {
        if (H(d40) > 0) H(d40)--; else HB(d48) = 0;
        if (I(FISH + 0x44) == 1) I(FISH + 0x44) = 2;
    }
    if (HF(c48) != 1000.0f) {                        /* the water's height: the float rides on it */
        const int32_t c = H(d40);
        if (HB(d48) == 0) {
            const int32_t jerk = c < 16 && c > 0;
            if (jerk) FY = (float)((ld)HF(c48) - 0.800000011920929f + x87_fsin((ld)(c - 16) * 0.19634954631328583f) * 0.03999999910593033f);
            else FY = (float)((ld)HF(c48) - 0.800000011920929f + x87_fsin((ld)SINCE * 0.10000000149011612f) * 0.009999999776482582f);
            pose(0x472e11, FAIRY, jerk ? 9 : 8);
            if (H(d40) == 16) puff(0x472e41, 0, HW(c1c), HW(c48), HW(c24), 17, 0x3e99999au, 1);
        } else {
            pose(0x472e52, FAIRY, 9);
            FY = (float)((ld)HF(c48) - 0.800000011920929f - x87_fsin((ld)H(d40) * 0.19634954631328583f) * 0.25f);
        }
        const ld a = (ld)VIEW + 0.6283185482025146f;
        W(0x9b27598u) = HW(c44); W(0x9b2759cu) = HW(c48); W(0x9b275a0u) = HW(c4c);
        VIEW_SET = 1;
        H(bc8) = 4;
        HW(db8) = 0x3f400000u;
        F(0x9b27580u) = (float)(x87_fsin(a) * F(0x527498u) + FX);
        F(0x9b27584u) = (float)((ld)HF(c48) + F(0x5274a0u) + 5.0f);
        F(0x9b27588u) = (float)((ld)FZ - x87_fcos(a) * F(0x527498u));
    }
    line_end(1.0f);
    if (DOING == 14 && SINCE >= 35 && OK_PRESSED) {
        SINCE = 0;
        if (H(d44) > 0) DOING = 17;
        else { HW(db8) = 0x3f800000u; DOING = 0; gc0(0x472f84, 0x40d2c0u); VIEW_SET = 0; }
    }
    H(d8c) = 0; H(d7c) = 100; H(d80) = 100; H(d6c) = 0; HF(d50) = 0.0f; H(d78) = 0;
    for (int32_t i = 1; i != 9; i++) {               /* the line hangs in a screw */
        const ld a = (ld)i * 0.30000001192092896f * PI + FACING;
        const uint32_t r = ROPE(i);
        F(r) = (float)(x87_fcos(a) * 0.5f + ((ld)HF(cbc) - HF(c50)) * i * 0.1111111119389534f + HF(c50));
        F(r + 4) = along(0x9c48cc0u, 0x9c48c54u, i);
        F(r + 8) = (float)(x87_fsin(a) * 0.5f + ((ld)HF(cc4) - HF(c58)) * i * 0.1111111119389534f + HF(c58));
    }
}
static void water_jumps(uint32_t ring, uint32_t drop, uint32_t sound, uint32_t id, uint32_t size, uint32_t n)
{
    puff(ring, 0, HW(c1c), HW(c48), HW(c24), 145, size, n);
    const uint32_t s = bits((ld)rand01() * 0.10000000149011612f + 0.30000001192092896f), z = bits(((ld)rand01() - 0.5f) * 0.30000001192092896f + FZ);
    puff(drop, 0, bits(((ld)rand01() - 0.5f) * 0.30000001192092896f + FX), HW(c48), z, 17, s, 1);
    se(sound, id);
}
static void pull_lands(void)                         /* what her pull takes off the fish */
{
    const int32_t hold = H(d58), off = H(d64) < 0 ? -H(d64) : H(d64);
    float hurt = (float)((1.0f - x87_fcos((ld)hold * 0.015707964077591896f)) * 80.0f);
    H(d6c) = 3;
    if (hold > 99) hurt = 100.0f;
    if (off > H(d68) / 2) hurt = 0.0f;
    else { const ld half = (ld)H(d68) * 0.5f; hurt = (float)((half - off) / half * hurt); }
    const int32_t n = ftol(hurt);
    H(d80) -= n;
    if (H(d80) < 0) H(d80) = 0;
    gc5(0x473389, 0x4469b0u, HW(c1c), HW(c20), HW(c24), (uint32_t)n, 0);
    if (hurt == 0.0f) { SINCE = 0; DOING = 18; }
}
static void next_round(uint32_t r, uint32_t card)
{
    const float y = (float)((ld)HF(c48) - 1.0f);
    const ld at = ((ld)rand01() - 0.5f) * 0.20000000298023224f + y;
    H(d6c)++;
    FY = (float)at;
    if (H(d6c) != 60) return;
    H(d78)++;
    if (H(d80) == 0) {                               /* caught */
        const int32_t least = I(card + 0x10), most = I(card + 0x14);
        VIEW_SET = 0;
        SINCE = 0; DOING = 16;
        H(d88) = most > least ? (int32_t)((uint32_t)crt_rand() % (uint32_t)(most - least)) + least : least;
        I(r + 0x44) = 4;
        HF(c28) = 0.0f; HF(c2c) = 0.0f; HF(c30) = 0.0f;
    } else if (H(d78) == 3) { SINCE = 0; DOING = 18; }
    else {
        H(d6c) = 0; HF(d50) = 0.0f;
        FY = y;
        bite_speed(card + 0x1c + 4 * HW(d78));
        H(d64) = 0; H(d58) = 0;
    }
}
static void reels(void)                              /* 15: the gauge runs out and back; two presses */
{
    const uint32_t r = FISH, card = CARD(W(r + 0x2c));
    SISTER = 2;
    VIEW_SET = 1;
    if (++SINCE == 1) se(0x4730b1, 0x1db);
    if (SINCE % 8 == 0) water_jumps(0x4730f3, 0x473150, 0x47315a, 0x141, 0x3e99999au, 4);
    pose(0x473169, FAIRY, 9);
    const int32_t el = I(card + 4), rod = HB(f21);
    const float k = rod == 2 ? 0.8999999761581421f : (rod == 3 && el <= 1) || (rod == 4 && el >= 2) ? 0.800000011920929f : 1.0f;
    if (H(d6c) == 0) {
        HF(d50) = (float)((ld)HF(d54) * k + HF(d50));
        if (!(HF(d50) < 100.0f)) { HF(d50) = 100.0f; H(d6c) = 1; }
    } else if (H(d6c) == 1) {
        HF(d50) = (float)((ld)HF(d50) - (ld)HF(d54) * k);
        if (H(d58) == 0) { if (!(HF(d50) > 0.0f)) { HF(d50) = 0.0f; H(d6c) = 0; } }
        else if (!(HF(d50) > -18.0f)) { HF(d50) = -18.0f; H(d6c) = 2; H(d64) = -18; }
    }
    const int32_t phase = H(d6c);
    if (H(d5c) > 0) H(d5c)--;
    if (H(d60) > 0) H(d60)--;
    if (phase == 0 || phase == 1) {
        if (H(d58) == 0) {
            if (HF(d50) != 0.0f && OK_PRESSED) {
                if (HF(d50) > 99.0f) { H(d5c) = 30; H(d58) = 100; se(0x4735af, 0x17b); }
                else { H(d58) = ftol(HF(d50)); se(0x4735d1, 0x145); }
            }
        } else if (H(d64) == 0 && OK_PRESSED) {
            const int32_t just = (HF(d50) > -1.0f && HF(d50) < 1.0f) || HF(d50) == 0.0f;
            if (just) { if (HF(d50) != 0.0f) HF(d50) = 0.0f; H(d60) = 30; }
            se(0x473661, just ? 0x17b : 0x145);
            H(d64) = ftol(HF(d50));
            H(d6c) = 2;
        }
    } else if (phase == 2) pull_lands();
    else next_round(r, card);
    FX = (float)(((ld)rand01() - 0.5f) * 0.5f + HF(c44));
    FZ = (float)(((ld)rand01() - 0.5f) * 0.5f + HF(c4c));
    line_end(1.2999999523162842f);
    line_straight();
}
static void fish_up(uint32_t s)                      /* what she says of it; the book */
{
    const uint32_t r = FISH;
    gc2(0x473be7, 0x46ec70u, W(r + 0x2c) + 60, ~0u);
    const uint32_t k = W(r + 0x2c);
    if (k == 4 || k == 10) se(0x473c6b, crt_rand() & 1 ? 0x1fd : 0x210);
    else if (I(s + 0x3cc8 + 4 * k) < H(d88)) { I(s + 0x3cc8 + 4 * k) = H(d88); H(d8c) = 1; se(0x473c25, 0x1e8); }
    else if (crt_rand() & 1) se(0x473c3d, 0x20e);
    else se(0x473c4c, 0x203);
    const uint32_t count = s + 0x3e58 + 4 * W(r + 0x2c);
    if (++I(count) > 99) I(count) = 99;
}
static void lands_fish(uint32_t s)                   /* 16 */
{
    const ld a = (ld)FACING + 1.5707963705062866f, sn = x87_fsin(a), cs = x87_fcos((float)a);
    const float cs_ = (float)cs;
    HF(c54) = (float)((ld)Y + 4.0f);
    SINCE++;
    SISTER = 2;
    HW(db8) = 0x3f800000u;
    HF(c50) = (float)(sn * 2.200000047683716f + X);
    HF(c58) = (float)(cs * 2.200000047683716f + Z);
    if (SINCE == 13) {
        HF(c28) = (float)(sn * 0.800000011920929f); HF(c2c) = 0.5f; HF(c30) = (float)((ld)cs_ * 0.800000011920929f);
        water_jumps(0x473841, 0x47389e, 0x4738a8, 0x142, 0x3f000000u, 12);
    }
    if (SINCE > 30) {
        HF(c28) = (float)(((ld)X - FX) * 0.009999999776482582f + HF(c28));
        HF(c2c) = (float)(((ld)Y + 3.0f - FY) * 0.009999999776482582f + HF(c2c));
        HF(c30) = (float)(((ld)Z - FZ) * 0.009999999776482582f + HF(c30));
    }
    if (SINCE == 1) {
        line_straight();
        for (int32_t i = 1; i != 10; i++) for (uint32_t k = 0; k != 12; k += 4) W(ROPE_V(i) + k) = 0;
    }
    for (int32_t i = 1; i != 10; i++) {              /* a wave runs along it */
        const uint32_t v = ROPE_V(i);
        if (SINCE < i || SINCE >= i + 8) continue;
        const float at = (float)(((ld)i * 0.052000001072883606f + 0.5f) * PI), k = (float)((ld)i * 0.009999999776482582f + 0.001500000013038516f);
        F(v) = (float)(x87_fsin((ld)VIEW + PI - at) * k + F(v));
        F(v + 4) = (float)((ld)i * 0.004999999888241291f + F(v + 4) + 0.03999999910593033f);
        F(v + 8) = (float)((ld)F(v + 8) - x87_fcos((ld)VIEW + PI - at) * k);
    }
    for (int32_t i = 1; i != 10; i++) {
        const uint32_t v = ROPE_V(i), r = ROPE(i);
        float g[32];
        for (uint32_t k = 0; k != 12; k += 4) F(r + k) = (float)((ld)F(v + k) + F(r + k));
        for (uint32_t k = 0; k != 12; k += 4) F(v + k) = (float)((ld)F(v + k) * 0.9800000190734863f);
        F(v + 4) = (float)((ld)F(v + 4) - 0.014999999664723873f);
        if (gc4(0x473abf, 0x42ebd0u, W(r), W(r + 4), W(r + 8), P(g)) == 0) continue;
        if (F(r + 4) < g[7]) F(r + 4) = g[7];
        if (F(r + 4) < g[3]) F(r + 4) = g[3];
    }
    if (SINCE < 60) {
        FX = (float)((ld)HF(c28) * 0.5f + FX); FY = (float)((ld)HF(c2c) * 0.5f + FY); FZ = (float)((ld)HF(c30) * 0.5f + FZ);
        HF(c28) = (float)((ld)HF(c28) * 0.949999988079071f); HF(c2c) = (float)((ld)HF(c2c) * 0.949999988079071f); HF(c30) = (float)((ld)HF(c30) * 0.949999988079071f);
    }
    line_end(1.2999999523162842f);
    if (SINCE == 60) fish_up(s);
    pose(0x473cae, FAIRY, 10);
    const int32_t k = I(FISH + 0x2c);
    pose(0x473cfb, HER, SINCE < 56 ? 10 : k == 4 || k == 10 ? 16 : 15);
    if (SINCE < 120 || !OK_PRESSED) return;
    gc1(0x473d20, 0x407140u, 1);
    gc0(0x473d25, 0x40d2c0u);
    SISTER = 0;
    rests();
    pose(0x473d41, HER, 0);
}
static void fish_gone(void)                          /* 17, 18 */
{
    if (++SINCE == 1) se(0x473d7f, crt_rand() & 1 ? 0x1fd : 0x210);
    SISTER = 2;
    pose(0x473d98, FAIRY, 9);
    if (SINCE != 80) return;
    HW(db8) = 0x3f800000u;
    rests();
    gc0(0x473dc4, 0x40d2c0u);
    VIEW_SET = 0;
}
static void axe(void)                                /* 7 on the ground, 8 in the air, 9 landed */
{
    const int32_t k = DOING;
    SINCE++;
    SPLASH(0x474112, 0x47411c, 0x474180);
    pose(0x474199, HER, 8);
    if (SINCE < 10 && k == 7 && GROUNDED) { if (SINCE == 1) VY = 0.30000001192092896f; pushed(0.20000000298023224f); }
    if (SINCE == 5) {
        gc0(0x474205, 0x44b610u);
        if (ALONE_B != 0) { static const uint16_t say[3] = { 0x270, 0x28e, 0x260 }; se(0x474254, say[(uint32_t)crt_rand() % 3u]); }
        else se(0x474254, crt_rand() & 1 ? 0x25b : 0x25c);
        se(0x474261, 0x157);
    }
    if (((k == 7 && GROUNDED) || (k == 8 && H(f00) != 0)) && SINCE <= 4 && rolls()) return;
    if ((k == 7 || k == 8) && SINCE >= 10 && GROUNDED) {
        const uint32_t x = bits(x87_fsin(FACING) * 3.0f + X), z = bits(x87_fcos(FACING) * 3.0f + Z);
        puff(0x474342, 0, x, HW(d94), z, 64, 0x3e4ccccdu, 1);
        puff(0x474359, 0, x, HW(d94), z, 54, 0x3ecccccdu, 64);
        shot(0x474367, 25);
        gc4(0x47437a, 0x446a90u, 8, 4, 4, 0x3f000000u);
        DOING = 9;
    }
    if (SINCE >= 35) rests();
}
static void heavy_cry(void)
{
    static const uint16_t b[3] = { 0x270, 0x28e, 0x260 }, a[3] = { 0x1fe, 0x1ff, 0x200 };
    if (H(eec) != 0) se(0x474705, (ALONE_B != 0 ? b : a)[(uint32_t)crt_rand() % 3u]);
    else if (ALONE_B != 0) se(0x474705, crt_rand() & 1 ? 0x26e : 0x26f);
    else se(0x474705, H(f60) != 0 ? 0x1f2 : 0x1f7);
}
static void third_blow(void)                         /* 4 */
{
    SINCE++;
    SPLASH(0x4743d8, 0x4743e2, 0x474447);
    if (LIGHT >= 60 && SINCE < 7 && rolls()) faces();
    pose(0x47451c, HER, 8);
    if (SINCE < 10 && DOING == 4 && GROUNDED) { if (SINCE == 1) VY = 0.20000000298023224f; pushed(0.20000000298023224f); }
    if (DOING == 4 ? SINCE <= 4 : DOING != 0) {
        if (DOING == 4 && H(f00) != 0 && rolls()) return;
        if (SINCE == 4 && (H(f30) > (int32_t)((uint32_t)crt_rand() % 100u) || I(0x9b273c8u) != 0)) {   /* a great one */
            H(eec) = 1;
            SAFE = 8;
            se(0x474608, 0x156);
            HIT_STOP = 30;
            puff(0x474640, 0, HW(d90), bits((ld)Y + 3.0f), HW(d98), 44, 0x3f800000u, 1);
        }
    }
    if (SINCE == 5) { se(0x474662, 0x157); heavy_cry(); shot(0x474724, DOING == 4 ? 4 : 22); }
    if (SINCE >= (DOING == 4 ? 35 : 25)) rests();
}
static void second_blow(void)                        /* 3, 6 */
{
    SINCE++;
    SPLASH(0x4747b5, 0x4747bf, 0x474823);
    pose(0x47483c, HER, 7);
    if (SINCE < 10) pushed(HB(f1e) ? 0.10000000149011612f : 0.20000000298023224f);
    if (SINCE == 4) { se(0x474892, 0x157); se(0x4748be, ALONE_B != 0 ? 0x26d : H(f60) != 0 ? 0x1ef : 0x1f1); shot(0x4748cf, 3); }
    if (SINCE > 8 && (PRESSED & 0x10)) LINKS |= 1;
    if (DOING == 6) { if (SINCE > 14 && LINKS == 3) { LINKS = 0; DOING = 2; SINCE = 0; return; } }
    else if (SINCE > 16 && LINKS == 3) { LINKS = 0; DOING = 4; SINCE = 0; return; }
    if (SINCE == 30) rests();
}
static void first_blow(void)                         /* 2, 5 */
{
    SINCE++;
    pose(0x474980, HER, 6);
    SPLASH(0x4749c2, 0x4749cc, 0x474a30);
    if (!(SINCE < 7 && rolls())) {
        if (SINCE == 8) {
            se(0x474a81, 0x157);
            H(f60) = crt_rand() & 1;
            se(0x474ab6, ALONE_B != 0 ? 0x26c : H(f60) != 0 ? 0x1ee : 0x21e);
            shot(0x474ac7, 2);
            gc0(0x474acf, 0x44b610u);
        }
        if (DOING == 2 && HB(f1e) && SINCE < 10) pushed(0.10000000149011612f);
        if (SINCE > 8 && (PRESSED & 0x10)) LINKS |= 1;
        if (LINKS == 3 && SINCE > (DOING == 5 ? 14 : 16)) { LINKS = 0; H(eec) = 0; DOING = DOING == 5 ? 6 : 3; SINCE = 0; }
    }
    if (SINCE == (LINKS & 2 ? 30 : 20)) rests();
}
static void acts(uint32_t s)
{
    switch (DOING) {
    case 1:                                          /* knocked down */
        VIEW_SET = 0;
        gc0(0x471903, 0x40d2c0u);
        DODGE = 0;
        if (H(e28) > 0) H(e28)--;
        else if (HP > 0.0f) rests();
        return;
    case 11:                                         /* bends down for it */
        if (++SINCE == 6 && H(dc0) != -1) gc0(0x47196e, 0x46e9d0u);
        if (SINCE >= 12) rests();
        return;
    }
    if (H(ecc) != 0) {                               /* slides */
        pose(0x4719ac, HER, 5);
        if (GROUNDED && TICK % 4 == 0) scattered(0x471a33, 0.5f, bits((ld)Y + 0.20000000298023224f), 43, 0x3e19999au);
        return;
    }
    switch (DOING) {
    case 0: idle(); break;
    case 2: case 5: first_blow(); break;
    case 3: case 6: second_blow(); break;
    case 4: third_blow(); break;
    case 7: case 8: case 9: axe(); break;
    case 12: casts_line(); break;
    case 14: waits_bite(); break;
    case 15: reels(); break;
    case 16: lands_fish(s); break;
    case 17: case 18: fish_gone(); break;
    case 20: spin_up(); break;
    case 21: whirl(); break;
    case 22: leap_blow(); break;
    case 24: case 25: case 26: case 27: thrust(); break;
    }
}

/* ---- her step ---- */
static void carried(void)                            /* a turning floor, the wind */
{
    if (F(0x9b27454u) != 0.0f) {
        const ld a = x87_fpatan(X, Z) + F(0x9b27454u);
        const float l = (float)x87_fsqrt((ld)Z * Z + (ld)X * X), z = (float)(x87_fcos(a) * l - Z);
        VX = (float)(x87_fsin(a) * l - X + VX);
        VZ = (float)((ld)VZ + z);
    }
    if (I(0x9b27458u) > 0) {
        I(0x9b27458u)--;
        VX = (float)(x87_fsin(F(0x9b2745cu)) * 0.10000000149011612f + VX);
        VZ = (float)(x87_fcos(F(0x9b2745cu)) * 0.10000000149011612f + VZ);
    }
}
static void no_faster(void)
{
    const ld v = x87_fsqrt((ld)VX * VX + (ld)VZ * VZ);
    ld most = SCRIPT_PAD == -1 ? (ld)HF(efc) + 0.30000001192092896f : (ld)0.30000001192092896f;
    if (H(e1c) != 0) { if (HB(e24) & 2) most += 0.06000000238418579f; else if (HB(e24) & 1) most += 0.030000001192092896f; }
    if (DOING == 1 || DOING == 20 || DOING == 26) most = 0.5f;
    if (WET == 1 && H(f04) == 0) {
        ld deep = (ld)F(WATER) - Y;
        if (deep > 1.0f) deep = 1.0f; else if (deep < 0.0f) deep = 0.0f;
        most = 0.30000001192092896f - deep * 0.10000000149011612f;
    }
    if (v < most) return;
    VX = (float)((ld)VX * most / v);
    VZ = (float)((ld)VZ * most / v);
}
static int32_t eighth(ld a) { return ftol((a + 0.39269909262657166f) * 1.2732394933700562f + 8.0f) & 7; }
static void sides(void)                              /* which of eight sides of each is seen */
{
    const int32_t d = eighth((ld)FACING + VIEW);
    H(ba0) = d;
    if (SISTER != 3 && SISTER != 4) H(bc8) = d;
    if (SISTER != 4 && AIM != -1) H(bc8) = 0;
    if (DOING == 16) { H(bc8) = 4; if (SINCE >= 56) H(ba0) = 3; }
    else if (DOING == 14) H(bc8) = 4;
    if ((I(0x9b2741cu) == 1 || I(0x9b2741cu) == 2) && TICKS < 800) { H(ba0) = 4; H(bc8) = 4; }
}
static void dodges(void)
{
    if (DOING == 1) return;
    if (DODGE == 1) { SAFE = 5; VY = 0.20000000298023224f; pose(0x474d51, HER, 5); gc0(0x474d59, 0x44b740u); }
    if (DODGE < 1) return;
    if (DODGE < 15) pushed_more((ld)I(0x9b27604u) * 0.009999999776482582f);
    if (DODGE == 10) se(0x474db4, 0x15a);
    if (DODGE > 10) {
        pose(0x474dd0, HER, 9);
        if (DODGE > 10 && DODGE < 25) {
            if (WET == 1) scattered(0x474e96, 1.5f, W(WATER), 145, bits((ld)rand01() * 0.20000000298023224f + 0.10000000149011612f));
            else scattered(0x474e96, 0.5f, bits((ld)Y + 0.20000000298023224f), 43, 0x3e19999au);
        }
    }
    if (++DODGE >= I(0x9b27600u)) DODGE = 0;
}
static void steps(void)
{
    const int32_t was = WET;
    gc0(0x474ebf, 0x46ce40u);
    if (WET == 1) {
        if (F(WATER) > Y && VY > 0.0f && !GROUNDED && H(c0c) != 0) { H(c0c) = 0; splash(0x474f48, 0x474f52, 0x474fb6); }
        if (GROUNDED) H(c0c) = 1;
        if (WET == 1 && was == 0 && VY < -0.20000000298023224f) splash(0x47502d, 0x475037, 0x47509b);
    }
    const int32_t k = DOING;
    float keep;
    if (DODGE != 0) keep = 0.9700000286102295f;
    else if (!GROUNDED) keep = 0.9900000095367432f;
    else if ((I(SCENE + 0x1b24) != 0 && H(f08) == 0) || (k >= 2 && k <= 6)) keep = 0.949999988079071f;
    else keep = GROUNDED ? 0.8199999928474426f : 0.9800000190734863f;
    VX = (float)((ld)VX * keep); VZ = (float)((ld)VZ * keep); VY = (float)((ld)VY * 0.949999988079071f);
    if (k >= 13 && k <= 18) SAFE = 5;
    if (k >= 12 && k <= 18) return;
    if ((HELD & 0x80) != 0 && I(0x9b27354u) == 0) {  /* the camera button held: lets go of the aim */
        if (++I(0x9e887a4u) >= 30) { I(0x9e887a4u) = 0; AIM = -1; gc0(0x475244, 0x44b710u); }
    } else I(0x9e887a4u) = 0;
}
static void shown_place(void)
{
    const int32_t u = ftol(256.0f - (ld)X * 0.5f), v = ftol(256.0f - (ld)Z * 0.5f);
    char b[256];
    if (u >= 0 && u < 512 && v >= 0 && v < 512) {
        gc3(0x4752b7, 0x4c238fu, P(b), 0x52d3b0u, B(0x9e0f1a8u + (uint32_t)(512 * v + u)));   /* "F:%d  " */
        dbg_text_put(30, 25, b);
    }
    gc3(0x4752de, 0x4c238fu, P(b), 0x52d3b0u, (uint32_t)u);
    dbg_text_put(30, 26, b);
    gc3(0x475302, 0x4c238fu, P(b), 0x52d3b0u, (uint32_t)v);
    dbg_text_put(30, 27, b);
}

/* ---- her sister's spell ---- */
static void stone_back(uint32_t site, int32_t i)
{
    const uint32_t a[7] = { HER, HW(d90), HW(d94), HW(d98), (uint32_t)CHOSEN(i), 1, 0x3f800000u };
    gcn(site, 0x446880u, 7, a);
}
static void gathers(uint32_t s)
{
    HF(e14) = (float)((ld)HF(e14) + 0.10000000149011612f);
    if (H(e0c) > 0) { H(e0c)++; if (H(e04) >= 2 && H(e10) < 16) H(e10)++; }
    else if (H(e10) > 0) { if (H(e10) < 32) H(e10)++; else H(e10) = 0; }
    if (HP > 0.0f && MODE == 1 && THROW == 0 && ++LIGHT == 1) at_her(0x4753c6, 32, 0x3f800000u, 1);
    if (H(e18) != 0 || !(HP > 0.0f) || MODE != 0) return;
    if ((PRESSED & 0x40) == 0 && ((HELD & 0x40) == 0 || H(e08) <= 0)) { if (H(e04) != 0) H(e18) = 1; return; }
    int32_t n = 0;
    for (int32_t i = 0; i != 6; i++) n += STONES(i) >= 0;
    if (n > 0 || H(e04) > 0) H(e08)++;
    if (n > 0) {
        if (H(e0c) == 0) { H(e0c) = 1; H(e10) = 1; se(0x475475, 0x17b); }
        const int32_t c = H(e04);
        if (c == 0) { CHOSEN(0) = STONES(0); H(e04) = 1; at_her(0x4754b4, 32, 0x3f800000u, 1); }
        else {
            const int32_t need = H(f14) != 0 ? 15 : c == 1 ? 35 : c == 2 ? 40 : c == 3 ? 45 : 30;
            if (H(e08) >= need && c < (int16_t)U16(s + 0x26)) { CHOSEN(c) = STONES(0); H(e0c) = 1; H(e08) = 1; H(e04) = c + 1; se(0x475530, 0x17b); }
        }
    }
    if (H(e08) != 300) return;                       /* held too long: they fall out of her hands */
    if (H(e04) == 1) stone_back(0x475575, 0);
    if (H(e04) == 2) { stone_back(0x4755ac, 0); stone_back(0x4755d7, 1); }
    if (H(e04) == 3) { stone_back(0x475611, 0); stone_back(0x47563c, 1); stone_back(0x475667, 2); }
    if (H(e04) == 4) { stone_back(0x4756a1, 0); stone_back(0x4756cc, 1); stone_back(0x4756f7, 2); stone_back(0x475724, 3); }
    H(e18) = 0; H(e0c) = 0; H(e10) = 0; H(e08) = 0; H(e04) = 0;
    se(0x47574f, 0x15c);
}
static float low_place(void) { const ld v = (ld)Y - 5.0f; return FLOOR < v ? (float)v : FLOOR; }
static void nearer(float x, float y, float z, float k)
{
    FX = (float)(((ld)x - FX) * k + FX); FY = (float)(((ld)y - FY) * k + FY); FZ = (float)(((ld)z - FZ) * k + FZ);
}
static void sister_flies(void)
{
    const float y = low_place(), b = -VIEW;
    const ld bob = (ld)TICK * 0.03999999910593033f;
    const float bob_ = (float)bob, ox = FX, oz = FZ;
    const ld up = x87_fsin(bob) * 0.20000000298023224f + y;
    const float up_ = (float)up;
    float tx = (float)((ld)X - x87_fcos(b)), ty = (float)(up + 3.0f), tz = (float)(x87_fsin(b) + Z);
    if (OVER > 30) {                                 /* she lies there: her sister comes close */
        const ld far_ = x87_fsin((ld)OVER * 0.20000000298023224f) * 0.5f + 1.5f;
        const float a = (float)((ld)b - 1.5707963705062866f);
        H(bc8) = 0;
        tx = (float)((ld)X - x87_fcos(a) * far_); ty = (float)((ld)up_ + 0.10000000149011612f); tz = (float)(x87_fsin(a) * far_ + Z);
    }
    if (SISTER == 1) { FX = tx; FY = ty; FZ = tz; SISTER = 0; }
    else if (SISTER == 2 || SISTER == 3 || SISTER == 4) {}
    else if (MODE == 1) {
        const ld a = 0.7853981852531433f - (ld)VIEW;
        const float z = (float)(x87_fsin(a) * 2.0f + Z);
        FX = (float)(((ld)X - x87_fcos(a) * 2.0f - FX) * 0.30000001192092896f + FX);
        FY = (float)((x87_fsin(bob_) * 0.10000000149011612f + y + 2.5f - FY) * 0.30000001192092896f + FY);
        FZ = (float)(((ld)z - FZ) * 0.30000001192092896f + FZ);
    } else if (H(ef8) != 0) {
        ld k = (ld)(30 - H(ef8)) * 0.05000000074505806f + 0.10000000149011612f;
        if (k > 1.0f) k = 1.0f;
        FX = (float)(((ld)tx - FX) * k + FX); FY = (float)(((ld)ty - 1.0f - FY) * k + FY); FZ = (float)(((ld)tz - FZ) * k + FZ);
    } else nearer(tx, ty, tz, DOING == 12 ? 0.20000000298023224f : 0.10000000149011612f);

    if (I(0x9dbe5b0u) == 0 && (I(0x9b273ccu) != 0 || TICK % 4 == 0) && HF(db0) > 0.0f) {
        const uint32_t z = bits((ld)FZ - x87_fcos(FACING) * 0.4000000059604645f), high = bits((ld)FY + 1.0f);
        puff(0x475a84, 0, bits((ld)FX - x87_fsin(FACING) * 0.4000000059604645f), high, z, ALONE_A != 0 ? 100 : 31, 0x3dcccccdu, 1);
    }
    if (OVER > 60) return;
    uint32_t n;
    if (H(ef8) != 0) { H(bc8) = 2; H(ef8)--; n = 7; }
    else if (SISTER == 2 || SISTER == 3) { SISTER = 0; return; }
    else if (SISTER == 4 || (DOING >= 12 && DOING <= 18)) return;
    else if (MODE == 1) { H(bc8) = 2; n = 7; }
    else if (H(e0c) > 0) n = 6;
    else if (H(e18) > 0) n = 7;
    else {
        const ld dx = (ld)FX - ox, dz = (ld)FZ - oz;
        n = 0;
        if (x87_fsqrt(dz * dz + dx * dx) > 0.10000000149011612f) { H(bc8) = eighth(x87_fpatan(dx, dz) + VIEW); n = 2; }
    }
    pose(0x475bc0, FAIRY, n);
}
static void light_thrown(void)
{
    if (THROW <= 0) return;
    if (--THROW != 20 || DODGE != 0) return;
    const float b = -VIEW;
    HIT_STOP = 4;
    const uint32_t x = bits(x87_fcos(b) * 1.5f + FX), y = bits((ld)FY + 1.5f), z = bits((ld)FZ - x87_fsin(b) * 1.5f);
    if (ALONE_A != 0) {
        puff(0x475c62, 0, x, y, z, 101, 0x3e4ccccdu, 1);
        puff(0x475c74, 0, x, y, z, 101, 0x3e4ccccdu, 1);
        se(0x475c7e, 0x151);
    } else {
        puff(0x475ca5, 0, x, y, z, 2, 0x3e4ccccdu, 1);
        shot(0x475cb3, 44);
        se(0x475cbd, 0x181);
    }
    LIGHT = 0;
    gc0(0x475ccb, 0x4566c0u);
}
static void stone_spent(void)
{
    if (H(e0c) != 4) return;
    const int32_t k = STONES(0);
    if (H(e04) >= 2) {
        const uint32_t z = bits((ld)F(0x9e6dd10u) - 7.5f);
        puff(0x475d4f, 0, bits((ld)F(0x9e6dd08u) + 2.5f), W(0x9e6dd0cu), z, k >= 0 && k <= 3 ? (uint32_t)k + 6 : 0, 0x3e4ccccdu, 1);
    }
    for (int32_t i = 1; i != 6; i++) { STONES(i - 1) = STONES(i); STONES(i) = -1; }
    STONES(5) = -1;
}
static void spell_goes(void)
{
    if (H(e18) > 0 && ++H(e18) == 15) { H(e18) = 0; return; }
    if (H(e18) == 0) return;
    if (H(e0c) <= 30 && (H(e04) != 1 || H(e0c) < 4)) return;
    int32_t spell = I(0x9b275b4u);
    if (spell == -1) {                               /* by the first stone, and how many more are like it */
        const int32_t r = (int32_t)((uint32_t)crt_rand() % 6u), first = CHOSEN(0);
        spell = first >= 0 && first <= 3 ? first : r;
        H(df4) = 0; H(df8) = 0; H(dfc) = 0; H(e00) = 0;
        for (int32_t i = 1; i != H(e04); i++) { if (CHOSEN(i) == first) spell += 4; else I(0x9c48df4u + 4 * (uint32_t)CHOSEN(i))++; }
    }
    gc0(0x475ec6, 0x44b550u);
    const int32_t line = (int32_t)gc2(0x475ece, 0x46fbb0u, (uint32_t)spell, ~0u);
    if (I(0x9c5a954u) == 0 && (I(0x9b272a8u) == -1 || I(0x9b272a8u) == 2) && line != -1) gc2(0x475efb, 0x46ec70u, (uint32_t)line + 2, 45);
    H(e0c) = 0;
    if (H(e04) == 1) H(e10) = 0;
    H(e08) = 0; H(e04) = 0;
}

/* ---- the aim ---- */
static int32_t fishing(void) { return DOING >= 12 && DOING <= 18; }
static int32_t seen(uint32_t site, uint32_t e, float *off) { *off = 0.0f; return gc3(site, 0x46eab0u, e, P(off), 0) != 0; }
static void next_aim(void)
{
    float off;
    if (AIM == -1) {
        gc0(0x475fcc, 0x44b670u);
        const int32_t to = (int32_t)gc0(0x475fd1, 0x470630u);
        if (to == -1) return;
        AIM = to;
        se(0x476074, 0x145);
        return;
    }
    int32_t i = AIM + 1;
    gc0(0x475fe9, 0x44b6e0u);
    for (int32_t n = 0; n != 128; n++, i++) {
        if (i == 128) i = 0;
        if (I(ACTOR(i) + 0x424) == 0 || !seen(0x47601f, ACTOR(i), &off)) continue;
        AIM = i;
        se(0x476074, 0x145);
        return;
    }
}
static void aim_aside(void)                          /* the next one to that side */
{
    const uint8_t way = B(PAD + 5);
    if ((way & 6) == 0) return;
    float best = way & 4 ? 1000.0f : -1000.0f, off;
    int32_t to = -1;
    const int32_t now = AIM;
    for (int32_t i = 0; i != 128; i++) {
        if (i == now || I(ACTOR(i) + 0x424) == 0 || !seen(0x4761a3, ACTOR(i), &off)) continue;
        if (B(PAD + 5) & 4 ? best > off && !(off < 0.0f) : best < off && !(off > 0.0f)) { best = off; to = i; }
    }
    if (to != -1) { AIM = to; se(0x476228, 0x145); }
}
static void keep_aim(void)
{
    if (AIM < 0) return;
    const uint32_t e = ACTOR(AIM);
    if (I(e + 0x424) != 1) { AIM = -1; return; }
    const float dx = (float)((ld)F(e + 0x3ec) - X), dz = (float)((ld)F(e + 0x3f4) - Z);
    if (F(e + 0x440) < -70.0f || (ld)F(e + 0x3f0) - Y < -10.0f) { if (I(0x5249f8u + 100u * W(e + 0x420)) != 1) { AIM = -1; return; } }
    else if (I(e + 0xab4) != 0 || I(e + 0xabc) != 0 || I(e + 0xaa4) > 0) { AIM = -1; return; }
    LOOK = (float)-x87_fpatan(dx, dz);
}
static void aims(void)
{
    const int32_t locked = I(0x9b27354u);
    int32_t tapped = 0;
    if (!fishing()) {
        if ((HELD & 0x80) != 0 && locked == 0) { if (!(HP > 0.0f)) { keep_aim(); return; } I(0x9e887a8u)++; }
        else {
            tapped = I(0x9e887a8u) > 0 && I(0x9e887a8u) < 15;
            I(0x9e887a8u) = 0;
            if (locked == 1) AIM = 0;
        }
    }
    if (!(HP > 0.0f)) { keep_aim(); return; }
    if (tapped) next_aim();
    if ((HELD & 0x80) != 0 && I(0x9b27354u) == 0 && AIM == -1) LOOK = turned(0x4760bb, LOOK, -FACING, 0x3d1a6a63u);   /* behind her */
    if (AIM != -1) { aim_aside(); keep_aim(); return; }
    if (fishing()) return;
    if (B(PAD + 1) & 4) LOOK = (float)((ld)LOOK + 0.05000000074505806f);
    if (B(PAD + 1) & 2) LOOK = (float)((ld)LOOK - 0.05000000074505806f);
}

static void footsteps(void)
{
    if (!GROUNDED) return;
    const ld v = x87_fsqrt((ld)VX * VX + (ld)VZ * VZ);
    const int32_t t = TICK;
    if (WET == 1) {
        const int32_t still = I(SCENE + 0x1b34);
        H(ec4)++;
        if (v > 0.15000000596046448f) {
            if (still == 0 && (t & 7) == 0) scattered(0x476471, 1.5f, W(WATER), 17, bits((ld)rand01() * 0.30000001192092896f + 0.800000011920929f));
            if ((TICK & 15) == 0) se(0x476487, 0x141);
            if ((TICK & 1) == 0) return;
            scattered(0x4764fa, 1.5f, W(WATER), 145, bits((ld)rand01() * 0.20000000298023224f + 0.10000000149011612f));
            if (I(SCENE + 0x1b34) == 0) scattered(0x47656b, 2.5f, W(WATER), 17, bits((ld)rand01() * 0.10000000149011612f + 0.20000000298023224f));
        } else if ((t & 15) == 0 && still == 0) puff(0x4765c4, 0, HW(d90), W(WATER), HW(d98), 17, bits((ld)rand01() * 0.20000000298023224f + 0.4000000059604645f), 1);
        return;
    }
    if (!(v > 0.20000000298023224f)) return;
    if (WET == 2) {
        if ((t & 3) == 0) {                          /* left and right */
            const ld a = t & 7 ? (ld)FACING - 1.5707963705062866f : (ld)FACING + 1.5707963705062866f;
            const uint32_t z = bits(x87_fcos(a) * 0.25f + Z);
            puff(0x476657, HER, bits(x87_fsin(a) * 0.25f + X), HW(d94), z, 80, 0x3f800000u, 1);
        }
    } else if ((t & 7) == 0) {
        const int32_t fast = HF(efc) != 0.0f;
        scattered(0x476657, 0.5f, bits((ld)Y + 0.5f), fast ? 14 : 43, fast ? 0x3e800000u : 0x3e19999au);
    }
    if (H(b9c) == 2 && (H(b94) & 15) == 10) { const int32_t k = KIND; se(0x4766ab, k == 0 || k == 4 || k == 6 ? 0x166 : 0x158); }
}
static void glare(void)                              /* how much of the sun is seen from here */
{
    const uint32_t m = SCENE;
    int32_t hidden = 0;
    if (I(m + 0x1a88) != 0) {
        float d[8];
        const uint32_t dx = bits((ld)F(m + 0x1a7c) - X), dy = bits((ld)F(m + 0x1a80) - Y);
        d[0] = (float)((ld)F(m + 0x1a84) - Z);
        const uint32_t a[7] = { HW(d90), HW(d94), HW(d98), dx, dy, bits(d[0]), P(d) };
        if (gcn(0x47671c, 0x42f5d0u, 7, a) != 0) { HF(ef4) = 0.0f; hidden = 1; }
        else hidden = HF(ef4) == 0.0f;
    } else HW(ef4) = 0x3f800000u;
    if (hidden) { const ld v = (ld)HF(ef0) - 0.05000000074505806f; HF(ef0) = v < 0.0f ? 0.0f : (float)v; }
    else { const ld v = (ld)HF(ef0) + 0.05000000074505806f; HF(ef0) = (float)v; if (v > HF(ef4)) HW(ef0) = HW(ef4); }
}
static void sister_says(void)
{
    float at[8];
    if (I(0x9b27368u) == 0) return;
    const uint32_t text = gc0(0x476848, 0x46ecc0u);
    if (text != 0 && I(0x9b27368u) == 1) gc4(0x476866, 0x407070u, 0x43ce0000u, 0x42e00000u, 0, text);
    I(0x9b27368u)++;
    if (I(0x9b2736cu) >= 0 && I(0x9b27368u) >= I(0x9b2736cu)) { I(0x9b27368u) = 0; gc1(0x476892, 0x407140u, 1); }
    gc4(0x4768bd, 0x478c80u, HW(c1c), bits((ld)FY + 1.5f), HW(c24), P(at));
    gc2(0x4768e0, 0x407770u, bits((ld)at[0] + 48.0f), bits((ld)at[1] - 64.0f));
    gc1(0x4768ea, 0x407750u, 0x3ecccccdu);
}

/* ---- the helpers she calls up: ten records of 988 bytes ---- */
static void helper_clip(uint32_t b, uint32_t h)
{
    const uint32_t clip = 0x52cc74u + 12u * (3u * W(b) + W(b + 0x60 + 4 * h)), at = b + 0x68 + 4 * h;   /* first, last, stays at its end */
    const ld len = (ld)I(clip + 4) - I(clip);
    if (!(len > F(at))) F(at) = I(clip + 8) == 0 ? (float)((ld)F(at) - len) : (float)len;
    for (uint32_t i = 0; i != 100; i++) I(b + 0x70 + 400 * h + 4 * i) = ftol(((ld)I(clip) + F(at)) * 16.66666603088379f);
}
static void helper(uint32_t b)
{
    if (I(b) == -1) return;
    const int32_t t = I(b + 0x4c);
    F(b + 0x34) = 0.5f;
    I(b + 0x48) = 255;
    if (t < 60) {
        const ld k = (ld)t * 0.01666666753590107f;
        F(b + 0x3c) = (float)k; F(b + 0x40) = (float)(2.0f - k);
        F(b + 0x28) = (float)((ld)F(b + 0x28) + 0.4000000059604645f);
    } else if (t > 900) {
        const ld k = (ld)(t - 900) * 0.01666666753590107f;
        F(b + 0x3c) = (float)(1.0f - k); F(b + 0x40) = (float)(k + 1.0f);
        F(b + 0x28) = (float)((ld)F(b + 0x28) + 0.4000000059604645f);
    }
    if (gc4(0x476987, 0x42ebd0u, W(b + 4), W(b + 8), W(b + 12), b + 0x39c) != 0) W(b + 0x398) = W(b + 0x3a8);
    const float y = low_place();
    const int32_t how = I(b + 0x54), last = KIND == 38;
    if (how == 0) {
        if (++I(b + 0x50) == 60) { I(b + 0x50) = 0; I(b + 0x54) = 1; }
        if (I(b + 0x4c) == 0) {
            const float a = -VIEW;
            F(b + 4) = (float)(x87_fsin(a) * 12.0f + X); F(b + 8) = (float)((ld)y + 1.0f); F(b + 12) = (float)(x87_fcos(a) * 12.0f + Z);
        }
    } else if (how == 3) gc2(0x476a3b, 0x46fb00u, b, 0);
    else if (last) gc1(0x476a64, 0x471170u, b);
    else if (I(b) == 0) gc1(0x476a7a, 0x470b20u, b);
    else if (I(b) == 1) gc1(0x476a82, 0x470930u, b);
    else if (I(b) == 2) gc1(0x476a8a, 0x470db0u, b);
    else if (I(b) == 3) gc1(0x476a92, 0x470750u, b);
    if (KIND == 38) {
        if (I(b + 0x4c) == 120) { gc1(0x476ac1, 0x471060u, W(b)); I(b) = -1; }
    } else {
        if (I(b) != 1) {                             /* it faces where she aims */
            const float a = -VIEW;
            ld x = x87_fsin(a) * 12.0f + X, z = x87_fcos(a) * 12.0f + Z;
            if (AIM >= 0) { x = F(ACTOR(AIM) + 0x3ec); z = F(ACTOR(AIM) + 0x3f4); }
            F(b + 0x28) = turned(0x476b65, F(b + 0x28), (float)x87_fpatan(x - F(b + 4), z - F(b + 12)), 0x3d80adfdu);
        }
        if (I(b + 0x4c) == 960) I(b) = -1;
    }
    for (uint32_t k = 0; k != 12; k += 4) F(b + 4 + k) = (float)((ld)F(b + 0x10 + k) + F(b + 4 + k));
    I(b + 0x4c)++;
    if (KIND != 38 && I(b) != 1) for (uint32_t k = 0; k != 12; k += 4) F(b + 0x10 + k) = (float)((ld)F(b + 0x10 + k) * 0.949999988079071f);
    helper_clip(b, 0);
    helper_clip(b, 1);
    if (I(b + 0x5c) == 0) { const ld v = (ld)F(b + 0x58) - 0.10000000149011612f; F(b + 0x58) = v < 0.0f ? 0.0f : (float)v; }
    else { const ld v = (ld)F(b + 0x58) + 0.10000000149011612f; F(b + 0x58) = v > 1.0f ? 1.0f : (float)v; }
    F(b + 0x68) = (float)((ld)F(b + 0x68) + 1.0f);
    F(b + 0x6c) = (float)((ld)F(b + 0x6c) + 1.0f);
}

/* FUN_00471280 */
void her_tick(void)
{
    const uint32_t s = 0x9c3c368u + 17068u * W(0x9b272acu);
    cries();
    counters(s);
    pickups(s);
    gc2(0x471840, 0x46c800u, HER, HW(dbc));
    gc2(0x471850, 0x46c800u, FAIRY, 1);
    gc2(0x47185c, 0x46c800u, 0x9c48bd8u, 42);
    if (HP == 0.0f) AIM = -1;
    VY = (float)((ld)VY - (DODGE != 0 && H(f00) != 0 && !(VY > 0.0f) ? 0.004999999888241291f : 0.029999999329447746f));
    if (VY < -2.0f) VY = -2.0f;
    if (DOING != 0) CHARGE = 0;
    acts(s);
    carried();
    no_faster();
    sides();
    dodges();
    steps();
    shown_place();
    gathers(s);
    sister_flies();
    light_thrown();
    stone_spent();
    if (H(e1c) > 0) H(e1c)--;
    if (H(e20) > 0 && (H(e20)--, HP > 0.0f) && H(e20) % 120 == 0) { H(e2c) = 30; gc2(0x475dd6, 0x46e510u, 3, 1); }
    spell_goes();
    aims();
    gc0(0x476322, 0x46dd40u);
    footsteps();
    glare();
    VIEW = turned(0x476771, VIEW, LOOK, 0x3d80adfdu);
    TICK++;
    if (SCRIPT_PAD == -1) {                          /* her heart, when little is left */
        const ld hp = (ld)HP + HP;
        if (!(hp > ((ld)I(s + 12) + I(s + 12)) * 0.20000000298023224f) && hp > 0.0f && (TICK & 31) == 0) se(0x4767d4, 0x182);
    }
    gc0(0x476837, 0x4013d0u);
    sister_says();
    for (uint32_t i = 0; i != 10; i++) helper(0x9c48f64u + 988u * i);
}

/* d3dx_core.c — src/d3dx_core.h */
#include "d3dx_core.h"
#include "gate.h"
#include "sysapi.h"
#include "x87.h"
#include <string.h>

#define P(x) ((uint32_t)(uintptr_t)(x))
#define AT(a) ((uint8_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define I(a) (*(int32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define SYS(site, slot, ...) gcn(site, W(slot), sizeof((uint32_t[]){ __VA_ARGS__ }) / 4, (uint32_t[]){ __VA_ARGS__ })   /* through retail's import table */
#define NEW(site, n) gc1(site, 0x4c2132u, n)                 /* operator new, delete */
#define DELETE(site, p) gc1(site, 0x4c20ecu, p)
#define SLOT(self, off) W(*(const uint32_t *)(self) + (off))
typedef long double ld;

/* ---- vertex formats ---- */
/* FUN_00483536: exact for texture coordinates of any size, but a format without a position counts 0 for it */
uint32_t dx_fvf_size(uint32_t fvf)
{
    static const uint8_t position[8] = { 0, 12, 16, 16, 20, 24, 28, 32 };
    uint32_t n = position[(fvf & FVF_POSITION) >> 1], sets = fvf >> 8 & 15;
    if ((fvf & FVF_NORMAL) != 0) n += 12;
    if ((fvf & FVF_POINT_SIZE) != 0) n += 4;
    if ((fvf & FVF_DIFFUSE) != 0) n += 4;
    if ((fvf & FVF_SPECULAR) != 0) n += 4;
    if (fvf >> 16 == 0) return n + 8 * sets;
    static const uint8_t uv[4] = { 8, 12, 16, 4 };
    for (uint32_t sizes = fvf >> 16; sets != 0; sets--, sizes >>= 2) n += uv[sizes & 3];
    return n;
}
/* FUN_0048374d: at most 8 sets of texture coordinates are taken; the offsets of those that are not there stay unwritten, but the first */
dx_fvf *dx_fvf_init(dx_fvf *self, uint32_t fvf)
{
    const uint32_t position = fvf & FVF_POSITION;
    uint32_t at = 0;
    self->fvf = fvf;
    self->normal = self->point_size = self->diffuse = self->specular = 0;
    self->weights = self->n_texcoords = self->texcoords[0] = 0;
    if (position == 2) at = 12;
    else if (position == 4) at = 16;
    else if (position >= 6) {
        self->weights = (position >> 1) - 2;
        at = 12 + 4 * self->weights;
    }
    if ((fvf & FVF_NORMAL) != 0) { self->normal = at; at += 12; }
    if ((fvf & FVF_POINT_SIZE) != 0) { self->point_size = at; at += 4; }
    if ((fvf & FVF_DIFFUSE) != 0) { self->diffuse = at; at += 4; }
    if ((fvf & FVF_SPECULAR) != 0) { self->specular = at; at += 4; }
    const uint32_t sets = fvf >> 8 & 15;
    self->n_texcoords = sets > 8 ? 8 : sets;
    for (uint32_t i = 0; i < self->n_texcoords; i++) {
        self->texcoords[i] = at;
        at += W(DX_TEXCOORD_SIZES + 4 * (fvf >> (16 + 2 * i) & 3));
    }
    self->stride = at;
    return self;
}
/* FUN_00485567 */
uint32_t dx_fvf_stride(uint32_t fvf)
{
    dx_fvf f;
    return dx_fvf_init(&f, fvf)->stride;
}
/* FUN_004911e4: no point size, no sizes of texture coordinates (all two floats), and xyz where both have xyzrhw */
uint32_t dx_fvf_union(uint32_t a, uint32_t b)
{
    dx_fvf x, y;
    dx_fvf_init(&x, a);
    dx_fvf_init(&y, b);
    const uint32_t weights = x.weights > y.weights ? x.weights : y.weights, sets = x.n_texcoords > y.n_texcoords ? x.n_texcoords : y.n_texcoords;
    uint32_t fvf = weights != 0 ? 2 * weights + 4 : 2;
    if ((x.normal | y.normal) != 0) fvf |= FVF_NORMAL;
    if ((x.diffuse | y.diffuse) != 0) fvf |= FVF_DIFFUSE;
    if ((x.specular | y.specular) != 0) fvf |= FVF_SPECULAR;
    return fvf | sets << 8;
}
/* FUN_00483871 */
void dx_fvf_texcoord_sizes(const dx_fvf *self, uint32_t *sizes)
{
    uint32_t i = 0;
    for (; i < self->n_texcoords; i++) sizes[i] = W(DX_TEXCOORD_SIZES + 4 * (self->fvf >> (16 + 2 * i) & 3));
    for (; i < 8; i++) sizes[i] = 0;
}
/* FUN_00483815 */
void dx_put_normal(const dx_fvf *self, uint32_t vertex, const uint32_t *normal)
{
    if (self->normal == 0) return;
    for (uint32_t i = 0; i < 3; i++) W(vertex + self->normal + 4 * i) = normal[i];
}
/* FUN_00483831 */
void dx_put_index(const dx_fvf *self, uint32_t vertex, uint32_t index)
{
    if ((self->fvf & FVF_LAST_WEIGHT_IS_INDEX) != 0 && self->weights != 0) W(vertex + 8 + 4 * self->weights) = index;
}
/* FUN_0049505e */
void dx_put_uv(const dx_fvf *self, uint32_t vertex, const uint32_t *uv)
{
    if (self->texcoords[0] == 0) return;
    W(vertex + self->texcoords[0]) = uv[0];
    W(vertex + self->texcoords[0] + 4) = uv[1];
}

/* the weights that are weights: without the matrix indices */
static uint32_t true_weights(const dx_fvf *f) { return (f->fvf & FVF_LAST_WEIGHT_IS_INDEX) != 0 && f->weights != 0 ? f->weights - 1 : f->weights; }
static uint32_t least(uint32_t a, uint32_t b) { return a < b ? a : b; }
/* FUN_004851d4: what the source lacks becomes 0, but one weight more behind a source with matrix indices becomes 1 - the others */
dx_converter *dx_converter_init(dx_converter *self, uint32_t from, uint32_t to)
{
    dx_fvf_init(&self->from, from);
    dx_fvf_init(&self->to, to);
    dx_fvf_texcoord_sizes(&self->from, self->from_sizes);
    dx_fvf_texcoord_sizes(&self->to, self->to_sizes);
    self->n_texcoords = least(self->from.n_texcoords, self->to.n_texcoords);
    for (uint32_t i = 0; i < self->n_texcoords; i++) {       /* the others' two numbers stay unwritten */
        self->texcoord_copy[i] = least(self->from_sizes[i], self->to_sizes[i]);
        self->texcoord_zero[i] = self->to_sizes[i] - self->texcoord_copy[i];
    }
    self->normal = self->from.normal != 0 && self->to.normal != 0;
    self->diffuse = self->from.diffuse != 0 && self->to.diffuse != 0;
    self->specular = self->from.specular != 0 && self->to.specular != 0;
    self->point_size = self->from.point_size != 0 && self->to.point_size != 0;
    const uint32_t indexed = (from & FVF_LAST_WEIGHT_IS_INDEX) != 0 && self->from.weights != 0;
    self->index = indexed && (to & FVF_LAST_WEIGHT_IS_INDEX) != 0 && self->to.weights != 0;
    const uint32_t wanted = true_weights(&self->to);
    self->weights_copy = least(wanted, true_weights(&self->from));
    self->weights_zero = wanted - self->weights_copy;
    self->last_weight = indexed && self->weights_zero != 0;
    if (self->last_weight != 0) self->weights_zero--;
    return self;
}
/* forward, as retail's rep movs: two vertices that overlap */
static void copied(uint8_t *to, const uint8_t *from, uint32_t n) { __asm__ volatile("rep movsb" : "+D"(to), "+S"(from), "+c"(n) : : "memory"); }
/* FUN_0048533c. The position's three floats only: rhw is neither read nor written */
void dx_convert(const dx_converter *self, const uint8_t *from, uint8_t *to)
{
    ld sum = 0;
    copied(to, from, 12);
    float *weight = (float *)(void *)(to + 12);
    for (uint32_t i = 0; i < self->weights_copy; i++) {
        const float w = F(from + 12 + 4 * i);
        sum = x87_adds(sum, &F(from + 12 + 4 * i));
        *weight++ = x87_moved(w);
    }
    if (self->last_weight != 0) *weight++ = (float)(1.0f - sum);
    for (uint32_t i = 0; i < self->weights_zero; i++) *weight++ = 0;
    if (self->index != 0) dx_put_index(&self->to, P(to), W(from + 8 + 4 * self->from.weights));
    else dx_put_index(&self->to, P(to), 0);
    if (self->normal != 0) dx_put_normal(&self->to, P(to), (const uint32_t *)(const void *)(from + self->from.normal));
    else if (self->to.normal != 0) memset(to + self->to.normal, 0, 12);
    if (self->to.point_size != 0) F(to + self->to.point_size) = self->point_size != 0 ? x87_moved(F(from + self->from.point_size)) : 0;
    if (self->to.diffuse != 0) W(to + self->to.diffuse) = self->diffuse != 0 ? W(from + self->from.diffuse) : 0;
    if (self->to.specular != 0) W(to + self->to.specular) = self->specular != 0 ? W(from + self->from.specular) : 0;
    const uint8_t *s = from + self->from.texcoords[0];
    uint8_t *t = to + self->to.texcoords[0];
    uint32_t i = 0;
    for (; i < self->n_texcoords; i++) {
        copied(t, s, self->texcoord_copy[i]);
        memset(t + self->texcoord_copy[i], 0, self->texcoord_zero[i]);
        s += self->from_sizes[i];
        t += self->to_sizes[i];
    }
    for (; i < self->to.n_texcoords; i++) {
        memset(t, 0, self->to_sizes[i]);
        t += self->to_sizes[i];
    }
}
/* FUN_0048557d: the mean of the points and the farthest from it, not the smallest sphere. No points: radius 1 */
uint32_t dx_bounding_sphere(const uint8_t *points, uint32_t n, uint32_t fvf, float *centre, float *radius)
{
    const uint32_t stride = dx_fvf_stride(fvf);
    if (points == 0 || centre == 0 || radius == 0) return DX_E_INVALIDCALL;
    centre[0] = centre[1] = centre[2] = 0;
    if (n == 0) { *radius = 1.0f; return 0; }
    const uint8_t *p = points;
    for (uint32_t i = 0; i < n; i++, p += stride)
        for (uint32_t k = 0; k < 3; k++) centre[k] = (float)x87_adds(F(p + 4 * k), &centre[k]);
    const ld part = 1.0f / (ld)n;
    float c[3];
    for (uint32_t k = 0; k < 3; k++) centre[k] = c[k] = (float)x87_muls(part, &centre[k]);
    ld far = 0;                                      /* squared */
    p = points;
    for (uint32_t i = 0; i < n; i++, p += stride) {
        const ld x = x87_subs(F(p), &c[0]), y = x87_subs(F(p + 4), &c[1]), z = x87_subs(F(p + 8), &c[2]), d = (z * z + y * y) + x * x;
        const float rounded = (float)d;
        if (d > far) far = rounded;                  /* compared before it is rounded */
    }
    *radius = (float)x87_fsqrt(far);
    return 0;
}

/* ---- arrays ---- */
/* FUN_00483be3: the compiler's helper for new T[n] */
void dx_construct(uint32_t at, uint32_t size, int32_t n, uint32_t constructor)
{
    if (constructor == 0x483c8eu) return;            /* dx_no_constructor: 3 bytes, no room there for the standalone's jump to the port */
    for (; n > 0; n--, at += size) gct0(0x483bf5, constructor, at);
}
/* FUN_00483c8e: the constructor of a class that sets nothing */
uint32_t dx_no_constructor(uint32_t self) { return self; }

/* ---- ID3DXBuffer ---- */
/* FUN_00494bdb */
dx_buffer *dx_buffer_ctor(dx_buffer *self)
{
    self->data = self->size = 0;
    self->vtable = VT_BUFFER;
    self->refs = 1;
    return self;
}
/* FUN_00494963 */
void dx_buffer_dtor(dx_buffer *self)
{
    self->vtable = VT_BUFFER;
    if (self->data != 0) DELETE(0x494971, self->data);
}
/* FUN_00494978 */
uint32_t dx_buffer_init(dx_buffer *self, uint32_t size)
{
    self->size = size;
    self->data = NEW(0x494983, size);
    return self->data != 0 ? 0 : DX_E_OUTOFMEMORY;
}
/* FUN_00494b78 */
uint32_t dx_buffer_delete(dx_buffer *self, uint32_t flags)
{
    gct0(0x494b7b, 0x494963u, P(self));              /* dx_buffer_dtor */
    if ((flags & 1) != 0) DELETE(0x494b88, P(self));
    return P(self);
}
/* FUN_004949ab */
uint32_t dx_buffer_release(dx_buffer *self)
{
    const uint32_t left = --self->refs;
    if (left == 0) gct1(0x4949c2, SLOT(self, XBUFFER_DTOR), P(self), 1);
    return left;
}
/* FUN_004949cb */
uint32_t dx_buffer_pointer(const dx_buffer *self) { return self->data; }
/* FUN_004834e3 */
uint32_t dx_create_buffer(uint32_t size, uint32_t *out)
{
    dx_buffer *b = (dx_buffer *)(void *)AT(NEW(0x4834e7, sizeof(dx_buffer)));
    if (b == 0) return DX_E_OUTOFMEMORY;
    dx_buffer_ctor(b);
    const uint32_t r = gct1(0x483511, SLOT(b, XBUFFER_INIT), P(b), size);
    if ((int32_t)r >= 0) *out = P(b);
    else gct1(0x48352c, SLOT(b, XBUFFER_DTOR), P(b), 1);
    return r;
}

/* ---- the processor and the system ---- */
#define KEY_DIRECT3D 0x4d76f4u                       /* "Software\Microsoft\Direct3D" */
#define LOCAL_MACHINE 0x80000002u
#define A_DWORD 4                                    /* REG_DWORD */
/* FUN_004945db */
uint32_t dx_registry(uint32_t type, uint32_t name, uint32_t data, uint32_t room)
{
    uint32_t key = 0, found = 0;
    if (SYS(0x4945f2, 0x4d1000u, LOCAL_MACHINE, KEY_DIRECT3D, P(&key)) != 0) return 0;          /* RegOpenKeyA */
    const uint32_t r = SYS(0x494610, 0x4d1004u, key, name, 0, P(&found), data, P(&room));       /* RegQueryValueExA */
    SYS(0x49461b, 0x4d1008u, key);                   /* RegCloseKey */
    return r == 0 && found == type;
}
/* FUN_00494637: asked without looking whether CPUID has a leaf 1 */
uint32_t dx_cpu_mmx(void)
{
    uint32_t r[4];
    g_sys.cpuid(1, r);
    return r[3] >> 23 & 1;
}
/* FUN_0049465c: the registry's DisableMMX is looked at each time, and once seen it stays */
int32_t dx_use_mmx(void)
{
    uint32_t key, type, size = 4, off;
    if (SYS(0x494671, 0x4d1000u, LOCAL_MACHINE, KEY_DIRECT3D, P(&key)) == 0) {   /* RegOpenKeyA */
        const uint32_t r = SYS(0x494699, 0x4d1004u, key, 0x4d7710u, 0, P(&type), P(&off), P(&size));   /* RegQueryValueExA, "DisableMMX" */
        if (r == 0 && type == A_DWORD && off != 0) {
            SYS(0x4946b1, 0x4d1008u, key);           /* RegCloseKey */
            I(DX_MMX_STATE) = 0;
            return 0;
        }
        SYS(0x4946c4, 0x4d1008u, key);
    }
    if (I(DX_MMX_STATE) < 0) {
        I(DX_MMX_STATE) = 0;
        if (dx_cpu_mmx() != 0) {
            __asm__ volatile("emms");
            I(DX_MMX_STATE) = 1;
        }
    }
    return I(DX_MMX_STATE);
}
/* FUN_0049472d. Retail compares the maker with nothing (it only lays "GenuineIntel" ready) and has a handler for a processor without CPUID,
 * which answers 0: no processor that runs this lacks it */
uint32_t dx_cpu_sse(void)
{
    uint32_t r[4], has = 0;
    g_sys.cpuid(0, r);
    if (r[0] == 0) return 0;
    g_sys.cpuid(1, r);
    if ((r[3] & 0x2000000) != 0) has |= 4;
    if ((r[3] & 0x4000000) != 0) has |= 8;
    return has;
}
/* FUN_004947d2: Windows NT is asked, but for SSE2; Windows 9x is believed to save the SSE registers from 98 second edition on.
 * An unknown system (GetVersionEx failed) counts as an old one, whatever it wrote */
uint32_t dx_cpu_feature(uint32_t feature)
{
    uint32_t v[37] = { 0x94 };                       /* OSVERSIONINFOA: size, major, minor, build, platform, text */
    int old = 0;
    const int failed = SYS(0x4947f9, 0x4d1188u, P(v)) == 0;   /* GetVersionExA */
    if (failed) old = 1;
    if (v[4] == 1) {
        if (v[1] < 4 || (v[1] == 4 && (v[2] < 10 || (uint16_t)v[3] < 1373))) old = 1;
    } else if (v[4] != 2) return 0;
    else if (!failed) {
        if (feature == 10) return gc0(0x494877, 0x49472du) & 8;                  /* dx_cpu_sse */
        return SYS(0x49486f, 0x4d1184u, feature);    /* IsProcessorFeaturePresent */
    }
    if (feature == 6) return old ? 0 : gc0(0x49485c, 0x49472du) & 4;
    if (feature == 7) return gc0(0x49484f, 0x4946f5u);                           /* CPUID's 3DNow! bit */
    if (feature == 10 && !old) return gc0(0x494877, 0x49472du) & 8;
    return 0;
}
/* FUN_00494cd2: the debug layers' output off and on around calls that may fail. d3d8.dll has the function, but if neither DLL did, every call would
 * load them once more */
void dx_debug_mute(uint32_t on)
{
    if (W(DX_DEBUG_MUTE) == 0 && W(DX_DEBUG_MUTE_D) == 0) {
        if (SYS(0x494cf4, 0x4d117cu, 0x4d77b0u) != 0) {                          /* GetModuleHandleA, "d3d8.dll" */
            const uint32_t dll = SYS(0x494d07, 0x4d1178u, 0x4d77b0u);            /* LoadLibraryA */
            if (dll != 0) W(DX_DEBUG_MUTE) = SYS(0x494d13, 0x4d1174u, dll, 0x4d77a0u);     /* GetProcAddress, "DebugSetMute" */
        }
        if (SYS(0x494d20, 0x4d117cu, 0x4d7794u) != 0) {                          /* "d3d8d.dll" */
            const uint32_t dll = SYS(0x494d27, 0x4d1178u, 0x4d7794u);
            if (dll != 0) W(DX_DEBUG_MUTE_D) = SYS(0x494d33, 0x4d1174u, dll, 0x4d77a0u);
        }
    }
    if (W(DX_DEBUG_MUTE) != 0) gc1(0x494d4b, W(DX_DEBUG_MUTE), on);
    if (W(DX_DEBUG_MUTE_D) != 0) gc1(0x494d5b, W(DX_DEBUG_MUTE_D), on);
}

/* ---- the math table ---- */
/* FUN_004a5107 */
uint32_t dx_math_x87(uint32_t *table)
{
    static const uint32_t fast[8] = { 0x4a4cabu, 0x4a4d49u, 0x4a4e33u, 0x4a4f96u, 0x4a5079u, 0x4a4d14u, 0x4a4dd4u, 0x4a4eccu };
    memcpy(table, fast, sizeof fast);
    return P(table);
}
/* FUN_00494886 */
uint32_t dx_math_init(uint32_t choose)
{
    if (choose == 0) {
        memcpy(AT(DX_MATH_TABLE), AT(DX_MATH_DEFAULTS), 4 * DX_MATH_SLOTS);
        W(DX_MATH_STATE) = 0xffff;
    } else if (W(DX_MATH_STATE) == 0xffff) {
        W(DX_MATH_STATE) = 0;
        memcpy(AT(DX_MATH_TABLE), AT(DX_MATH_DEFAULTS), 4 * DX_MATH_SLOTS);
        dx_math_x87(&W(DX_MATH_TABLE));
        uint32_t off = choose;
        if (gc4(0x4948eb, 0x4945dbu, A_DWORD, 0x4d772cu, P(&off), 4) == 0) off = 0;   /* dx_registry, "DisableD3DXPSGP" */
        if (off != 1) {
            if (gc1(0x494904, 0x4947d2u, 7) != 0) { gc1(0x49490f, 0x4a4a85u, DX_MATH_TABLE); W(DX_MATH_STATE) = 1; }
            else if (gc1(0x49491e, 0x4947d2u, 10) != 0) { gc1(0x494929, 0x4a48a0u, DX_MATH_TABLE); W(DX_MATH_STATE) = 2; }
            else if (gc1(0x49493c, 0x4947d2u, 6) != 0) { gc1(0x494947, 0x4a4790u, DX_MATH_TABLE); W(DX_MATH_STATE) = 3; }
        }
    }
    return W(DX_MATH_STATE);
}
#define NORMAL_SLOT (DX_MATH_TABLE + 4 * 6)
#define TRANSFORMATION_SLOT (DX_MATH_TABLE + 4 * 39)
/* FUN_004800fa */
uint32_t dx_transform_normal(uint32_t out, uint32_t v, uint32_t m) { return gc3(0x4800fa, W(NORMAL_SLOT), out, v, m); }
/* FUN_004800ed */
uint32_t dx_transform_normal_first(uint32_t out, uint32_t v, uint32_t m)
{
    gc1(0x4800ef, 0x494886u, 1);                     /* dx_math_init */
    return gc3(0x4800f4, W(NORMAL_SLOT), out, v, m);
}
/* FUN_004a4dd4: written by hand in assembly */
float *dx_transform_normal_x87(float *out, const float *v, const float *m)
{
    ld r[3];
    for (int i = 0; i != 3; i++) r[i] = (x87_muls(v[0], &m[i]) + x87_muls(v[1], &m[i + 4])) + x87_muls(v[2], &m[i + 8]);
    for (int i = 0; i != 3; i++) out[i] = (float)r[i];
    return out;
}
/* FUN_004814d8 */
uint32_t dx_transformation_matrix(const dx_transformation *a) { return gcn(0x4814d8, W(TRANSFORMATION_SLOT), 7, (const uint32_t *)(const void *)a); }
/* FUN_004814c7 */
uint32_t dx_transformation_matrix_first(const dx_transformation *a)
{
    gc1(0x4814cc, 0x494886u, 1);
    return gcn(0x4814d2, W(TRANSFORMATION_SLOT), 7, (const uint32_t *)(const void *)a);
}
static void diagonal(float *m, const float *d)
{
    memset(m, 0, 64);
    memcpy(m, d, 4); memcpy(m + 5, d + 1, 4); memcpy(m + 10, d + 2, 4);
    m[15] = 1.0f;
}
#define MUL(site, out, a, b) gc3(site, 0x4806e0u, P(out), P(a), P(b))            /* src/d3dxmath.c mat_mul */
#define TRANSPOSED(site, out, m) gc2(site, 0x480929u, P(out), P(m))              /* mat_transpose */
#define ROTATION(site, out, q) gc2(site, 0x4813b1u, P(out), P(q))                /* mat_rotation_quat */
/* FUN_00482b53: scaled (along axes of its own when there is a scaling rotation), turned, moved. Any part may be 0.
 * The centre of the scaling counts only with a scaling rotation: without one the scaling is about the origin */
float *dx_transformation_matrix_c(float *out, const float *scaling_centre, const float *scaling_rotation, const float *scaling,
                                  const float *rotation_centre, const float *rotation, const float *translation)
{
    static const float ones[3] = { 1.0f, 1.0f, 1.0f };
    float turn[16], back[16], scale[16];
    if (scaling == 0) diagonal(out, ones);
    else if (scaling_rotation == 0) diagonal(out, scaling);
    else {
        diagonal(scale, scaling);
        ROTATION(0x482be0, turn, scaling_rotation);
        if (scaling_centre == 0) {
            TRANSPOSED(0x482cb5, out, turn);
            MUL(0x482cc1, out, out, scale);
            MUL(0x482ccd, out, out, turn);
        } else {
            TRANSPOSED(0x482bfd, back, turn);
            diagonal(out, ones);
            for (int i = 0; i != 3; i++) out[12 + i] = -scaling_centre[i];
            MUL(0x482c75, out, out, back);
            MUL(0x482c81, out, out, scale);
            MUL(0x482c8d, out, out, turn);
            out[12] = (float)x87_adds(out[12], &scaling_centre[0]);
            out[13] = (float)x87_adds(scaling_centre[1], &out[13]);
            out[14] = (float)x87_adds(out[14], &scaling_centre[2]);
        }
    }
    if (rotation != 0) {
        ROTATION(0x482d89, turn, rotation);
        if (rotation_centre == 0) MUL(0x482dd7, out, out, turn);
        else {
            for (int i = 0; i != 3; i++) out[12 + i] = (float)x87_subs(out[12 + i], &rotation_centre[i]);
            MUL(0x482db6, out, out, turn);
            for (int i = 0; i != 3; i++) out[12 + i] = (float)x87_adds(out[12 + i], &rotation_centre[i]);
        }
    }
    if (translation != 0) {
        out[12] = (float)x87_adds(out[12], &translation[0]);
        out[13] = (float)x87_adds(translation[1], &out[13]);
        out[14] = (float)x87_adds(translation[2], &out[14]);
    }
    return out;
}

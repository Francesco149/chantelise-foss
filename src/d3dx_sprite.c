/* d3dx_sprite.c — src/d3dx_sprite.h.
 * A sprite holds two state blocks of the device: what Begin found, to put back, and its own states. Both are recorded at the first Begin, by
 * setting the same states twice. No result of the device is looked at, anywhere. */
#include "d3dx_sprite.h"
#include "gate.h"
#include "x87.h"

typedef long double ld;

#define P(x) ((uint32_t)(uintptr_t)(x))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define ARGS(...) sizeof((uint32_t[]){ __VA_ARGS__ }) / 4, (uint32_t[]){ __VA_ARGS__ }
#define COM(site, o, slot, ...) gcn(site, W(W(o) + (slot)), ARGS(o, ##__VA_ARGS__))      /* a method of a COM object */
#define FAILED(r) ((int32_t)(r) < 0)
/* the device's methods on self->device, which is read anew each time */
#define DEVICE(site, method, ...) COM(site, self->device, method, ##__VA_ARGS__)
#define STATE(site, state, value) DEVICE(site, DEV8_SET_RENDER_STATE, state, value)
#define STAGE(site, stage, state, value) DEVICE(site, DEV8_SET_TEXTURE_STAGE_STATE, stage, state, value)
#define MATRIX(site, which, m) DEVICE(site, DEV8_SET_TRANSFORM, which, P(m))

/* Direct3D 8's numbers */
enum { TS_VIEW = 2, TS_PROJECTION = 3, TS_WORLD = 0x100 };
enum {                                                              /* D3DRS_* */
    RS_ZENABLE = 7, RS_FILLMODE = 8, RS_ALPHATESTENABLE = 0xf, RS_SRCBLEND = 0x13, RS_DESTBLEND = 0x14, RS_CULLMODE = 0x16, RS_ALPHAREF = 0x18,
    RS_ALPHAFUNC = 0x19, RS_ALPHABLENDENABLE = 0x1b, RS_FOGENABLE = 0x1c, RS_SPECULARENABLE = 0x1d, RS_STENCILENABLE = 0x34, RS_WRAP0 = 0x80,
    RS_CLIPPING = 0x88, RS_LIGHTING = 0x89, RS_COLORVERTEX = 0x91, RS_VERTEXBLEND = 0x97, RS_CLIPPLANEENABLE = 0x98, RS_PATCHSEGMENTS = 0xa4,
    RS_INDEXEDVERTEXBLENDENABLE = 0xa7, RS_BLENDOP = 0xab
};
enum {                                                              /* D3DTSS_* */
    TSS_COLOROP = 1, TSS_COLORARG1 = 2, TSS_COLORARG2 = 3, TSS_ALPHAOP = 4, TSS_ALPHAARG1 = 5, TSS_ALPHAARG2 = 6, TSS_TEXCOORDINDEX = 0xb,
    TSS_ADDRESSU = 0xd, TSS_ADDRESSV = 0xe, TSS_MAGFILTER = 0x10, TSS_MINFILTER = 0x11, TSS_MIPFILTER = 0x12, TSS_TEXTURETRANSFORMFLAGS = 0x18
};
#define FVF_TRANSFORMED 0x144u                       /* xyzrhw, diffuse, one pair of texture coordinates */
#define FVF_UNTRANSFORMED 0x142u                     /* xyz … */

typedef struct vertex_rhw { float x, y, z, rhw; uint32_t colour; float u, v; } vertex_rhw;
typedef struct vertex_xyz { float x, y, z; uint32_t colour; float u, v; } vertex_xyz;
_Static_assert(sizeof(vertex_rhw) == 0x1c && sizeof(vertex_xyz) == 0x18, "the strides");

/* ---- its life ---- */
/* FUN_00493263: D3DXCreateSprite. init refuses no more than what is refused here already */
uint32_t dx_sprite_create(uint32_t device, uint32_t *out)
{
    if (device == 0 || out == 0) return DX_E_INVALIDCALL;
    uint32_t s = gc1(0x493285, 0x4c2132u, sizeof(dx_sprite));        /* operator new */
    if (s != 0) s = gct0(0x493291, 0x496d3bu, s);                     /* dx_sprite_ctor */
    if (s == 0) return DX_E_OUTOFMEMORY;
    const uint32_t r = gct1(0x4932ad, 0x4962efu, s, device);          /* dx_sprite_init */
    if (FAILED(r)) {
        gct1(0x4932bc, 0x493174u, s, 1);                             /* dx_sprite_delete */
        return r;
    }
    *out = s;
    return 0;
}
/* FUN_00496d3b: alpha_blend and clips stay unwritten till init */
dx_sprite *dx_sprite_ctor(dx_sprite *self)
{
    self->vtable = VT_SPRITE;
    self->refs = 1;
    self->device = 0;
    self->begun = 0;
    self->state_before = 0;
    self->state_own = 0;
    return self;
}
/* FUN_004962ef: what the card can do. Vertices with rhw when it clips them or the device is a pure one; alpha blending needs both factors,
 * else the alpha test does */
uint32_t dx_sprite_init(dx_sprite *self, uint32_t device)
{
    uint32_t caps[53], how[4];                       /* D3DCAPS8, D3DDEVICE_CREATION_PARAMETERS: retail reads them whether the calls filled them or not */
    if (device == 0) return DX_E_INVALIDCALL;
    self->device = device;
    COM(0x496311, device, COM_ADDREF);
    DEVICE(0x49631e, DEV8_CAPS, P(caps));
    DEVICE(0x49632b, DEV8_CREATION_PARAMETERS, P(how));
    self->clips = (caps[8] & 0x200) != 0 || (how[3] & 0x10) != 0;    /* PrimitiveMiscCaps CLIPTLVERTS; BehaviorFlags PUREDEVICE */
    self->alpha_blend = (caps[11] & 0x10) != 0 && (caps[12] & 0x20) != 0;    /* SrcBlendCaps SRCALPHA, DestBlendCaps INVSRCALPHA */
    return 0;
}
/* FUN_004962af: nothing of the object is cleared */
void dx_sprite_dtor(dx_sprite *self)
{
    self->vtable = VT_SPRITE;
    if (self->device == 0) return;
    if (self->state_own != 0) DEVICE(0x4962ca, DEV8_DELETE_STATE_BLOCK, self->state_own);
    if (self->state_before != 0) DEVICE(0x4962de, DEV8_DELETE_STATE_BLOCK, self->state_before);
    DEVICE(0x4962ea, COM_RELEASE);
}
/* FUN_00493174 */
dx_sprite *dx_sprite_delete(dx_sprite *self, uint32_t flags)
{
    gct0(0x493177, 0x4962afu, P(self));                              /* dx_sprite_dtor */
    if ((flags & 1) != 0) gc1(0x493184, 0x4c20ecu, P(self));         /* operator delete */
    return self;
}

/* ---- IUnknown, the device ---- */
static int same_iid(const uint32_t *a, const uint32_t *b) { return a[0] == b[0] && a[1] == b[1] && a[2] == b[2] && a[3] == b[3]; }
/* FUN_004963f9: IUnknown or ID3DXSprite */
uint32_t dx_sprite_query(dx_sprite *self, const uint32_t *iid, uint32_t *out)
{
    if (!same_iid(iid, (const uint32_t *)(uintptr_t)0x4d82c0u) && !same_iid(iid, (const uint32_t *)(uintptr_t)0x4dbec8u)) return DX_E_NOINTERFACE;
    *out = P(self);
    COM(0x49642b, P(self), COM_ADDREF);
    return 0;
}
/* FUN_0049499e */
uint32_t dx_addref(dx_sprite *self) { return ++self->refs; }
/* FUN_0049643d */
uint32_t dx_sprite_release(dx_sprite *self)
{
    if (--self->refs != 0) return self->refs;
    gct1(0x49644b, 0x493174u, P(self), 1);                           /* dx_sprite_delete */
    return 0;
}
/* FUN_00496364 */
uint32_t dx_sprite_device(dx_sprite *self, uint32_t *out)
{
    if (out == 0) return DX_E_INVALIDCALL;
    *out = self->device;
    DEVICE(0x496382, COM_ADDREF);
    return 0;
}

/* ---- drawing ---- */
/* FUN_00496455: the first time records what a sprite changes (block `state_before`: the same states, and the texture, the stream and the world matrix)
 * and what it wants (`state_own`); then the device's states go into the first and the second is applied. The viewport is asked every time:
 * pixels to clip space is the world matrix of untransformed vertices, z always 0 */
uint32_t dx_sprite_begin(dx_sprite *self)
{
    float m[16];
    if (self->begun != 0) return DX_E_FAIL;
    if (self->state_before == 0)
        for (uint32_t pass = 0; pass < 2; pass++) {
            DEVICE(0x496487, DEV8_BEGIN_STATE_BLOCK);
            DEVICE(0x4964a3, DEV8_SET_VERTEX_SHADER, self->clips != 0 ? FVF_TRANSFORMED : FVF_UNTRANSFORMED);
            if (self->clips == 0) {
                for (int i = 0; i != 16; i++) m[i] = i % 5 == 0 ? 1.0f : 0.0f;
                MATRIX(0x49650e, TS_VIEW, m);
                MATRIX(0x496520, TS_PROJECTION, m);
                if (pass == 0) MATRIX(0x49653a, TS_WORLD, m);
            }
            STATE(0x496549, RS_ZENABLE, 0);
            STATE(0x496559, RS_FILLMODE, 3);                         /* solid */
            STATE(0x496568, RS_CULLMODE, 1);                         /* none */
            STATE(0x49657a, RS_WRAP0, 0);
            STATE(0x49658c, RS_CLIPPING, 1);
            STATE(0x49659e, RS_VERTEXBLEND, 0);
            STATE(0x4965b0, RS_CLIPPLANEENABLE, 0);
            STATE(0x4965c2, RS_PATCHSEGMENTS, 1);
            STATE(0x4965d4, RS_INDEXEDVERTEXBLENDENABLE, 0);
            if (self->clips == 0) {
                STATE(0x4965e8, RS_FOGENABLE, 0);
                STATE(0x4965f7, RS_SPECULARENABLE, 0);
                STATE(0x496606, RS_STENCILENABLE, 0);
                STATE(0x496618, RS_LIGHTING, 0);
                STATE(0x49662a, RS_COLORVERTEX, 1);
            }
            STAGE(0x49663a, 0, TSS_COLOROP, 4);                      /* modulate */
            STAGE(0x49664b, 0, TSS_COLORARG1, 2);                    /* texture */
            STAGE(0x49665b, 0, TSS_COLORARG2, 0);                    /* diffuse */
            STAGE(0x49666c, 0, TSS_ALPHAOP, 4);
            STAGE(0x49667d, 0, TSS_ALPHAARG1, 2);
            STAGE(0x49668d, 0, TSS_ALPHAARG2, 0);
            STAGE(0x49669c, 1, TSS_COLOROP, 1);                      /* off */
            STAGE(0x4966ac, 1, TSS_ALPHAOP, 1);
            STAGE(0x4966bd, 0, TSS_MAGFILTER, 2);                    /* linear */
            STAGE(0x4966ce, 0, TSS_MINFILTER, 2);
            STAGE(0x4966de, 0, TSS_MIPFILTER, 0);
            STAGE(0x4966ee, 0, TSS_TEXCOORDINDEX, 0);
            STAGE(0x4966ff, 0, TSS_ADDRESSU, 3);                     /* clamp */
            STAGE(0x496710, 0, TSS_ADDRESSV, 3);
            STAGE(0x496720, 0, TSS_TEXTURETRANSFORMFLAGS, 0);
            uint32_t last, value;
            if (self->alpha_blend != 0) {
                STATE(0x496734, RS_ALPHABLENDENABLE, 1);
                STATE(0x496744, RS_SRCBLEND, 5);                     /* source alpha */
                STATE(0x496754, RS_DESTBLEND, 6);                    /* one minus it */
                last = RS_BLENDOP, value = 1;                        /* add */
            } else {
                STATE(0x496765, RS_ALPHATESTENABLE, 1);
                STATE(0x496775, RS_ALPHAFUNC, 7);                    /* greater or equal */
                last = RS_ALPHAREF, value = 0x7f;
            }
            STATE(0x496785, last, value);
            uint32_t *block = &self->state_own;
            if (pass == 0) {
                DEVICE(0x49679c, DEV8_SET_TEXTURE, 0, 0);
                DEVICE(0x4967ab, DEV8_SET_STREAM_SOURCE, 0, 0, 0);
                block = &self->state_before;
            }
            DEVICE(0x4967bb, DEV8_END_STATE_BLOCK, P(block));
        }
    DEVICE(0x4967d7, DEV8_CAPTURE_STATE_BLOCK, self->state_before);
    DEVICE(0x4967e6, DEV8_APPLY_STATE_BLOCK, self->state_own);
    if (self->clips == 0) {
        uint32_t view[6];                            /* D3DVIEWPORT8: read whether the call filled it or not */
        DEVICE(0x4967ff, DEV8_GET_VIEWPORT, P(view));
        const ld across = 1.0f / (ld)view[2];
        const float down = (float)(1.0f / (ld)view[3]);
        for (int i = 0; i != 16; i++) m[i] = 0.0f;
        m[0] = (float)(across + across);
        m[12] = (float)(-across - 1.0f);
        m[5] = (float)((ld)down * -2.0f);
        m[13] = (float)((ld)down + 1.0f);
        m[15] = 1.0f;
        MATRIX(0x496877, TS_WORLD, m);
    }
    self->begun = 1;
    return 0;
}

/* FUN_00496891: the scaling, the turn about `centre` and the move as one matrix (D3DXMatrixTransformation), then DrawTransform. The turn is
 * about z by MINUS `rotation`: the quaternion is (0, 0, sin, cos) of -rotation / 2. No turn at all for 0 (-0 too; a NaN turns) */
uint32_t dx_sprite_draw(dx_sprite *self, uint32_t texture, uint32_t rect, const uint32_t *scaling, const uint32_t *centre, float rotation,
                        const uint32_t *translation, uint32_t colour)
{
    uint32_t scale[3], middle[3], move[3];           /* floats, copied as they are */
    float turn[4], m[16];
    const float one = 1.0f, none = 0.0f;
    if (scaling != 0) {
        scale[0] = scaling[0], scale[1] = scaling[1];
        scale[2] = *(const uint32_t *)(const void *)&one;
    }
    if (centre != 0) {
        middle[0] = centre[0], middle[1] = centre[1];
        middle[2] = *(const uint32_t *)(const void *)&none;
    }
    const int turned = rotation != 0.0f;
    if (turned) {
        turn[0] = 0.0f, turn[1] = 0.0f;
        const ld half = -0.5f * (ld)rotation;
        turn[2] = (float)x87_fsin(half);
        turn[3] = (float)x87_fcos(half);
    }
    if (translation != 0) {
        move[0] = translation[0], move[1] = translation[1];
        move[2] = *(const uint32_t *)(const void *)&none;
    }
    /* out, scaling centre, scaling rotation, scaling, rotation centre, rotation, translation */
    const uint32_t a[7] = { P(m), 0, 0, scaling != 0 ? P(scale) : 0, centre != 0 ? P(middle) : 0, turned ? P(turn) : 0, translation != 0 ? P(move) : 0 };
    gcn(0x496947, 0x4814d8u, 7, a);                  /* D3DXMatrixTransformation (slot 39 of the math table) */
    return COM(0x49695f, P(self), XSPRITE_DRAW_TRANSFORM, texture, rect, P(m), colour);
}

/* formats with alpha: what a texture of an opaque colour still blends */
static int has_alpha(int32_t format)
{
    switch (format) {
    case 21: case 25: case 26: case 28: case 29: case 40: case 41: case 51: case 52:      /* A8R8G8B8, A1R5G5B5, A4R4G4B4, A8, A8R3G3B2, A8P8, P8, A8L8, A4L4 */
    case 0x32545844: case 0x33545844: case 0x34545844: case 0x35545844:                   /* DXT2 .. DXT5 */
        return 1;
    default:
        return 0;
    }
}
/* FUN_00496968: the part `rect` (left, top, right, bottom in texels; 0: all of level 0) as two triangles, its size in pixels, through `transform`
 * (0: none) by D3DXVec3TransformCoord. Vertices with rhw are moved half a pixel up and left and their z is dropped; the others go through the
 * device's matrices as they are. Right and bottom may lie past the texture, left and top not. Begin and End around it if nobody has begun */
uint32_t dx_sprite_draw_transform(dx_sprite *self, uint32_t texture, const uint32_t *rect, uint32_t transform, uint32_t colour)
{
    uint32_t desc[8];                                /* D3DSURFACE_DESC: Format, …, Width at 6, Height at 7; read whether the call filled it or not */
    int32_t left, top, right, bottom;
    if (texture == 0) return DX_E_INVALIDCALL;
    COM(0x496991, texture, TEX8_LEVEL_DESC, 0, P(desc));
    if (rect != 0) {
        left = (int32_t)rect[0], top = (int32_t)rect[1], right = (int32_t)rect[2], bottom = (int32_t)rect[3];
        if (left < 0 || left > right || left > (int32_t)desc[6] || top < 0 || top > bottom || top > (int32_t)desc[7]) return DX_E_INVALIDCALL;
    } else {
        left = 0, top = 0, right = (int32_t)desc[6], bottom = (int32_t)desc[7];
    }
    uint32_t blend = (colour & 0xff000000u) != 0xff000000u;
    if (!blend && has_alpha((int32_t)desc[0])) blend = 1;
    const uint32_t begun = self->begun;
    if (begun == 0) {
        const uint32_t r = COM(0x496a61, P(self), XSPRITE_BEGIN);
        if (FAILED(r)) return r;
    }
    DEVICE(0x496a77, DEV8_SET_TEXTURE, 0, texture);
    STATE(0x496a94, self->alpha_blend != 0 ? RS_ALPHABLENDENABLE : RS_ALPHATESTENABLE, blend);

    const float width = (float)(int32_t)((uint32_t)right - (uint32_t)left), height = (float)(int32_t)((uint32_t)bottom - (uint32_t)top);
    const float us = (float)(1.0f / (ld)desc[6]), vs = (float)(1.0f / (ld)desc[7]);
    const float u0 = (float)((ld)left * us), u1 = (float)((ld)right * us);
    const float v0 = (float)((ld)top * vs), v1 = (float)((ld)bottom * vs);
    if (self->clips != 0) {
        vertex_rhw q[4] = { { 0.0f, 0.0f, 0.0f, 1.0f, colour, u0, v0 }, { 0.0f, height, 0.0f, 1.0f, colour, u0, v1 },
                            { width, height, 0.0f, 1.0f, colour, u1, v1 }, { width, 0.0f, 0.0f, 1.0f, colour, u1, v0 } };
        for (int i = 0; i != 4; i++) {
            if (transform != 0) gc3(0x496bf9, 0x4800e7u, P(&q[i]), P(&q[i]), transform);   /* slot 10 of the math table */
            q[i].x = q[i].x - 0.5f;
            q[i].y = q[i].y - 0.5f;
            q[i].z = 0.0f;
            q[i].rhw = 1.0f;
        }
        DEVICE(0x496d19, DEV8_DRAW_UP, 6, 2, P(q), sizeof q[0]);      /* a fan of 2 triangles */
    } else {
        vertex_xyz q[4] = { { 0.0f, 0.0f, 0.0f, colour, u0, v0 }, { 0.0f, height, 0.0f, colour, u0, v1 },
                            { width, height, 0.0f, colour, u1, v1 }, { width, 0.0f, 0.0f, colour, u1, v0 } };
        if (transform != 0)
            for (int i = 0; i != 4; i++) gc3(0x496cfe, 0x4800e7u, P(&q[i]), P(&q[i]), transform);
        DEVICE(0x496d19, DEV8_DRAW_UP, 6, 2, P(q), sizeof q[0]);
    }
    if (begun == 0) {
        const uint32_t r = COM(0x496d28, P(self), XSPRITE_END);
        if (FAILED(r)) return r;
    }
    return 0;
}
/* FUN_0049638a */
uint32_t dx_sprite_end(dx_sprite *self)
{
    if (self->begun == 0) return DX_E_FAIL;
    DEVICE(0x4963a5, DEV8_APPLY_STATE_BLOCK, self->state_before);
    self->begun = 0;
    return 0;
}

/* ---- a lost device ---- */
/* FUN_004963b5: the state blocks go; `begun` stays */
uint32_t dx_sprite_lost(dx_sprite *self)
{
    if (self->device == 0) return 0;
    if (self->state_own != 0) {
        DEVICE(0x4963cc, DEV8_DELETE_STATE_BLOCK, self->state_own);
        self->state_own = 0;
    }
    if (self->state_before != 0) {
        DEVICE(0x4963e4, DEV8_DELETE_STATE_BLOCK, self->state_before);
        self->state_before = 0;
    }
    return 0;
}
/* FUN_004963f4: the next Begin records them again */
uint32_t dx_sprite_reset(void) { return 0; }

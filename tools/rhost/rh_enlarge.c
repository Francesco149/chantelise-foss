/* rh_enlarge.c — the product's full screen (rh_product.c "the device"): the finished picture enlarged with a linear filter.
 * The original changes the display's mode and the monitor or the card enlarges the picture, smoothly. Our full screen is a window, and Present's own stretch takes the
 * nearest pixel: 1024x768 on 1440x1080 has pixels one and two wide side by side. So the back buffer is copied into a texture, drawn once into the back buffer of a
 * swap chain as large as the monitor, black beside the picture, and that one is presented: so nothing another window drew over the bars stays there. The game's device, back buffer and frame stay as they are: every state changed here is
 * read before and put back after (the device is never a "pure" one: src/window.c device_make). What a card refuses is left to Present's stretch. */
#define COBJMACROS
#include "rhost.h"
#include <d3d8.h>

static struct { IDirect3DSwapChain8 *chain; IDirect3DTexture8 *tex; IDirect3DSurface8 *in, *out; UINT w, h; LONG cw, ch; int refused; } E;     /* in: the texture's surface; out, cw x ch: the chain's back buffer */
#define DROP(p) do { if (p) { IUnknown_Release((IUnknown *)(p)); (p) = NULL; } } while (0)

/* before Reset, which fails while something of ours lives in the card's memory */
void rh_enlarge_forget(void) { DROP(E.in); DROP(E.out); DROP(E.tex); DROP(E.chain); E.refused = 0; }

static int made(IDirect3DDevice8 *d, HWND w, const D3DSURFACE_DESC *b, LONG cw, LONG ch)
{
    if (E.chain && E.w == b->Width && E.h == b->Height && E.cw == cw && E.ch == ch) return 1;
    rh_enlarge_forget();
    D3DPRESENT_PARAMETERS p = { .BackBufferWidth = (UINT)cw, .BackBufferHeight = (UINT)ch, .BackBufferFormat = b->Format, .BackBufferCount = 1, .SwapEffect = D3DSWAPEFFECT_COPY,
                                .hDeviceWindow = w, .Windowed = TRUE };
    HRESULT r = b->MultiSampleType != D3DMULTISAMPLE_NONE ? E_FAIL : IDirect3DDevice8_CreateTexture(d, b->Width, b->Height, 1, D3DUSAGE_RENDERTARGET, b->Format, D3DPOOL_DEFAULT, &E.tex);
    if (r >= 0) r = IDirect3DTexture8_GetSurfaceLevel(E.tex, 0, &E.in);
    if (r >= 0) r = IDirect3DDevice8_CreateAdditionalSwapChain(d, &p, &E.chain);
    if (r >= 0) r = IDirect3DSwapChain8_GetBackBuffer(E.chain, 0, D3DBACKBUFFER_TYPE_MONO, &E.out);
    if (r < 0) {
        rh_log("full screen: no smooth picture (%08lx), Present enlarges it\n", (unsigned long)r);
        rh_enlarge_forget(); E.refused = r != D3DERR_DEVICELOST;       /* lost: Present tells the game, which asks for Reset */
        return 0;
    }
    E.w = b->Width; E.h = b->Height; E.cw = cw; E.ch = ch;
    rh_log("full screen: %ux%u drawn into %ldx%ld with a linear filter\n", E.w, E.h, cw, ch);
    return 1;
}

static const struct { D3DRENDERSTATETYPE s; DWORD v; } RS[] = {
    { D3DRS_ZENABLE, D3DZB_FALSE }, { D3DRS_ZWRITEENABLE, FALSE }, { D3DRS_ALPHATESTENABLE, FALSE }, { D3DRS_ALPHABLENDENABLE, FALSE }, { D3DRS_FOGENABLE, FALSE },
    { D3DRS_STENCILENABLE, FALSE }, { D3DRS_CULLMODE, D3DCULL_NONE }, { D3DRS_FILLMODE, D3DFILL_SOLID }, { D3DRS_SPECULARENABLE, FALSE }, { D3DRS_DITHERENABLE, FALSE },
    { D3DRS_WRAP0, 0 }, { D3DRS_COLORWRITEENABLE, 15 }, { D3DRS_CLIPPING, TRUE }, { D3DRS_CLIPPLANEENABLE, 0 } };
static const struct { DWORD stage; D3DTEXTURESTAGESTATETYPE s; DWORD v; } TS[] = {
    { 0, D3DTSS_COLOROP, D3DTOP_SELECTARG1 }, { 0, D3DTSS_COLORARG1, D3DTA_TEXTURE }, { 0, D3DTSS_ALPHAOP, D3DTOP_DISABLE }, { 0, D3DTSS_RESULTARG, D3DTA_CURRENT },
    { 0, D3DTSS_TEXCOORDINDEX, 0 }, { 0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE }, { 0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP }, { 0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP },
    { 0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR }, { 0, D3DTSS_MINFILTER, D3DTEXF_LINEAR }, { 0, D3DTSS_MIPFILTER, D3DTEXF_NONE },
    { 1, D3DTSS_COLOROP, D3DTOP_DISABLE }, { 1, D3DTSS_ALPHAOP, D3DTOP_DISABLE } };
#define N(a) ((int)(sizeof(a) / sizeof *(a)))

static HRESULT draw(IDirect3DDevice8 *d, IDirect3DSurface8 *back, const RECT *to)
{
    DWORD rs[N(RS)], ts[N(TS)], vs = 0, ps = 0; UINT stride = 0; D3DVIEWPORT8 vp;
    IDirect3DSurface8 *depth = NULL, *target = NULL; IDirect3DBaseTexture8 *tex = NULL; IDirect3DVertexBuffer8 *vb = NULL;
    const float l = (float)to->left - 0.5f, t = (float)to->top - 0.5f, x = (float)to->right - 0.5f, y = (float)to->bottom - 0.5f;   /* a pixel's middle is at whole numbers there */
    const struct { float x, y, z, w, u, v; } q[4] = { { l, t, 0, 1, 0, 0 }, { x, t, 0, 1, 1, 0 }, { l, y, 0, 1, 0, 1 }, { x, y, 0, 1, 1, 1 } };
    HRESULT r = IDirect3DDevice8_CopyRects(d, back, NULL, 0, E.in, NULL);
    if (r < 0 || (r = IDirect3DDevice8_GetRenderTarget(d, &target)) < 0) return r;
    IDirect3DDevice8_GetDepthStencilSurface(d, &depth);
    IDirect3DDevice8_GetViewport(d, &vp);
    IDirect3DDevice8_GetVertexShader(d, &vs); IDirect3DDevice8_GetPixelShader(d, &ps);
    IDirect3DDevice8_GetTexture(d, 0, &tex); IDirect3DDevice8_GetStreamSource(d, 0, &vb, &stride);
    for (int i = 0; i < N(RS); i++) IDirect3DDevice8_GetRenderState(d, RS[i].s, &rs[i]);
    for (int i = 0; i < N(TS); i++) IDirect3DDevice8_GetTextureStageState(d, TS[i].stage, TS[i].s, &ts[i]);

    if ((r = IDirect3DDevice8_SetRenderTarget(d, E.out, NULL)) >= 0) {
        for (int i = 0; i < N(RS); i++) IDirect3DDevice8_SetRenderState(d, RS[i].s, RS[i].v);
        for (int i = 0; i < N(TS); i++) IDirect3DDevice8_SetTextureStageState(d, TS[i].stage, TS[i].s, TS[i].v);
        IDirect3DDevice8_SetPixelShader(d, 0); IDirect3DDevice8_SetVertexShader(d, D3DFVF_XYZRHW | D3DFVF_TEX1);
        IDirect3DDevice8_SetTexture(d, 0, (IDirect3DBaseTexture8 *)E.tex);
        IDirect3DDevice8_Clear(d, 0, NULL, D3DCLEAR_TARGET, 0, 1.0f, 0);
        if ((r = IDirect3DDevice8_BeginScene(d)) >= 0) {
            r = IDirect3DDevice8_DrawPrimitiveUP(d, D3DPT_TRIANGLESTRIP, 2, q, sizeof *q);
            IDirect3DDevice8_EndScene(d);
        }
    }
    IDirect3DDevice8_SetRenderTarget(d, target, depth); IDirect3DDevice8_SetViewport(d, &vp);
    for (int i = 0; i < N(RS); i++) IDirect3DDevice8_SetRenderState(d, RS[i].s, rs[i]);
    for (int i = 0; i < N(TS); i++) IDirect3DDevice8_SetTextureStageState(d, TS[i].stage, TS[i].s, ts[i]);
    IDirect3DDevice8_SetVertexShader(d, vs); IDirect3DDevice8_SetPixelShader(d, ps);
    IDirect3DDevice8_SetTexture(d, 0, tex); IDirect3DDevice8_SetStreamSource(d, 0, vb, stride);
    DROP(target); DROP(depth); DROP(tex); DROP(vb);
    return r;
}

/* 1: presented, *result is Present's; 0: nothing done, the caller presents */
int rh_enlarge(IDirect3DDevice8 *d, HWND w, const RECT *to, HRESULT *result)
{
    RECT all;
    IDirect3DSurface8 *back = NULL; D3DSURFACE_DESC b;
    if (E.refused || !GetClientRect(w, &all) || IDirect3DDevice8_GetBackBuffer(d, 0, D3DBACKBUFFER_TYPE_MONO, &back) < 0) return 0;
    int done = 0;
    if (IDirect3DSurface8_GetDesc(back, &b) >= 0 && made(d, w, &b, all.right, all.bottom) && draw(d, back, to) >= 0) {
        *result = IDirect3DSwapChain8_Present(E.chain, NULL, NULL, w, NULL);
        done = 1;
    }
    DROP(back);
    return done;
}

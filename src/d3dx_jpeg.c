/* d3dx_jpeg.c — src/d3dx_jpeg.h
 *
 * Behind gates, never ported (only a real JPEG gets there; in the standalone a call names itself and stops):
 *   0x4a633d start_decompress   0x4a62b9 read_scanlines   0x4a6106 finish_decompress   0x4a5ef9 default_decompress_parms
 *   0x4b581a jpeg_abort         0x4b48d8 initial_setup    0x4b4c9b start_input_pass
 *   the markers: 0x4a7576 next_marker  0x4a63fe SOI  0x4a648c SOF  0x4a6def DAC  0x4a6f46 DHT  0x4a71da DQT  0x4a6787 SOS
 *                0x4a7403 DRI  0x4a74da skip
 * and, through pointers, what jpeg_std_error and the two inits leave in the tables (emit_message, output_message, the virtual arrays ...).
 * Shadows: none for what the longjmp passes through (error exit, read_header, consume_input, the markers' three readers) and none for the
 * three that take the memory manager down (destroy_decompress, destroy, self_destruct): cinfo lies in the caller's stack frame, which a
 * shadow does not roll back, so the second run would find the manager gone already. Probes compare all of them. */
#include "d3dx_jpeg.h"
#include "gate.h"
#include "sysapi.h"
#include <string.h>

#define P(x) ((uint32_t)(uintptr_t)(x))
#define AT(a) ((uint8_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define I(a) (*(int32_t *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))

#define E_FAIL_ 0x80004005u
#define E_OUTOFMEMORY_ 0x8007000eu
#define FMT_X8R8G8B8 0x16u
#define FMT_L8 0x32u
/* jpeg_decompress_struct (boolean is a byte here) */
#define CINFO_SIZE 0x1a8u
#define C_ERR 0x00
#define C_MEM 0x04
#define C_PROGRESS 0x08
#define C_IS_DECOMPRESSOR 0x0c
#define C_STATE 0x10
#define C_SRC 0x14
#define C_DCT_METHOD 0x44
#define C_WIDTH 0x5c
#define C_HEIGHT 0x60
#define C_COMPONENTS 0x68
#define C_SCANLINE 0x78
#define C_INPUT_SCAN 0x7c
#define C_OUTPUT_SCAN 0x84
#define C_COEF_BITS 0x8c
#define C_QUANT 0x90
#define C_DC_HUFF 0xa0
#define C_AC_HUFF 0xb0
#define C_COMP_INFO 0xc4
#define C_UNREAD 0x178
#define C_INPUTCTL 0x18c
#define C_MARKER 0x190
/* jpeg_error_mgr, 0x84 bytes; D3DX puts its jmp_buf right behind */
#define ERR_EXIT 0x00
#define ERR_EMIT 0x04
#define ERR_OUTPUT 0x08
#define ERR_RESET 0x10
#define ERR_CODE 0x14
#define ERR_PARM 0x18
#define ERR_WARNINGS 0x6c
#define ERR_JMPBUF 0x84
/* states */
#define DSTATE_START 0xc8
#define DSTATE_INHEADER 0xc9
#define DSTATE_READY 0xca
#define DSTATE_STOPPING 0xd2
/* what the port stores and compares against: retail's functions */
#define FN_NOTHING 0x49a85cu

/* ---- setjmp / longjmp as the exe's library has them, because either side's can be the one jumping: retail's error exit calls retail's
 * _longjmp on a buffer the port filled, and the port's error exit may be asked to leave through a buffer retail's _setjmp3 filled.
 * The buffer: [0] EBP [1] EBX [2] EDI [3] ESI [4] ESP (at the call) [5] EIP [6] fs:0 [7] try level [8] 'VC20' [9] unwind function.
 * The port's own registers do not all survive that way (EBP is none here, and _longjmp reads [EBP + 8] for a debugger): they wait in a
 * record of the port's, and the buffer resumes in a stub that takes them from there. */
typedef struct { uint32_t ebp, ebx, esi, edi, eip; } jpg_regs;
static __attribute__((naked, noinline, returns_twice)) int jpg_setjmp(uint32_t *buffer, jpg_regs *own)
{
    __asm__("movl 4(%esp), %edx\n\t"
            "movl 8(%esp), %ecx\n\t"
            "movl %ebp, 0(%ecx)\n\t"
            "movl %ebx, 4(%ecx)\n\t"
            "movl %esi, 8(%ecx)\n\t"
            "movl %edi, 12(%ecx)\n\t"
            "movl (%esp), %eax\n\t"
            "movl %eax, 16(%ecx)\n\t"
            "movl %esp, 0(%edx)\n\t"
            "movl $0, 4(%edx)\n\t"
            "movl $0, 8(%edx)\n\t"
            "movl %ecx, 12(%edx)\n\t"
            "movl %esp, 16(%edx)\n\t"
            "movl $1f, 20(%edx)\n\t"
            "movl %fs:0, %eax\n\t"
            "movl %eax, 24(%edx)\n\t"
            "movl $-1, 28(%edx)\n\t"
            "movl $0x56433230, 32(%edx)\n\t"
            "movl $0, 36(%edx)\n\t"
            "xorl %eax, %eax\n\t"
            "ret\n"
            "1:\n\t"
            "movl 0(%esi), %ebp\n\t"
            "movl 4(%esi), %ebx\n\t"
            "movl 12(%esi), %edi\n\t"
            "movl 16(%esi), %edx\n\t"
            "movl 8(%esi), %esi\n\t"
            "jmp *%edx");
}
/* _longjmp(buffer, 1) less its unwinding: nothing between a setjmp here and the error exit puts a handler on fs:0 */
static __attribute__((naked, noinline, noreturn)) void jpg_jump(uint32_t buffer)
{
    __asm__("movl 4(%esp), %edx\n\t"
            "movl 0(%edx), %ebp\n\t"
            "movl 4(%edx), %ebx\n\t"
            "movl 8(%edx), %edi\n\t"
            "movl 12(%edx), %esi\n\t"
            "movl $1, %eax\n\t"
            "movl 16(%edx), %esp\n\t"
            "addl $4, %esp\n\t"
            "jmp *20(%edx)");
}
/* _longjmp's note for a debugger (__NLG_Notify): where it goes, the word above that frame's return address, the frame */
static void jump_note(uint32_t to, uint32_t word, uint32_t frame)
{
    W(0x536f8cu) = to;
    W(0x536f90u) = word;
    W(0x536f94u) = frame;
}

/* ERREXIT: the code is in place; (*cinfo->err->error_exit)(cinfo) */
static void report(uint32_t site, uint32_t cinfo, uint32_t code)
{
    W(W(cinfo + C_ERR) + ERR_CODE) = code;
    gc1(site, W(W(cinfo + C_ERR) + ERR_EXIT), cinfo);
}
static void report1(uint32_t site, uint32_t cinfo, uint32_t code, uint32_t parm)
{
    W(W(cinfo + C_ERR) + ERR_CODE) = code;
    W(W(cinfo + C_ERR) + ERR_PARM) = parm;
    gc1(site, W(W(cinfo + C_ERR) + ERR_EXIT), cinfo);
}

/* ---- D3DX's error manager and source ---- */
/* FUN_00499e2e: the error_exit D3DX installs: the message, then back to the reader. Its output_message does nothing until the header
 * has been read, and that nothing is a lone RET with no room for a jump: not called */
void dx_jpeg_error_exit(uint32_t cinfo)
{
    const uint32_t say = W(W(cinfo + C_ERR) + ERR_OUTPUT);
    if (say != FN_NOTHING) gc1(0x499e36, say, cinfo);
    const uint32_t buffer = W(cinfo + C_ERR) + ERR_JMPBUF;
    g_gate.leave(W(buffer + 16));
    jump_note(W(buffer + 20), W(W(buffer) + 8), W(buffer));
    jpg_jump(buffer);
}
/* FUN_00499e4a: the source's fill_input_buffer: the whole file again, from the start. Its BOOL is AL over the source's address */
uint32_t dx_jpeg_fill_buffer(uint32_t cinfo)
{
    const uint32_t src = W(cinfo + C_SRC);
    W(src) = W(src + 0x1c);                          /* next_input_byte = D3DX's data */
    W(src + 4) = W(src + 0x20);                      /* bytes_in_buffer = its size */
    return (src & 0xffffff00u) | 1;
}
/* FUN_0049a85c: one RET, the callback for what needs none */
void dx_jpeg_nothing(void)
{
}

/* ---- the reader ---- */
/* FUN_00499e70: thiscall. The error manager, the jmp_buf and cinfo stay where retail has them in its frame (their addresses go out).
 * A JPEG is read into new[] rows of L8 (one component) or X8R8G8B8 (three, the X byte 0) */
uint32_t dx_jpeg_load(dx_jpeg_image *self, uint32_t data, uint32_t size)
{
    const uint32_t out = P(self);
    char *frame = g_gate.buf(0x499e70u);             /* retail's EBP - 0x274 */
    const uint32_t err = P(frame), jmpbuf = err + ERR_JMPBUF, cinfo = err + 0xc4;
    uint32_t rc, rows;
    W(cinfo + C_ERR) = gc1(0x499e86, 0x4a7bf6u, err);
    W(err + ERR_EXIT) = 0x499e2eu;
    W(err + ERR_OUTPUT) = FN_NOTHING;
    port_mark mark;
    g_gate.mark(&mark);
    jpg_regs back;
    if (jpg_setjmp((uint32_t *)AT(jmpbuf), &back) != 0) {
        g_gate.unwind(&mark);
        jump_note(0x499eb4u, data, err + 0x274);     /* the note as it reads after retail's own setjmp: whoever jumped noted the port's */
        rc = E_FAIL_;
        goto done;
    }
    gc3(0x499ed3, 0x4a5e34u, cinfo, 0x3d, CINFO_SIZE);
    const uint32_t src = gc3(0x499ee8, W(W(cinfo + C_MEM)), cinfo, 0, 0x24);      /* alloc_small, the permanent pool */
    W(cinfo + C_SRC) = src;
    W(src + 0x20) = size;
    W(src + 0x08) = FN_NOTHING;                      /* init_source */
    W(src + 0x0c) = 0x499e4au;                       /* fill_input_buffer */
    W(src + 0x10) = 0x499e5fu;                       /* skip_input_data */
    W(src + 0x14) = 0x4a794fu;                       /* resync_to_restart */
    W(src + 0x18) = FN_NOTHING;                      /* term_source */
    W(src + 4) = 0;
    W(src) = 0;
    W(src + 0x1c) = data;
    gc2(0x499f2f, 0x4a61adu, cinfo, 1);
    if (gc0(0x499f37, 0x49465cu) == 0) W(cinfo + C_DCT_METHOD) = 1;              /* JDCT_IFAST without MMX */
    W(err + ERR_OUTPUT) = 0x4a7b00u;
    gc1(0x499f57, 0x4a633du, cinfo);
    const uint32_t components = W(cinfo + C_COMPONENTS);
    if (components != 1 && components != 3) {
        rc = E_FAIL_;
        goto done;
    }
    const uint32_t width = W(cinfo + C_WIDTH);
    if (components == 1) {
        W(out) = FMT_L8;
        W(out + 0x30) = width;                       /* pitch */
    } else {
        W(out + 0x30) = width << 2;
        W(out) = FMT_X8R8G8B8;
    }
    W(out + 0x34) = 0;                               /* palette */
    W(out + 0x0c) = width;
    const uint32_t height = W(cinfo + C_HEIGHT);
    W(out + 0x10) = height;
    W(out + 0x14) = 1;                               /* depth */
    if (W(out + 0x40) != 0) {                        /* the pixels are wanted, not only the sizes */
        const uint32_t bytes = W(out + 0x30) * height;
        W(out + 0x38) = 1;                           /* they are the image's to delete */
        const uint32_t pixels = gc1(0x499fbf, 0x4c2132u, bytes);
        W(out + 4) = pixels;
        if (pixels == 0) {
            rc = E_OUTOFMEMORY_;
            goto done;
        }
        const uint32_t stride = W(cinfo + C_WIDTH) * W(cinfo + C_COMPONENTS);
        rows = gc4(0x499ff3, W(W(cinfo + C_MEM) + 8), cinfo, 1, stride, 1);      /* alloc_sarray, the image's pool: one row */
        if (rows == 0) {
            rc = E_OUTOFMEMORY_;
            goto done;
        }
        if (W(out) == FMT_L8) {
            if (W(cinfo + C_SCANLINE) < W(cinfo + C_HEIGHT)) {
                uint32_t to = W(out + 4);
                do {
                    gc3(0x49a02b, 0x4a62b9u, cinfo, rows, 1);
                    memcpy(AT(to), AT(W(rows)), W(cinfo + C_WIDTH));
                    to += W(cinfo + C_WIDTH);
                } while (W(cinfo + C_SCANLINE) < W(cinfo + C_HEIGHT));
            }
        } else if (W(out) == FMT_X8R8G8B8) {
            uint32_t to = W(out + 4);
            while (W(cinfo + C_SCANLINE) < W(cinfo + C_HEIGHT)) {
                gc3(0x49a079, 0x4a62b9u, cinfo, rows, 1);
                uint32_t from = W(rows);
                const uint32_t end = to + W(cinfo + C_WIDTH) * 4;
                for (; to < end; to += 4, from += 3) W(to) = (uint32_t)B(from) << 16 | (uint32_t)B(from + 1) << 8 | B(from + 2);
            }
        }
        gc1(0x49a0c2, 0x4a6106u, cinfo);
    }
    rc = 0;
done:
    gc1(0x49a0d1, 0x4a5ef4u, cinfo);
    return rc;
}

/* ---- jdapimin ---- */
/* FUN_004a5e34: jpeg_CreateDecompress */
void dx_jpeg_create_decompress(uint32_t cinfo, int32_t version, uint32_t structsize)
{
    W(cinfo + C_MEM) = 0;
    if (version != 0x3d) {                           /* JERR_BAD_LIB_VERSION */
        W(W(cinfo + C_ERR) + ERR_CODE) = 0xa;
        W(W(cinfo + C_ERR) + ERR_PARM) = 0x3d;
        W(W(cinfo + C_ERR) + ERR_PARM + 4) = (uint32_t)version;
        gc1(0x4a5e60, W(W(cinfo + C_ERR) + ERR_EXIT), cinfo);
    }
    if (structsize != CINFO_SIZE) {                  /* JERR_BAD_STRUCT_SIZE */
        W(W(cinfo + C_ERR) + ERR_CODE) = 0x13;
        W(W(cinfo + C_ERR) + ERR_PARM) = CINFO_SIZE;
        W(W(cinfo + C_ERR) + ERR_PARM + 4) = structsize;
        gc1(0x4a5e86, W(W(cinfo + C_ERR) + ERR_EXIT), cinfo);
    }
    const uint32_t err = W(cinfo + C_ERR);
    memset(AT(cinfo), 0, CINFO_SIZE);
    W(cinfo + C_ERR) = err;
    B(cinfo + C_IS_DECOMPRESSOR) = 1;
    gc1(0x4a5e9c, 0x4b5766u, cinfo);                 /* the memory manager */
    W(cinfo + C_PROGRESS) = 0;
    W(cinfo + C_SRC) = 0;
    for (uint32_t i = 0; i < 4; i++) W(cinfo + C_QUANT + 4 * i) = 0;
    for (uint32_t i = 0; i < 4; i++) {
        W(cinfo + C_DC_HUFF + 4 * i) = 0;
        W(cinfo + C_AC_HUFF + 4 * i) = 0;
    }
    gc1(0x4a5eca, 0x4a7a68u, cinfo);                 /* the marker reader */
    gc1(0x4a5ed0, 0x4b4db0u, cinfo);                 /* the input controller */
    if (B(0x5356e0u) == 2) B(0x5356e0u) = (uint8_t)gc0(0x4a5ee0, 0x4b48a6u);     /* MMX: asked once */
    W(cinfo + C_STATE) = DSTATE_START;
}
/* FUN_004a5ef4: a jmp to jpeg_destroy */
void dx_jpeg_destroy_decompress(uint32_t cinfo)
{
    gc1(0x4a5ef4, 0x4b583cu, cinfo);
}
/* FUN_004b583c: jpeg_destroy: the pools and the manager go through the manager's own self_destruct */
void dx_jpeg_destroy(uint32_t cinfo)
{
    const uint32_t mem = W(cinfo + C_MEM);
    if (mem != 0) gc1(0x4b5849, W(mem + 0x28), cinfo);
    W(cinfo + C_MEM) = 0;
    W(cinfo + C_STATE) = 0;
}
/* FUN_004a606c: jpeg_consume_input */
uint32_t dx_jpeg_consume_input(uint32_t cinfo)
{
    const int32_t state = I(cinfo + C_STATE);
    if (state == DSTATE_START) {
        gc1(0x4a60d1, W(W(cinfo + C_INPUTCTL) + 4), cinfo);                      /* reset_input_controller */
        gc1(0x4a60d8, W(W(cinfo + C_SRC) + 8), cinfo);                           /* init_source */
        W(cinfo + C_STATE) = DSTATE_INHEADER;
    } else if (state != DSTATE_INHEADER) {
        if (state == DSTATE_READY) return 1;         /* JPEG_REACHED_SOS */
        if ((state > DSTATE_READY && state <= 0xd0) || state == DSTATE_STOPPING) return gc1(0x4a60a5, W(W(cinfo + C_INPUTCTL)), cinfo);
        report1(0x4a60c0, cinfo, 0x12, W(cinfo + C_STATE));                      /* JERR_BAD_STATE */
        return 0;
    }
    const uint32_t got = gc1(0x4a60eb, W(W(cinfo + C_INPUTCTL)), cinfo);         /* consume_input */
    if (got == 1) {
        gcr0(0x4a60f5, 0x4a5ef9u, 0, cinfo);         /* default_decompress_parms */
        W(cinfo + C_STATE) = DSTATE_READY;
    }
    return got;
}
/* FUN_004a61ad: jpeg_read_header */
uint32_t dx_jpeg_read_header(uint32_t cinfo, uint32_t require_image)
{
    const int32_t state = I(cinfo + C_STATE);
    if (state != DSTATE_START && state != DSTATE_INHEADER) report1(0x4a61d7, cinfo, 0x12, W(cinfo + C_STATE));
    const uint32_t got = gc1(0x4a61db, 0x4a606cu, cinfo);
    if (got != 2) return got;                        /* a scan starts (1), or suspended (0) */
    if ((uint8_t)require_image != 0) report(0x4a61fc, cinfo, 0x32);              /* JERR_NO_IMAGE */
    gc1(0x4a6200, 0x4b581au, cinfo);                 /* jpeg_abort: a file of tables only */
    return 2;
}

/* ---- jdmarker ---- */
/* FUN_004a764d: the file must start with SOI. The two bytes are taken without looking how many there are: an empty file is read past,
 * a file of one byte is refilled and gives that byte twice. Its BOOL is AL: over fill_input_buffer's answer, or over cinfo */
uint32_t dx_jpeg_first_marker(uint32_t cinfo)
{
    const uint32_t src = W(cinfo + C_SRC);
    uint32_t left = W(src + 4), at = W(src);
    if (left == 0) {
        const uint32_t more = gc1(0x4a7664, W(src + 0x0c), cinfo);
        if ((uint8_t)more == 0) return more & 0xffffff00u;
        at = W(src);
        left = W(src + 4);
    }
    const uint32_t first = B(at++);
    if (--left == 0) {
        const uint32_t more = gc1(0x4a7681, W(src + 0x0c), cinfo);
        if ((uint8_t)more == 0) return more & 0xffffff00u;
        at = W(src);
        left = W(src + 4);
    }
    const uint32_t second = B(at++);
    left--;
    if (first != 0xff || second != 0xd8) {           /* JERR_NO_SOI */
        W(W(cinfo + C_ERR) + ERR_CODE) = 0x34;
        W(W(cinfo + C_ERR) + ERR_PARM) = first;
        W(W(cinfo + C_ERR) + ERR_PARM + 4) = second;
        gc1(0x4a76c9, W(W(cinfo + C_ERR) + ERR_EXIT), cinfo);
    }
    W(cinfo + C_UNREAD) = second;
    W(src) = at;
    W(src + 4) = left;
    return (cinfo & 0xffffff00u) | 1;
}
/* FUN_004a76e4: read_markers: one marker after another until a scan or the end. 0 = the data ran out */
uint32_t dx_jpeg_read_markers(uint32_t cinfo)
{
    for (;;) {
        if (W(cinfo + C_UNREAD) == 0) {
            const uint8_t got = B(W(cinfo + C_MARKER) + 0x50) == 0 ? (uint8_t)gc1(0x4a7706, 0x4a764du, cinfo)      /* no SOI yet */
                                                                  : (uint8_t)gc1(0x4a770d, 0x4a7576u, cinfo);
            if (got == 0) return 0;
        }
        const int32_t m = I(cinfo + C_UNREAD);
        uint8_t ok = 1;
        if ((m >= 0xc5 && m <= 0xc8) || m == 0xc3 || m == 0xcb || (m >= 0xcd && m <= 0xcf)) {
            report1(0x4a780a, cinfo, 0x3b, W(cinfo + C_UNREAD));                  /* JERR_SOF_UNSUPPORTED */
        } else if (m == 0xc0 || m == 0xc1 || m == 0xc2 || m == 0xc9 || m == 0xca) {                   /* SOF */
            g_gate.esi = cinfo;                      /* CL = progressive, the stack argument = arithmetic coding */
            ok = (uint8_t)gct1(0x4a77ad, 0x4a648cu, m == 0xc2 || m == 0xca, m >= 0xc9);
        } else if (m == 0xc4) {
            ok = (uint8_t)gcr0(0x4a7779, 0x4a6f46u, cinfo, cinfo);                /* DHT */
        } else if (m == 0xcc) {
            ok = (uint8_t)gcr0(0x4a7799, 0x4a6defu, 0, cinfo);                    /* DAC */
        } else if (m == 0xd8) {
            ok = (uint8_t)gcr0(0x4a7812, 0x4a63feu, 0, cinfo);                    /* SOI */
        } else if (m == 0xda) {                                                   /* SOS: the scan is the caller's */
            if ((uint8_t)gcr0(0x4a789f, 0x4a6787u, 0, cinfo) == 0) return 0;
            W(cinfo + C_UNREAD) = 0;
            return 1;
        } else if (m == 0xd9) {                                                   /* EOI */
            W(W(cinfo + C_ERR) + ERR_CODE) = 0x54;
            gc2(0x4a78c1, W(W(cinfo + C_ERR) + ERR_EMIT), cinfo, 1);
            W(cinfo + C_UNREAD) = 0;
            return 2;
        } else if (m == 1 || (m >= 0xd0 && m <= 0xd7)) {                          /* TEM, RSTn: a trace and nothing else */
            W(W(cinfo + C_ERR) + ERR_CODE) = 0x5b;
            W(W(cinfo + C_ERR) + ERR_PARM) = W(cinfo + C_UNREAD);
            gc2(0x4a7832, W(W(cinfo + C_ERR) + ERR_EMIT), cinfo, 1);
        } else if (m == 0xdb) {
            ok = (uint8_t)gcr0(0x4a783a, 0x4a71dau, cinfo, cinfo);                /* DQT */
        } else if (m == 0xdc) {
            ok = (uint8_t)gc1(0x4a7889, 0x4a74dau, cinfo);                        /* DNL: skipped */
        } else if (m == 0xdd) {
            ok = (uint8_t)gc1(0x4a7881, 0x4a7403u, cinfo);                        /* DRI */
        } else if (m >= 0xe0 && m <= 0xef) {                                      /* APPn */
            ok = (uint8_t)gc1(0x4a7877, W(W(cinfo + C_MARKER) + 0x10 + 4 * (uint32_t)(m - 0xe0)), cinfo);
        } else if (m == 0xfe) {                                                   /* COM */
            ok = (uint8_t)gc1(0x4a786b, W(W(cinfo + C_MARKER) + 0x0c), cinfo);
        } else {
            report1(0x4a780a, cinfo, 0x43, W(cinfo + C_UNREAD));                  /* JERR_UNKNOWN_MARKER */
        }
        if (ok == 0) return 0;
        W(cinfo + C_UNREAD) = 0;
    }
}
/* FUN_004a7a3e: reset_marker_reader */
void dx_jpeg_reset_marker_reader(uint32_t cinfo)
{
    W(cinfo + C_COMP_INFO) = 0;                      /* until SOF */
    W(cinfo + C_INPUT_SCAN) = 0;
    W(cinfo + C_UNREAD) = 0;
    B(W(cinfo + C_MARKER) + 0x50) = 0;               /* saw_SOI */
    B(W(cinfo + C_MARKER) + 0x51) = 0;               /* saw_SOF */
    W(W(cinfo + C_MARKER) + 0x58) = 0;               /* discarded_bytes */
}
/* FUN_004a7a68: jinit_marker_reader. next_restart_num (+0x54) and the padding stay as malloc left them */
void dx_jpeg_marker_reader_init(uint32_t cinfo)
{
    const uint32_t marker = gc3(0x4a7a75, W(W(cinfo + C_MEM)), cinfo, 0, 0x5c);
    W(cinfo + C_MARKER) = marker;
    W(marker) = 0x4a7a3eu;                           /* reset_marker_reader */
    W(W(cinfo + C_MARKER) + 4) = 0x4a76e4u;          /* read_markers */
    W(W(cinfo + C_MARKER) + 8) = 0x4a78d1u;          /* read_restart_marker */
    W(W(cinfo + C_MARKER) + 0x0c) = 0x4a74dau;       /* COM: skip */
    for (uint32_t at = 0x10; at < 0x50; at += 4) W(W(cinfo + C_MARKER) + at) = 0x4a74dau;       /* APPn: skip */
    W(W(cinfo + C_MARKER) + 0x10) = 0x4a6a39u;       /* APP0 */
    W(W(cinfo + C_MARKER) + 0x48) = 0x4a6c75u;       /* APP14 */
    gc1(0x4a7add, 0x4a7a3eu, cinfo);
}

/* ---- jerror ---- */
/* FUN_004a7be5: reset_error_mgr */
void dx_jpeg_reset_error_mgr(uint32_t cinfo)
{
    W(W(cinfo + C_ERR) + ERR_WARNINGS) = 0;
    W(W(cinfo + C_ERR) + ERR_CODE) = 0;
}
/* FUN_004a7bf6: jpeg_std_error. msg_parm is left alone */
uint32_t dx_jpeg_std_error(uint32_t err)
{
    W(err + ERR_EXIT) = 0x4a7ae5u;
    W(err + ERR_EMIT) = 0x4a7b1du;
    W(err + ERR_OUTPUT) = 0x4a7b00u;
    W(err + 0x0c) = 0x4a7b4eu;                       /* format_message */
    W(err + ERR_RESET) = 0x4a7be5u;
    W(err + 0x68) = 0;                               /* trace_level */
    W(err + ERR_WARNINGS) = 0;
    W(err + ERR_CODE) = 0;
    W(err + 0x70) = 0x4d82e0u;                       /* the message table, its last index, no addon table */
    W(err + 0x74) = 0x77;
    W(err + 0x78) = 0;
    W(err + 0x7c) = 0;
    W(err + 0x80) = 0;
    return err;
}

/* FUN_004b48a6: the exe's patch to libjpeg: CPUID's MMX bit. Retail first looks whether EFLAGS' ID bit can be changed, as it can on
 * every processor that runs this */
uint32_t dx_jpeg_mmx(void)
{
    uint32_t r[4];
    g_sys.cpuid(1, r);
    return r[3] >> 23 & 1;
}

/* ---- jdinput ---- */
/* FUN_004b4cd5: consume_input while markers are read */
uint32_t dx_jpeg_consume_markers(uint32_t cinfo)
{
    const uint32_t ctl = W(cinfo + C_INPUTCTL);
    if (B(ctl + 0x11) != 0) return 2;                /* eoi_reached */
    const uint32_t got = gc1(0x4b4cf6, W(W(cinfo + C_MARKER) + 4), cinfo);       /* read_markers */
    if (got == 1) {                                  /* a scan */
        if (B(ctl + 0x14) != 0) {                    /* the first: inheaders */
            gcr0(0x4b4d3c, 0x4b48d8u, 0, cinfo);     /* initial_setup */
            B(ctl + 0x14) = 0;
        } else {
            if (B(ctl + 0x10) == 0) report(0x4b4d57, cinfo, 0x22);               /* JERR_EOI_EXPECTED */
            gc1(0x4b4d5b, 0x4b4c9bu, cinfo);         /* start_input_pass */
        }
    } else if (got == 2) {                           /* the end */
        B(ctl + 0x11) = 1;
        if (B(ctl + 0x14) != 0) {
            if (B(W(cinfo + C_MARKER) + 0x51) != 0) report(0x4b4d22, cinfo, 0x3a);              /* JERR_SOF_NO_SOS */
        } else if (I(cinfo + C_OUTPUT_SCAN) > I(cinfo + C_INPUT_SCAN)) {
            W(cinfo + C_OUTPUT_SCAN) = W(cinfo + C_INPUT_SCAN);
        }
    }
    return got;
}
/* FUN_004b4d68: reset_input_controller: the error manager and the marker reader too */
void dx_jpeg_reset_input_controller(uint32_t cinfo)
{
    const uint32_t ctl = W(cinfo + C_INPUTCTL);
    B(ctl + 0x10) = 0;                               /* has_multiple_scans */
    B(ctl + 0x11) = 0;                               /* eoi_reached */
    W(ctl) = 0x4b4cd5u;                              /* consume_input: markers again */
    B(ctl + 0x14) = 1;                               /* inheaders */
    gc1(0x4b4d88, W(W(cinfo + C_ERR) + ERR_RESET), cinfo);
    gc1(0x4b4d92, W(W(cinfo + C_MARKER)), cinfo);
    W(cinfo + C_COEF_BITS) = 0;
}
/* FUN_004b4db0: jinit_input_controller */
void dx_jpeg_input_controller_init(uint32_t cinfo)
{
    const uint32_t ctl = gc3(0x4b4dbd, W(W(cinfo + C_MEM)), cinfo, 0, 0x18);
    W(cinfo + C_INPUTCTL) = ctl;
    B(ctl + 0x10) = 0;
    B(ctl + 0x11) = 0;
    W(ctl) = 0x4b4cd5u;
    W(ctl + 4) = 0x4b4d68u;
    W(ctl + 8) = 0x4b4c9bu;                          /* start_input_pass */
    W(ctl + 0x0c) = 0x4b4d9fu;                       /* finish_input_pass */
    B(ctl + 0x14) = 1;
}

/* ---- jmemmgr, jmemnobs ----
 * The manager, 0x50 bytes: 11 methods, max_memory_to_use (0x2c), small_list[2] (0x30), large_list[2] (0x38), the virtual arrays' two
 * lists (0x40, 0x44), total_space_allocated (0x48). A pool: next, bytes_used, bytes_left, a word never written, the bytes */
#define MAX_ALLOC_CHUNK 1000000000u
#define MIN_SLOP 50u
/* out_of_memory (0x4b4df1, its EAX and EDX are cinfo and the place): JERR_OUT_OF_MEMORY with where it happened */
static void out_of_memory(uint32_t site, uint32_t cinfo, uint32_t which)     /* site: alloc_small's call of it */
{
    report1(site, cinfo, 0x35, which);
}
/* FUN_004b4e06: alloc_small */
uint32_t dx_jpeg_alloc_small(uint32_t cinfo, int32_t pool, uint32_t size)
{
    const uint32_t mem = W(cinfo + C_MEM);
    if (size > MAX_ALLOC_CHUNK - 16) out_of_memory(0x4b4e26, cinfo, 1);
    if ((size & 7) != 0) size += 8 - (size & 7);
    if (pool < 0 || pool >= 2) report1(0x4b4e56, cinfo, 0xc, (uint32_t)pool);    /* JERR_BAD_POOL_ID */
    const uint32_t list = mem + 0x30 + 4 * (uint32_t)pool;
    uint32_t last = 0, block = W(list);
    while (block != 0 && W(block + 8) < size) {
        last = block;
        block = W(block);
    }
    if (block == 0) {                                /* a new pool: with room to spare (the slop), less if malloc says no */
        const uint32_t least = size + 16;
        uint32_t slop = W((last == 0 ? 0x4d9d28u : 0x4d9d30u) + 4 * (uint32_t)pool);       /* first, extra: {1600, 16000}, {0, 5000} */
        if (slop > MAX_ALLOC_CHUNK - least) slop = MAX_ALLOC_CHUNK - least;
        while ((block = gc2(0x4b4ec0, 0x4b8978u, cinfo, slop + least)) == 0) {
            slop >>= 1;
            if (slop < MIN_SLOP) out_of_memory(0x4b4eb4, cinfo, 2);
        }
        W(mem + 0x48) += slop + least;
        W(block) = 0;
        W(block + 4) = 0;
        W(block + 8) = slop + size;
        W(last == 0 ? list : last) = block;
    }
    const uint32_t used = W(block + 4);
    W(block + 8) -= size;
    W(block + 4) = used + size;
    return block + 16 + used;
}
/* a chain of pools back to free() */
static void free_chain(uint32_t site, uint32_t cinfo, uint32_t mem, uint32_t block)
{
    while (block != 0) {
        const uint32_t next = W(block), bytes = W(block + 8) + W(block + 4) + 16;
        gc3(site, 0x4bec0bu, cinfo, block, bytes);
        W(mem + 0x48) -= bytes;
        block = next;
    }
}
/* the virtual arrays of one list that have a backing store open close it */
static void close_arrays(uint32_t site, uint32_t cinfo, uint32_t array)
{
    for (; array != 0; array = W(array + 0x24))
        if (B(array + 0x22) != 0) {
            B(array + 0x22) = 0;
            gc2(site, W(array + 0x30), cinfo, array + 0x28);
        }
}
/* FUN_004b5655: free_pool. The image's pool has the virtual arrays */
void dx_jpeg_free_pool(uint32_t cinfo, int32_t pool)
{
    const uint32_t mem = W(cinfo + C_MEM);
    if (pool < 0 || pool >= 2) report1(0x4b567e, cinfo, 0xc, (uint32_t)pool);
    if (pool == 1) {
        close_arrays(0x4b569c, cinfo, W(mem + 0x40));
        W(mem + 0x40) = 0;
        close_arrays(0x4b56c1, cinfo, W(mem + 0x44));
        W(mem + 0x44) = 0;
    }
    uint32_t block = W(mem + 0x38 + 4 * (uint32_t)pool);
    W(mem + 0x38 + 4 * (uint32_t)pool) = 0;
    free_chain(0x4b56ee, cinfo, mem, block);
    block = W(mem + 0x30 + 4 * (uint32_t)pool);
    W(mem + 0x30 + 4 * (uint32_t)pool) = 0;
    free_chain(0x4b5720, cinfo, mem, block);
}
/* FUN_004b5736: self_destruct: the image's pool, the permanent one, the manager */
void dx_jpeg_self_destruct(uint32_t cinfo)
{
    for (int32_t pool = 1; pool >= 0; pool--) gc2(0x4b5741, 0x4b5655u, cinfo, (uint32_t)pool);
    gc3(0x4b5751, 0x4bec0bu, cinfo, W(cinfo + C_MEM), 0x50);
    W(cinfo + C_MEM) = 0;                            /* jpeg_mem_term (0x4c20b3) is empty */
}
/* FUN_004b5766: jinit_memory_mgr */
void dx_jpeg_memory_mgr_init(uint32_t cinfo)
{
    static const uint32_t METHODS[11] = { 0x4b4e06u, 0x4b4f02u, 0x4b4f90u, 0x4b5022u, 0x4b50c0u, 0x4b5121u, 0x4b5182u, 0x4b5414u, 0x4b5532u, 0x4b5655u, 0x4b5736u };
    W(cinfo + C_MEM) = 0;
    const uint32_t mem = gc2(0x4b577d, 0x4b8978u, cinfo, 0x50);
    if (mem == 0) {
        report1(0x4b57a0, cinfo, 0x35, 0);
        return;
    }
    for (uint32_t i = 0; i < 11; i++) W(mem + 4 * i) = METHODS[i];
    W(mem + 0x2c) = 0;                               /* jpeg_mem_init (0x4c3e97) answers 0 */
    for (uint32_t pool = 0; pool < 2; pool++) {
        W(mem + 0x30 + 4 * pool) = 0;
        W(mem + 0x38 + 4 * pool) = 0;
    }
    W(mem + 0x40) = 0;
    W(mem + 0x44) = 0;
    W(mem + 0x48) = 0x50;
    W(cinfo + C_MEM) = mem;
}
/* FUN_004b8978: jpeg_get_small and _large: malloc */
uint32_t dx_jpeg_get_small(uint32_t cinfo, uint32_t size)
{
    (void)cinfo;
    return gc1(0x4b897c, 0x4c22adu, size);
}
/* FUN_004bec0b: jpeg_free_small and _large, and zlib's zcfree: free */
void dx_jpeg_free_small(uint32_t cinfo, uint32_t p)
{
    (void)cinfo;
    gc1(0x4bec0f, 0x4c2140u, p);
}

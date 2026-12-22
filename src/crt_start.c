/* crt_start.c — src/crt_start.h */
#include "crt_start.h"
#include "crt_num.h"
#include "crt_pure.h"
#include "crt_text.h"
#include "gate.h"

#define P(x) ((uint32_t)(uintptr_t)(x))
#define AT(a) ((uint8_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define SYS0(site, slot) gc0(site, W(slot))
#define SYS(site, slot, ...) gcn(site, W(slot), sizeof((uint32_t[]){ __VA_ARGS__ }) / 4, (uint32_t[]){ __VA_ARGS__ })   /* through retail's import table */
#define EXIT_PROCESS(site, code) gc1(site, W(0x4d1194u), code)

/* ---- the processor ---- */
/* FUN_004c45ce: the first Pentium's division */
int32_t crt_p5_bug(void)
{
    const volatile double x = 4195835.0, y = 3145727.0;
    const volatile double off = (double)((long double)x - (long double)x / y * y);
    return off > 1.0;
}
/* FUN_004c460c */
int32_t crt_p5_mp_bug(void)
{
    const uint32_t kernel = SYS(0x4c4611, 0x4d117cu, 0x4db0b4u);                             /* GetModuleHandleA("KERNEL32") */
    const uint32_t present = kernel != 0 ? SYS(0x4c4621, 0x4d1174u, kernel, 0x4db098u) : 0;  /* GetProcAddress(.., "IsProcessorFeaturePresent") */
    return present != 0 ? (int32_t)gc1(0x4c462d, present, 0) : crt_p5_bug();
}
/* FUN_004c209c */
void crt_fpmath(void)
{
    crt_cfltcvt_init();
    W(0x9e9feacu) = gc0(0x4c20a1, 0x4c460cu);        /* __ms_p5_mp_test_fdiv */
    crt_setdefaultprecision();
    __asm__ volatile("fnclex");
}
/* FUN_004c9c95 */
int32_t crt_sptype(uint32_t lo, uint32_t hi)
{
    if (hi == 0x7ff00000u && lo == 0) return 1;
    if (hi == 0xfff00000u && lo == 0) return 2;
    if ((hi >> 16 & 0x7ff8) == 0x7ff8) return 3;
    return (hi >> 16 & 0x7ff8) == 0x7ff0 && ((hi & 0x7ffffu) != 0 || lo != 0) ? 4 : 0;
}

/* ---- what is called back ---- */
/* FUN_004c6f85 */
int32_t crt_callnewh(uint32_t size) { return W(0x9e9ff50u) != 0 && gc1(0x4c6f92, W(0x9e9ff50u), size) != 0; }
/* FUN_004cebec */
void crt_set_filter(void) { W(0x9ea0220u) = SYS(0x4cebf1, 0x4d1078u, 0x4ceba6u); }           /* SetUnhandledExceptionFilter */
/* FUN_004cec42 */
int32_t crt_validate_execute(uint32_t fn) { return SYS(0x4cec4a, 0x4d1070u, fn) == 0; }       /* IsBadCodePtr */
/* FUN_004ceba6: a C++ exception nobody catches ends the program; else the filter before */
int32_t crt_unhandled(uint32_t info)
{
    const uint32_t r = W(info);
    if (W(r) == 0xe06d7363u && W(r + 0x10) == 3 && W(r + 0x14) == 0x19930520u) return (int32_t)gc0(0x4cebc4, 0x4c7f15u);   /* terminate */
    if (W(0x9ea0220u) == 0 || gc1(0x4cebd3, 0x4cec42u, W(0x9ea0220u)) == 0) return 0;        /* _ValidateExecute */
    return (int32_t)gc1(0x4cebde, W(0x9ea0220u), info);
}

/* ---- in and out ---- */
/* FUN_004c2d3a: quick: without what atexit was given; stay: return to the caller */
void crt_doexit(uint32_t code, int32_t quick, uint32_t stay)
{
    if (W(0x9e9fef8u) == 1) SYS(0x4c2d51, 0x4d1158u, SYS0(0x4c2d4a, 0x4d1154u), code);        /* on the way out already: TerminateProcess(GetCurrentProcess(), ..) */
    W(0x9e9fef4u) = 1;
    *AT(0x9e9fef0u) = (uint8_t)stay;
    if (quick == 0) {
        if (W(0x9ea1610u) != 0)
            for (uint32_t f = W(0x9ea160cu) - 4; f >= W(0x9ea1610u); f -= 4) if (W(f) != 0) gc0(0x4c2d8c, W(f));   /* the last one first */
        gc2(0x4c2da4, 0x4c2dd3u, 0x4de144u, 0x4de14cu);
    }
    gc2(0x4c2db5, 0x4c2dd3u, 0x4de150u, 0x4de158u);
    if (stay != 0) return;
    W(0x9e9fef8u) = 1;
    EXIT_PROCESS(0x4c2dcb, code);
}
/* FUN_004c2d18 */
void crt_exit(uint32_t code) { gc3(0x4c2d20, 0x4c2d3au, code, 0, 0); }
/* FUN_004c2d29 */
void crt_exit_quick(uint32_t code) { gc3(0x4c2d31, 0x4c2d3au, code, 1, 0); }

#define APP W(0x9e9ff20u)                                    /* 1: a console program, 0: not said (then 0x536f74 does), 2: windows */
#define CONSOLE() (APP == 1 || (APP == 0 && W(0x536f74u) == 1))
/* FUN_004ceb1d: user32 is loaded only now */
int32_t crt_message_box(uint32_t text, uint32_t title, uint32_t type)
{
    uint32_t owner = 0;
    if (W(0x9ea0214u) == 0) {
        const uint32_t user = SYS(0x4ceb2f, 0x4d1178u, 0x4dbd24u);                            /* LoadLibraryA("user32.dll") */
        if (user == 0) return 0;
        W(0x9ea0214u) = SYS(0x4ceb47, 0x4d1174u, user, 0x4dbd18u);                            /* GetProcAddress: "MessageBoxA" */
        if (W(0x9ea0214u) == 0) return 0;
        W(0x9ea0218u) = SYS(0x4ceb58, 0x4d1174u, user, 0x4dbd08u);                            /* "GetActiveWindow" */
        W(0x9ea021cu) = SYS(0x4ceb65, 0x4d1174u, user, 0x4dbcf4u);                            /* "GetLastActivePopup" */
    }
    if (W(0x9ea0218u) != 0) {
        owner = gc0(0x4ceb75, W(0x9ea0218u));
        if (owner != 0 && W(0x9ea021cu) != 0) owner = gc1(0x4ceb87, W(0x9ea021cu), owner);
    }
    return (int32_t)SYS(0x4ceb98, 0x9ea0214u, owner, text, title, type);
}
/* FUN_004c9927: one of the runtime's own errors ("R6002" ..), to stderr or in a box */
void crt_nmsg_write(uint32_t error)
{
    uint32_t e = 0x537688u;                          /* number, text; .. */
    while (e < 0x537718u && W(e) != error) e += 8;
    if (W(e) != error) return;
    const uint32_t what = e + 4;
    if (CONSOLE()) {
        uint32_t done = error;
        const uint32_t n = crt_strlen(AT(W(what)));
        SYS(0x4c9a71, 0x4d116cu, SYS(0x4c9a6a, 0x4d10d8u, 0xfffffff4u), W(what), n, P(&done), 0);   /* WriteFile(GetStdHandle(STD_ERROR_HANDLE), ..) */
        return;
    }
    if (error == 252) return;
    uint8_t name[264], text[160];
    if (SYS(0x4c9994, 0x4d110cu, 0, P(name), 260) == 0) crt_strcpy(name, AT(0x4db480u));      /* GetModuleFileNameA; "<program name unknown>" */
    uint8_t *shown = name;
    if (crt_strlen(name) + 1 > 60) { shown = name + crt_strlen(name) - 59; crt_strncpy(shown, AT(0x4db47cu), 3); }   /* "..." and the last 56 */
    crt_strcpy(text, AT(0x4db460u));                                                          /* "Runtime Error!\n\nProgram: " */
    crt_strcat(text, shown);
    crt_strcat(text, AT(0x4db45cu));
    crt_strcat(text, AT(W(what)));
    gc3(0x4c9a46, 0x4ceb1du, P(text), 0x4db434u, 0x12010);
}
/* FUN_004c98ee */
void crt_msg_banner(void)
{
    if (!CONSOLE()) return;
    gc1(0x4c990a, 0x4c9927u, 252);
    if (W(0x9ea0088u) != 0) gc0(0x4c9919, W(0x9ea0088u));
    gc1(0x4c9920, 0x4c9927u, 255);
}
/* FUN_004c2fbf */
void crt_amsg_exit(uint32_t error)
{
    if (APP == 1) gc0(0x4c2fc8, 0x4c98eeu);
    gc1(0x4c2fd1, 0x4c9927u, error);
    SYS(0x4c2fdb, 0x536f70u, 255);                   /* __exit, through a pointer */
}
/* FUN_004c2fe4: before there is anything to undo */
void crt_fast_error_exit(uint32_t error)
{
    if (APP == 1) gc0(0x4c2fed, 0x4c98eeu);
    gc1(0x4c2ff6, 0x4c9927u, error);
    EXIT_PROCESS(0x4c3001, 255);
}

/* ---- exceptions as signals: {code, signal, handler} .. at 0x537600, 0x537680 of them; 0 the system's, 1 ignored, 5 taken as handled ---- */
/* FUN_004c941b */
uint32_t crt_xcptlookup(uint32_t code)
{
    const uint32_t end = 0x537600u + 12u * W(0x537680u);
    uint32_t e = 0x537600u;
    if (W(e) != code) do e += 12; while (e < end && W(e) != code);
    return e < end && W(e) == code ? e : 0;
}
/* FUN_004c92da */
int32_t crt_xcptfilter(uint32_t code, uint32_t info)
{
    const uint32_t e = gc1(0x4c92e1, 0x4c941bu, code), handler = e != 0 ? W(e + 8) : 0;
    if (handler == 0) return (int32_t)SYS(0x4c9412, 0x4d10bcu, info);                         /* UnhandledExceptionFilter */
    if (handler == 5) { W(e + 8) = 0; return 1; }
    if (handler == 1) return -1;
    const uint32_t before = W(0x9e9ff7cu);
    W(0x9e9ff7cu) = info;
    if (W(e + 4) == 8) {                             /* SIGFPE: all of its rows, and which one it was */
        const int32_t first = (int32_t)W(0x537678u), n = (int32_t)W(0x53767cu);
        for (int32_t k = first; k < first + n; k++) W(0x537608u + 12u * (uint32_t)k) = 0;
        const uint32_t kind = W(0x537684u);
        switch (W(e)) {
        case 0xc000008eu: W(0x537684u) = 0x83; break;
        case 0xc0000090u: W(0x537684u) = 0x81; break;
        case 0xc0000091u: W(0x537684u) = 0x84; break;
        case 0xc0000093u: W(0x537684u) = 0x85; break;
        case 0xc000008du: W(0x537684u) = 0x82; break;
        case 0xc000008fu: W(0x537684u) = 0x86; break;
        case 0xc0000092u: W(0x537684u) = 0x8a; break;
        }
        gc2(0x4c93ed, handler, 8, W(0x537684u));
        W(0x537684u) = kind;
    } else {
        W(e + 8) = 0;
        gc1(0x4c93ff, handler, W(e + 4));
    }
    W(0x9e9ff7cu) = before;
    return -1;
}

/* ---- the entry point's __try around everything after the heap: its filter is _XcptFilter, its handler _exit(the exception's code) ----
 * A frame on the system's own list of handlers (fs:0), as MSVC's code makes it, at the place it has in retail's stack frame: the system unwinds only to
 * a frame that lies above the ones in between. Both functions are entered at retail's addresses and not through a gate: they run below whatever
 * raised the exception, no place in this function's frame says where. */
typedef struct { void *back[5]; volatile uint32_t code; } landing;
typedef struct { uint32_t before; void *handler; landing *to; volatile int32_t inside; } seh;
#define XCPT_FILTER ((int32_t (*)(uint32_t, uint32_t))0x4c92dau)
#define EXIT_QUICK ((void (*)(uint32_t))0x4c2d29u)
static void seh_back(landing *to) __attribute__((noinline));     /* does not return */
static void seh_back(landing *to) { __builtin_longjmp(to->back, 1); }
static int32_t seh_handler(uint32_t *record, seh *f, uint32_t context, uint32_t unused)       /* 0: go on where it happened, 1: the next handler */
{
    __asm__ volatile("cld");
    if ((record[1] & 6) != 0 || f->inside == 0) return 1;                                     /* the stack is being unwound past us */
    uint32_t info[2] = { P(record), context };       /* EXCEPTION_POINTERS */
    f->to->code = record[0];
    const int32_t r = XCPT_FILTER(record[0], P(info));
    if (r < 0) return 0;
    if (r == 0) return 1;
    uint32_t to = P(f), what = P(record);            /* RtlUnwind(f, back here, record, 0): the handlers above us clean up; it keeps no register */
    __asm__ volatile("push %%ebp\n\tpush $0\n\tpush %%edx\n\tpush $1f\n\tpush %%ecx\n\tcall *%%eax\n1:\tpop %%ebp"
                     : "+c"(to), "+d"(what) : "a"(W(0x4d112cu)) : "ebx", "esi", "edi", "memory", "cc");
    W(0x536f8cu) = 0x4c2fb4u;                        /* a note for debuggers, __NLG_Notify: where it goes on, what lies above that function's return address, */
    W(0x536f90u) = W(P(f) + 0x18);
    W(0x536f94u) = P(f) + 0x10;                      /* and its frame */
    f->inside = 0;
    seh_back(f->to);
    return 1;
}
/* FUN_004c2ec9: the exe's entry point */
void crt_start(void)
{
    landing to;
    seh *f = (seh *)(void *)g_gate.buf(0x4c2ec9u);
    f->handler = (void *)seh_handler; f->to = &to; f->inside = 0;
    __asm__ volatile("movl %%fs:0, %%eax\n\tmovl %%eax, %0\n\tmovl %1, %%fs:0" : "=m"(f->before) : "r"(f) : "eax", "memory");
    if (__builtin_setjmp(to.back) != 0) EXIT_QUICK(to.code);
    const uint32_t v = SYS0(0x4c2eef, 0x4d1130u);    /* GetVersion */
    W(0x9e9fec8u) = v >> 8 & 0xff;
    W(0x9e9fec4u) = v & 0xff;
    W(0x9e9fec0u) = ((v & 0xff) << 8) + (v >> 8 & 0xff);
    W(0x9e9febcu) = v >> 16;
    if (gc1(0x4c2f23, 0x4c5c1bu, 0) == 0) gc1(0x4c2f2f, 0x4c2fe4u, 28);                       /* __heap_init */
    f->inside = 1;
    gc0(0x4c2f38, 0x4c7aa7u);                        /* __ioinit */
    W(0x9ea1600u) = SYS0(0x4c2f3d, 0x4d1134u);       /* GetCommandLineA */
    W(0x9e9ff18u) = gc0(0x4c2f48, 0x4c97bcu);        /* ___crtGetEnvironmentStringsA */
    gc0(0x4c2f52, 0x4c956fu);                        /* __setargv */
    gc0(0x4c2f57, 0x4c94b6u);                        /* __setenvp */
    gc0(0x4c2f5c, 0x4c2cebu);                        /* __cinit */
    uint32_t info[17];                               /* STARTUPINFOA: [11] flags, [12] how to show the window */
    info[11] = 0;
    SYS(0x4c2f68, 0x4d1138u, P(info));               /* GetStartupInfoA */
    const uint32_t line = gc0(0x4c2f6e, 0x4c945eu);  /* __wincmdln */
    const uint32_t show = (info[11] & 1) != 0 ? info[12] & 0xffff : 10;
    const uint32_t self = SYS(0x4c2f8b, 0x4d117cu, 0);                                        /* GetModuleHandleA */
    const uint32_t code = gcn(0x4c2f92, 0x4662a0u, 4, (uint32_t[]){ self, 0, line, show });   /* WinMain */
    gc1(0x4c2f9b, 0x4c2d18u, code);                  /* exit */
}

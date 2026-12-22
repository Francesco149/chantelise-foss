/* d3dx_jpeg's stand-ins: the decoder behind the reader, the CRT's heap, the method tables' targets. State at FS (probes.py names the fields), a list of
 * markers at FDATA, every argument and what the objects hold at that moment into the hash H (tools/port/probelib.py) */
typedef unsigned int u; typedef unsigned char b;
#define H (*(volatile u *)HASH)
#define F(k) (((volatile u *)FS)[k])
#define C __attribute__((used))
#define NI static __attribute__((noinline))
#define NAKED __attribute__((naked, used))
#define LEAVE(code) (*(void(__attribute__((stdcall)) * volatile *)(u))EXIT)(code)
#define AT(a) (*(volatile u *)(a))
NI void h(u v) { u x = H; H = (x << 5 | x >> 27) + v; }
NI void block(u at, u n) { while (n--) { h(AT(at)); at += 4; } }
/* what an error_exit finds: the code, its parameters, how far the decompressor is */
NI void error(u tag, u cinfo)
{
    u err = AT(cinfo);
    h(tag); h(cinfo); h(AT(err + 0x14)); h(AT(err + 0x18)); h(AT(err + 0x1c)); h(AT(cinfo + 4)); h(AT(cinfo + 0x10));
}
C void c_die(u cinfo) { error(0x40, cinfo); LEAVE(7); }
C void c_err(u cinfo) { error(0x41, cinfo); if (++F(9) > 6) LEAVE(9); }
C void c_emit(u cinfo, u level) { error(0x42, cinfo); h(level); h(AT(cinfo + 0x178)); }
/* output_message: retail's _longjmp compares the buffer's registration with fs:0, which only a stand-in knows */
C void c_say(u cinfo)
{
    u fs0;
    __asm__ volatile("movl %%fs:0, %0" : "=r"(fs0));
    error(0x43, cinfo);
    AT(AT(cinfo) + 0x84 + 0x18) = fs0;
}
/* FS 25: the buffer; the registration c_say wrote there is not the same in the two halves of a probe */
C void c_note_land(u eax, u ebx, u esi, u edi, u ebp, u esp) { h(0x44); h(eax); h(ebx); h(esi); h(edi); h(ebp); h(esp); AT(F(25) + 0x18) = 0; LEAVE(5); }
NAKED void c_land(void) { __asm__("pushl %esp\n\tpushl %ebp\n\tpushl %edi\n\tpushl %esi\n\tpushl %ebx\n\tpushl %eax\n\tcall _c_note_land"); }
/* the heap */
NI u chunk(u tag, u size)
{
    h(tag); h(size);
    u k = F(0); F(0) = k + 1;
    return k < 32 && (F(1) >> k & 1) ? 0 : F(2) + 0x100 * (k < 8 ? k : 7);
}
C u c_malloc(u size) { return chunk(1, size); }
C void c_free(u p) { h(2); h(p); block(p, p ? 4 : 0); }
C u c_get_small(u cinfo, u size) { h(cinfo); return chunk(3, size); }
C void c_free_small(u cinfo, u p, u size) { h(4); h(cinfo); h(p); h(size); h(AT(cinfo + 4)); h(AT(F(3) + 0x48)); }
C u c_new(u size) { h(5); h(size); return F(3); }
C u c_sarray(u cinfo, u pool, u w, u n) { h(6); h(cinfo); h(pool); h(w); h(n); h(AT(cinfo + 4)); return F(4); }
/* the decoder behind the reader */
NI void source(u cinfo) { u s = AT(cinfo + 0x14), e = AT(cinfo); if (s) block(s, 9); h(AT(e)); h(AT(e + 8)); h(AT(cinfo + 0x10)); h(AT(cinfo + 0x44)); }
C void c_header(u cinfo, u require) { h(8); h(cinfo); h(require); source(cinfo); }
C void c_start(u cinfo)
{
    h(7); h(cinfo); source(cinfo);
    AT(cinfo + 0x68) = F(5); AT(cinfo + 0x5c) = F(6); AT(cinfo + 0x60) = F(7); AT(cinfo + 0x78) = F(8);
}
C void c_read(u cinfo, u rows, u n)
{
    h(9); h(cinfo); h(rows); h(n); h(AT(cinfo + 0x78));
    u line = AT(cinfo + 0x78), bytes = AT(cinfo + 0x5c) * AT(cinfo + 0x68);
    volatile b *row = (volatile b *)AT(rows);
    for (u i = 0; i < bytes && i < 64; i++) row[i] = (b)(0x1d * i + 0x35 * line + 3);
    AT(cinfo + 0x78) = line + F(18);
}
C void c_finish(u cinfo) { h(10); h(cinfo); h(AT(cinfo + 0x78)); h(AT(cinfo + 0x10)); block(F(19), F(20)); }
C u c_usemmx(void) { h(11); return F(14); }
C u c_probe_mmx(void) { h(12); return 0x5a5a5a00u + F(14); }
/* the markers: what each handler answers (AL; the rest is noise), and which marker comes next */
NI u answer(void) { u k = F(13); F(13) = k + 1; return 0x5a5a5a00u | !(F(12) >> (k & 31) & 1); }
NI u next(u tag, u cinfo)
{
    h(tag); h(cinfo);
    u k = F(10); F(10) = k + 1;
    if (k >= F(11)) return 0x11223300u;
    AT(cinfo + 0x178) = AT(FDATA + 4 * k);
    return 0x11223301u;
}
C u c_next(u cinfo) { return next(0x20, cinfo); }
C u c_first(u cinfo) { return next(0x21, cinfo); }
C u c_skip(u cinfo) { h(0x22); h(cinfo); h(AT(cinfo + 0x178)); return answer(); }
C u c_dri(u cinfo) { h(0x23); h(cinfo); h(AT(cinfo + 0x178)); return answer(); }
C u c_app(u cinfo) { h(0x24); h(cinfo); h(AT(cinfo + 0x178)); return answer(); }
C u c_com(u cinfo) { h(0x25); h(cinfo); h(AT(cinfo + 0x178)); return answer(); }
C u c_reg(u tag, u esi, u ebx, u ecx, u arg)
{
    h(tag); h(esi);
    if (tag == 0x30) { h(ecx & 0xff); h(arg); }                  /* SOF */
    else if (tag <= 0x35) h(ebx);                                /* parms, setup: ESI alone, EBX is their caller's */
    return answer();
}
#define REG(name, tag) NAKED void c_##name(void) { __asm__("pushl 4(%esp)\n\tpushl %ecx\n\tpushl %ebx\n\tpushl %esi\n\tpushl $" #tag "\n\tcall _c_reg\n\taddl $20, %esp\n\tret"); }
REG(sof, 0x30)
REG(dht, 0x31)
REG(dqt, 0x32)
REG(dac, 0x33)
REG(soi, 0x34)
REG(sos, 0x35)
REG(parms, 0x36)
REG(setup, 0x37)
/* the other tables' targets */
C u c_consume(u cinfo) { h(0x50); h(cinfo); h(AT(cinfo + 0x10)); return F(15); }
C void c_reset_ic(u cinfo) { h(0x51); h(cinfo); h(AT(cinfo + 0x10)); }
C void c_init_src(u cinfo) { h(0x52); h(cinfo); h(AT(cinfo + 0x10)); }
C void c_abort(u cinfo) { h(0x53); h(cinfo); h(AT(cinfo + 0x10)); }
C void c_pass(u cinfo) { h(0x54); h(cinfo); u c = AT(cinfo + 0x18c); h(AT(c + 0x10)); h(AT(c + 0x14)); }
C u c_markers(u cinfo) { h(0x55); h(cinfo); u c = AT(cinfo + 0x18c); h(AT(c + 0x10)); h(AT(c + 0x14)); return F(17); }
C void c_reset_err(u cinfo) { h(0x56); h(cinfo); u c = AT(cinfo + 0x18c); block(c, 6); h(AT(cinfo + 0x8c)); }
C void c_reset_marker(u cinfo) { h(0x57); h(cinfo); u c = AT(cinfo + 0x18c); block(c, 6); h(AT(cinfo + 0x8c)); }
C void c_whole(u cinfo) { h(0x58); h(cinfo); block(cinfo, 106); h(*(volatile b *)0x5356e0); }
/* a memory manager that also scribbles where the constructor clears after it */
C void c_mem(u cinfo)
{
    h(0x59); h(cinfo); block(cinfo, 106);
    AT(cinfo + 4) = 0x1234567; AT(cinfo + 8) = 0x81818181; AT(cinfo + 0x14) = 0x82828282;
    for (u at = 0x8c; at <= 0xc4; at += 4) AT(cinfo + at) = 0x83000000 + at;
}
/* alloc_small for a whole read: the size as asked, a chunk full of what was there */
C u c_small(u cinfo, u pool, u size) { h(cinfo); h(pool); return chunk(0x61, size); }
C void c_destroy(u cinfo) { h(0x5a); h(cinfo); h(AT(cinfo + 4)); }
C void c_self(u cinfo) { h(0x5b); h(cinfo); h(AT(cinfo + 4)); h(AT(cinfo + 0x10)); AT(cinfo + 4) = 0x777; AT(cinfo + 0x10) = 0x888; }
C void c_close(u cinfo, u info) { h(0x5c); h(cinfo); h(info); h(AT(info - 8)); h(AT(F(3) + 0x40)); h(AT(F(3) + 0x44)); }
C void c_pool(u cinfo, u pool) { h(0x5d); h(cinfo); h(pool); h(AT(cinfo + 4)); }
C u c_alloc(u cinfo, u pool, u size) { h(0x5e); h(cinfo); h(pool); h(size); h(AT(cinfo + 0x18c)); h(AT(cinfo + 0x190)); return F(4); }
C void c_marker_reset(u cinfo) { h(0x5f); h(cinfo); block(AT(cinfo + 0x190), 23); }
/* first_marker's source: FS 21 counts the fills, FS 22 says which fail (bit k), a good one sets next_input_byte and bytes_in_buffer to FS 23, 24 */
C u c_fill(u cinfo)
{
    h(0x60); h(cinfo);
    u k = F(21); F(21) = k + 1;
    u s = AT(cinfo + 0x14); h(AT(s)); h(AT(s + 4));
    if (F(22) >> (k & 31) & 1) return 0xaabbcd00u;
    AT(s) = F(23); AT(s + 4) = F(24);
    return 0xaabbcc01u;
}

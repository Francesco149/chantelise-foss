/* d3dx_image's stand-ins: the heap, the readers under the loader, and libpng behind the signature check. State at FS (probes.py names the
 * fields), the allocations made at FDATA (address, size), every argument and what the objects hold at that moment into the hash H
 * (tools/port/probelib.py). Nothing is ever handed out beyond the pool probes.py gives: a size over 0x1000 is refused */
typedef unsigned int u; typedef unsigned char b;
#define H (*(volatile u *)HASH)
#define F(k) (((volatile u *)FS)[k])
#define AT(a) (*(volatile u *)(a))
#define C __attribute__((used))
#define T __attribute__((used, thiscall))
#define NI static __attribute__((noinline))
NI void h(u v) { u x = H; H = (x << 5 | x >> 27) + v; }
NI void block(u at, u n) { while (n--) { h(AT(at)); at += 4; } }
/* the image being read, as it stands when somebody is called */
NI void seen(void) { if (F(50)) block(F(50), 21); }

/* ---- the heap: F0 calls so far, F1 which of them fail, F2 the pool, F4 used, F5 its size ---- */
C u c_new(u size)
{
    h(1); h(size); seen();
    u k = F(0); F(0) = k + 1;
    if ((k < 32 && (F(1) >> k & 1)) || k >= 100 || size > 0x1000) return 0;
    u at = F(2) + F(4) + 0x80, used = F(4) + ((size + 0x10f) & ~0xfu);
    if (used > F(5)) return 0;
    F(4) = used;
    for (u i = 0; i < (size + 7) >> 2; i++) AT(at + 4 * i) = 0xa6000000u + 0x10101u * (k & 7) + i;
    ((volatile u *)FDATA)[2 * k] = at;
    ((volatile u *)FDATA)[2 * k + 1] = size;
    return at;
}
C void c_delete(u p)
{
    h(2); h(p); seen();
    for (u k = 0; k < F(0) && k < 100; k++)
        if (((volatile u *)FDATA)[2 * k] == p) block(p, ((volatile u *)FDATA)[2 * k + 1] >> 2);
}

/* ---- the readers under the loader. F(10 + id) what reader id answers, F(20 + id) what it leaves: 1 pixels, 2 owned, 4 palette,
 * 8 owned, 0x10 a mip chain, 0x20 a next face; F60 .. F65 width, height, depth, format, the chain, the face ---- */
NI u reader(u id, u self, u data, u size)
{
    h(0x100 + id); h(self); h(data); h(size); block(self, 21);
    u e = F(20 + id), *o = (u *)self;
    o[0] = F(63) + id;
    o[3] = F(60); o[4] = F(61); o[5] = F(62);
    if (e & 1) o[1] = 0x1110000 + 0x10 * id;
    if (e & 2) o[14] = 1;
    if (e & 4) o[2] = 0x2220000 + 0x10 * id;
    if (e & 8) o[15] = 1;
    if (e & 0x10) o[19] = F(64);
    if (e & 0x20) o[20] = F(65);
    return F(10 + id);
}
T u c_bmp(u self, u data, u size) { return reader(0, self, data, size); }
T u c_jpg(u self, u data, u size) { return reader(1, self, data, size); }
T u c_tga(u self, u data, u size) { return reader(2, self, data, size); }
T u c_png(u self, u data, u size) { return reader(3, self, data, size); }
T u c_dds(u self, u data, u size) { return reader(4, self, data, size); }
T u c_ppm(u self, u data, u size) { return reader(5, self, data, size); }
T u c_dib(u self, u data, u size) { return reader(6, self, data, size); }
T u c_del_image(u self, u flags) { h(3); h(self); h(flags); block(self, 21); return self; }
T void c_dtor(u self) { h(5); h(self); block(self, 21); }
C u c_code16(u format) { h(4); h(format); return format ^ 0x5a5a; }

/* ---- libpng. F30 the png struct, F31 the info struct, F32 read_info leaves by longjmp, F33 .. 36 width, height, depth, colour type,
 * F37 get_sRGB's answer, F38 its intent, F39 get_gAMA's answer, F40 F41 the gamma, F42 the valid chunks, F43 channels, F44 rowbytes,
 * F45 read_image leaves, F46 F47 the palette and its length, F48 F49 the alpha values and their number ---- */
NI void call(u tag, u png) { h(tag); h(png); seen(); }
NI void leave(u png) { ((void (*)(u, u))0x4c412c)(png, 1); }
C u c_create(u version, u error, u efn, u wfn) { h(0x200); h(version); h(error); h(efn); h(wfn); seen(); return F(30); }
C u c_info(u png) { call(0x201, png); return F(31); }
C void c_read_fn(u png, u io, u fn) { call(0x202, png); h(io); h(AT(io)); h(AT(io + 4)); h(fn); }
C void c_read_info(u png, u info) { call(0x203, png); h(info); if (F(32)) leave(png); }
C void c_ihdr(u png, u info, u *w, u *hh, u *depth, u *color, u a, u b_, u c)
{
    call(0x204, png); h(info); h((u)w); h((u)hh); h((u)depth); h((u)color); h(a); h(b_); h(c);
    *w = F(33); *hh = F(34); *depth = F(35); *color = F(36);
    /* the frame the addresses came out of: a later stand-in may leave things in the slots the reader must write itself */
    F(54) = (u)w + 0x30;
    if (F(55)) AT(F(54) - 0xc) = F(55);
}
C void c_strip16(u png) { call(0x205, png); }
/* the one way out that leaves the struct behind: without the jump buffer, which is not the same in the two halves */
C void c_strip16_clear(u png) { call(0x205, png); for (u i = 0; i < 10; i++) AT(png + 4 * i) = 0; }
C void c_packing(u png) { call(0x206, png); }
C void c_expand(u png) { call(0x207, png); }
C u c_get_srgb(u png, u info, u *intent) { call(0x208, png); h(info); h((u)intent); if (F(37)) *intent = F(38); return F(37); }
C void c_set_srgb(u png, u info, u intent) { call(0x209, png); h(info); h(intent); }
C u c_get_gama(u png, u info, u *gamma) { call(0x20a, png); h(info); h((u)gamma); if (F(39)) { gamma[0] = F(40); gamma[1] = F(41); } return F(39); }
C void c_set_gamma(u png, u a, u b_, u c, u d) { call(0x20b, png); h(a); h(b_); h(c); h(d); }
C u c_valid(u png, u info, u flag) { call(0x20c, png); h(info); h(flag); return F(42) & flag; }
C void c_bgr(u png) { call(0x20d, png); }
C void c_filler(u png, u value, u where) { call(0x20e, png); h(value); h(where); }
C void c_update(u png, u info) { call(0x20f, png); h(info); }
C u c_channels(u png, u info) { call(0x210, png); h(info); return F(43); }
C u c_rowbytes(u png, u info) { call(0x211, png); h(info); return F(44); }
C void c_read_image(u png, u *rows)
{
    call(0x212, png); h((u)rows);
    u n = F(34) < 8 ? F(34) : 8, bytes = F(44) < 32 ? F(44) : 32;
    if (F(53)) {                                      /* the two counts and the gamma table */
        AT(F(54) - 0x28) = F(53);
        AT(F(54) - 0x20) = F(53);
        for (u i = 0; i < 64; i++) AT(F(54) - 0x154 + 4 * i) = 0xeeeeeeeeu;
    }
    if (F(52))
        for (u y = 0; y < n; y++) {
            h(rows[y]);
            for (u x = 0; x < bytes; x++) ((volatile b *)rows[y])[x] = (b)(0x1d * x + 0x35 * y + 3);
        }
    if (F(45)) leave(png);
}
C void c_plte(u png, u info, u *palette, u *n) { call(0x213, png); h(info); h((u)palette); h((u)n); *palette = F(46); *n = F(47); }
C void c_trns(u png, u info, u *alpha, u *n, u values) { call(0x214, png); h(info); h((u)alpha); h((u)n); h(values); *alpha = F(48); *n = F(49); }
C void c_destroy(u *png, u *info, u end)
{
    call(0x215, (u)png); h((u)info); h(end); h(*png); h(*info);
    for (u i = 0; i < 10; i++) AT(*png + 4 * i) = 0;
}

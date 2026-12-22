"""crt_init: the changes of src/crt_init.c no probe can notice (tools/port/mutants.py), each with its reason from the code. Those that begin with
"ends in __amsg_exit:" are roads a probe cannot walk while the exit's stand-in returns."""

ENVP = ("ends in __amsg_exit: malloc refuses the list (code 9). Retail keeps the list in esi past the call and writes its end through it, so a "
        "stand-in that returns cannot keep retail from writing through null")
IOINIT = ("ends in __amsg_exit: malloc refuses the first block (code 27). Retail keeps the block in esi past the call and writes the handles' "
          "defaults through it, so a stand-in that returns cannot keep retail from writing through null")
TERMINATED = "the fourth byte is overwritten with 0 by the next statement"

_all = "for (int c = 0; c < 256; c++) all[c] = (uint8_t)c;"
_envp = "if (to == 0) FAIL(0x4c9504, 9);"
_ioinit = "if (first == 0) FAIL(0x4c7ac1, 27);"

NO_EFFECT = [
    ("crt_isctype", "uint8_t text[4] = { (uint8_t)c, 0, 0, 0 };", "0", "1",
     "text[3]: retail leaves it unwritten. The callee is told a count of 1 or 2, and only text[count], the 0 retail does write, is more than that"),
    ("crt_set_sb_up_low", _all, "0", "1", "all[0] is overwritten with a blank by the next statement"),
    ("crt_set_sb_up_low", _all, "c < 256", "c <= 256",
     "one byte written past the port's own local array: not state that is compared, and retail stops at 256 (cmp eax, 100h / jb)"),
    ("crt_setmbcp", "while (known < 0x537600u && W(known) != cp) known += 0x30;", "known < 0x537600u", "known <= 0x537600u",
     "known comes to 0x537600 exactly. Whatever is compared there, the loop leaves known at or past it, and it is only tested with < 0x537600 after"),
    ("crt_parse_cmdline", "int copy = 1;", "1", "2", "copy is only tested against 0"),
    ("crt_setenvp", _envp, "0", "1", ENVP + ". The two conditions differ only for a list at 0 or at 1"),
    ("crt_setenvp", _envp, "FAIL(0x4c9504, 9);", "", ENVP),
    ("crt_setenvp", _envp, "9", "10", ENVP),
    ("crt_setenvp", _envp, "9", "8", ENVP),
    ("crt_environment", "else return 0;", "return 0;", "",
     "reached with 0x9ea0084 still 0: neither of the two tests that follow is for 0, and the second one returns 0 with nothing done in between"),
    ("crt_getenv", "if (crt_strlen(AT(W(e))) > n && *AT(W(e) + n) == '=' && gc3(0x4cfb5b, 0x4cfe21u, W(e), P(name), n) == 0) return W(e) + n + 1;   /* __mbsnbicoll */",
     "crt_strlen(AT(W(e))) > n", "crt_strlen(AT(W(e))) >= n", "an entry as long as the name has its terminator at [n], which is not '='"),
    ("no_handles", "static void no_handles(uint32_t block) { for (uint32_t at = block; at < block + 0x100; at += 8) { *AT(at + 4) = 0; W(at) = 0xffffffffu; *AT(at + 5) = 10; } }",
     "0x100", "0xff", "the step is 8: the last entry is at block + 0xf8 either way"),
    ("crt_ioinit", _ioinit, "0", "1", IOINIT + ". The two conditions differ only for a block at 0 or at 1"),
    ("crt_ioinit", _ioinit, "FAIL(0x4c7ac1, 27);", "", IOINIT),
    ("crt_ioinit", _ioinit, "27", "28", IOINIT),
    ("crt_ioinit", _ioinit, "27", "26", IOINIT),
    ("crt_initstdio", "else if (n < 20) n = I(0x9ea12a0u) = 20;", "n < 20", "n <= 20", "at n = 20 the global that n was read from is set to 20"),
    ("crt_tzset", "crt_strncpy(NAME, p, 3);", "3", "4", TERMINATED),
    ("crt_tzset", "if (*p == '-') { minus = 1; p++; }", "1", "2", "minus is only tested against 0"),
    ("crt_tzset", "if (*p != 0) { crt_strncpy(SUMMER_NAME, p, 3); SUMMER_NAME[3] = 0; }", "3", "4", TERMINATED),
]

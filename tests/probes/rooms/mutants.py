"""rooms: the small changes of src/rooms.c no probe can notice. src/maptick.h was looked at the same way once, its text put into rooms.c for that run
(2026-12-22: 1035 changes; left there: living()'s sum counted downwards, which is only ever compared with 0)."""
NO_EFFECT = [
    ("whole", "EACH_THING(o) n += I(o) == kind && I(o + 0x1dc) == 0;", "n += I(o) == kind && I(o + 0x1dc) == 0", "n -= I(o) == kind && I(o + 0x1dc) == 0", "the sum is only compared with 0"),
    ("colliseum_tick", "if (HER_Y > -0.2f) { if (++MARK(0) > 600) gc0(0x44b0dc, 0x446dd0u); }", "0.2f", "0.2", "no float lies between -0.2f and -0.2, and -0.2f itself is above neither"),
    ("waterways_tick", "others += state != 0 && !(state == 1 && I(e) == 88);", "others += state != 0 && !(state == 1 && I(e) == 88)", "others -= state != 0 && !(state == 1 && I(e) == 88)", "the sum is only compared with 0"),
]

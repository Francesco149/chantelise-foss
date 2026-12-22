# tools/standalone: the proof that nothing of the original's code runs, and none of its bytes are in ours

`rhost.exe --standalone` (`tools/rhost/rh_sa.c`) maps the data sections of the user's exe only; its code range is INT3 but for a jump into the port at every ported entry.
`prove_no_retail_code.py` derives that again from the files:

    /opt/src/nix-lab/utils/cap-run.sh -m 1500 python3 tools/standalone/prove_no_retail_code.py [--spans build/port/spans.tsv] [--audit RUN/standalone_audit.txt ..]

| check | passes when |
|---|---|
| image | what is copied from the exe is data: no executable section, no function IDA knows |
| bytes, code | no stretch shared with retail's code of 128 bytes or a whole function (the same C gives the same encoding here and there: listed) |
| bytes, data | no 16-byte window of retail's data; constant fill, counters and ASCII text aside |
| audit | the run's own account, written before its first instruction: verdict OK, INT3 but the jumps, nothing executable elsewhere, the jumps = the gate's hooks |

A table found by "bytes, data" is read from the user's exe instead: `RETAIL_STATIC(va, T, name, dims) = { .. }` (`src/retail_data.h`).
Not proven here: that the port is right (the gates do that), and the resource section `.rsrc` (Windows reads it out of the user's file).

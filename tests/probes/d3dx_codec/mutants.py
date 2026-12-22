"""d3dx_codec: the changes of src/d3dx_codec.c no probe can notice (tools/port/mutants.py), each with its reason from the code"""
NO_EFFECT = [
    ("BYTE_TO_UNIT", "#define BYTE_TO_UNIT 0.00392156886f                          /* 1 / 255, as a float */", "0.00392156886f", "0.00392156886",
     "the only values multiplied by it are the bytes 0 .. 255: each product rounds to the same float with the double constant as with the float one "
     "(checked for all 256)"),
]

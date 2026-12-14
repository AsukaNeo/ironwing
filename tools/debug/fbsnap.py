#!/usr/bin/env python3
"""fbsnap.py <va> <w> <h> <pitch> <out.png> - a linear R5G6B5 surface from guest memory."""
import sys, struct
args = sys.argv[1:]; sys.argv = sys.argv[:1]
import importlib.util, io, contextlib
spec = importlib.util.spec_from_file_location("peek", __file__.replace("fbsnap.py", "peek.py"))
peek = importlib.util.module_from_spec(spec)
with contextlib.redirect_stdout(io.StringIO()):
    spec.loader.exec_module(peek)
from PIL import Image
va, W, H, P = int(args[0], 16), int(args[1]), int(args[2]), int(args[3])
d = peek.rd(peek.off + va, P * H)
im = Image.new("RGB", (W, H)); px = []
for y in range(H):
    row = struct.unpack_from(f"<{W}H", d, y * P)
    px += [(((p >> 11) & 31) * 255 // 31, ((p >> 5) & 63) * 255 // 63, (p & 31) * 255 // 31) for p in row]
im.putdata(px); im.save(args[4])

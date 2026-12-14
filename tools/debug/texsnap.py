#!/usr/bin/env python3
"""texsnap.py <va> <w> <h> <out prefix> <count> [gap s] - snapshot a swizzled
32-bit texture from the running game's memory, <count> times, as PNGs."""
import sys, time, struct
args = sys.argv[1:]; sys.argv = sys.argv[:1]
import importlib.util, io, contextlib
spec = importlib.util.spec_from_file_location("peek", __file__.replace("texsnap.py", "peek.py"))
peek = importlib.util.module_from_spec(spec)
with contextlib.redirect_stdout(io.StringIO()):
    spec.loader.exec_module(peek)
from PIL import Image
va, W, H, pre, n = int(args[0], 16), int(args[1]), int(args[2]), args[3], int(args[4])
gap = float(args[5]) if len(args) > 5 else 0.05
def unswz(x, y):
    o = b = xb = yb = 0
    while (1 << xb) < W or (1 << yb) < H:
        if (1 << xb) < W: o |= ((x >> xb) & 1) << b; b += 1; xb += 1
        if (1 << yb) < H: o |= ((y >> yb) & 1) << b; b += 1; yb += 1
    return o
idx = [unswz(x, y) for y in range(H) for x in range(W)]
for k in range(n):
    d = peek.rd(peek.off + va, W * H * 4)
    px = struct.unpack(f"<{W*H}I", d)
    im = Image.new("RGB", (W, H)); im.putdata([((p >> 16) & 255, (p >> 8) & 255, p & 255) for p in (px[i] for i in idx)])
    im.save(f"{pre}{k:02d}.png"); time.sleep(gap)
print(n, "snapshots")

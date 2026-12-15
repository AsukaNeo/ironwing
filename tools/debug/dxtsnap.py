#!/usr/bin/env python3
"""dxtsnap.py <va> <w> <h> <out.png> - a DXT1 texture (Xbox: linear block order) from guest memory, RGB and alpha side by side."""
import sys, struct
args = sys.argv[1:]; sys.argv = sys.argv[:1]
import importlib.util, io, contextlib
spec = importlib.util.spec_from_file_location("peek", __file__.replace("dxtsnap.py", "peek.py"))
peek = importlib.util.module_from_spec(spec)
with contextlib.redirect_stdout(io.StringIO()):
    spec.loader.exec_module(peek)
from PIL import Image
va, W, H, out = int(args[0], 16), int(args[1]), int(args[2]), args[3]
d = peek.rd(peek.off + va, W * H // 2)
def c565(c): return (((c >> 11) & 31) * 255 // 31, ((c >> 5) & 63) * 255 // 63, (c & 31) * 255 // 31)
im = Image.new("RGBA", (W, H)); px = im.load(); o = 0
for by in range(H // 4):
    for bx in range(W // 4):
        c0, c1, bits = struct.unpack_from("<HHI", d, o); o += 8
        a, b = c565(c0), c565(c1)
        if c0 > c1: pal = [a + (255,), b + (255,), tuple((2*a[i]+b[i])//3 for i in range(3)) + (255,), tuple((a[i]+2*b[i])//3 for i in range(3)) + (255,)]
        else: pal = [a + (255,), b + (255,), tuple((a[i]+b[i])//2 for i in range(3)) + (255,), (0, 0, 0, 0)]
        for k in range(16):
            px[bx*4 + k % 4, by*4 + k // 4] = pal[(bits >> (2*k)) & 3]
rgb = im.convert("RGB"); al = im.getchannel("A").convert("RGB")
s = Image.new("RGB", (W * 2, H)); s.paste(rgb, (0, 0)); s.paste(al, (W, 0)); s.save(out); print("ok")

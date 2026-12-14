#!/usr/bin/env python3
"""sheet.py <dir> <out.png> [from s] [first] - a contact sheet of a run's window captures."""
import glob, os, sys
from PIL import Image, ImageDraw
fr = int(sys.argv[3]) if len(sys.argv) > 3 else 0
fs = [f for f in sorted(glob.glob(os.path.join(sys.argv[1], "*.png"))) if int(os.path.basename(f)[:4]) >= fr]
fs = fs[:20] if len(sys.argv) > 4 else fs[-20:]   # [first]: the start of a burst
if not fs:
    sys.exit("no frames")
cols = 5; rows = (len(fs) + cols - 1) // cols
sheet = Image.new("RGB", (cols * 320, rows * 240))
for i, f in enumerate(fs):
    im = Image.open(f).convert("RGB").resize((320, 240))
    ImageDraw.Draw(im).text((4, 4), os.path.basename(f)[:-4] + "s", fill=(255, 255, 0))
    sheet.paste(im, ((i % cols) * 320, (i // cols) * 240))
sheet.save(sys.argv[2])
print(len(fs), "frames")

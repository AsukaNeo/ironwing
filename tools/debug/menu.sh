#!/bin/bash
# tools/debug/menu.sh <name> [dump seconds] - drive to area select (Valley 1)
# and dump every presented frame for [dump seconds] (default 3) to shots/<name>/.
# Extra RECOMP_* settings come from the caller's environment. Prints the
# frames as B (old transition frame showing) or . (clean). STAGE=1 stops at
# the stage menu instead.
cd "$(dirname "$0")/../.."
N=$1; D=shots/$N; rm -rf "$D"; mkdir -p "$D"; : > logs/$N.txt
RECOMP_FOCUS_PAUSE=0 RECOMP_PAD_LIVE="$(cygpath -w logs/$N.txt)" RECOMP_GPU_PRESENT_DUMP="$(cygpath -w $D)\\p" ./build/Release/ironwing.exe > logs/$N.log 2>&1 &
sleep 32; echo start >> logs/$N.txt; sleep 5; echo a >> logs/$N.txt; sleep 5; echo start >> logs/$N.txt; sleep 5; [ -z "$STAGE" ] && echo start >> logs/$N.txt; sleep 6
touch $D/p.flag; sleep ${2:-3}; rm -f $D/p.flag; sleep 1
taskkill //F //IM ironwing.exe >/dev/null
python - "$D" <<'PY'
import glob, sys
from PIL import Image, ImageStat
fs = sorted(glob.glob(sys.argv[1] + '/p*.bmp'))
s = ''.join('B' if ImageStat.Stat(Image.open(f).convert('L').crop((0, 300, 60, 470))).mean[0] > 40 else '.' for f in fs)
print(len(fs), 'frames,', s.count('B'), 'bad:', s)
PY

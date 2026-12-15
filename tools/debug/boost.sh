#!/bin/bash
# tools/debug/boost.sh <name> [dump seconds] - drive into Valley 1 (first mission),
# boost forward (left stick up + click), and dump every presented frame from
# just after the boost for [dump seconds] (default 3) to shots/<name>/.
# Extra RECOMP_* settings come from the caller's environment.
cd "$(dirname "$0")/../.."
N=$1; D=shots/$N; rm -rf "$D"; mkdir -p "$D"; : > logs/$N.txt
# The Windows PID of this copy (other copies may be running: leave them).
OLD=$(tasklist //FI "IMAGENAME eq ironwing.exe" //FO CSV //NH | cut -d, -f2 | tr -d '"')
RECOMP_FOCUS_PAUSE=0 RECOMP_PAD_LIVE="$(cygpath -wa logs/$N.txt)" RECOMP_GPU_PRESENT_DUMP="$(cygpath -wa $D)\\p" ./build/Release/ironwing.exe > logs/$N.log 2>&1 &
sleep 3; WP=""
for p in $(tasklist //FI "IMAGENAME eq ironwing.exe" //FO CSV //NH | cut -d, -f2 | tr -d '"'); do
  echo "$OLD" | grep -qx "$p" || WP=$p
done
sleep 31; for k in start a start start a; do echo $k >> logs/$N.txt; sleep 5; done
sleep 25; echo a >> logs/$N.txt; sleep 8; echo a >> logs/$N.txt; sleep 4; echo a >> logs/$N.txt; sleep 50
echo "lup:300" >> logs/$N.txt; echo "lup+lthumb:250" >> logs/$N.txt; echo "lup:1500" >> logs/$N.txt
sleep 0.5; [ "${2:-3}" != 0 ] && { touch $D/p.flag; sleep ${2:-3}; rm -f $D/p.flag; }; sleep 1
# POST="b x ..." presses each step 4 s apart after the dump and dumps 0.4 s
# of frames 2 s after each one (log lines "POST <step> from frame N").
for k in $POST; do
  echo "$k" >> logs/$N.txt; sleep 2
  echo "POST $k from frame $(ls $D/p*.bmp 2>/dev/null | wc -l)"
  touch $D/p.flag; sleep 0.4; rm -f $D/p.flag; sleep 1.6
done
# AGAIN=1 boosts once more after POST and dumps 2 s of it.
if [ -n "$AGAIN" ]; then
  # IW_MEM_FLAG: two memory snapshots standing still, then two at MEMAT
  # seconds after the steps go in (default 0.5 and 0.8).
  if [ -n "$IW_MEM_FLAG" ]; then
    for t in 1 2; do touch "$IW_MEM_FLAG"; sleep 0.3; rm -f "$IW_MEM_FLAG"; sleep 0.3; done
  fi
  echo "AGAIN from frame $(ls $D/p*.bmp 2>/dev/null | wc -l)"
  [ -n "$IW_MEM_FLAG" ] && touch $D/p.flag
  for k in ${AGAINSTEPS:-lup:300 lup+lthumb:250 lup:1500}; do echo "$k" >> logs/$N.txt; done
  if [ -n "$IW_MEM_FLAG" ]; then
    T0=0; for t in ${MEMAT:-0.5 0.8}; do sleep $(python -c "print(max(0,$t-$T0))"); T0=$t
      touch "$IW_MEM_FLAG"; sleep 0.1; rm -f "$IW_MEM_FLAG"; T0=$(python -c "print($T0+0.1)"); done
  fi
  sleep 0.5; touch $D/p.flag; [ -n "$RECOMP_FRAME_TRACE" ] && { sleep ${TDELAY:-0}; touch "$RECOMP_FRAME_TRACE"; }; [ -n "$IW_STACK_FLAG" ] && { sleep ${TDELAY:-0}; touch "$IW_STACK_FLAG"; }; sleep 2; rm -f $D/p.flag; sleep 1
fi
[ -n "$WP" ] && taskkill //F //PID $WP > /dev/null 2>&1
python - "$D" <<'PY'
import glob, sys
from PIL import Image
fs = sorted(glob.glob(sys.argv[1] + '/p*.bmp'))
w = Image.new('RGB', (240 * 8, 180 * 5))
for i, f in enumerate(fs[::6][:40]):
    w.paste(Image.open(f).convert('RGB').resize((240, 180)), ((i % 8) * 240, (i // 8) * 180))
w.save(sys.argv[1] + '_sheet.png')
print(len(fs), 'frames; sheet', sys.argv[1] + '_sheet.png')
PY

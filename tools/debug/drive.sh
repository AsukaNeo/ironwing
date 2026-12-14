#!/bin/bash
# tools/debug/drive.sh <name> <seconds> <pad script> [shot every N s] [sheet from s]
# Runs the game with a pad script, captures the window every N seconds to
# shots/run_<name>/ and writes shots/<name>.png, a contact sheet of them.
cd "$(dirname "$0")/../.."
NAME=$1; SECS=$2; SCRIPT=$3; EVERY=${4:-4}; FROM=${5:-0}
D=shots/run_$NAME; mkdir -p "$D"; find "$D" -name '*.png' -delete
python tools/debug/grab.py "$D" "$EVERY" "$SECS" &
GRAB=$!
RECOMP_FOCUS_PAUSE=${RECOMP_FOCUS_PAUSE:-0} RECOMP_PAD_SCRIPT="$SCRIPT" python tools/debug/runx.py "$NAME" "$SECS"
wait $GRAB
python tools/debug/sheet.py "$D" "shots/$NAME.png" "$FROM"
grep -n 'CRASH\]' "logs/$NAME.log" | head -3 | cut -c1-120
grep -n 'STATE\]' "logs/$NAME.log" | sed 's/.*state //' | tr '\n' ' ' | cut -c1-200; echo
grep -E '\[FILE\]' "logs/$NAME.log" | tail -2 | cut -c1-100
grep -oE 'Failed to resolve VA 0x[0-9A-F]+' "logs/$NAME.log" | sort | uniq -c | head

#!/bin/bash
# tools/debug/burst.sh <name> <seconds> <pad script> <burst from s> [every s]
# Like drive.sh, but grabs the window every [every] s (default 0.1) from
# <burst from s> on, and sheets the first 20 frames of the burst.
cd "$(dirname "$0")/../.."
NAME=$1; SECS=$2; SCRIPT=$3; FROM=$4; EVERY=${5:-0.1}
D=shots/run_$NAME; mkdir -p "$D"; find "$D" -name '*.png' -delete
python tools/debug/grab.py "$D" "$EVERY" "$SECS" "$FROM" &
GRAB=$!
RECOMP_FOCUS_PAUSE=${RECOMP_FOCUS_PAUSE:-0} RECOMP_PAD_SCRIPT="$SCRIPT" python tools/debug/runx.py "$NAME" "$SECS"
wait $GRAB
ls "$D" | wc -l

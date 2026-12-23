#!/bin/bash
# usage: ./lift.sh [run.log]  -- (seed from a run's log,) lift the XBE to C
set -eo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
XBE="$ROOT/game/default.xbe"
# Code sections besides .text: the statically linked XDK libraries.
# EFFDATA, DOLBY and .data are flagged executable but hold data.
SECTIONS=D3D,D3DX,XGRPH,DSOUND,MMATRIX,XPP
# Loops that wait on hardware: their back edges yield (RECOMP_SPIN_WAIT) and
# call iw_spin_wait_hook (recomp_manual.c). D3D's KickOff waiting for the
# write-back flush (0x0019DD4A; MakeSpace's own flush 0x0019DCBA) and MakeSpace
# waiting for GET (0x0019DF58):
# spinning there took a whole core from the walker that answers both, and a
# busy machine turned boosts into 1-30 fps (2026-12-22).
SPIN="--spin-wait 0x0019DD4A --spin-wait 0x0019DCBA --spin-wait 0x0019DF58"
cd "$ROOT/../xboxrecomp"
AJ=tools/disasm/output/default_analysis.json
mkdir -p tools/disasm/output
[ -f $AJ ] || py -3 -m tools.xbe_parser "$XBE" --json $AJ --quiet
if [ -n "$1" ]; then
  py -3 -m tools.seed_from_log "$ROOT/$1" "$XBE" --functions tools/disasm/output/functions.json --seeds "$ROOT/seeds/seed_functions.json" --analysis-json $AJ
fi
py -3 -m tools.disasm "$XBE" --analysis-json $AJ --text-only --extra-sections $SECTIONS --seed-functions "$ROOT/seeds/seed_functions.json" | tail -5
py -3 -m tools.func_id "$XBE" | tail -3
py -3 -m tools.abi_analysis "$XBE" | tail -3
py -3 -m tools.recomp "$XBE" --all --split 250 --back-edge-yield --cxx-eh --entry-stubs $SPIN --gen-dir "$ROOT/src/recomp/gen" --exclude-manual "$ROOT/src/recomp_manual.c" 2>&1 | tail -8

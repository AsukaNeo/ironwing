#!/usr/bin/env python3
"""runx.py <log> [seconds] - run the game, log to logs/<log>.log, report its real exit code."""
import subprocess, sys, os
log = open(f"logs/{sys.argv[1]}.log", "wb")
import os; os.environ.setdefault("RECOMP_LAUNCHER", "0")
p = subprocess.Popen([r"build\Release\ironwing.exe"], stdout=log, stderr=subprocess.STDOUT)
try:
    print("exit %#x" % (p.wait(float(sys.argv[2]) if len(sys.argv) > 2 else 60) & 0xFFFFFFFF))
except subprocess.TimeoutExpired:
    p.kill(); p.wait(); print("still running; killed")

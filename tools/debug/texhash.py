#!/usr/bin/env python3
"""texhash.py <va> <bytes> <count> [gap s] - hash a guest memory range over time."""
import sys, time, hashlib
args = sys.argv[1:]; sys.argv = sys.argv[:1]
import importlib.util, io, contextlib
spec = importlib.util.spec_from_file_location("peek", __file__.replace("texhash.py", "peek.py"))
peek = importlib.util.module_from_spec(spec)
with contextlib.redirect_stdout(io.StringIO()):
    spec.loader.exec_module(peek)
va, n, cnt = int(args[0], 16), int(args[1], 0), int(args[2])
gap = float(args[3]) if len(args) > 3 else 0.05
t0 = time.time(); last = None; out = []
for k in range(cnt):
    d = peek.rd(peek.off + va, n); h = hashlib.md5(d).hexdigest()[:6]
    out.append("%.2f:%s%s" % (time.time() - t0, h, "*" if h != last else "")); last = h
    time.sleep(gap)
print(" ".join(out))

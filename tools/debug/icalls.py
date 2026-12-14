#!/usr/bin/env python3
"""icalls.py - which guest indirect calls is a running game making?

  py -3 tools/debug/icalls.py [seconds]

Reads the toolkit's g_icall_trace ring (16 entries, shared by all threads) over
and over from outside the process, and prints a histogram of the targets.
Kernel thunks show as 0xFE000000 + 4 * slot.
"""
import collections, ctypes, ctypes.wintypes as w, re, struct, subprocess, sys, time

MAP = "build/Release/ironwing.map"
k = ctypes.WinDLL("kernel32", use_last_error=True)
k.OpenProcess.restype = w.HANDLE
k.ReadProcessMemory.argtypes = [w.HANDLE, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)]
k.CreateToolhelp32Snapshot.restype = w.HANDLE
class ME32(ctypes.Structure):
    _fields_ = [("dwSize", w.DWORD), ("id", w.DWORD), ("pid", w.DWORD), ("g", w.DWORD), ("pg", w.DWORD),
                ("base", ctypes.c_void_p), ("size", w.DWORD), ("hm", ctypes.c_void_p), ("name", ctypes.c_char * 256), ("path", ctypes.c_char * 260)]
pref, rva = None, None
for ln in open(MAP, errors="replace"):
    if pref is None and "Preferred load address is" in ln:
        pref = int(ln.split()[-1], 16)
    m = re.match(r'^\s*[0-9a-fA-F]{4}:[0-9a-fA-F]{8}\s+(\S+)\s+([0-9a-fA-F]{8,16})\b', ln)
    if m and m.group(1) in ("g_icall_trace", "_g_icall_trace"):
        rva = int(m.group(2), 16) - pref
out = subprocess.run(["tasklist", "/FI", "IMAGENAME eq ironwing.exe", "/FO", "CSV", "/NH"], capture_output=True, text=True).stdout
pid = int(out.split('","')[1])
proc = k.OpenProcess(0x0410, False, pid)
snap = k.CreateToolhelp32Snapshot(8 | 0x10, pid)
me = ME32(); me.dwSize = ctypes.sizeof(me)
k.Module32First(snap, ctypes.byref(me))
buf = ctypes.create_string_buffer(64)
got = ctypes.c_size_t(0)
hist = collections.Counter()
end = time.time() + float(sys.argv[1] if len(sys.argv) > 1 else 5)
n = 0
while time.time() < end:
    if k.ReadProcessMemory(proc, ctypes.c_void_p(me.base + rva), buf, 64, ctypes.byref(got)):
        hist.update(set(struct.unpack("<16I", buf.raw)))
        n += 1
print(n, "reads")
for t, c in hist.most_common(60):
    print(f"{t:08X} {c}")

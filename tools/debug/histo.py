#!/usr/bin/env python3
"""histo.py - what's in a guest buffer: histo.py <va> <bytes> <bpp(1|2|4)> ..."""
import collections, ctypes, ctypes.wintypes as w, re, struct, subprocess, sys
MAP = "build/Release/ironwing.map"
k = ctypes.WinDLL("kernel32")
k.OpenProcess.restype = w.HANDLE
k.ReadProcessMemory.argtypes = [w.HANDLE, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)]
k.CreateToolhelp32Snapshot.restype = w.HANDLE
class ME32(ctypes.Structure):
    _fields_ = [("dwSize", w.DWORD), ("id", w.DWORD), ("pid", w.DWORD), ("g", w.DWORD), ("pg", w.DWORD),
                ("base", ctypes.c_void_p), ("size", w.DWORD), ("hm", ctypes.c_void_p), ("name", ctypes.c_char * 256), ("path", ctypes.c_char * 260)]
pref = rva = None
for ln in open(MAP, errors="replace"):
    if pref is None and "Preferred load address is" in ln:
        pref = int(ln.split()[-1], 16)
    m = re.match(r'^\s*[0-9a-fA-F]{4}:[0-9a-fA-F]{8}\s+(\S+)\s+([0-9a-fA-F]{8,16})\b', ln)
    if m and m.group(1) == "g_memory_offset":
        rva = int(m.group(2), 16) - pref
pid = int(subprocess.run(["tasklist", "/FI", "IMAGENAME eq ironwing.exe", "/FO", "CSV", "/NH"], capture_output=True, text=True).stdout.split('","')[1])
proc = k.OpenProcess(0x0410, False, pid)
snap = k.CreateToolhelp32Snapshot(8 | 0x10, pid)
me = ME32(); me.dwSize = ctypes.sizeof(me)
k.Module32First(snap, ctypes.byref(me))
def rd(a, n):
    b = ctypes.create_string_buffer(n); g = ctypes.c_size_t(0)
    return b.raw[:g.value] if k.ReadProcessMemory(proc, ctypes.c_void_p(a), b, n, ctypes.byref(g)) else b""
off = struct.unpack("<q", rd(me.base + rva, 8))[0]
a = sys.argv[1:]
for i in range(0, len(a), 3):
    va, n, bpp = int(a[i], 16), int(a[i + 1], 0), int(a[i + 2])
    d = rd(off + va, n)
    c = collections.Counter(d[j:j + bpp] for j in range(0, len(d) - bpp + 1, bpp))
    print(f"{va:08X} got {len(d)}: distinct {len(c)}; top " + " ".join(f"{bytes(reversed(v)).hex()}x{m}" for v, m in c.most_common(6)))

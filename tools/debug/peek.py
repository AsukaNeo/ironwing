#!/usr/bin/env python3
"""peek.py - read guest memory of the running game.

  py -3 tools/debug/peek.py 0x583F54 [0x...:bytes] ...     dwords at an address
  py -3 tools/debug/peek.py '[0x583F54]+0:0x60'            one pointer deref first
"""
import ctypes, ctypes.wintypes as w, re, struct, subprocess, sys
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
    if m and m.group(1) == "g_memory_offset":
        rva = int(m.group(2), 16) - pref
pid = int(subprocess.run(["tasklist", "/FI", "IMAGENAME eq ironwing.exe", "/FO", "CSV", "/NH"], capture_output=True, text=True).stdout.split('","')[1])
proc = k.OpenProcess(0x0410, False, pid)
snap = k.CreateToolhelp32Snapshot(8 | 0x10, pid)
me = ME32(); me.dwSize = ctypes.sizeof(me)
k.Module32First(snap, ctypes.byref(me))
def rd(addr, n):
    b = ctypes.create_string_buffer(n); g = ctypes.c_size_t(0)
    return b.raw[:g.value] if k.ReadProcessMemory(proc, ctypes.c_void_p(addr), b, n, ctypes.byref(g)) else b""
off = struct.unpack("<q", rd(me.base + rva, 8))[0]
print("g_memory_offset", hex(off))
for a in sys.argv[1:]:
    m = re.match(r'^\[(0x[0-9a-fA-F]+)\]\+?(0x[0-9a-fA-F]+|\d+)?(?::(0x[0-9a-fA-F]+|\d+))?$', a)
    if m:
        va = struct.unpack("<I", rd(off + int(m.group(1), 16), 4))[0] + int(m.group(2) or "0", 0)
        n = int(m.group(3) or "0x40", 0)
    else:
        p = a.split(":"); va = int(p[0], 16); n = int(p[1], 0) if len(p) > 1 else 0x40
    d = rd(off + va, n)
    print(f"{a} -> {va:08X}")
    for i in range(0, len(d) - 3, 16):
        print(f"  {va + i:08X}: " + " ".join(f"{x:08X}" for x in struct.unpack_from(f"<{min(4, (len(d) - i) // 4)}I", d, i)))

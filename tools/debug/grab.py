#!/usr/bin/env python3
"""grab.py <dir> <every s> <until s> [from s] - capture the game window (D3D11 content too) to PNGs,
named by seconds (and ms) since start; [from s] skips the start, for bursts. PrintWindow(PW_CLIENTONLY | PW_RENDERFULLCONTENT)."""
import ctypes, ctypes.wintypes as w, os, subprocess, sys, time
from PIL import Image
u = ctypes.WinDLL("user32"); g = ctypes.WinDLL("gdi32")
u.SetProcessDPIAware()
for f in (g.CreateCompatibleDC, g.CreateCompatibleBitmap, g.SelectObject): f.restype = ctypes.c_void_p
g.CreateCompatibleDC.argtypes = [ctypes.c_void_p]
g.CreateCompatibleBitmap.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_int]
g.SelectObject.argtypes = [ctypes.c_void_p, ctypes.c_void_p]
g.GetDIBits.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_uint, ctypes.c_uint, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_uint]
g.DeleteObject.argtypes = [ctypes.c_void_p]; g.DeleteDC.argtypes = [ctypes.c_void_p]
u.GetDC.restype = ctypes.c_void_p; u.GetDC.argtypes = [w.HWND]; u.ReleaseDC.argtypes = [w.HWND, ctypes.c_void_p]
u.PrintWindow.argtypes = [w.HWND, ctypes.c_void_p, ctypes.c_uint]
PROC = ctypes.WINFUNCTYPE(w.BOOL, w.HWND, w.LPARAM)
def pid():
    o = subprocess.run(["tasklist", "/FI", "IMAGENAME eq ironwing.exe", "/FO", "CSV", "/NH"], capture_output=True, text=True).stdout
    return int(o.split('","')[1]) if '","' in o else None
def window(p):
    found = []
    def cb(h, _):
        q = w.DWORD(); u.GetWindowThreadProcessId(h, ctypes.byref(q)); r = w.RECT(); u.GetClientRect(h, ctypes.byref(r))
        if q.value == p and u.IsWindowVisible(h) and r.right > 200:
            found.append(h)
        return True
    u.EnumWindows(PROC(cb), 0)
    return found[0] if found else None
def shot(h, path):
    r = w.RECT(); u.GetClientRect(h, ctypes.byref(r)); W, H = r.right, r.bottom
    sdc = u.GetDC(h); dc = g.CreateCompatibleDC(sdc); bm = g.CreateCompatibleBitmap(sdc, W, H); g.SelectObject(dc, bm)
    u.PrintWindow(h, dc, 3)
    hdr = (ctypes.c_int * 10)(40, W, -H, 0x200001, 0, 0, 0, 0, 0, 0)
    buf = ctypes.create_string_buffer(W * H * 4)
    g.GetDIBits(dc, bm, 0, H, buf, hdr, 0)
    Image.frombuffer("RGB", (W, H), buf, "raw", "BGRX", 0, 1).save(path)
    g.DeleteObject(bm); g.DeleteDC(dc); u.ReleaseDC(h, sdc)
out, every, until = sys.argv[1], float(sys.argv[2]), float(sys.argv[3])
from_s = float(sys.argv[4]) if len(sys.argv) > 4 else 0.0
os.makedirs(out, exist_ok=True)
t0 = time.time(); h = None
while time.time() - t0 < until:
    p = pid()
    if p and time.time() - t0 >= from_s:
        h = h or window(p)
        if h:
            try:
                shot(h, os.path.join(out, "%04d_%03d.png" % divmod(int((time.time() - t0) * 1000), 1000)))
            except Exception as e:
                print("grab:", e); h = None
    time.sleep(every)

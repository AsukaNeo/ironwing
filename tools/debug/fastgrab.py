#!/usr/bin/env python3
"""fastgrab.py <dir> <seconds> <from s> - copy the game window's client area
from the screen (BitBlt of the desktop DC) as fast as it goes, for flicker.
The window must be visible and on top; frames go to memory, then to PNGs
named by ms since start."""
import ctypes, ctypes.wintypes as w, os, sys, time
from PIL import Image
sys.path.insert(0, os.path.dirname(__file__))
import importlib.util
spec = importlib.util.spec_from_file_location("grab", os.path.join(os.path.dirname(__file__), "grab.py"))
u = ctypes.WinDLL("user32"); g = ctypes.WinDLL("gdi32"); u.SetProcessDPIAware()
for f in (g.CreateCompatibleDC, g.CreateCompatibleBitmap, g.SelectObject): f.restype = ctypes.c_void_p
g.CreateCompatibleDC.argtypes = [ctypes.c_void_p]
g.CreateCompatibleBitmap.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_int]
g.SelectObject.argtypes = [ctypes.c_void_p, ctypes.c_void_p]
g.BitBlt.argtypes = [ctypes.c_void_p] + [ctypes.c_int] * 4 + [ctypes.c_void_p, ctypes.c_int, ctypes.c_int, ctypes.c_uint]
g.GetDIBits.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_uint, ctypes.c_uint, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_uint]
u.GetDC.restype = ctypes.c_void_p; u.GetDC.argtypes = [w.HWND]
PROC = ctypes.WINFUNCTYPE(w.BOOL, w.HWND, w.LPARAM)
import subprocess
def pid():
    o = subprocess.run(["tasklist", "/FI", "IMAGENAME eq ironwing.exe", "/FO", "CSV", "/NH"], capture_output=True, text=True).stdout
    return int(o.split('","')[1]) if '","' in o else None
def window(p):
    found = []
    def cb(h, _):
        q = w.DWORD(); u.GetWindowThreadProcessId(h, ctypes.byref(q)); r = w.RECT(); u.GetClientRect(h, ctypes.byref(r))
        if q.value == p and u.IsWindowVisible(h) and r.right > 200: found.append(h)
        return True
    u.EnumWindows(PROC(cb), 0); return found[0] if found else None
out, secs, frm = sys.argv[1], float(sys.argv[2]), float(sys.argv[3])
os.makedirs(out, exist_ok=True); t0 = time.time()
h = None
while time.time() - t0 < frm:
    time.sleep(0.5)
while not h:
    p = pid(); h = window(p) if p else None; time.sleep(0.2)
u.SetForegroundWindow(h)
r = w.RECT(); u.GetClientRect(h, ctypes.byref(r)); W, H = r.right, r.bottom
pt = w.POINT(0, 0); u.ClientToScreen(h, ctypes.byref(pt))
sdc = u.GetDC(None); dc = g.CreateCompatibleDC(sdc); bm = g.CreateCompatibleBitmap(sdc, W, H); g.SelectObject(dc, bm)
hdr = (ctypes.c_int * 10)(40, W, -H, 0x200001, 0, 0, 0, 0, 0, 0)
frames = []
end = time.time() + secs
while time.time() < end:
    g.BitBlt(dc, 0, 0, W, H, sdc, pt.x, pt.y, 0x00CC0020)
    buf = ctypes.create_string_buffer(W * H * 4); g.GetDIBits(dc, bm, 0, H, buf, hdr, 0)
    frames.append((time.time() - t0, buf.raw))
for t, b in frames:
    Image.frombuffer("RGB", (W, H), b, "raw", "BGRX", 0, 1).save(os.path.join(out, "%04d_%03d.png" % divmod(int(t * 1000), 1000)))
print(len(frames), "frames in", secs, "s")

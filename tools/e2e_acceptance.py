"""
End-to-end real-mouse acceptance suite for Sudu (Blood).
Uses Win32 SendInput to drive the real GUI window and ImageGrab (physical pixels 1:1) to capture screenshots.
"""
import ctypes
import os
import subprocess
import sys
import time
from ctypes import wintypes
from PIL import Image, ImageGrab

ctypes.windll.user32.SetProcessDpiAwarenessContext(ctypes.c_void_p(-4))
user32 = ctypes.windll.user32

EXE = sys.argv[1] if len(sys.argv) > 1 else r"D:\AI\sudu-blood\sudu.exe"
OUT_DIR = sys.argv[2] if len(sys.argv) > 2 else r"D:\AI\sudu-blood\shots\acceptance"
os.makedirs(OUT_DIR, exist_ok=True)
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(EXE)))


class MOUSEINPUT(ctypes.Structure):
    _fields_ = [("dx", ctypes.c_long), ("dy", ctypes.c_long), ("mouseData", wintypes.DWORD),
                ("dwFlags", wintypes.DWORD), ("time", wintypes.DWORD), ("dwExtraInfo", ctypes.POINTER(ctypes.c_ulong))]


class INPUT(ctypes.Structure):
    _fields_ = [("type", wintypes.DWORD), ("mi", MOUSEINPUT)]


def send(flags, x=0, y=0):
    inp = INPUT(0, MOUSEINPUT(x, y, 0, flags, 0, None))
    user32.SendInput(1, ctypes.byref(inp), ctypes.sizeof(inp))


def move_abs(sx, sy):
    nx = int(sx * 65535 / user32.GetSystemMetrics(0))
    ny = int(sy * 65535 / user32.GetSystemMetrics(1))
    send(0x8000 | 0x0001, nx, ny)
    time.sleep(0.04)


def click_at(sx, sy):
    move_abs(sx, sy)
    send(0x0002)
    time.sleep(0.06)
    send(0x0004)
    time.sleep(0.18)


def press_vk(vk):
    user32.keybd_event(vk, 0, 0, 0)
    time.sleep(0.03)
    user32.keybd_event(vk, 0, 2, 0)
    time.sleep(0.03)


def press_ctrl(vk):
    user32.keybd_event(0x11, 0, 0, 0)
    time.sleep(0.03)
    user32.keybd_event(vk, 0, 0, 0)
    time.sleep(0.04)
    user32.keybd_event(vk, 0, 2, 0)
    time.sleep(0.03)
    user32.keybd_event(0x11, 0, 2, 0)
    time.sleep(0.05)


def type_text(s):
    for ch in s:
        user32.PostMessageW(HWND, 0x0102, ord(ch), 0)
        time.sleep(0.04)


WNDENUMPROC = ctypes.WINFUNCTYPE(ctypes.c_bool, wintypes.HWND, wintypes.LPARAM)


def find_window_for_pid(pid):
    found = []

    def cb(hwnd, lParam):
        p = wintypes.DWORD()
        user32.GetWindowThreadProcessId(hwnd, ctypes.byref(p))
        if p.value == pid and user32.IsWindowVisible(hwnd):
            r = wintypes.RECT()
            user32.GetWindowRect(hwnd, ctypes.byref(r))
            if r.right - r.left > 200:
                found.append(hwnd)
        return True

    user32.EnumWindows(WNDENUMPROC(cb), 0)
    return found[0] if found else None


def shot(name):
    user32.SetWindowPos(HWND, -1, 0, 0, 0, 0, 0x0002 | 0x0001 | 0x0040)
    user32.SetForegroundWindow(HWND)
    time.sleep(0.25)
    r = wintypes.RECT()
    user32.GetWindowRect(HWND, ctypes.byref(r))
    im = ImageGrab.grab(bbox=(r.left, r.top, r.right, r.bottom))
    path = os.path.join(OUT_DIR, name + ".png")
    im.save(path)
    user32.SetWindowPos(HWND, -2, 0, 0, 0, 0, 0x0002 | 0x0001)
    return im


def count_color_pixels(im, target_rgb, tol=30):
    w, h = im.size
    px = im.load()
    cnt = 0
    for y in range(50, h - 30, 2):
        for x in range(20, w - 20, 2):
            r, g, b = px[x, y][:3]
            if abs(r - target_rgb[0]) <= tol and abs(g - target_rgb[1]) <= tol and abs(b - target_rgb[2]) <= tol:
                cnt += 1
    return cnt


def launch(doc_path, extra_env=None):
    global HWND
    for proc in subprocess.run(["powershell", "-NoProfile", "-Command",
                                "Get-CimInstance Win32_Process -Filter \"Name='sudu.exe'\" | Select-Object -ExpandProperty ExecutablePath"],
                               capture_output=True, text=True).stdout.splitlines():
        proc = proc.strip()
        if proc.lower() == EXE.lower():
            subprocess.run(["powershell", "-NoProfile", "-Command",
                            f"Get-CimInstance Win32_Process -Filter \"Name='sudu.exe'\" | Where-Object {{ $_.ExecutablePath -eq '{EXE}' }} | ForEach-Object {{ Stop-Process -Id $_.ProcessId -Force }}"],
                           capture_output=True)
    env = os.environ.copy()
    env["SUDU_NO_SESSION"] = "1"
    env["SUDU_OPEN"] = doc_path
    if extra_env:
        env.update(extra_env)
    p = subprocess.Popen([EXE], env=env)
    time.sleep(1.8)
    HWND = find_window_for_pid(p.pid)
    if not HWND:
        raise RuntimeError("sudu window not found for pid " + str(p.pid))
    r = wintypes.RECT()
    user32.GetWindowRect(HWND, ctypes.byref(r))
    w, h = r.right - r.left, r.bottom - r.top
    if w < 1100:
        user32.SetWindowPos(HWND, 0, 40, 40, 1200, 820, 0x0040)
        time.sleep(0.4)
        user32.GetWindowRect(HWND, ctypes.byref(r))
    return p, (r.left, r.top, r.right - r.left, r.bottom - r.top)


results = []

# ============================================================
# SCENARIO 1: Markdown rich UI interactions
# ============================================================
p, (L, T, W, H) = launch(os.path.join(ROOT, "assets", "sample.md"))
user32.SetForegroundWindow(HWND)
im = shot("01_initial_clean")
results.append(("01_initial_clean", im.size))

# Header button positions from view.blood:
# xr = win_w - 40 (close), min at xr-76, settings at xr-158, find at xr-194, lang at xr-230, info at xr-122
# Mode pill left edge px = xr - 244 - 148 = win_w - 432
xr = W - 40
def hdr_click(offset_from_xr, name):
    click_at(L + (xr - offset_from_xr) + 16, T + 20)
    return shot(name)

# Open settings
im_settings = hdr_click(158, "02_settings_open")
results.append(("02_settings_open", "captured"))

# Toggle theme via settings: panel px = W - 300 - 14 = W - 314; swatch y = 46 + 42 + 17 = 105
# Pure black swatch i=4: px + 18 + 4*53 + 22 = W - 314 + 252 = W - 62
click_at(L + W - 62, T + 105)
im_pb = shot("03_theme_pureblack_clicked")
# Check canvas darkness at (L+300, T+500)
bg_px = im_pb.getpixel((300, 500))[:3]
results.append(("03_pureblack_bg_rgb", bg_px))

# Switch to White swatch i=0: px + 18 + 22 = W - 274
click_at(L + W - 274, T + 105)
im_white = shot("04_theme_white_clicked")
results.append(("04_white_bg_rgb", im_white.getpixel((300, 500))[:3]))

# Toggle line numbers row: y = py(46) + 182 + 17 = 245
click_at(L + W - 160, T + 245)
# Switch to English: language button y = py(46) + 304 + 16 = 366
click_at(L + W - 160, T + 366)
# Close settings by clicking outside (body center)
click_at(L + 360, T + 600)
im_en_ln = shot("05_english_linenums_on")
results.append(("05_english_linenums_captured", True))

# 2) Drag selection on body text (drag across lines)
# Find a paragraph line: after header(40) + ~80px, click at (L+200, T+140) drag to (L+720, T+220)
move_abs(L + 200, T + 140)
send(0x0002)
for step in range(1, 20):
    move_abs(L + 200 + step * 26, T + 140 + step * 4)
    time.sleep(0.03)
time.sleep(0.2)
im_drag = shot("06_drag_select_held")
# Count blue-ish selection pixels: light blue selection in light theme has B > R by >20 and B > G by >10
w, h = im_drag.size
blue_px = 0
for yy in range(60, h - 40, 2):
    for xx in range(150, w - 50, 2):
        r, g, b = im_drag.getpixel((xx, yy))[:3]
        if b > r + 18 and b > g + 8 and b > 180:
            blue_px += 1
results.append(("06_drag_selection_blue_pixels", blue_px))
send(0x0004)
im_after_up = shot("07_drag_select_released")
results.append(("07_after_mouseup_blue_pixels", sum(
    1 for yy in range(60, h - 40, 3) for xx in range(150, w - 50, 3)
    if (lambda c: c[2] > c[0] + 18 and c[2] > c[1] + 8 and c[2] > 180)(im_after_up.getpixel((xx, yy))[:3])
)))

# Switch back to Chinese via header lang button (xr - 230)
hdr_click(230, "08_lang_back_zh")

# 3) Enter edit mode via Mode pill right half: px = W - 432, edit segment center = px + 114 = W - 318
click_at(L + W - 318, T + 20)
im_edit = shot("09_edit_mode")
# Click into a paragraph and type Chinese + check toolbar not overlapping
click_at(L + 400, T + 140)
type_text("XYZ")
time.sleep(0.2)
im_typed = shot("10_edit_typed")
press_ctrl(0x5A)  # Ctrl+Z
press_ctrl(0x5A)
im_undo = shot("11_edit_undo")

# 4) Find bar via header find button (offset 194) and search input
hdr_click(194, "12_find_open")
type_text("阅读")
im_find = shot("13_find_query")
press_vk(0x1B)  # Escape close find

p.terminate()
time.sleep(0.5)

# ============================================================
# SCENARIO 2: TXT & YAML line numbers + no markdown parsing in TXT
# ============================================================
p2, (L, T, W, H) = launch(os.path.join(ROOT, "assets", "sample.txt"),
                          {"SUDU_LINENUM": "1", "SUDU_LANG": "zh", "SUDU_THEME": "1"})
im_txt = shot("20_txt_linenums")
results.append(("20_txt_captured", im_txt.size))
p2.terminate()
time.sleep(0.5)

p3, (L, T, W, H) = launch(os.path.join(ROOT, "assets", "sample.yaml"),
                          {"SUDU_LINENUM": "1", "SUDU_LANG": "zh", "SUDU_THEME": "0"})
im_yaml = shot("21_yaml_linenums")
results.append(("21_yaml_captured", im_yaml.size))
p3.terminate()
time.sleep(0.5)

print("=== E2E RESULTS ===")
for k, v in results:
    print(f"{k}: {v}")

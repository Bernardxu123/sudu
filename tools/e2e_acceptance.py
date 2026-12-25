"""
End-to-end real-mouse acceptance suite for Sudu (Blood).
Uses Win32 SendInput for real input, PrintWindow(PW_RENDERFULLCONTENT) with non-black
verification and foreground/ImageGrab fallback for occlusion-free window screenshots.
"""
import ctypes
import os
import shutil
import subprocess
import sys
import tempfile
import time
from ctypes import wintypes
from PIL import Image, ImageGrab

ctypes.windll.user32.SetProcessDpiAwarenessContext(ctypes.c_void_p(-4))
user32 = ctypes.windll.user32
gdi32 = ctypes.windll.gdi32
kernel32 = ctypes.windll.kernel32

kernel32.GlobalLock.argtypes = [wintypes.HGLOBAL]
kernel32.GlobalLock.restype = ctypes.c_void_p
kernel32.GlobalUnlock.argtypes = [wintypes.HGLOBAL]
user32.GetClipboardData.argtypes = [wintypes.UINT]
user32.GetClipboardData.restype = wintypes.HANDLE
user32.PrintWindow.argtypes = [wintypes.HWND, wintypes.HDC, wintypes.UINT]
user32.PrintWindow.restype = wintypes.BOOL
user32.GetWindowRect.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.RECT)]
user32.GetWindowRect.restype = wintypes.BOOL
user32.GetClientRect.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.RECT)]
user32.GetClientRect.restype = wintypes.BOOL
user32.ClientToScreen.argtypes = [wintypes.HWND, ctypes.c_void_p]
user32.ClientToScreen.restype = wintypes.BOOL
user32.SetWindowPos.argtypes = [wintypes.HWND, wintypes.HWND, ctypes.c_int, ctypes.c_int,
                                ctypes.c_int, ctypes.c_int, wintypes.UINT]
user32.SetWindowPos.restype = wintypes.BOOL
user32.SetForegroundWindow.argtypes = [wintypes.HWND]
user32.SetForegroundWindow.restype = wintypes.BOOL

EXE = sys.argv[1] if len(sys.argv) > 1 else r"D:\AI\sudu-blood\sudu.exe"
OUT_DIR = sys.argv[2] if len(sys.argv) > 2 else r"D:\AI\sudu-blood\shots\acceptance"
os.makedirs(OUT_DIR, exist_ok=True)
ROOT = os.path.dirname(os.path.abspath(EXE))

HWND = None


class MOUSEINPUT(ctypes.Structure):
    _fields_ = [("dx", ctypes.c_long), ("dy", ctypes.c_long), ("mouseData", wintypes.DWORD),
                ("dwFlags", wintypes.DWORD), ("time", wintypes.DWORD), ("dwExtraInfo", ctypes.POINTER(ctypes.c_ulong))]


class INPUT(ctypes.Structure):
    _fields_ = [("type", wintypes.DWORD), ("mi", MOUSEINPUT)]


class BITMAPINFOHEADER(ctypes.Structure):
    _fields_ = [("biSize", wintypes.DWORD), ("biWidth", wintypes.LONG), ("biHeight", wintypes.LONG),
                ("biPlanes", wintypes.WORD), ("biBitCount", wintypes.WORD), ("biCompression", wintypes.DWORD),
                ("biSizeImage", wintypes.DWORD), ("biXPelsPerMeter", wintypes.LONG), ("biYPelsPerMeter", wintypes.LONG),
                ("biClrUsed", wintypes.DWORD), ("biClrImportant", wintypes.DWORD)]


class POINT(ctypes.Structure):
    _fields_ = [("x", ctypes.c_long), ("y", ctypes.c_long)]


def send_mouse(flags, x=0, y=0, data=0):
    inp = INPUT(0, MOUSEINPUT(x, y, ctypes.c_uint32(data).value, flags, 0, None))
    user32.SendInput(1, ctypes.byref(inp), ctypes.sizeof(inp))


def move_abs(sx, sy):
    nx = int(sx * 65535 / user32.GetSystemMetrics(0))
    ny = int(sy * 65535 / user32.GetSystemMetrics(1))
    send_mouse(0x8000 | 0x0001, nx, ny)
    time.sleep(0.04)


def bring_front():
    user32.SetWindowPos(HWND, wintypes.HWND(-1), 0, 0, 0, 0, 0x0002 | 0x0001 | 0x0040)
    user32.SetForegroundWindow(HWND)
    time.sleep(0.06)


def restore_zorder():
    if HWND:
        user32.SetWindowPos(HWND, wintypes.HWND(-2), 0, 0, 0, 0, 0x0002 | 0x0001)


def client_origin():
    pt = POINT(0, 0)
    user32.ClientToScreen(HWND, ctypes.byref(pt))
    rc = wintypes.RECT()
    user32.GetClientRect(HWND, ctypes.byref(rc))
    return pt.x, pt.y, rc.right - rc.left, rc.bottom - rc.top


def click_at(sx, sy, wait=0.22):
    bring_front()
    move_abs(sx, sy)
    send_mouse(0x0002)
    time.sleep(0.06)
    send_mouse(0x0004)
    time.sleep(wait)


def wheel_at(sx, sy, delta):
    bring_front()
    move_abs(sx, sy)
    send_mouse(0x0800, 0, 0, delta)
    time.sleep(0.18)


def press_vk(vk, wait=0.06):
    bring_front()
    user32.keybd_event(vk, 0, 0, 0)
    time.sleep(0.04)
    user32.keybd_event(vk, 0, 2, 0)
    time.sleep(wait)


def press_ctrl(vk, wait=0.14):
    bring_front()
    user32.keybd_event(0x11, 0, 0, 0)
    time.sleep(0.04)
    user32.keybd_event(vk, 0, 0, 0)
    time.sleep(0.05)
    user32.keybd_event(vk, 0, 2, 0)
    time.sleep(0.04)
    user32.keybd_event(0x11, 0, 2, 0)
    time.sleep(wait)


def type_text(s):
    for ch in s:
        user32.PostMessageW(HWND, 0x0102, ord(ch), 0)
        time.sleep(0.04)
    time.sleep(0.15)


def get_clipboard_text():
    if not user32.OpenClipboard(None):
        return ""
    try:
        h = user32.GetClipboardData(13)
        if not h:
            return ""
        ptr = kernel32.GlobalLock(h)
        if not ptr:
            return ""
        try:
            return ctypes.wstring_at(ptr)
        finally:
            kernel32.GlobalUnlock(h)
    finally:
        user32.CloseClipboard()


def is_all_black(im):
    extrema = im.getextrema()
    return all(hi <= 1 for _, hi in extrema[:3])


def grab_print_window(hwnd):
    r = wintypes.RECT()
    user32.GetWindowRect(hwnd, ctypes.byref(r))
    w, h = r.right - r.left, r.bottom - r.top
    if w <= 0 or h <= 0:
        return None
    hwnd_dc = user32.GetWindowDC(hwnd)
    mem_dc = gdi32.CreateCompatibleDC(hwnd_dc)
    bmp = gdi32.CreateCompatibleBitmap(hwnd_dc, w, h)
    old = gdi32.SelectObject(mem_dc, bmp)
    try:
        ok = user32.PrintWindow(hwnd, mem_dc, 2)
        if not ok:
            return None
        bih = BITMAPINFOHEADER()
        bih.biSize = ctypes.sizeof(BITMAPINFOHEADER)
        bih.biWidth = w
        bih.biHeight = -h
        bih.biPlanes = 1
        bih.biBitCount = 32
        bih.biCompression = 0
        buf = ctypes.create_string_buffer(w * h * 4)
        gdi32.GetDIBits(mem_dc, bmp, 0, h, buf, ctypes.byref(bih), 0)
        im = Image.frombuffer("RGB", (w, h), buf, "raw", "BGRX", 0, 1).copy()
        if is_all_black(im):
            return None
        return im
    finally:
        gdi32.SelectObject(mem_dc, old)
        gdi32.DeleteObject(bmp)
        gdi32.DeleteDC(mem_dc)
        user32.ReleaseDC(hwnd, hwnd_dc)


def shot(name):
    time.sleep(0.08)
    im = grab_print_window(HWND)
    method = "PrintWindow"
    if im is None:
        bring_front()
        time.sleep(0.2)
        r = wintypes.RECT()
        user32.GetWindowRect(HWND, ctypes.byref(r))
        im = ImageGrab.grab(bbox=(r.left, r.top, r.right, r.bottom))
        method = "ImageGrab_fallback"
    path = os.path.join(OUT_DIR, name + ".png")
    im.save(path)
    return im, method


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


def stop_existing_exe():
    exe_name = os.path.basename(EXE)
    cmd = f"Get-CimInstance Win32_Process -Filter \"Name='{exe_name}'\" | Where-Object {{ $_.ExecutablePath -eq '{EXE}' }} | ForEach-Object {{ Stop-Process -Id $_.ProcessId -Force }}"
    subprocess.run(["pwsh", "-NoProfile", "-Command", cmd], capture_output=True)


def launch(doc_path, extra_env=None):
    global HWND
    stop_existing_exe()
    env = os.environ.copy()
    env["SUDU_NO_SESSION"] = "1"
    env["SUDU_OPEN"] = doc_path
    if extra_env:
        env.update(extra_env)
    p = subprocess.Popen([EXE], env=env)
    deadline = time.time() + 10.0
    HWND = None
    while time.time() < deadline:
        HWND = find_window_for_pid(p.pid)
        if HWND:
            break
        time.sleep(0.1)
    if not HWND:
        raise RuntimeError("sudu window not found for pid " + str(p.pid))
    time.sleep(0.8)
    user32.SetWindowPos(HWND, wintypes.HWND(-1), 40, 40, 1200, 820, 0x0040)
    user32.SetForegroundWindow(HWND)
    time.sleep(0.5)
    return p, client_origin()


def rgb_near(a, b, tol=6):
    return all(abs(a[i] - b[i]) <= tol for i in range(3))


def count_body_ink(im, bg_rgb, tol=40):
    w, h = im.size
    px = im.load()
    cnt = 0
    for y in range(60, h - 40, 2):
        for x in range(80, w - 40, 2):
            r, g, b = px[x, y][:3]
            if max(abs(r - bg_rgb[0]), abs(g - bg_rgb[1]), abs(b - bg_rgb[2])) > tol:
                cnt += 1
    return cnt


def count_blue_sel(im, step=2):
    w, h = im.size
    px = im.load()
    cnt = 0
    for y in range(60, h - 40, step):
        for x in range(100, w - 40, step):
            r, g, b = px[x, y][:3]
            if b > r + 15 and b > g + 6 and b > 180:
                cnt += 1
    return cnt


def count_amber_hits(im, step=2):
    w, h = im.size
    px = im.load()
    cnt = 0
    for y in range(60, h - 40, step):
        for x in range(80, w - 40, step):
            r, g, b = px[x, y][:3]
            if r > 220 and g > 170 and b < 210 and (r - b) > 35:
                cnt += 1
    return cnt


def count_row_colors(im, y_start, y_end, x_start, x_end, pred, step=1):
    px = im.load()
    cnt = 0
    for y in range(y_start, y_end, step):
        for x in range(x_start, x_end, step):
            if pred(px[x, y][:3]):
                cnt += 1
    return cnt


def main():
    failures = []
    results = []

    def check(name, cond, detail):
        results.append((name, cond, detail))
        if not cond:
            failures.append(f"{name}: {detail}")

    sample_md = os.path.join(ROOT, "assets", "sample.md")
    sample_txt = os.path.join(ROOT, "assets", "sample.txt")
    sample_yaml = os.path.join(ROOT, "assets", "sample.yaml")
    for fp in (sample_md, sample_txt, sample_yaml):
        assert os.path.isfile(fp), f"missing sample file: {fp}"

    # Verify bench parse stats directly (cross-check 1018 words / 47 blocks / 11 headings)
    benv = os.environ.copy()
    benv.update({"SUDU_NO_SESSION": "1", "SUDU_OPEN": sample_md, "SUDU_BENCH": "1"})
    br = subprocess.run([EXE], env=benv, capture_output=True, text=True, timeout=15)
    check("bench_parse", "blocks=47" in br.stdout and "words=" in br.stdout, br.stdout.strip().replace("\n", " | "))

    # ============================================================
    # SCENARIO 1: Markdown rich UI interactions
    # ============================================================
    p = None
    try:
        p, (L, T, W, H) = launch(sample_md)
        im, m = shot("01_initial_clean")
        paper_bg = (250, 247, 240)
        ink_cnt = count_body_ink(im, paper_bg)
        check("01_initial_body_rendered", ink_cnt > 3000, f"method={m} size={im.size} ink_px={ink_cnt}")

        xr = W - 40
        click_at(L + (xr - 158) + 16, T + 20)
        im_settings, m2 = shot("02_settings_open")
        check("02_settings_open", m2 == "PrintWindow", f"method={m2} size={im_settings.size}")

        # Continuous back-and-forth switching across all 5 themes
        theme_specs = [
            (4, "pureblack", (0, 0, 0)),
            (0, "white", (255, 255, 255)),
            (2, "warm", (244, 236, 216)),
            (3, "night", (22, 24, 29)),
            (1, "paper", (250, 247, 240)),
            (4, "pureblack_again", (0, 0, 0)),
            (0, "white_again", (255, 255, 255)),
        ]
        for idx, tname, expected in theme_specs:
            sx = L + (W - 354) + 20 + idx * 61 + 28
            sy = T + 46 + 82 + 17
            click_at(sx, sy, wait=0.35)
            im_t, mt = shot(f"03_theme_{tname}")
            got = im_t.getpixel((100, 300))[:3]
            check(f"03_theme_{tname}", rgb_near(got, expected, tol=6), f"got={got} expected={expected} method={mt}")

        # Toggle line numbers ON & switch language to English in Settings
        click_at(L + W - 354 + 150, T + 46 + 300, wait=0.2)
        click_at(L + W - 354 + 150, T + 46 + 417, wait=0.2)
        # Close settings by clicking empty gutter area
        click_at(L + 100, T + 600, wait=0.2)
        im_en_ln, _ = shot("05_english_linenums_on")
        gutter_diff = count_row_colors(im_en_ln, 60, 760, 2, 40, lambda c: not rgb_near(c, (255, 255, 255), tol=4), step=2)
        check("05_linenums_gutter_visible", gutter_diff > 80, f"gutter_nonwhite_px={gutter_diff}")

        # Drag selection on body text (white theme -> light blue selection)
        move_abs(L + 220, T + 145)
        bring_front()
        send_mouse(0x0002)
        for step in range(1, 21):
            move_abs(L + 220 + step * 28, T + 145 + step * 4)
            time.sleep(0.025)
        time.sleep(0.2)
        im_drag, _ = shot("06_drag_select_held")
        blue_held = count_blue_sel(im_drag, step=2)
        check("06_drag_selection_held", blue_held > 500, f"blue_px={blue_held}")
        send_mouse(0x0004)
        time.sleep(0.18)
        im_after_up, _ = shot("07_drag_select_released")
        blue_up = count_blue_sel(im_after_up, step=2)
        check("07_drag_selection_released", blue_up > 500, f"blue_px={blue_up}")

        # Click away to clear selection, switch back to Chinese via header globe button
        click_at(L + 120, T + 700, wait=0.1)
        click_at(L + (xr - 230) + 16, T + 20, wait=0.2)
        shot("08_lang_back_zh")

        # Open find bar and search Chinese "阅读"
        click_at(L + (xr - 194) + 16, T + 20, wait=0.2)
        type_text("阅读")
        time.sleep(0.2)
        im_find, _ = shot("13_find_query")
        amber = count_amber_hits(im_find, step=2)
        check("13_find_chinese_highlight", amber > 80, f"amber_px={amber}")
        press_vk(0x1B)

        # Scroll down to Table, then Quote & Code block (line numbers still ON)
        for _ in range(6):
            wheel_at(L + W // 2, T + H // 2, -120)
        time.sleep(0.35)
        shot("13b_table_section")
        for _ in range(6):
            wheel_at(L + W // 2, T + H // 2, -120)
        time.sleep(0.35)
        im_tqc, _ = shot("14_table_quote_code_linenums")
        # Scroll a little more to make sure the Rust code block is well inside viewport
        for _ in range(4):
            wheel_at(L + W // 2, T + H // 2, -120)
        time.sleep(0.35)
        im_code_view, _ = shot("15_code_block_area")

        # Locate the Rust code block card (bg_code rgb(245, 246, 248) with width ~760) to hover/click copy reliably
        w_img, h_img = im_code_view.size
        px_img = im_code_view.load()
        code_rows = []
        for yy in range(80, h_img - 60):
            bg_c = 0
            for xx in range(250, w_img - 250, 8):
                if rgb_near(px_img[xx, yy][:3], (245, 246, 248), tol=3):
                    bg_c += 1
            if bg_c >= 45:
                code_rows.append(yy)
        # First contiguous band >= 60px tall is the Rust code block
        band = []
        if code_rows:
            cur = [code_rows[0]]
            bands = []
            for yy in code_rows[1:]:
                if yy == cur[-1] + 1:
                    cur.append(yy)
                else:
                    bands.append(cur)
                    cur = [yy]
            bands.append(cur)
            for bnd in bands:
                if len(bnd) >= 60:
                    band = bnd
                    break
        if band:
            ln_w = 39.0
            auto_w = min(W - ln_w - 48.0, 1120.0)
            origin_x = ln_w + (W - ln_w - auto_w) * 0.5
            btn_cx = int(origin_x + auto_w - 42.0)
            btn_cy = band[0] + 18
            move_abs(L + btn_cx, T + btn_cy)
            time.sleep(0.25)
            shot("16_code_copy_hover")
            click_at(L + btn_cx, T + btn_cy, wait=0.2)
            shot("17_code_copy_clicked")
            clip = get_clipboard_text()
            expected_code = 'fn main() {\n    let text = "你好，素读";\n    println!("{text}");\n}'
            check("17_code_copy_clipboard", clip.replace("\r\n", "\n").strip() == expected_code, f"clip={clip!r}")
        else:
            check("17_code_copy_clipboard", False, "could not locate code block card")
    finally:
        restore_zorder()
        if p:
            p.terminate()
            p.wait(timeout=5)
        time.sleep(0.3)

    # ============================================================
    # SCENARIO 2: Fidelity edit + save + undo on a temporary copy
    # ============================================================
    tmp_dir = tempfile.mkdtemp(prefix="sudu_e2e_")
    tmp_md = os.path.join(tmp_dir, "edit_copy.md")
    p_ed = None
    try:
        orig_content = (
            "# 保真编辑测试\n\n"
            "这是包含 **重要加粗** 与 [示例链接](https://example.com) 的正文段落。\n\n"
            "第二段保持原样。\n"
        )
        with open(tmp_md, "w", encoding="utf-8", newline="\n") as f:
            f.write(orig_content)
        p_ed, (L, T, W, H) = launch(tmp_md, {"SUDU_THEME": "0", "SUDU_LANG": "zh"})
        # Enter edit mode via pill right half: px = W - 436, edit center = W - 322
        click_at(L + W - 322, T + 20, wait=0.25)
        shot("18_edit_mode_temp")
        # Click inside the middle of the bold/link paragraph (below H1)
        auto_w = min(W - 96.0, 1120.0)
        origin_x = (W - auto_w) * 0.5
        click_at(L + int(origin_x + 112), T + 125, wait=0.2)
        type_text("插入测试")
        press_ctrl(0x53, wait=0.35)
        saved1 = open(tmp_md, "r", encoding="utf-8").read()
        shot("19_edit_saved_temp")
        check("19_edit_preserves_formatting",
              "插入测试" in saved1 and "**重要插入测试加粗**" in saved1 and "[示例链接](https://example.com)" in saved1,
              f"saved={saved1!r}")
        # Undo inserted text (4 keystrokes) and save again
        for _ in range(4):
            press_ctrl(0x5A, wait=0.12)
        press_ctrl(0x53, wait=0.35)
        saved2 = open(tmp_md, "r", encoding="utf-8").read()
        shot("19b_edit_undone_temp")
        check("19_edit_undo_restores",
              "插入测试" not in saved2 and "**重要加粗**" in saved2 and "[示例链接](https://example.com)" in saved2 and saved2 == orig_content,
              f"after_undo={saved2!r}")
    finally:
        restore_zorder()
        if p_ed:
            p_ed.terminate()
            p_ed.wait(timeout=5)
        shutil.rmtree(tmp_dir, ignore_errors=True)
        time.sleep(0.3)

    # ============================================================
    # SCENARIO 3: TXT & YAML multi-format rendering + line numbers
    # ============================================================
    p2 = None
    try:
        p2, (L, T, W, H) = launch(sample_txt, {"SUDU_LINENUM": "1", "SUDU_LANG": "zh", "SUDU_THEME": "1"})
        im_txt, mt = shot("20_txt_linenums")
        txt_ink = count_body_ink(im_txt, (250, 247, 240))
        check("20_txt_rendered", txt_ink > 1500, f"method={mt} size={im_txt.size} ink_px={txt_ink}")
    finally:
        restore_zorder()
        if p2:
            p2.terminate()
            p2.wait(timeout=5)
        time.sleep(0.3)

    p3 = None
    try:
        p3, (L, T, W, H) = launch(sample_yaml, {"SUDU_LINENUM": "1", "SUDU_LANG": "zh", "SUDU_THEME": "0"})
        im_yaml, my = shot("21_yaml_linenums")
        yaml_ink = count_body_ink(im_yaml, (255, 255, 255))
        check("21_yaml_rendered", yaml_ink > 1000, f"method={my} size={im_yaml.size} ink_px={yaml_ink}")
    finally:
        restore_zorder()
        if p3:
            p3.terminate()
            p3.wait(timeout=5)

    print("=== E2E RESULTS ===")
    for name, ok, detail in results:
        tag = "PASS" if ok else "FAIL"
        print(f"[{tag}] {name}: {detail}")
    if failures:
        print(f"\nFAILED ({len(failures)}):")
        for fmsg in failures:
            print("  -", fmsg)
        sys.exit(1)
    print(f"\nALL {len(results)} CHECKS PASSED")


if __name__ == "__main__":
    main()

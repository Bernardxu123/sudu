"""Real-mouse acceptance for Sudu v1.3 settings, width slider, version and gutter.

Run with Pillow via uv:
    uv run --with pillow python tools/e2e_ui_acceptance.py [path-to-sudu.exe]
"""
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import e2e_acceptance as E

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
E.EXE = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "sudu.exe")
E.OUT_DIR = os.path.join(ROOT, "shots", "acceptance-v13")
os.makedirs(E.OUT_DIR, exist_ok=True)

PAPER = (250, 247, 240)
SIDEBAR = (243, 239, 229)


def dark_left(im, y0=54, y1=102, x_limit=835, threshold=430):
    px = im.load()
    w, h = im.size
    for x in range(0, min(x_limit, w)):
        for y in range(y0, min(y1, h)):
            r, g, b = px[x, y][:3]
            if r + g + b < threshold:
                return x
    return None


def region_ink(im, x0, x1, y0, y1, threshold=600):
    px = im.load()
    w, h = im.size
    count = 0
    for x in range(max(0, x0), min(w, x1)):
        for y in range(max(0, y0), min(h, y1)):
            r, g, b = px[x, y][:3]
            if r + g + b < threshold:
                count += 1
    return count


def main():
    results = []

    def check(name, cond, detail):
        results.append((name, bool(cond), detail))
        print(f"[{'PASS' if cond else 'FAIL'}] {name}: {detail}")

    p = None
    try:
        p, (L, T, W, H) = E.launch(
            os.path.join(ROOT, "assets", "sample.md"),
            {"SUDU_THEME": "1", "SUDU_LANG": "zh"},
        )
        px = W - 354.0
        py = 46.0

        def chip(i):
            E.click_at(L + px + 20 + i * 61 + 28, T + py + 204 + 14, wait=0.3)

        def outside():
            E.click_at(L + 70, T + 620, wait=0.25)

        im0, m0 = E.shot("v13_00_auto_default")
        start_auto = dark_left(im0)
        check("default_auto_h1_left", start_auto is not None and abs(start_auto - 48) <= 6,
              f"h1_left={start_auto} expected~48 method={m0}")

        E.click_at(L + (W - 40 - 158) + 16, T + 20, wait=0.3)
        im1, m1 = E.shot("v13_01_settings_auto")
        bg_panel = im1.getpixel((int(px + 170), int(py + 12)))[:3]
        check("settings_panel_visible", E.rgb_near(bg_panel, (253, 251, 247), tol=4),
              f"pixel@panel={bg_panel} method={m1}")

        # Narrow / Standard / Wide / Full capsules clicked while settings stays open.
        compact_auto_w = min(W - 96.0, 1120.0)
        expectations = [
            (0, "narrow", (W - 640.0) * 0.5),
            (1, "standard", (W - 760.0) * 0.5),
            (2, "wide", (W - 920.0) * 0.5),
            (3, "full", (W - (W - 40.0)) * 0.5),
        ]
        for idx, name, expected_left in expectations:
            chip(idx)
            im, method = E.shot(f"v13_02_{name}")
            left = dark_left(im)
            check(f"chip_{name}_column", left is not None and abs(left - expected_left) <= 6,
                  f"h1_left={left} expected~{expected_left} method={method}")

        # Auto capsule restores the fluid width without touching page_width forever.
        chip(4)
        im_auto2, _ = E.shot("v13_03_auto_again")
        left_auto2 = dark_left(im_auto2)
        expected_auto_left = (W - compact_auto_w) * 0.5
        check("chip_auto_column", left_auto2 is not None and abs(left_auto2 - expected_auto_left) <= 6,
              f"h1_left={left_auto2} expected~{expected_auto_left:.0f}")

        track_x = px + 20.0
        cy = py + 256.0
        auto_knob_x = track_x + ((compact_auto_w - 520.0) / 600.0) * 300.0

        def drag_x(x1, x2, steps=26, hold=0.16):
            E.bring_front()
            E.move_abs(L + x1, T + cy)
            time.sleep(0.1)
            E.send_mouse(0x0002)
            time.sleep(0.12)
            for si in range(1, steps + 1):
                xx = x1 + (x2 - x1) * si / steps
                E.move_abs(L + xx, T + cy)
                time.sleep(0.03)
            time.sleep(hold)
            E.send_mouse(0x0004)
            time.sleep(0.35)

        # Drag away from all stops: width should become the continuous ~800px value.
        custom_x = track_x + ((800.0 - 520.0) / 600.0) * 300.0
        drag_x(auto_knob_x, custom_x)
        im_custom, _ = E.shot("v13_04_custom_800")
        left_custom = dark_left(im_custom)
        expected_custom_left = (W - 800.0) * 0.5
        check("slider_free_drag", left_custom is not None and abs(left_custom - expected_custom_left) <= 6,
              f"h1_left={left_custom} expected~{expected_custom_left:.0f} (dragged auto knob to custom width 800)")

        # Drag near the Full tick. Without snapping raw width would be ~1108 (left~46);
        # magnetic snapping to 1120 must produce the Full semantics (left~20).
        full_tick_x = track_x + ((1120.0 - 520.0) / 600.0) * 300.0
        drag_x(custom_x, full_tick_x - 6.0)
        im_snap, _ = E.shot("v13_05_snap_full")
        left_snap = dark_left(im_snap)
        check("slider_snap_full_near_tick", left_snap is not None and left_snap <= 28,
              f"h1_left={left_snap} expected~20 (raw unsnapped would be ~46)")

        # Version capsule -> About overlay; inspect that the scrim darkens the page.
        before = im_snap.getpixel((60, 300))[:3]
        E.click_at(L + px + 252 + 34, T + py + 17 + 11, wait=0.35)
        im_about, _ = E.shot("v13_06_about_version")
        after = im_about.getpixel((60, 300))[:3]
        check("version_pill_opens_about", sum(after) < sum(before) - 70,
              f"scrim pixel {before} -> {after} (manual visual: title pill shows v1.3.0)")
        E.click_at(L + 600, T + 420, wait=0.25)

        # Toggle line numbers from the new settings row; close and verify light gutter.
        E.click_at(L + (W - 40 - 158) + 16, T + 20, wait=0.3)
        E.click_at(L + px + 150, T + py + 300, wait=0.35)
        outside()
        im_ln, _ = E.shot("v13_07_linenums_on_light")
        bg_sample = im_ln.getpixel((4, 320))[:3]
        check("gutter_has_no_sidebar_band", E.rgb_near(bg_sample, PAPER, tol=3),
              f"bg@left={bg_sample} paper={PAPER} sidebar_band={SIDEBAR}")
        left_ln = dark_left(im_ln)
        expected_gutter_left = 53
        check("gutter_on_h1_left", left_ln is not None and 48 <= left_ln <= 62,
              f"h1_left={left_ln} expected~{expected_gutter_left} with ~33px light gutter + full preset")
        nums = region_ink(im_ln, 2, 38, 110, 760, threshold=580)
        check("gutter_numbers_visible", nums > 30, f"number_ink_px={nums}")

        # Toggle back off and confirm geometry returns.
        E.click_at(L + (W - 40 - 158) + 16, T + 20, wait=0.3)
        E.click_at(L + px + 150, T + py + 300, wait=0.35)
        outside()
        im_off, _ = E.shot("v13_08_linenums_off_again")
        left_off = dark_left(im_off)
        check("toggle_line_numbers_off", left_off is not None and abs(left_off - 20) <= 6,
              f"h1_left={left_off} expected~20 (manual Full preset remains active)")
    finally:
        try:
            E.restore_zorder()
        except Exception:
            pass
        if p is not None:
            try:
                p.terminate()
                p.wait(timeout=5)
            except Exception:
                pass

    failed = [r for r in results if not r[1]]
    print(f"\nUI ACCEPTANCE: {len(results) - len(failed)}/{len(results)} checks passed; shots: {E.OUT_DIR}")
    if failed:
        for name, _, detail in failed:
            print(f"  FAIL {name}: {detail}")
        sys.exit(1)


if __name__ == "__main__":
    main()

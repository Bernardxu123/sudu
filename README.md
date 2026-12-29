<div align="center">

<img src="assets/icon-256.png" width="96" alt="Sudu icon">

# Sudu · Blood Edition (v1.3.2)

**Open Markdown, TXT, and YAML like turning a quiet page.**

Pure **Blood** application logic + thin C++ native layer (Win32 / D3D11 / Direct2D / DirectWrite) · No Electron · No WebView · **1.58 MB single binary**

**English** · [中文](./README_ZH.md) · [What's New](#whats-new-in-v132) · [Benchmarks](#blood-vs-rust-benchmarks) · [Screenshots](#screenshots) · [Shortcuts](#shortcuts) · [Build](#build--verify) · [Contributors](#contributors)

</div>

---

## Why the Blood Rewrite

The earlier Rust + iced (`v0.3.4`) edition established Sudu's calm reading aesthetic, while carrying heavier binary size, GPU memory footprint, UTF-8-only loading, and slow parsing on table-heavy large files. **Sudu** rewrites the application and UI logic in **Blood** atop native **D3D11 / Direct2D / DirectWrite** and **MD4C**, keeping the executable around **1.58 MB** while adding TXT/YAML support, automatic multi-encoding detection, continuous WYSIWYG line numbers, inline code pills, draggable wide tables, bilingual Chinese/English UI, and continuous magnetic page-width control.

> The Blood rewrite is the **`main`** branch. The legacy Rust (`v0.3.4`) source and binaries remain preserved under the [`v0.3.4` tag and release](https://github.com/Bernardxu123/sudu/releases/tag/v0.3.4) (and tags `v0.1.0`–`v0.3.4`).

## What's New in v1.3.2

- **Restore resize cursor hints on borderless window edges**: Adding `WS_SYSMENU` without `WS_THICKFRAME` in `v1.3.1` (PR #1) caused Windows `DefWindowProcW(WM_SETCURSOR)` to fall back to `IDC_ARROW` on all resize borders/corners even though edge resizing still worked. `SuduWndProc` in `native/render.cpp` now handles `WM_SETCURSOR` explicitly via `resize_cursor_for_hit` so all 8 border/corner directions show `IDC_SIZEWE` / `IDC_SIZENS` / `IDC_SIZENWSE` / `IDC_SIZENESW` on hover and throughout `custom_resizing` drags, without modifying window styles or taskbar minimize behavior.
- **Fix `probe_image_dims` FFI pointer passing** ([PR #4](https://github.com/Bernardxu123/sudu/pull/4) by [`@DiegoCraft26`](https://github.com/DiegoCraft26)): Marked `out_w` and `out_h` as `@ptr` in `src/ffi.blood` to match `sudu_probe_image_dims`'s 4-parameter C signature in `native/sudu_native.h:203` and `native/io_assets.cpp:504` (currently unused), resolving the tracked known limit from `v1.3.1`.
- **Built with Blood `0.0.26`**: Synced version metadata to `1.3.2` across app code, manifest, and RC resources.

<details>
<summary>Previous release highlights (v1.3.1)</summary>

A focused community bug-fix release — thank you to [`@t5k6`](https://github.com/t5k6) and [`@DiegoCraft26`](https://github.com/DiegoCraft26) for contributing all three fixes!

- **Taskbar click minimizes the borderless window** ([PR #1](https://github.com/Bernardxu123/sudu/pull/1) by [`@t5k6`](https://github.com/t5k6)): Added `WS_MINIMIZEBOX | WS_SYSMENU` to the `WS_POPUP` window style in `native/render.cpp` so Explorer minimizes/restores the active window when clicking its taskbar button, without changing the borderless appearance. Right-clicking the custom title bar (`HTCAPTION`) opens the system menu (`Alt+Space` remains intercepted by the app's `WM_SYSKEYDOWN`/`WM_SYSCHAR` handlers, and `WS_MAXIMIZEBOX` is not added).
- **Include the last character when drag-selecting text** ([PR #3](https://github.com/Bernardxu123/sudu/pull/3) by [`@t5k6`](https://github.com/t5k6)): Added `apply_hit_trailing` in `src/mouse.blood` so body and table-cell hit-testing respects DirectWrite's trailing-half flag via `editor.next_cluster`, fixing off-by-one selection endpoints at line ends (while keeping `find_link_at_point` unchanged).
- **Fix `rich_line_info` FFI pointer passing** ([PR #2](https://github.com/Bernardxu123/sudu/pull/2) by [`@DiegoCraft26`](https://github.com/DiegoCraft26)): Marked `out_rect` and `out_se` as `@ptr` in `src/ffi.blood` to match `sudu_rich_line_info`'s 4-parameter C signature, eliminating a latent crash where `out_rect.len` would be passed as the `out_start_end_u8` pointer (currently unused).
- **Built with Blood `0.0.24`**: Synced version metadata to `1.3.1` across app code, manifest, and RC resources.

</details>

<details>
<summary>Previous release highlights (v1.3.0)</summary>

- **Continuous page width with magnetic snap + Auto**: Replaced the old three-step switch with a **unified segmented rail (`Narrow 640 / Standard 760 / Wide 920 / Full 1120 / Auto`) paired with a continuous 520–1120 px slider**. Dragging snaps magnetically within ±24 px of preset stops, **reflows the document live while dragging**, and persists on release; legacy `width_mode` sessions migrate automatically.
- **Redesigned settings popover (`340×516`)**: Top **3-tile quick view bar** (`Outline` / `Line #` / `Edit`), **merged font-size stepper capsule** (`− | 100% | +`), grouped hairline sections with right-aligned shortcut hints (`Alt+Shift+L`), and a clickable version pill opening About.
- **Inline code rounded pills**: Subtle theme-aware rounded pills behind inline code spans in prose, quotes, lists, tasks, and table cells without changing caret/selection offsets (fenced code blocks stay pill-free).
- **Continuous WYSIWYG line numbers & exact baseline alignment**: Lightweight paper-blended gutter numbered continuously from 1 across headings, paragraphs, list items, logical code lines, and table rows, aligned strictly to DirectWrite's first-line baseline (`rich_first_baseline` / `draw_text_baseline`).
- **Wide-table horizontal scrolling & clean merged borders**: Draggable horizontal scrollbar, subtle left/right overflow fade cues, middle-button drag panning, native `WM_MOUSEHWHEEL`, `Shift + Wheel`, `scroll_x`-aware hit-testing/selection, data-row hover highlight, 2-line wrapped headers, and per-cell HTML `<table>` borders.
- **Typography & editing stability fixes**: Theme line-height multipliers (reading: 1.80–1.88; rich-edit: capped at 1.55; headings `1.32×`; code `1.35×`), fixed `raw_start` prefix doubling on save, fixed double `list_marker_offset` / missing `block_y` in list hit-testing, preserved unique block IDs on structural edits, and removed idle 8 ms redraw spinning during slider hold.

</details>

## Blood vs Rust Benchmarks

All measurements below were captured on the **same Windows x64 machine** (`SUDU_NO_SESSION=1`; Blood used `SUDU_BENCH=1` over 3 runs, median reported; Rust used `SUDU_PROFILE=1` redirected to a file to avoid pipe blocking; memory is `WorkingSet` / `PrivateMemory` once loaded and settled).

> **Benchmark scope**: Performance timings and memory numbers below were measured on the `v1.2.0` build and have not been re-run on `v1.3.2`. Binary size and LOC are updated for `v1.3.2`.

### 1. Baseline & Standard Document (`sample.md`, 4,201 bytes / 47 blocks / 11 headings / 1 table)

| Metric | Rust wgpu (`v0.3.4`) | Rust tiny-skia (`v0.3.4`) | **Blood Edition** | Blood vs Rust wgpu |
| :--- | ---: | ---: | ---: | :--- |
| Binary size (`v1.3.2`) | 12.13 MB (`12,717,056 B`) | 7.51 MB (`7,869,952 B`) | **1.58 MB (`1,656,832 B`)** | **−87.0%** |
| Source LOC (`v1.3.2`, incl. blanks, excl. `vendor/` & icon paths) | 17,549 `.rs` (18 files) | same | **9,079 `.blood` + 4,545 C/C++** (13,624 total) | **−22.4%** |
| Cold-start TTFF (`v1.2.0`) | 339.4 ms | 124.1 ms (CPU software) | **237.4 ms** (233.6–245.4 ms) | **30.1% faster** |
| Document parse `doc.parse` (`v1.2.0`) | 0.26 ms | 0.80 ms | **0.38 ms** (0.28–0.78 ms) | Sub-millisecond |
| Memory WS / Private (`v1.2.0`) | 163.9 / 195.2 MB | 29.3 / 28.3 MB | **57.5 / 61.1 MB** | **−64.9% WS / −68.7% Priv** |
| Edit model cost per keystroke (`v1.2.0`) | — | — | **0.005 ms** (5 µs, 0.003–0.008 ms) | In-place zero-copy |

### 2. Stress Document (`bench_1mb.md`, 1,048,786 bytes / 12,624 blocks / 4,208 headings / 2,104 GFM tables)

| Metric | Rust wgpu (`v0.3.4`) | Rust tiny-skia (`v0.3.4`) | **Blood Edition (`v1.2.0`)** | Blood vs Rust wgpu |
| :--- | ---: | ---: | ---: | :--- |
| Document parse `doc.parse` | 6,483.1 ms | 6,634.0 ms | **40.2 ms** (39.5–55.7 ms) | **161× faster** |
| Cold-start TTFF | 6,816.4 ms (6,744.0 ms no profile) | 6,756.5 ms | **263.8 ms** (256.5–298.3 ms) | **25.8× faster** |
| Memory WS / Private | 201.2 / 241.1 MB | 57.8 / 64.9 MB | **75.4 / 79.8 MB** | **−62.5% WS / −66.9% Priv** |
| Edit model cost per keystroke | — | — | **0.010 ms** (10 µs, 0.007–0.030 ms) | No full-doc clone |
| Scroll loop avg frame (incl. 60Hz `Present(1)` vsync) | — | — | **15.6 ms** (15.5–18.3 ms) | Vsync-bound 60Hz |

### 3. Feature & Engineering Comparison

| Area | Rust Edition (`v0.3.4`) | **Blood Edition (`v1.3.2`)** |
| :--- | :--- | :--- |
| Rendering backend | iced + wgpu (Vulkan) / tiny-skia | **Native D3D11 + Direct2D + DirectWrite** (MiSans / Segoe UI) |
| Text encodings | UTF-8 | **Auto-detect UTF-8 / UTF-8 BOM / UTF-16LE / UTF-16BE / GBK & GB18030** |
| File formats | Markdown | **Markdown / TXT (raw plain text) / YAML (syntax highlighting)** |
| Inline code & alignment | Plain colored text | **Theme-aware rounded code pills + DirectWrite baseline-aligned markers, checkboxes & gutter** |
| Line numbers | No | **Toggleable continuous WYSIWYG line numbers** (settings tile / `Ctrl+Shift+L`), dynamic width, active edit highlight |
| UI language | Chinese only | **Live Chinese / English toggle** (settings / `Alt+Shift+L`), follows system locale by default |
| Page width | Fixed 3 steps | **Unified rail (`640 / 760 / 920 / 1120 / Auto`) + continuous 520–1120 px magnetic slider with live reflow** |
| Tables | Basic GFM + HTML | **Body-size hairline grid, clean `rowspan`/`colspan` borders, hover row highlight, draggable scrollbar + `WM_MOUSEHWHEEL` + middle-drag pan + `scroll_x`-aware hit-testing** |
| Window resize & taskbar | Dependent on winit/wgpu loop | **`DXGI_SCALING_NONE` + non-blocking border drag-resize with explicit `WM_SETCURSOR`**, taskbar click minimize/restore (`WS_MINIMIZEBOX` + `WS_SYSMENU`) |
| Outline sidebar | Single-line truncation | **Multi-line wrapping, dynamic row heights, wheel scrolling & scrollbar** |
| Themes & motion | 5 themes | **5 themes (White / Paper / Night / Warm / Pure Black OLED) + 180 ms sRGB crossfade + spring scroll**; `340×516` popover |
| Images | Placeholder only (offline) | **Local WIC/WebP/SVG + async WinHTTP HTTPS download & disk cache (offline toggle)** |
| Data safety | Atomic save | **1.5 s idle autosave, focus-loss autosave, external conflict modal, unsaved-leave prompt, atomic replace** |

## Encodings & Multi-Format Support

`sudu_decode_file_utf8` in `native/text_decode.cpp` detects and converts text files to UTF-8 in order:
1. **UTF-8 with BOM** (`EF BB BF`)
2. **UTF-16LE** (`FF FE`)
3. **UTF-16BE** (`FE FF`)
4. **Strict UTF-8** (`MultiByteToWideChar` with `MB_ERR_INVALID_CHARS`)
5. **GBK / GB18030** (Code Page `54936` fallback for legacy Chinese Windows files)

Format-specific modes:
- **`.md` / `.markdown`**: MD4C parsing + HTML `<table>` (`colspan`/`rowspan`), preserves YAML Frontmatter, CRLF line endings, and Markdown prefixes on edit.
- **`.txt`**: Raw plain text without Markdown symbol interpretation (`**`, `#`, etc. stay literal).
- **`.yaml` / `.yml`**: Monospace view with distinct coloring for keys, comments, and values.

## Screenshots

| Paper Theme · Inline Pills & Aligned Lists | Pure Black OLED · Reading & Gutter |
| :---: | :---: |
| ![Paper theme](docs/blood-reading-paper.png) | ![Pure Black OLED](docs/blood-pureblack-linenum.png) |

| Night Theme · Redesigned Settings Popover | English UI · Active Quick Tiles & Unified Width Rail |
| :---: | :---: |
| ![Night settings](docs/blood-night-settings.png) | ![English settings](docs/blood-settings-en.png) |

| TXT Plain-Text Preservation | YAML Syntax Highlighting |
| :---: | :---: |
| ![TXT mode](docs/blood-txt.png) | ![YAML highlighting](docs/blood-yaml.png) |

## Shortcuts

| Action | Shortcut / Gesture |
| :--- | :--- |
| Open file / folder / Quick Open | `Ctrl+O` / `Ctrl+Shift+O` / `Ctrl+P` |
| Toggle in-place editing | `Ctrl+E` or top-bar Read/Edit pill / settings tile |
| Save | `Ctrl+S` |
| Outline sidebar / Line numbers | `Ctrl+B` / `Ctrl+Shift+L` / settings tiles |
| Find / Replace | `Ctrl+F` / `Ctrl+H` (`Enter` / `F3` to step) |
| Undo / Redo | `Ctrl+Z` / `Ctrl+Y` (or `Ctrl+Shift+Z`) |
| Bold / Italic / Inline code / Strikethrough | `Ctrl+Shift+B` / `I` / `K` / `X` |
| Cycle theme / Zoom / Reload | `Ctrl+T` / `Ctrl+=`·`Ctrl+-` / `Ctrl+R` |
| Switch UI language (ZH / EN) | `Alt+Shift+L` or Settings popover |
| Horizontal scroll on wide tables | Drag scrollbar / Middle-drag pan / Two-finger horizontal swipe / `Shift` + Wheel |
| Dismiss overlay / Exit edit | `Esc` |

## Download

Grab `v1.3.2` from [GitHub Releases](https://github.com/Bernardxu123/sudu/releases/latest):
- `sudu.exe` (1.58 MB / `1,656,832` bytes): standalone portable executable with zero external DLL dependencies.
- `sudu-blood-1.3.2-windows-x64.zip`: full portable archive (`sudu.exe`, bilingual READMEs, clean sample docs, third-party notices).
- `SHA256SUMS.txt`: SHA-256 checksums.

Targets Windows 10/11 x64. Binaries are unsigned; if SmartScreen prompts on first launch, choose *More info* → *Run anyway*.

## Build & Verify

Requires Windows 10/11, PowerShell 7, LLVM Clang 16+, MSVC C++ Build Tools, Windows SDK, and Blood 0.0.26.

```powershell
$env:BLOOD_CC = "C:\Program Files\LLVM\bin\clang.exe"
blood check
blood lint
blood test --all-reaching

pwsh -NoProfile -File .\build.ps1 -SkipClean
uv run --with pillow python .\tools\e2e_acceptance.py
```

## Known Limits

- Focused on lightweight local reading and in-place editing; math formulas, Mermaid, mindmaps, and footnotes are not rendered.
- Tested on Windows x64 only; macOS and Linux are not targeted.
- In CommonMark parsing, manually typed non-sequential ordered list numbers (e.g., `1., 2., 10.`) renumber sequentially (`1., 2., 3.`) per spec.

## Third-Party Notices

See [THIRD_PARTY_NOTICES.md](./THIRD_PARTY_NOTICES.md): [MD4C](https://github.com/mity/md4c) (MIT), [libwebp](https://github.com/webmproject/libwebp) (BSD-3-Clause), [NanoSVG](https://github.com/memononen/nanosvg) (zlib), [Solar Icons](https://solar-icons.dev/) (CC BY 4.0).

---

## Contributors

<div align="center">

Thank you to everyone who helped make Sudu calmer, sharper, and more reliable.

<table>
  <tr>
    <td align="center" width="240">
      <a href="https://github.com/t5k6">
        <img src="https://avatars.githubusercontent.com/u/12563212?v=4&s=128" width="64" height="64" alt="t5k6">
        <br>
        <strong>@t5k6</strong>
      </a>
      <br>
      <sub>Maeglin</sub>
      <br>
      <sub>
        <a href="https://github.com/Bernardxu123/sudu/pull/1">#1 Taskbar minimize</a> ·
        <a href="https://github.com/Bernardxu123/sudu/pull/3">#3 Drag selection</a>
      </sub>
    </td>
    <td align="center" width="240">
      <a href="https://github.com/DiegoCraft26">
        <img src="https://avatars.githubusercontent.com/u/92272351?v=4&s=128" width="64" height="64" alt="DiegoCraft26">
        <br>
        <strong>@DiegoCraft26</strong>
      </a>
      <br>
      <sub>Diego Alejandro Moreno</sub>
      <br>
      <sub>
        <a href="https://github.com/Bernardxu123/sudu/pull/2">#2 <code>rich_line_info</code> FFI</a> ·
        <a href="https://github.com/Bernardxu123/sudu/pull/4">#4 <code>probe_image_dims</code> FFI</a>
      </sub>
    </td>
  </tr>
</table>

<sub>Spotted a bug or have an idea? Pull requests and issues are always welcome.</sub>

</div>

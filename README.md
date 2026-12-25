<div align="center">

<img src="assets/icon-256.png" width="96" alt="Sudu icon">

# Sudu · Blood Edition (v1.3.0)

**Open Markdown, TXT, and YAML like turning a quiet page.**

Pure **Blood** application logic + thin C++ native layer (Win32 / D3D11 / Direct2D / DirectWrite) · No Electron · No WebView · **1.55 MB single binary**

**English** · [中文](./README_ZH.md) · [What's New](#whats-new-in-v130) · [Benchmarks](#blood-vs-rust-benchmarks) · [Screenshots](#screenshots) · [Shortcuts](#shortcuts) · [Build](#build--verify)

</div>

---

## Why the Blood Rewrite

The earlier Rust + iced (`v0.3.4`) edition established Sudu's calm reading aesthetic, while carrying heavier binary size, GPU memory footprint, UTF-8-only loading, and slow parsing on table-heavy large files. **Sudu v1.3.0** rewrites the application and UI logic in **Blood 0.0.22** atop native **D3D11 / Direct2D / DirectWrite** and **MD4C**, shrinking the executable to **1.55 MB** while adding TXT/YAML support, automatic multi-encoding detection, continuous WYSIWYG line numbers, inline code pills, draggable wide tables, bilingual Chinese/English UI, and continuous magnetic page-width control.

> The Blood rewrite is now the **`main`** branch. The legacy Rust (`v0.3.4`) source and binaries remain preserved under the [`v0.3.4` tag and release](https://github.com/Bernardxu123/sudu/releases/tag/v0.3.4) (and tags `v0.1.0`–`v0.3.4`).

## What's New in v1.3.0

- **Continuous page width with magnetic snap + Auto**: Replaced the old three-step switch with a **unified segmented rail (`Narrow 640 / Standard 760 / Wide 920 / Full 1120 / Auto`) paired with a continuous 520–1120 px slider**. Dragging snaps magnetically within ±24 px of preset stops, **reflows the document live while dragging**, and persists on release; legacy `width_mode` sessions migrate automatically.
- **Redesigned settings popover (`340×516`)**:
  - Top **3-tile quick view bar** (`Outline` / `Line #` / `Edit`) with accent border and active indicator dot.
  - **Merged font-size stepper capsule** (`− | 100% | +`).
  - Grouped hairline sections with right-aligned shortcut hints (`Alt+Shift+L`).
  - Clickable **`v1.3.0` version pill** in the settings header opening About, where `v1.3.0` also appears beside the title.
- **Inline code rounded pills**: Inline code spans in prose, quotes, lists, tasks, and table cells now render inside subtle theme-aware rounded pills without changing caret/selection offsets (fenced code blocks stay pill-free).
- **Continuous WYSIWYG line numbers & exact baseline alignment**: Lightweight paper-blended gutter numbered continuously from 1 across headings, paragraphs, list items, logical code lines, and table rows, with accent highlight on the active edit target. Unordered bullets, ordered numerals (`1.`–`9.`, `10.` right-edge aligned), task checkboxes, edit `#` hint, and gutter line numbers all align strictly to DirectWrite's first-line baseline (`rich_first_baseline` / `draw_text_baseline`).
- **Wide-table horizontal scrolling & clean merged borders**:
  - Fully interactive horizontal scrollbar (**click track to jump, drag thumb**; 6 px at rest / 8 px on hover or drag, visible on all 5 themes including Pure Black OLED), subtle left/right overflow fade cues, **middle-button drag panning**, native **`WM_MOUSEHWHEEL`** (touchpad two-finger horizontal swipe / tilt wheel), and `Shift + Wheel`.
  - Table hit-testing, click-to-edit caret, and selection now respect `scroll_x`, and data rows highlight gently on hover.
  - HTML `<table>` borders are now drawn per cell so no horizontal divider cuts through `rowspan` cells or vertical rule through `colspan` cells.
  - Tighter table padding matching body text size, full hairline grid with 6 px rounded frame, and 2-line wrapped header minimums so wider tables fit on screen before overflowing.
- **Typography & editing stability fixes**:
  - Fixed theme line-height multiplier application (reading: 1.80–1.88; rich-edit: capped at 1.55; heading ladder `1.56 / 1.38 / 1.25 / 1.15 / 1.08 / 1.03` at `1.32×` line height; code: `1.35×`).
  - Fixed `raw_start` trimming in `src/doc.blood` that doubled `# `, `> `, `- `, `1. `, and `[x] ` prefixes when saving edited headings, quotes, lists, and task items.
  - Fixed double `list_marker_offset` and missing `block_y` subtraction in link/caret hit-testing inside lists.
  - Structural edits now preserve unique non-zero block IDs instead of reallocating every block ID.
  - Removed idle 8 ms redraw spinning during slider hold.

## Blood vs Rust Benchmarks

All measurements below were captured on the **same Windows x64 machine** (`SUDU_NO_SESSION=1`; Blood used `SUDU_BENCH=1` over 3 runs, median reported; Rust used `SUDU_PROFILE=1` redirected to a file to avoid pipe blocking; memory is `WorkingSet` / `PrivateMemory` once loaded and settled).

> **Benchmark scope**: Performance timings and memory numbers below were measured on the `v1.2.0` build and have not been re-run on `v1.3.0`. Binary size and LOC are updated for `v1.3.0`.

### 1. Baseline & Standard Document (`sample.md`, 4,201 bytes / 47 blocks / 11 headings / 1 table)

| Metric | Rust wgpu (`v0.3.4`) | Rust tiny-skia (`v0.3.4`) | **Blood Edition** | Blood vs Rust wgpu |
| :--- | ---: | ---: | ---: | :--- |
| Binary size (`v1.3.0`) | 12.13 MB (`12,717,056 B`) | 7.51 MB (`7,869,952 B`) | **1.55 MB (`1,629,696 B`)** | **−87.2%** |
| Source LOC (`v1.3.0`, incl. blanks, excl. `vendor/` & icon paths) | 17,549 `.rs` (18 files) | same | **9,069 `.blood` + 4,521 C/C++** (13,590 total) | **−22.6%** |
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

| Area | Rust Edition (`v0.3.4`) | **Blood Edition (`v1.3.0`)** |
| :--- | :--- | :--- |
| Rendering backend | iced + wgpu (Vulkan) / tiny-skia | **Native D3D11 + Direct2D + DirectWrite** (MiSans / Segoe UI) |
| Text encodings | UTF-8 | **Auto-detect UTF-8 / UTF-8 BOM / UTF-16LE / UTF-16BE / GBK & GB18030** |
| File formats | Markdown | **Markdown / TXT (raw plain text) / YAML (syntax highlighting)** |
| Inline code & alignment | Plain colored text | **Theme-aware rounded code pills + DirectWrite baseline-aligned markers, checkboxes & gutter** |
| Line numbers | No | **Toggleable continuous WYSIWYG line numbers** (settings tile / `Ctrl+Shift+L`), dynamic width, active edit highlight |
| UI language | Chinese only | **Live Chinese / English toggle** (settings / `Alt+Shift+L`), follows system locale by default |
| Page width | Fixed 3 steps | **Unified rail (`640 / 760 / 920 / 1120 / Auto`) + continuous 520–1120 px magnetic slider with live reflow** |
| Tables | Basic GFM + HTML | **Body-size hairline grid, clean `rowspan`/`colspan` borders, hover row highlight, draggable scrollbar + `WM_MOUSEHWHEEL` + middle-drag pan + `scroll_x`-aware hit-testing** |
| Window resize | Dependent on winit/wgpu loop | **`DXGI_SCALING_NONE` + non-blocking border drag-resize**, live reflow with zero stretching |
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

Grab `v1.3.0` from [GitHub Releases](https://github.com/Bernardxu123/sudu/releases/latest):
- `sudu.exe` (1.55 MB / `1,629,696` bytes): standalone portable executable with zero external DLL dependencies.
- `sudu-blood-1.3.0-windows-x64.zip`: full portable archive (`sudu.exe`, bilingual READMEs, clean sample docs, third-party notices).
- `SHA256SUMS.txt`: SHA-256 checksums.

Targets Windows 10/11 x64. Binaries are unsigned; if SmartScreen prompts on first launch, choose *More info* → *Run anyway*.

## Build & Verify

Requires Windows 10/11, PowerShell 7, LLVM Clang 16+, MSVC C++ Build Tools, Windows SDK, and Blood 0.0.22.

```powershell
$env:BLOOD_CC = "C:\Program Files\LLVM\bin\clang.exe"
blood check
blood lint
blood test --all-reaching

pwsh -NoProfile -File .\build.ps1
uv run --with pillow python .\tools\e2e_acceptance.py
```

## Known Limits

- Focused on lightweight local reading and in-place editing; math formulas, Mermaid, mindmaps, and footnotes are not rendered.
- Tested on Windows x64 only; macOS and Linux are not targeted.
- In CommonMark parsing, manually typed non-sequential ordered list numbers (e.g., `1., 2., 10.`) renumber sequentially (`1., 2., 3.`) per spec.

## Third-Party Notices

See [THIRD_PARTY_NOTICES.md](./THIRD_PARTY_NOTICES.md): [MD4C](https://github.com/mity/md4c) (MIT), [libwebp](https://github.com/webmproject/libwebp) (BSD-3-Clause), [NanoSVG](https://github.com/memononen/nanosvg) (zlib), [Solar Icons](https://solar-icons.dev/) (CC BY 4.0).

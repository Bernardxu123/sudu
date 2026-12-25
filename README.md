<div align="center">

<img src="assets/icon-256.png" width="96" alt="Sudu icon">

# Sudu · Blood Edition (v1.2.0)

**Open Markdown, TXT, and YAML like turning a quiet page.**

Pure **Blood** application logic + thin C++ native layer (Win32 / D3D11 / Direct2D / DirectWrite) · No Electron · No WebView · **1.52 MB single binary**

**English** · [中文](./README_ZH.md) · [Benchmarks](#blood-vs-rust-benchmarks) · [Encodings & Formats](#encodings--multi-format-support) · [Screenshots](#screenshots) · [Shortcuts](#shortcuts) · [Build](#build--verify)

</div>

---

## Why the Blood Rewrite

The earlier Rust + iced (`v0.3.4`) edition established Sudu's calm reading aesthetic, while carrying heavier binary size, GPU memory footprint, UTF-8-only loading, and slow parsing on table-heavy large files. **Sudu v1.2.0** rewrites the application and UI logic in **Blood 0.0.22** atop native **D3D11 / Direct2D / DirectWrite** and **MD4C**, shrinking the executable to **1.52 MB** while adding TXT/YAML support, automatic multi-encoding detection, optional physical line numbers, bilingual Chinese/English UI, fluid window width, and adaptive multi-line outline wrapping.

> The legacy Rust (`v0.3.4`) codebase remains preserved on the `main` branch (and earlier releases); the Blood rewrite source lives on the `blood` branch.

## Blood vs Rust Benchmarks

All fresh measurements below were captured on the **same Windows x64 machine** (`SUDU_NO_SESSION=1`; Blood used `SUDU_BENCH=1` over 3 runs, median reported; Rust used `SUDU_PROFILE=1` redirected to a file to avoid pipe blocking; memory is `WorkingSet` / `PrivateMemory` once loaded and settled).

### 1. Baseline & Standard Document (`sample.md`, 4,201 bytes / 47 blocks / 11 headings / 1 table)

| Metric | Rust wgpu (`v0.3.4`) | Rust tiny-skia (`v0.3.4`) | **Blood Edition (`v1.2.0`)** | Blood vs Rust wgpu |
| :--- | ---: | ---: | ---: | :--- |
| Binary size | 12.13 MB (`12,717,056 B`) | 7.51 MB (`7,869,952 B`) | **1.52 MB (`1,589,248 B`)** | **−87.5%** |
| Source LOC (incl. blanks, excl. `vendor/` & icon paths) | 17,549 `.rs` (18 files) | same | **8,350 `.blood` + 4,447 C/C++** (12,797 total) | **−27.1%** |
| Cold-start TTFF | 339.4 ms | 124.1 ms (CPU software) | **237.4 ms** (233.6–245.4 ms) | **30.1% faster** |
| Document parse (`doc.parse`) | 0.26 ms | 0.80 ms | **0.38 ms** (0.28–0.78 ms) | Sub-millisecond |
| Memory (WorkingSet / Private) | 163.9 / 195.2 MB | 29.3 / 28.3 MB | **57.5 / 61.1 MB** | **−64.9% WS / −68.7% Priv** |
| Edit model cost per keystroke | — | — | **0.005 ms** (5 µs, 0.003–0.008 ms) | In-place zero-copy |

### 2. Stress Document (`bench_1mb.md`, 1,048,786 bytes / 12,624 blocks / 4,208 headings / 2,104 GFM tables)

| Metric | Rust wgpu (`v0.3.4`) | Rust tiny-skia (`v0.3.4`) | **Blood Edition (`v1.2.0`)** | Blood vs Rust wgpu |
| :--- | ---: | ---: | ---: | :--- |
| Document parse (`doc.parse`) | 6,483.1 ms | 6,634.0 ms | **40.2 ms** (39.5–55.7 ms) | **161× faster** |
| Cold-start TTFF | 6,816.4 ms (6,744.0 ms without profile) | 6,756.5 ms | **263.8 ms** (256.5–298.3 ms) | **25.8× faster** |
| Memory (WorkingSet / Private) | 201.2 / 241.1 MB | 57.8 / 64.9 MB | **75.4 / 79.8 MB** | **−62.5% WS / −66.9% Priv** |
| Edit model cost per keystroke | — | — | **0.010 ms** (10 µs, 0.007–0.030 ms) | No full-doc clone |
| Scroll loop avg frame (incl. 60Hz `Present(1)` vsync) | — | — | **15.6 ms** (15.5–18.3 ms) | Vsync-bound 60Hz |

> **Notes**:
> - On `bench_1mb.md` (2,104 tables, 4,208 headings), Rust `v0.3.4` spends ~6.5 s in `doc.parse` (6,744 ms window-ready even without `SUDU_PROFILE`). For reference, the earlier Rust `v0.3.0` README recorded numbers on a lighter 1 MB / 5,285-block / **20-table** fixture: TTFF `364 ms`, first layout `5.2 ms`, scroll CPU p50/p99 `0.07 / 0.70 ms`, edit frame `0.49 ms`, edit action `0.12 ms`, 1 MB search `0.64 ms`.
> - Blood's `scroll_frame_avg_ms` includes DXGI 60Hz vsync wait (~16.7 ms), not pure CPU time.
> - `Rust tiny-skia` uses CPU software rendering (no D3D11/Vulkan device buffers), keeping idle RAM low on small files while still taking 6.6 s to parse `bench_1mb.md`.

### 3. Feature & Engineering Comparison

| Area | Rust Edition (`v0.3.4`) | **Blood Edition (`v1.2.0`)** |
| :--- | :--- | :--- |
| Rendering backend | iced + wgpu (Vulkan) / tiny-skia | **Native D3D11 + Direct2D + DirectWrite** (MiSans / Segoe UI) |
| Text encodings | UTF-8 | **Auto-detect UTF-8 / UTF-8 BOM / UTF-16LE / UTF-16BE / GBK & GB18030** |
| File formats | Markdown | **Markdown / TXT (raw plain text) / YAML (syntax highlighting)** |
| Line numbers | No | **Toggleable physical line numbers** (settings / `Ctrl+Shift+L`), CRLF/Frontmatter offsets & code-block alignment |
| UI language | Chinese only | **Live Chinese / English toggle** (settings / `Alt+Shift+L`), follows system locale by default |
| Content width | Fixed Narrow / Medium / Wide | **Narrow (720 px) / Auto (default, fluid to window) / Full** |
| Window resize | Dependent on winit/wgpu loop | **`DXGI_SCALING_NONE` + non-blocking border drag-resize**, live reflow with zero stretching |
| Outline sidebar | Single-line truncation | **Multi-line wrapping, dynamic row heights, wheel scrolling & scrollbar** |
| Empty `.md` editing | — | **Direct edit/typing on 0-byte `.md`, Enter after heading starts a paragraph, auto-save & undo** |
| Themes & motion | 5 themes | **5 themes (White / Paper / Night / Warm / Pure Black OLED) + 180 ms sRGB crossfade + spring scroll** |
| Images | Placeholder only (offline) | **Local WIC/WebP/SVG + async WinHTTP HTTPS download & disk cache (offline toggle)** |
| Data safety | Atomic save | **1.5 s idle autosave, focus-loss autosave, external conflict modal, unsaved-leave prompt, atomic replace** |

## Encodings & Multi-Format Support

`sudu_decode_file_utf8` in `native/text_decode.cpp` detects and converts text files to UTF-8 in order (verified with a standalone C++ test harness across all 5 encodings):
1. **UTF-8 with BOM** (`EF BB BF`)
2. **UTF-16LE** (`FF FE`)
3. **UTF-16BE** (`FE FF`)
4. **Strict UTF-8** (Windows `MultiByteToWideChar` with `MB_ERR_INVALID_CHARS`)
5. **GBK / GB18030** (Code Page `54936` fallback for legacy Chinese Windows files)

Format-specific modes:
- **`.md` / `.markdown`**: MD4C parsing + HTML `<table>` (`colspan`/`rowspan`), preserves YAML Frontmatter, CRLF line endings, physical line numbers, and inline styles (bold, links) during edits.
- **`.txt`**: Raw plain text without Markdown symbol interpretation (`**`, `#`, etc. stay literal), continuous line numbers.
- **`.yaml` / `.yml`**: Monospace view with distinct coloring for keys, comments, and values.

## Screenshots

| Paper Theme · Adaptive Outline | Pure Black OLED · Tables & Code Gutter |
| :---: | :---: |
| ![Paper theme](docs/blood-reading-paper.png) | ![Pure Black OLED](docs/blood-pureblack-linenum.png) |

| English UI · Settings Popover | TXT Plain-Text Preservation |
| :---: | :---: |
| ![English settings](docs/blood-settings-en.png) | ![TXT mode](docs/blood-txt.png) |

| YAML Syntax Highlighting |
| :---: |
| ![YAML highlighting](docs/blood-yaml.png) |

## Shortcuts

| Action | Shortcut |
| :--- | :--- |
| Open file / folder / Quick Open | `Ctrl+O` / `Ctrl+Shift+O` / `Ctrl+P` |
| Toggle in-place editing | `Ctrl+E` or top-bar Read/Edit pill |
| Save | `Ctrl+S` |
| Outline sidebar / Line numbers | `Ctrl+B` / `Ctrl+Shift+L` |
| Find / Replace | `Ctrl+F` / `Ctrl+H` (`Enter` / `F3` to step) |
| Undo / Redo | `Ctrl+Z` / `Ctrl+Y` (or `Ctrl+Shift+Z`) |
| Bold / Italic / Inline code / Strikethrough | `Ctrl+Shift+B` / `I` / `K` / `X` |
| Cycle theme / Zoom / Reload | `Ctrl+T` / `Ctrl+=`·`Ctrl+-` / `Ctrl+R` |
| Switch UI language (ZH / EN) | `Alt+Shift+L` or Settings popover |
| Horizontal scroll on wide tables | `Shift` + Mouse Wheel |
| Dismiss overlay / Exit edit | `Esc` |

## Download

Grab `v1.2.0` from [GitHub Releases](https://github.com/Bernardxu123/sudu/releases/latest):
- `sudu.exe` (1.52 MB): standalone portable executable with zero external DLL dependencies.
- `sudu-blood-1.2.0-windows-x64.zip`: full portable archive (`sudu.exe`, bilingual READMEs, clean sample docs, third-party notices).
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
python .\tools\e2e_acceptance.py
```

## Known Limits

- Focused on lightweight local reading and in-place editing; math formulas, Mermaid, and footnotes are not rendered.
- Tested on Windows x64 only; macOS and Linux are not targeted.
- After splitting an empty file with Enter, the status bar's line count lags until reload (file contents and block count save correctly).

## Third-Party Notices

See [THIRD_PARTY_NOTICES.md](./THIRD_PARTY_NOTICES.md): [MD4C](https://github.com/mity/md4c) (MIT), [libwebp](https://github.com/webmproject/libwebp) (BSD-3-Clause), [NanoSVG](https://github.com/memononen/nanosvg) (zlib), [Solar Icons](https://solar-icons.dev/) (CC BY 4.0).

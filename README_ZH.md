<div align="center">

<img src="assets/icon-256.png" width="96" alt="素读图标">

# 素读 Sudu · Blood Edition (v1.3.0)

**让打开 Markdown、TXT 与 YAML，像翻开一页安静的纸。**

纯 **Blood** 主程序 + 极薄 C++ 原生层（Win32 / D3D11 / Direct2D / DirectWrite）· 无 Electron · 无 WebView · **单文件 1.55 MB**

[English](./README.md) · **中文** · [v1.3.0 更新](#v130-更新) · [版本对比](#blood-vs-rust-实测对比) · [界面展示](#界面展示) · [快捷键](#快捷键) · [构建与验证](#构建与验证)

</div>

---

## 为什么升级到 Blood 版

原版 Rust + iced (`v0.3.4`) 已经把阅读体验打磨得很克制，但在安装包体积、GPU 内存占用、多编码兼容和超大复杂文档解析上仍有明显包袱。**素读 v1.3.0** 使用 **Blood 0.0.22** 重写全部业务与界面逻辑，底层直连 Windows 原生 **D3D11 / Direct2D / DirectWrite** 与 **MD4C**，把体积压到 **1.55 MB**，同时补齐 TXT/YAML 兼容、多编码自动识别、连续内容行号、行内代码胶囊底色、可拖动宽表滚动、中英双语和连续磁吸页面宽度控制。

> Blood 重写版现已作为 **`main`** 主线分支。原版 Rust（`v0.3.4`）源码与发布包完整保留在 [`v0.3.4` 标签与发布页](https://github.com/Bernardxu123/sudu/releases/tag/v0.3.4)（以及历史 `v0.1.0`–`v0.3.4` 标签）。

## v1.3.0 更新

- **页面宽度：连体分段槽 + 无级磁吸滑块 + 自动档**：把旧三档开关升级为 **连体分段轨道（`窄 640 / 标准 760 / 较宽 920 / 全宽 1120 / 自动`）搭配连续 520–1120 px 磁吸滑块**。靠近档位 ±24 px 自动吸附，**拖动期间正文实时重排**，松手写入会话；旧会话 `width_mode` 自动迁移。
- **设置下拉面板重构（`340×516`）**：
  - 顶部新增 **3 格快捷视图栏**（`大纲` / `行号` / `编辑`），激活态带强调色描边与右上角圆点指示。
  - **字号合体步进胶囊**（`− | 100% | +`）。
  - 分组细线与右对齐快捷键提示（`Alt+Shift+L`）。
  - 标题右侧新增可点击 **`v1.3.0` 版本胶囊** 直达「关于」，关于对话框标题旁同步显示 `v1.3.0`。
- **行内代码圆角底色胶囊**：正文、引用、列表、任务项与表格单元格内的行内代码现带主题适配的柔和圆角底色（深色系使用不透明混色，纯黑主题同样清晰），不改变任何光标/选区字节偏移；围栏代码块保持清爽无胶囊。
- **连续内容行号与精确基线对齐**：纸面轻量行号从 1 连续编号（标题/段落/列表各占一行号，代码逐逻辑行，表格逐行），编辑态当前目标高亮。无序圆点、有序序号（`1.`–`9.` 与 `10.` 右缘垂直对齐）、任务复选框、编辑 `#` 提示和左侧行号全部严格对齐 DirectWrite 首行基线（`rich_first_baseline` / `draw_text_baseline`）。
- **宽表横向拖动与合并单元格修正**：
  - 横向滚动条支持**点击轨道跳转与拖动滑块**（常态 6 px / 悬停拖动 8 px，五套主题含纯黑 OLED 均清晰可见），搭配左右溢出渐隐提示、**中键拖移**、原生 **`WM_MOUSEHWHEEL`**（触控板双指横滑 / 倾斜滚轮）与 `Shift + 滚轮`。
  - 表格点击、选区和编辑光标全部接入真实 `scroll_x`，恢复数据行悬停高亮。
  - HTML `<table>` 改按单元格绘制底边，彻底消除 `rowspan` 横线穿字与 `colspan` 竖线穿字。
  - 表格与正文同字号、紧凑留白、完整细网格 + 6 px 圆角外框，并放宽长表头为 2 行折行以尽量单屏完整呈现。
- **排版与编辑稳定性修复**：
  - 修复主题行高倍数未生效问题（阅读 1.80–1.88，富文本编辑 ≤1.55，标题阶梯 `1.56/1.38/1.25/1.15/1.08/1.03`、`1.32×` 行高，代码 `1.35×`）。
  - 修复 `src/doc.blood` 裁剪 `raw_start` 导致编辑保存标题/引用/列表/任务项时前缀翻倍（`# #`、`> >`、`  -   -`、`1. 1.`、`[x] [x]`）的缺陷。
  - 修复列表内链接/选区命中的双重 `list_marker_offset` 及漏减 `block_y` 问题。
  - 结构编辑保留未改动块的唯一 ID，并移除滑块静止按住时的 8 ms 空转重绘。

## Blood vs Rust 实测对比

以下性能与内存数据均为**同一台 Windows x64 机器**实测（`SUDU_NO_SESSION=1`；Blood 使用 `SUDU_BENCH=1` 三次取中位数，Rust 使用 `SUDU_PROFILE=1` 文件重定向输出避免管道阻塞；内存为启动加载完成稳定后的 `WorkingSet` / `PrivateMemory`）。

> **基准口径说明**：性能耗时与内存数据采集自 `v1.2.0` 构建，尚未在 `v1.3.0` 上重新跑分；可执行文件体积与源码行数已按 `v1.3.0` 实测更新。

### 1. 基础指标与常规文档（`sample.md`，4,201 字节 / 47 块 / 11 标题 / 1 表格）

| 指标 | Rust wgpu (`v0.3.4`) | Rust tiny-skia (`v0.3.4`) | **Blood Edition** | Blood vs Rust wgpu |
| :--- | ---: | ---: | ---: | :--- |
| 可执行文件体积（`v1.3.0`） | 12.13 MB (`12,717,056 B`) | 7.51 MB (`7,869,952 B`) | **1.55 MB (`1,629,696 B`)** | **小 87.2%** |
| 源码规模（`v1.3.0`，含空行，不含 `vendor/` 与图标数组） | 17,549 行 `.rs`（18 文件） | 同左 | **9,069 行 `.blood` + 4,521 行 C/C++**（共 13,590 行） | **少 22.6%** |
| 冷启动首帧 TTFF（`v1.2.0`） | 339.4 ms | 124.1 ms（纯软渲） | **237.4 ms**（233.6–245.4 ms） | **快 30.1%** |
| 文档解析 `doc.parse`（`v1.2.0`） | 0.26 ms | 0.80 ms | **0.38 ms**（0.28–0.78 ms） | 同量级（<1 ms） |
| 内存 WS / Private（`v1.2.0`） | 163.9 / 195.2 MB | 29.3 / 28.3 MB | **57.5 / 61.1 MB** | **WS 省 64.9% / Priv 省 68.7%** |
| 单次敲字模型开销（`v1.2.0`） | — | — | **0.005 ms**（5 µs，0.003–0.008 ms） | 原地零拷贝编辑 |

### 2. 重压文档实测（`bench_1mb.md`，1,048,786 字节 / 12,624 块 / 4,208 标题 / 2,104 GFM 表格）

| 指标 | Rust wgpu (`v0.3.4`) | Rust tiny-skia (`v0.3.4`) | **Blood Edition (`v1.2.0`)** | Blood vs Rust wgpu |
| :--- | ---: | ---: | ---: | :--- |
| 文档解析 `doc.parse` | 6,483.1 ms | 6,634.0 ms | **40.2 ms**（39.5–55.7 ms） | **快 161×** |
| 冷启动首帧 TTFF | 6,816.4 ms（无 profile 6,744.0 ms） | 6,756.5 ms | **263.8 ms**（256.5–298.3 ms） | **快 25.8×** |
| 内存 WS / Private | 201.2 / 241.1 MB | 57.8 / 64.9 MB | **75.4 / 79.8 MB** | **WS 省 62.5% / Priv 省 66.9%** |
| 单次敲字模型开销 | — | — | **0.010 ms**（10 µs，0.007–0.030 ms） | 零整文档深拷贝 |
| 滚动循环每帧均值（含 60Hz `Present(1)` 垂直同步） | — | — | **15.6 ms**（15.5–18.3 ms） | 满帧 60Hz |

### 3. 功能与工程维度对比

| 能力维度 | Rust 版 (`v0.3.4`) | **Blood Edition (`v1.3.0`)** |
| :--- | :--- | :--- |
| 渲染管线 | iced + wgpu (Vulkan) / tiny-skia | **原生 D3D11 + Direct2D + DirectWrite**（MiSans / Segoe UI） |
| 文本编码 | UTF-8 | **UTF-8 / UTF-8 BOM / UTF-16LE / UTF-16BE / GBK & GB18030 自动识别** |
| 支持格式 | Markdown | **Markdown / TXT（纯文本原样保留）/ YAML（语法配色）** |
| 行内代码与对齐 | 仅文字变色 | **主题适配圆角胶囊底色 + DirectWrite 基线对齐列表符号、复选框与行号** |
| 连续内容行号 | 无 | **可开关**（设置磁贴 / `Ctrl+Shift+L`），宽度自适应、编辑当前行高亮 |
| 界面语言 | 仅中文 | **中英双语一键切换**（设置面板 / `Alt+Shift+L`），默认跟随系统语言 |
| 页面宽度 | 固定三档 | **连体槽（`640/760/920/1120/自动`）+ 520–1120 px 磁吸滑块（拖动实时重排）** |
| 表格体验 | 基础 GFM + HTML | **同正文字号细网格、无 `rowspan`/`colspan` 穿线、悬停行高亮、可拖滚动条 + 横向滚轮 + 中键拖移 + `scroll_x` 命中** |
| 窗口缩放 | 重绘依赖 winit/wgpu | **`DXGI_SCALING_NONE` + 非阻塞边框拖拽缩放**，实时重排无拉伸形变 |
| 大纲侧边栏 | 单行裁切 | **多行自动换行、动态行高、独立滚轮滚动与滚动条** |
| 主题与动效 | 5 套主题 | **5 套主题（白/纸/夜/米黄/纯黑 OLED）+ 180ms sRGB 过渡 + 弹簧滚动**；`340×516` 弹层 |
| 图片支持 | 占位卡（不联网） | **本地 WIC/WebP/SVG + HTTPS WinHTTP 异步下载与磁盘缓存（支持离线模式）** |
| 数据安全 | 原子保存 | **1.5s 空闲自动保存、失焦保存、外部变更冲突框、未保存离开确认、原子写盘** |

## 新编码与多格式兼容

`native/text_decode.cpp` 中的 `sudu_decode_file_utf8` 按以下顺序自动检测并无损转换为 UTF-8：
1. **UTF-8 with BOM**（`EF BB BF`）
2. **UTF-16LE**（`FF FE`）
3. **UTF-16BE**（`FE FF`）
4. **严格 UTF-8**（`MultiByteToWideChar` + `MB_ERR_INVALID_CHARS` 校验）
5. **GBK / GB18030**（Code Page `54936` 自动回退，兼容历史中文 Windows 文本）

格式模式：
- **`.md` / `.markdown`**：MD4C 解析 + HTML `<table>`（含 `colspan` / `rowspan`），保留 Frontmatter、CRLF 换行及编辑时的原始前缀。
- **`.txt`**：纯文本模式，不解析 `**`、`#` 等 Markdown 标记。
- **`.yaml` / `.yml`**：等宽字体显示，键名、注释与值分色高亮。

## 界面展示

| 纸感主题 · 行内代码胶囊与基线对齐 | 纯黑 OLED · 阅读与行号 |
| :---: | :---: |
| ![纸感主题](docs/blood-reading-paper.png) | ![纯黑 OLED](docs/blood-pureblack-linenum.png) |

| 夜间主题 · 新版设置弹层 | 英文界面 · 激活态磁贴与连体宽度槽 |
| :---: | :---: |
| ![夜间设置面板](docs/blood-night-settings.png) | ![英文设置面板](docs/blood-settings-en.png) |

| TXT 纯文本原样保留 | YAML 语法结构高亮 |
| :---: | :---: |
| ![TXT 纯文本](docs/blood-txt.png) | ![YAML 高亮](docs/blood-yaml.png) |

## 快捷键

| 操作 | 快捷键 / 手势 |
| :--- | :--- |
| 打开文件 / 打开文件夹 / 快速打开 | `Ctrl+O` / `Ctrl+Shift+O` / `Ctrl+P` |
| 进入或退出原位编辑 | `Ctrl+E` 或顶栏胶囊 / 设置磁贴 |
| 保存修改 | `Ctrl+S` |
| 侧边大纲 / 左侧行号 | `Ctrl+B` / `Ctrl+Shift+L` / 设置磁贴 |
| 查找 / 替换 | `Ctrl+F` / `Ctrl+H`（`Enter` / `F3` 跳转） |
| 撤销 / 重做 | `Ctrl+Z` / `Ctrl+Y`（或 `Ctrl+Shift+Z`） |
| 粗体 / 斜体 / 行内代码 / 删除线 | `Ctrl+Shift+B` / `I` / `K` / `X` |
| 切换主题 / 缩放字体 / 重读文件 | `Ctrl+T` / `Ctrl+=`·`Ctrl+-` / `Ctrl+R` |
| 中英文界面切换 | `Alt+Shift+L` 或设置面板 |
| 宽表格横向滚动 | 拖动滚动条 / 中键拖移 / 触控板双指横滑 / `Shift` + 滚轮 |
| 关闭弹层 / 退出编辑 | `Esc` |

## 下载与使用

前往 [GitHub Releases](https://github.com/Bernardxu123/sudu/releases/latest) 下载 `v1.3.0`：
- `sudu.exe`（1.55 MB / `1,629,696` 字节）：单文件绿色便携版，无外部 DLL 依赖。
- `sudu-blood-1.3.0-windows-x64.zip`：完整便携包（含 `sudu.exe`、中英文说明、干净样例文档与第三方许可）。
- `SHA256SUMS.txt`：SHA-256 校验文件。

支持 Windows 10/11 x64。未做商业代码签名，首次运行如遇 SmartScreen 提示，点「更多信息」→「仍要运行」。

## 构建与验证

依赖：Windows 10/11、PowerShell 7、LLVM Clang 16+、MSVC C++ Build Tools、Windows SDK、Blood 0.0.22。

```powershell
$env:BLOOD_CC = "C:\Program Files\LLVM\bin\clang.exe"
blood check
blood lint
blood test --all-reaching

pwsh -NoProfile -File .\build.ps1
uv run --with pillow python .\tools\e2e_acceptance.py
```

## 已知边界

- 专注于轻量本地读写与所见即所得编辑，数学公式、Mermaid、导图与脚注暂未支持。
- 仅在 Windows x64 实测；macOS / Linux 未适配。
- 按 CommonMark 规范，手写不连续有序列表序号（如 `1.`、`2.`、`10.`）在渲染时会按序重排为 `1.`、`2.`、`3.`。

## 许可与致谢

第三方开源组件见 [THIRD_PARTY_NOTICES.md](./THIRD_PARTY_NOTICES.md)：[MD4C](https://github.com/mity/md4c) (MIT)、[libwebp](https://github.com/webmproject/libwebp) (BSD-3-Clause)、[NanoSVG](https://github.com/memononen/nanosvg) (zlib)、[Solar Icons](https://solar-icons.dev/) (CC BY 4.0)。

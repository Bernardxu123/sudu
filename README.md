<div align="center">

<img src="assets/icon-256.png" width="96" alt="素读图标">

# 素读 Sudu · Blood Edition (v1.2.0)

**让打开 Markdown、TXT 与 YAML，像翻开一页安静的纸。**

纯 **Blood** 主程序 + 极薄 C++ 原生层（Win32 / D3D11 / Direct2D / DirectWrite）· 无 Electron · 无 WebView · **单文件 1.52 MB**

[English README](./README_EN.md) · [版本对比](#blood-vs-rust-实测对比) · [编码与格式](#新编码与多格式兼容) · [界面展示](#界面展示) · [快捷键](#快捷键) · [构建与验证](#构建与验证)

</div>

---

## 为什么升级到 Blood 版

原版 Rust + iced (`v0.3.4`) 已经把阅读体验打磨得很克制，但在安装包体积、GPU 内存占用、多编码兼容和超大复杂文档解析上仍有明显包袱。**素读 v1.2.0** 使用 **Blood 0.0.22** 重写全部业务与界面逻辑，底层直连 Windows 原生 **D3D11 / Direct2D / DirectWrite** 与 **MD4C**，把体积压到 **1.52 MB**，同时补齐 TXT/YAML 兼容、多编码自动识别、可选行号、中英双语、自适应流式版心与大纲多行自适应。

> 原版 Rust (`v0.3.4`) 源码完整保留在仓库 `main` 分支（及历史 Release），Blood 重写版源码位于 `blood` 分支。

## Blood vs Rust 实测对比

以下数据均为**同一台 Windows x64 机器**实测（`SUDU_NO_SESSION=1`；Blood 使用 `SUDU_BENCH=1` 三次取中位数，Rust 使用 `SUDU_PROFILE=1` 文件重定向输出避免管道阻塞；内存为启动加载完成稳定后的 `WorkingSet` / `PrivateMemory`）。

### 1. 基础指标与常规文档（`sample.md`，4,201 字节 / 47 块 / 11 标题 / 1 表格）

| 指标 | Rust wgpu (`v0.3.4`) | Rust tiny-skia (`v0.3.4`) | **Blood Edition (`v1.2.0`)** | Blood vs Rust wgpu |
| :--- | ---: | ---: | ---: | :--- |
| 可执行文件体积 | 12.13 MB (`12,717,056 B`) | 7.51 MB (`7,869,952 B`) | **1.52 MB (`1,589,248 B`)** | **小 87.5%** |
| 源码规模（含空行，不含 `vendor/` 与图标数组） | 17,549 行 `.rs`（18 文件） | 同左 | **8,350 行 `.blood` + 4,447 行 C/C++**（共 12,797 行） | **少 27.1%** |
| 冷启动首帧 TTFF | 339.4 ms | 124.1 ms（纯软渲） | **237.4 ms**（233.6–245.4 ms） | **快 30.1%** |
| 文档解析 `doc.parse` | 0.26 ms | 0.80 ms | **0.38 ms**（0.28–0.78 ms） | 同量级（<1 ms） |
| 内存 WorkingSet / Private | 163.9 / 195.2 MB | 29.3 / 28.3 MB | **57.5 / 61.1 MB** | **WS 省 64.9% / Priv 省 68.7%** |
| 单次敲字模型开销 | — | — | **0.005 ms**（5 µs，0.003–0.008 ms） | 原地零拷贝编辑 |

### 2. 重压文档实测（`bench_1mb.md`，1,048,786 字节 / 12,624 块 / 4,208 标题 / 2,104 GFM 表格）

| 指标 | Rust wgpu (`v0.3.4`) | Rust tiny-skia (`v0.3.4`) | **Blood Edition (`v1.2.0`)** | Blood vs Rust wgpu |
| :--- | ---: | ---: | ---: | :--- |
| 文档解析 `doc.parse` | 6,483.1 ms | 6,634.0 ms | **40.2 ms**（39.5–55.7 ms） | **快 161×** |
| 冷启动首帧 TTFF | 6,816.4 ms（无 profile 实测窗口就绪 6,744.0 ms） | 6,756.5 ms | **263.8 ms**（256.5–298.3 ms） | **快 25.8×** |
| 内存 WorkingSet / Private | 201.2 / 241.1 MB | 57.8 / 64.9 MB | **75.4 / 79.8 MB** | **WS 省 62.5% / Priv 省 66.9%** |
| 单次敲字模型开销 | — | — | **0.010 ms**（10 µs，0.007–0.030 ms） | 零整文档深拷贝 |
| 滚动循环每帧均值（含 60Hz `Present(1)` 垂直同步） | — | — | **15.6 ms**（15.5–18.3 ms） | 满帧 60Hz |

> **说明**：
> - `bench_1mb.md` 含 2,104 张表格与 4,208 个标题，Rust `v0.3.4` 在此结构上解析耗时 ~6.5 秒（即使关闭 `SUDU_PROFILE` 窗口就绪也需 6,744 ms）；而原版 README 记录的历史 `v0.3.0` 基准（1 MB / 5,285 块 / **20 张表格**）中，Rust 数据为：TTFF `364 ms`、首屏排版 `5.2 ms`、滚动帧 CPU p50/p99 `0.07 / 0.70 ms`、编辑帧 `0.49 ms`、编辑动作 `0.12 ms`、1 MB `Ctrl+F` 搜索 `0.64 ms`。
> - Blood 的 `scroll_frame_avg_ms` 包含 DXGI 垂直同步等待（60Hz ≈ 16.7 ms），并非纯 CPU 耗时。
> - `Rust tiny-skia` 是纯 CPU 软件渲染器（不初始化 D3D11/Vulkan 显存管线），因此在小文档上常驻内存更低，但重压文档解析耗时同样高达 6.6 秒。

### 3. 功能与工程维度对比

| 能力维度 | Rust 版 (`v0.3.4`) | **Blood Edition (`v1.2.0`)** |
| :--- | :--- | :--- |
| 渲染管线 | iced + wgpu (Vulkan) / tiny-skia | **原生 D3D11 + Direct2D + DirectWrite**（MiSans / Segoe UI） |
| 文本编码 | UTF-8 | **UTF-8 / UTF-8 BOM / UTF-16LE / UTF-16BE / GBK & GB18030 自动识别** |
| 支持格式 | Markdown | **Markdown / TXT（纯文本原样保留）/ YAML（语法配色）** |
| 左侧物理行号 | 无 | **可开关**（设置面板 / `Ctrl+Shift+L`），含 CRLF/Frontmatter 偏移与代码块逐行对齐 |
| 界面语言 | 仅中文 | **中英双语一键切换**（设置面板 / `Alt+Shift+L`），默认跟随系统语言 |
| 版心宽度 | 固定三档窄/适中/宽 | **窄 (720px) / 自适应（默认，贴合窗口留白）/ 铺满** |
| 窗口缩放 | 重绘依赖 winit/wgpu | **`DXGI_SCALING_NONE` + 非阻塞边框拖拽缩放**，实时重排无拉伸形变 |
| 大纲侧边栏 | 单行裁切 | **多行自动换行、动态行高、独立滚轮滚动与滚动条** |
| 空文件编辑 | — | **支持 0 字节 `.md` 直接进入编辑、输入、标题回车自动转正文、自动保存与撤销** |
| 主题与动效 | 5 套主题 | **5 套主题（白/纸/夜/米黄/纯黑 OLED）+ 180ms sRGB 平滑过渡 + 弹簧滚动** |
| 图片支持 | 占位卡（不联网） | **本地 WIC/WebP/SVG + HTTPS WinHTTP 异步下载与磁盘缓存（支持离线模式）** |
| 数据安全 | 原子保存 | **1.5s 空闲自动保存、失焦自动保存、外部变更检测冲突框、未保存离开确认、原子写盘** |

## 新编码与多格式兼容

`native/text_decode.cpp` 中的 `sudu_decode_file_utf8` 按以下顺序自动检测并无损转换为 UTF-8（均已通过 C++ 测试桩验证）：
1. **UTF-8 with BOM**（`EF BB BF`）
2. **UTF-16LE**（`FF FE`）
3. **UTF-16BE**（`FE FF`）
4. **严格 UTF-8**（Windows `MultiByteToWideChar` + `MB_ERR_INVALID_CHARS` 校验）
5. **GBK / GB18030**（Code Page `54936` 自动回退，兼容历史中文 Windows 文本）

同时针对不同扩展名启用独立模式：
- **`.md` / `.markdown`**：MD4C 解析 + HTML `<table>`（含 `colspan` / `rowspan`），保留 Frontmatter 与原文件物理行号，编辑时仅替换改动块，保留粗体/链接等行内样式及 CRLF 换行。
- **`.txt`**：纯文本模式，不解析 `**`、`#` 等 Markdown 标记，逐行对应物理行号。
- **`.yaml` / `.yml`**：等宽字体显示，键名、注释与值分色高亮，无损编辑保存。

## 界面展示

| 纸感主题 · 大纲自适应换行 | 纯黑 OLED · 表格去竖线与行号对齐 |
| :---: | :---: |
| ![纸感主题](docs/blood-reading-paper.png) | ![纯黑 OLED](docs/blood-pureblack-linenum.png) |

| 英文界面 · 设置面板（五主题 / 版心 / 行号 / 双语） | TXT 纯文本原样保留 |
| :---: | :---: |
| ![英文设置面板](docs/blood-settings-en.png) | ![TXT 纯文本](docs/blood-txt.png) |

| YAML 语法结构高亮 |
| :---: |
| ![YAML 高亮](docs/blood-yaml.png) |

## 快捷键

| 操作 | 快捷键 |
| :--- | :--- |
| 打开文件 / 打开文件夹 / 快速打开 | `Ctrl+O` / `Ctrl+Shift+O` / `Ctrl+P` |
| 进入或退出原位编辑 | `Ctrl+E` 或顶栏「阅读 / 编辑」胶囊 |
| 保存修改 | `Ctrl+S` |
| 侧边大纲 / 左侧行号 | `Ctrl+B` / `Ctrl+Shift+L` |
| 查找 / 替换 | `Ctrl+F` / `Ctrl+H`（`Enter` / `F3` 跳转） |
| 撤销 / 重做 | `Ctrl+Z` / `Ctrl+Y`（或 `Ctrl+Shift+Z`） |
| 粗体 / 斜体 / 行内代码 / 删除线 | `Ctrl+Shift+B` / `I` / `K` / `X` |
| 切换主题 / 缩放字体 / 重读文件 | `Ctrl+T` / `Ctrl+=`·`Ctrl+-` / `Ctrl+R` |
| 中英文界面切换 | `Alt+Shift+L` 或设置面板 |
| 宽表格横向滚动 | `Shift` + 滚轮 |
| 关闭弹层 / 退出编辑 | `Esc` |

## 下载与使用

前往 [GitHub Releases](https://github.com/Bernardxu123/sudu/releases/latest) 下载 `v1.2.0`：
- `sudu.exe`（1.52 MB）：单文件绿色便携版，无外部 DLL 依赖，直接运行即可。
- `sudu-blood-1.2.0-windows-x64.zip`：完整便携包（含 `sudu.exe`、中英文说明、样例文档与第三方许可）。
- `SHA256SUMS.txt`：SHA-256 校验文件。

支持 Windows 10/11 x64。未做商业代码签名，首次运行如遇 SmartScreen 提示，点「更多信息」→「仍要运行」。

## 构建与验证

依赖：Windows 10/11、PowerShell 7、LLVM Clang 16+、MSVC C++ Build Tools、Windows SDK、Blood 0.0.22。

```powershell
# 静态检查、Lint 与单元测试（24/24 通过）
$env:BLOOD_CC = "C:\Program Files\LLVM\bin\clang.exe"
blood check
blood lint
blood test --all-reaching

# 一键编译并嵌入应用图标（7 尺寸 PNG ICO）与 PerMonitorV2 manifest
pwsh -NoProfile -File .\build.ps1

# 真实交互 E2E 验收
python .\tools\e2e_acceptance.py
```

## 已知边界

- 专注于轻量本地读写与所见即所得编辑，数学公式、Mermaid 与脚注暂未渲染。
- 仅在 Windows x64 实测；macOS / Linux 未适配。
- 编辑空文件回车拆块后，底栏行计数暂未同步刷新（文件内容与块数均正常保存）。

## 许可与致谢

第三方开源组件见 [THIRD_PARTY_NOTICES.md](./THIRD_PARTY_NOTICES.md)：[MD4C](https://github.com/mity/md4c) (MIT)、[libwebp](https://github.com/webmproject/libwebp) (BSD-3-Clause)、[NanoSVG](https://github.com/memononen/nanosvg) (zlib)、[Solar Icons](https://solar-icons.dev/) (CC BY 4.0)。

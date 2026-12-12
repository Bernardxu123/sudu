<div align="center">

<img src="assets/icon-256.png" width="104" alt="素读图标">

# 素读 · sudu

**让打开 Markdown，像翻开一页安静的纸。**

Rust + iced 0.14 100% 原生自绘 · 无 Electron · 无 WebView · 单文件 7.5 MB

![Rust](https://img.shields.io/badge/Rust-2021-orange?logo=rust)
![iced](https://img.shields.io/badge/iced-0.14-blue)
![platform](https://img.shields.io/badge/platform-Windows%2011%20x64-0078D4)
![license](https://img.shields.io/badge/license-MIT-green)

[设计哲学](#设计哲学-philosophy) · [亮点](#核心亮点-highlights) · [性能](#性能对比-performance) · [界面](#界面展示-interface) · [快捷键](#快捷键-shortcuts) · [下载](#下载与使用-download) · [构建](#从源码构建-build)

</div>

---

## 设计哲学 Philosophy

「素读」是一种不带注释、只读正文的读书法。这个项目只做同一件事：**把一页 Markdown 放到屏幕上，然后退到背景里。**

- **不做浏览器壳。** 没有 Electron，没有 WebView2，没有 Qt，没有运行时下载器。Rust + [iced](https://github.com/iced-rs/iced) 0.14 直接开原生窗口，字形、表格、光标、选区全部由我们自己绘制——所以启动在毫秒级，滚动没有合成层等待。
- **安静优先于功能密度。** 没有文件树常驻、没有账号、没有插件市场、没有每日弹窗。侧栏只在需要时出现，浮层只有 1px 描边，**全站零阴影**。
- **排版是主角。** 全站无衬线（Microsoft YaHei UI / Segoe UI），中文标点不落行首、不断词中；表格去掉竖线只留呼吸感；滚动条压到 6px——所有装饰都为阅读让路。
- **性能不是优化出来的，是架构决定的。** 虚拟化文档组件、零重排搜索、写时复制编辑、预算制预排版，都是为「一兆字节的文档也像一页纸一样跟手」而设计的。

## 核心亮点 Highlights

### ⚡ 原生极速，毫秒级响应

- **Vulkan 低功耗集显优选**：启动时自动挑选最合适的 GPU 后端（缺 Vulkan 时安全回退），TTFF 从 899 ms 降到 **364 ms**。
- **`mimalloc` 全局分配器 + 写时复制编辑**：一次敲字只复制被修改的那一块，不再深拷贝整篇文档。
- **异步图片 + 预算制预排版**：图片先按文件头尺寸占位、后台线程解码降采样；滚动前方 2~3 块在每帧 2 ms 预算内提前排版。
- **零重排搜索**：查找高亮从字形排版中彻底剥离，1 MB 文档按一次键 **0 次重排**。

### 🎨 极简苹果风 × 5 套精调护眼主题

- **纯黑 OLED**（新增）：`#000000` 真黑画布 + `#E2E2E7` 防眩柔白字，深色环境下眼睛不刺、屏幕不费电。
- 白、纸、米黄、夜，共 5 套配色，每套都单独调过正文、边框、代码块、引用与表格底色。
- **31 枚 1.5px 极细线性矢量 SVG 图标**，按主题着色，wgpu 与软件渲染画面一致。
- 6px 极细滚动条、零阴影 `1px` 描边浮层、圆形主题色卡、统一 6/10/12px 圆角。

### ✍️ 连续所见即所得 + 全能表格引擎

- 统一 `DocWidget` 连续渲染态原位编辑：标题仍是标题、表格仍是表格，直接点进去改。
- **完整表格引擎**：标准 GFM + 原生 HTML `<table>`（含 `colspan` / `rowspan`）、超宽表独立横向滚动、单元格内查找替换与撤销重做。
- **拖选自动滚屏**：左键拖选到视口上下边缘（甚至拖出窗口），页面按 180 → 3200 px/s 平滑跟进，选区逐行延展；16ms 条件定时器驱动，松手即停。
- **鼠标悬停代码块即出复制按钮**：右上角原位把语言角标换成 24px 小按钮，一点复制纯代码正文（不含围栏与语言行），对勾反馈 1.5s 自动回退；编辑态也不会误落光标。
- 三档版心宽度（窄 / 适中 / 宽）、17px 字号步进、会话记忆（文件、阅读进度、主题、字号、版心、窗口位置）。

### 🪶 单文件绿色便携

- `sudu.exe` **12.1 MB**（wgpu 硬件加速）/ `sudu-tiny.exe` **7.5 MB**（tiny-skia 软件渲染，无 GPU 依赖）。
- 免安装、无注册表写入、无后台进程、无联网请求；会话只写一个本地 JSON。

## 性能对比 Performance

同一台机器、同一份 **1 MB / 5,285 个块 / 20 个复杂表格**的样本，`SUDU_PROFILE` 打点取中位数（Windows 11 x64，核显 Vulkan，vsync 60Hz）：

| 指标 | v0.2.0 | **v0.3.0** | 变化 |
| --- | ---: | ---: | --- |
| 冷启动 TTFF | 899 ms | **364 ms** | **−59.5%**（速度 ×2.47） |
| 首屏排版 | 13.6 ms | **5.2 ms** | **−62%**（提速 2.6×） |
| 滚动帧 CPU p50 / p99 | 0.12 / 6.59 ms | **0.07 / 0.70 ms** | **p99 −89%**（9.4×） |
| 编辑敲字单帧 | 4.62 ms | **0.49 ms** | **−89%**（9.4×） |
| 编辑逻辑动作（按键处理） | 7.00 ms | **0.12 ms** | **58×** |
| 1 MB `Ctrl+F` 搜索 | 10.0 ms | **0.64 ms** | **−94%**（15.6×），触发重排 **378 → 0 次** |

> 滚动帧 p99 从 6.59 ms 降到 0.70 ms 后，CPU 侧已没有一帧逼近 16.7 ms 的帧预算；剩余抖动来自操作系统的呈现调度，而非渲染本身。

## 升级清单 What's New

### v0.3.4 · 拖选滚屏重构（修复「只滚几行就停」）

- **根因**：v0.3.3 用 RedrawRequested 自排程续命，而每次滚动都会触发一次布局重绘；重绘请求（NextFrame）优先级高于定时帧，equest_redraw_at 被反复吞掉，链条几帧后即断——表现为滚几行就停。
- **新架构**：改成 **条件订阅的 16ms 定时器**（Subscription + 	ime 循环，仅在左键框选期间挂载），滚屏节奏不再依赖文档组件的重绘链；松手即摘掉订阅，非拖拽时 0 定时器、0 Win32 调用。
- **光标位置改用 Win32 实时坐标**：GetCursorPos + ScreenToClient 取窗口内逻辑坐标（缩放比由「客户区物理宽 ÷ 逻辑宽」实时得出），鼠标在窗口外、拖出标题栏上方同样精确；GetAsyncKeyState 检测物理左键，**在窗口外松手也能在 16ms 内停止**。
- **速度**：视口上下各 36px 内带 180 → 520 px/s；拖出视口（含拖出窗口）0..160px 二次加速 520 → 2800 px/s，封顶 3200 px/s；按真实 dt 计算，单帧钳制 50ms。
- **选区同步**：每帧用「绝对目标滚动位置 + 钳制到视口内的光标」重新命中，新入屏块按需局部排版；到达文档首尾立即停，不再空转。
### v0.3.3 · 拖选自动滚屏

- **拖到边缘就自己滚**：左键框选时鼠标进入视口上下 32px，页面按速度曲线持续滚动；拖出视口后继续加速（内带 120 → 450 px/s、外带 450 → 2200 px/s，上限 2400），长文档一拖到底。
- **选区实时跟随**：滚动一像素，选区就延展一像素——鼠标停在边缘不动，选区也会逐行顺滑跟进；滚到首尾自动停，不会空转。
- **零空闲开销**：速度按真实帧间隔计算，只有「拖拽 + 处在边缘」时才排下一帧；松手、窗口失焦、按 `Esc` 立即清空状态，静止时 0 定时器。
### v0.3.2 · 代码块悬停复制

- **静止态不变**：右上角仍只显示柔和的语言角标；鼠标进入代码块才原位换成按钮。
- **一次点击拿到干净代码**：复制的是代码正文，` ``` ` 围栏与 `rust` 这类语言行不会混进剪贴板；点击事件被拦截，阅读态不选中、编辑态不跳光标。
- **只在该重绘时重绘**：悬停状态全部下沉到 `DocWidgetState`，同一块内移动鼠标不触发重绘；「已复制」靠排一次定时帧回退，没有轮询。
- 视觉沿用设计 Token：24px 高、6px 圆角、`bg_surface` 不透明底、1px 细描边、零阴影，悬停时切 `bg_hover` / `border_strong`。

### v0.3.1 · 自定义字体（零内置、零首帧）

- **正文与代码可换字体**：设置 Popover 里用 `‹ 名称 ›` 左右循环，切换即时重排并写入 `session.json`；默认仍是微软雅黑 / Consolas。
- **零内置**：不打包任何字体文件，exe 体积一个字节不涨。候选只列**本机真实可用**的字体（查运行中的字体数据库，不是猜文件名），白名单含 MiSans、HarmonyOS Sans SC、Source Han Sans SC、Noto Sans CJK SC、Cascadia Mono/Code、JetBrains Mono、Fira Code、Sarasa Mono SC 等。
- **两种来源**：系统已装字体，以及 exe 同级 `fonts/` 目录下的 `.ttf` / `.otf`（读 OpenType name 表取家族名，等宽字自动进代码候选）。
- **零首帧代价**：没有 `fonts/` 目录时启动只多一次 `Path::exists`（实测 `main.fonts 0.0 ms`，11 轮交错 A/B TTFF 366.6 → 365.3 ms，无退化）；列表在第一次打开设置时才懒扫描（0.3 ms）；`session.json` 选中外挂字体时启动只加载那一个文件。

### v0.3.0 · 底层性能重构

- **启动链路**：默认选择 Vulkan + 低功耗偏好（存在 `vulkan-1.dll` 时生效，外部 `WGPU_*` 环境变量仍可覆盖，`SUDU_GPU=off` 可关闭），TTFF −59.5%。
- **图片管线重写**：`ImageStore` 只读文件头（PNG/GIF/BMP/WEBP/JPEG/SVG，<0.05 ms）拿到尺寸立刻占位，真实解码与降采样交给后台线程与 64 张 LRU 缓存；布局与绘制路径中不再有任何同步解码。
- **搜索与排版解耦**：`SearchIndex` 按块分组命中，高亮改为绘制阶段的矩形填充并按块缓存，查找不再触发文本重排。
- **表格排版单遍化**：左对齐且不折行的单元格复用测宽那一遍的 `Paragraph`，整表按 `(文档版本, 宽度, 字号, 主题)` 缓存，重入 0 次整形。
- **零分配查找**：稀有字母锚点 + `memchr` / `memchr2` 跳扫 + ASCII 快路径，1 MB 文档 0.64 ms 出全部命中。
- **编辑写时复制**：`blocks: Vec<Arc<Block>>`，改一个字只克隆一块；撤销快照共享指针数组；非结构性编辑不再重建全篇元数据（5,285 次 id 重排 + 1 MB 字数重扫被移除）。
- **预算制预排版 + 淘汰滞回**：滚动方向每帧最多 3 块、2 ms 预算向前排版，块离开可见带 ±4,200px 才淘汰。
- **`mimalloc` 全局分配器**，交错 A/B 下布局 −20%、帧 p99 −26%。构建期拒绝了两项无实测收益的改动（fat LTO、复杂脚本降级整形）。
- **顺带修掉的跳转缺陷**：搜索/大纲跳转曾被一帧之前的布局回包消费掉，现已正确落位。

### v0.3.0 · 苹果极简界面与交互升级

- **五主题体系**：`ThemeId` + 静态缓存，新增纯黑 OLED；统一表面 / 文字 / 点缀三阶色板与圆角规范。
- **31 枚 1.5px 线性 SVG 图标**替换全部粗细混杂的图标；双后端渲染一致。
- **悬浮查找/替换卡**：右上角 1px 描边零阴影，`Aa` 大小写、暖琥珀 `n / m` 计数胶囊、正文淡暖黄/暖橙双级高亮。
- **设置 Popover**：5 枚圆形主题色卡预览、`− 17px +` 字号步进、窄/适中/宽三档版心。
- **正文细节**：表格去竖线、单元格呼吸感、标题左侧 `#` 轻标、6px 细滚动条、顶栏面包屑 + 阅读/编辑胶囊。
- **大纲侧栏**：3px 激活指示条、标题层级缩进、当前章节自动跟随。

## 界面展示 Interface

### 纸感主题 · 安静的一页

<img src="docs/reading-paper.png" alt="纸感主题阅读态">

顶栏只留文件名面包屑与「阅读 / 编辑」胶囊，右侧是搜索与设置两枚 1.5px 线性图标。左侧大纲侧栏用 3px 指示条标出当前章节，正文全无衬线、表格去掉竖线只留横向呼吸感，右侧 6px 细滚动条几乎不打扰视线。

### 纯黑 OLED · 深夜不刺眼

<img src="docs/editing-pureblack.png" alt="纯黑 OLED 编辑态">

`#000000` 真黑画布配 `#E2E2E7` 防眩柔白字，OLED 屏下黑色像素直接熄灭。编辑栏是一排 1.5px 线性图标；光标所在标题左侧浮出淡淡的 `#` 轻标，提醒你它仍然是 Markdown——但排版从不退化成源码。

### 悬浮查找 · 双级高亮

<img src="docs/search-floating.png" alt="悬浮查找卡与双级高亮">

查找卡浮在右上角：1px 描边、零阴影、圆角 12px。`Aa` 切换大小写敏感，暖琥珀胶囊显示命中位置，`↑` / `↓` 或 `F3` 逐个跳转。正文里当前命中是暖橙，其余命中是淡暖黄——两级配色让「我在哪」和「还有多少」一眼可辨。

### 设置浮层 · 五个主题，四个旋钮

<img src="docs/settings-popover.png" alt="设置 Popover">

主题是五枚圆形色卡，选中的那枚带一圈发丝描边；字号用 `− 17px +` 步进，版心三档（窄 / 适中 / 宽），正文与代码字体用 `‹ 名称 ›` 左右循环——全部即时生效并记进会话。下面直接列出全部快捷键：好的设置面板不该需要说明书。

想用自带字体？把 `.ttf` / `.otf` 放进 exe 同级的 `fonts/` 目录即可，它会出现在正文（或等宽时出现在代码）候选里，不安装、不写注册表。

## 快捷键 Shortcuts

| 操作 | 快捷键 |
| --- | --- |
| 打开文件 / 打开文件夹 | `Ctrl+O` / `Ctrl+Shift+O`（或 `Ctrl+P`） |
| 大纲侧栏 | `Ctrl+B` |
| 文档内查找 / 替换 | `Ctrl+F` / `Ctrl+H` |
| 下一个 / 上一个命中 | `Enter` / `Shift+Enter`，`F3` / `Shift+F3` |
| 翻页 / 行滚 / 首尾 | `PageUp`·`PageDown` / `↑`·`↓` / `Home`·`End` |
| 进入或退出所见即所得编辑 | `Ctrl+E` |
| 保存修改 | `Ctrl+S` |
| 粗体 / 斜体 / 行内代码 / 删除线 | `Ctrl+Shift+B` / `I` / `K` / `X` |
| 撤销 / 重做 | `Ctrl+Z` / `Ctrl+Y` |
| 表格跳格 / 末格新增行 | `Tab` / `Shift+Tab` |
| 表格增删行列 | `Alt+方向键`（`Alt+Shift+↑/←` 删除行/列） |
| 切换主题 / 放大 / 缩小 / 重读文件 | `Ctrl+T` / `Ctrl+=` / `Ctrl+-` / `Ctrl+R` |
| 关闭浮层 / 退出编辑 | `Esc` |

## 下载与使用 Download

到 [Releases](https://github.com/Bernardxu123/sudu/releases/latest) 取 `v0.3.4`：

| 文件 | 适合 | 体积 | 特点 |
| --- | --- | ---: | --- |
| `sudu.exe` | 日常使用 | 12.1 MB | wgpu 硬件渲染（默认 Vulkan 低功耗），滚动最跟手 |
| `sudu-tiny.exe` | 老机器 / 虚拟机 / 无 GPU 环境 | 7.5 MB | tiny-skia 软件渲染，启动 140 ms 级，内存约 60 MB |
| `sudu-v0.3.4-win64.zip` | 一次拿全 | 9.0 MB | 两个 exe + LICENSE |
| `SHA256SUMS.txt` | 校验 | — | 下载后核对 |

Windows 11 x64，绿色免安装。exe 未做代码签名，首次运行可能被 SmartScreen 拦截：点「更多信息」→「仍要运行」。

**可选：绑定 `.md` 双击打开**（写入当前用户 `HKCU`，不需要管理员；先把 exe 放到一个固定目录）：

```powershell
pwsh -File tools/register.ps1 -Exe "D:\Tools\sudu\sudu.exe" -Backup
```

脚本会写入 `SuDu.Markdown` ProgID、`Applications\sudu.exe` 与 `.md / .markdown / .mdown / .mkd` 的 `OpenWithProgids`，最后调用 `SHChangeNotify` 让资源管理器立即刷新。`-Backup` 会先把 `HKCU\Software\Classes` 与文件关联分支导出到 `%TEMP%\sudu-reg-backup.reg` 再改动。

## 从源码构建 Build

当前只在 **Windows + WinLibs MinGW-w64 (UCRT) + Rust GNU 工具链**下验证（MSVC 未测试）。`build.rs` 用 `windres` 编译 exe 图标与版本资源，需要 MinGW 的 `bin` 在 `PATH`。

```powershell
rustup toolchain install stable-x86_64-pc-windows-gnu

cargo build --release                                             # 硬件加速版
cargo build --release --no-default-features --features backend-tiny  # 轻量版
```

产物在 `target/release/sudu.exe`。`cargo test --release` 覆盖文档解析、查找、编辑与表格 31 项测试。

> 仓库路径含中文时 GNU ld 可能链接失败：设 `CARGO_TARGET_DIR` 到纯 ASCII 路径。
> 构建目录若带 Low 完整性标签，产物会继承它并在写文件时报「拒绝访问」，发布前用 `pwsh -File tools/package.ps1 -Source <exe> -Dest <目标>` 复制并 `icacls /setintegritylevel Medium`。

## 已知边界 Known Limits

- 专注轻量本地读写：数学公式、Mermaid、脚注暂不渲染；网络图片只显示占位卡，不联网拉取。
- 仅在 Windows 11 x64 实测；Windows 10 可运行但未单独验证，Linux / macOS 未适配。
- 大文档（>5 MB）首屏仍会有一次全量解析，属下一阶段目标。

## 设计参考与许可

- [rmdv](https://github.com/minchenlee/rmdv)（MIT）：主题组织、事件→元素、锚点滚动的最初灵感。
- [iced](https://github.com/iced-rs/iced)：跨平台原生 GUI 框架，`wgpu` 与 `cosmic_text` 由它提供。
- 图标为项目内自绘 SVG；应用图标由项目作者提供。字体不捆绑，使用系统字体。

素读以 [MIT License](LICENSE) 发布。历次升级纪要见 [NOTES.md](NOTES.md)。

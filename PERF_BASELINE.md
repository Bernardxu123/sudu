# 素读 性能基线（PERF_BASELINE）

> 采集日期：2026-12-04 · 版本 `sudu 0.2.0`（commit `babe930` + 本次打点改动）· 平台 Windows 11 / rustc 1.100.0 / `x86_64-pc-windows-gnu`
> 本文所有数字都是本机实测，命令与原始日志见 §7 §8。未验证项在 §6 单独标出。

## 0. 结论先行

| 阶段 | 中位数 | 占 TTFF |
| --- | --- | --- |
| `main()` → `iced::application().run()` | **1.2 ms** | 0.1% |
| 1MB 文档读取 + Markdown/表格解析 | **21.0 ms** | 2.3% |
| iced/winit/wgpu 初始化 → 首帧 `view()` | **736 ms** | 82% |
| 首屏 layout + shaping（含图片解码） | **13.6 ms** | 1.5% |
| 首帧提交 → TTFF | **899 ms** | 100% |

三个结论：

1. **启动由 wgpu 后端支配，不是文档大小**：同一份代码换 `tiny-skia` 后端，TTFF 从 899ms 降到 167ms，常驻内存从 235MB 降到 59MB（§4.7）。1MB 文档与 4KB 文档的 TTFF 都是 ~875ms。
2. **滚动本身很便宜，抖动来自"重排/解码"**：`view+layout+draw` 的 p50 只有 0.12ms，但 p99 达 6.6ms——尖峰恰好是表格重排（单表 1.8–2.4ms，双 pass shaping）、图片同步解码（5–9ms/张）、以及 Ctrl+F 触发的全可见块重新 shaping。
3. **Ctrl+F 的代价分两半**：全文扫描 9–11ms/次（每次按键），加上"高亮烘焙进 shaped span"导致可见块全部重新 shaping（`search_rev` 失效）。

## 1. 测试环境

| 项 | 值 |
| --- | --- |
| CPU | Intel Core i7-10870H（8C/16T, 2.2GHz） |
| 内存 | 32 GB |
| GPU | Intel UHD Graphics（30.0.101.1340）+ NVIDIA RTX 3060 Laptop（32.0.16.2147）+ GameViewer 虚拟显示适配器 |
| OS | Windows 11 专业版 |
| 工具链 | `stable-x86_64-pc-windows-gnu`（rust-toolchain.toml），rustc 1.100.0，链接器 = WinGet mingw64 gcc |
| 构建 | `cargo build --release`，`opt-level=3` / `lto=thin` / `codegen-units=1` |
| 产物 | `D:/AI/sudu-target/release/sudu.exe`（12,308,480 B）；tiny-skia 变体 `D:/AI/sudu-target-tiny/release/sudu.exe` |
| 窗口 | 1120×820 逻辑像素，`decorations:false`（自定义顶栏） |

双显卡笔记本：wgpu 使用 `PowerPreference::HighPerformance`（iced_wgpu 默认），初始化可能包含独显唤醒，绝对值会因机器而异；但"后端支配启动"的结论由同机 tiny-skia 对照证明，不依赖具体显卡。

## 2. 打点机制（`SUDU_PROFILE`）

新增 `src/prof.rs`（395 行），默认关闭。

| 环境变量 | 作用 |
| --- | --- |
| `SUDU_PROFILE=1` | 启用打点，输出到 stdout（GUI 子系统下建议配合下面的 LOG） |
| `SUDU_PROFILE_LOG=<path>` | 输出重定向到文件（截断写、逐行 flush） |
| `SUDU_PROFILE_AUTO=1` | 自动压测脚本：滚动 180 帧 → 5 次 Ctrl+F → 打印统计并关窗退出 |
| `SUDU_PROFILE_BENCH=1` | 无 GUI 基准模式：dev 模式下重复 `doc::load` ×7 与 `doc::find_matches` ×7，打印 min/p50/max 后退出 |

**默认零开销的边界**：关闭时每个入口只是一次 `Relaxed` 原子读（`src/prof.rs:on()`），不读时钟、不格式化、不分配；事件订阅在 `App::subscription` 里按 `prof::on()` 三选一（`src/app.rs:281`），关闭时不会在热路径上多走任何分支。开启时 `view`/`draw` 各多一次 `Instant::now()`。

开启后 `iced::window::frames()` 会让窗口保持逐帧重绘（否则 iced 是渲染按需，空闲时不产生帧、也就测不到）。因此 `SUDU_PROFILE=1` 的空闲 CPU 占用高于正常使用，属于测量模式预期行为；测出的单帧成本是上限（含打点本身的 ~2 次 `Instant::now()`）。

采集的指标与落点：

| 指标 | 落点 | 说明 |
| --- | --- | --- |
| `main.setup` | `src/main.rs:78-108` | `main()` 进入到构造完 `iced::application(..)`、调用 `.run()` 之前 |
| `run.enter` | `src/main.rs:107` | 交出控制权给 iced |
| `doc.io.read` / `doc.parse` | `src/doc.rs:102`、`116` | 文件读取；解析（含表格解析，另计 `table.parse`） |
| `theme.fonts.locate` | `src/theme.rs:72` | 字体族探测（仅文件存在性） |
| `app.view#1` | `src/app.rs:1147` | 首次 `view()`：此时渲染器与字体系统已就绪 |
| `doc.layout#1` / `.shape` | `src/doc_widget.rs:579` | 首屏 layout 总耗时 / 从 layout 入口到首次 `materialize_range` 结束（含 `sync` + shaping + 表格 + 图片解码） |
| `window.first_redraw` | `src/prof.rs:present_at` | TTFF：取自 `iced::window::frames()` 事件的 `Instant` 时间戳 |
| `frames.view+layout+draw` | `src/app.rs:1147` → `src/doc_widget.rs:844` | 单帧 CPU 成本；与滚动输入 200ms 内的帧单独统计为 `frames.scroll` |
| `frame_interval` | `src/prof.rs:present_at` | 相邻两次重绘事件的间隔（含 vsync 等待），滚动期间统计；wgpu 与 tiny 都会输出 |
| `frames.edit_keystroke` / `.edit_wait` / `.edit_frame` | `src/app.rs:706`、`src/prof.rs:frame_begin` | 输入→呈现总延迟 / 其中等待下一帧的时间 / 该帧 `view+layout+draw` 的 CPU 成本 |
| `find.full_text` | `src/app.rs:981` | `doc::find_matches` 单次耗时与命中数 |
| `table.parse` / `table.render` | `src/table.rs:42`、`324`；`src/doc_widget.rs:2140` | 表格解析 / 表格排版（含每格两次 shaping） |
| `text.shape` / `image.decode` | `src/doc_widget.rs:1799`；`src/images.rs:38` | shaping 调用次数与耗时；图片解码 |
| `stat table.re-render` | `src/prof.rs:report_frames` | 每个表格块被重新排版的次数（Top6） |

## 3. 压测样本 `tools/bench_1mb.md`

由 `node tools/gen-bench.mjs tools/bench_1mb.md 1048576` 确定性生成（见 `tools/gen-bench.mjs`）：

- **1,048,671 B**（1 MiB），UTF-8
- **5,285 个块 / 43 个标题 / 205,189 字**
- 中英文混排段落 2,490+ 段，H2–H6 层级（`#` 1 处 + 43 处标题）
- 20 个表格：10 个 GFM 宽表（8 列、10–12 行、对齐标记、行内代码）+ 10 个 HTML 表（`rowspan`/`colspan`/`<br>`/`<code>`/`align`）
- 20 个代码块（rust/python/js/bash/text）
- 40 处图片引用：`../assets/icon-256.png`、`../assets/icon-preview.png`、`../docs/reading.png`、`../docs/night.png`、`../docs/settings.png`、`../assets/icons/settings.svg`、1 张缺失文件、1 个 `https://` 远程地址（走占位符，不发网络请求）
- 列表、嵌套列表、任务列表、引用块、分隔线

总高度 400,651 逻辑像素（≈ 5,285 块 × 75.8px）。

复现命令：

```powershell
cargo build --release
$env:SUDU_PROFILE="1"; $env:SUDU_PROFILE_AUTO="1"; $env:SUDU_NO_SESSION="1"
$env:SUDU_PROFILE_LOG="perf\baseline.log"
& D:\AI\sudu-target\release\sudu.exe tools\bench_1mb.md   # 约 4 秒后自动关窗
```

## 4. 基线数据

统计口径：`cargo build --release`（wgpu 后端），1MB 样本，n=3 次独立进程（`perf/final_big1..3.log`），取中位数。

### 4.1 启动与 TTFF

| 指标 | 中位数 | 区间 |
| --- | --- | --- |
| `main()` → `run()`（含 session 读、图标解码、字体探测） | **1.16 ms** | 0.94 – 1.97 ms |
| `run()` → 首帧 `view()`（winit 窗口 + wgpu 设备 + 字体系统） | **736 ms** | 732 – 840 ms |
| 首屏 layout（`doc.layout#1`，19 个块） | **13.6 ms** | 13.2 – 15.7 ms |
| **TTFF（首帧呈现）** | **899 ms** | 889 – 1019 ms（n=6 全样本 846 – 1019） |
| 首帧后 `window.opened` 事件到达 | 1000 ms | 事件晚于首帧 ~85ms |

分解（`perf/final_big1.log`）：

```
t=  5.817ms  doc.io.read      0.547ms  bytes=1048671
t= 30.423ms  doc.parse       20.925ms  blocks=5285 headings=43 tables=20 words=205189
t=870.556ms  app.view#1                 renderer + font system ready
t=971.196ms  doc.layout#1               height=400651.0
t=1033.806ms window.first_redraw        TTFF=1019.380ms (event timestamp)
```

### 4.2 文件 I/O + Markdown 解析 + 表格引擎

| 指标 | 值 |
| --- | --- |
| `fs::read` 1 MiB | **0.55 ms**（0.53 – 0.62） |
| `doc::parse` 全量 | **20.5 ms**（20.4 – 20.9） |
| └ 其中 `table.parse`（20 表 / 622 格） | **2.27 ms**（1.80 – 2.39），单表 0.09 – 0.16 ms |
| 解析吞吐 | ≈ 51 MB/s、258 块/ms |
| 解析产物 | 5,285 块、43 标题、20 表、205,189 字 |
| 无 GUI 基准（`SUDU_PROFILE_BENCH`，7 次） | `doc.load` min 16.83 / p50 18.38 / max 23.32 ms |

表格解析只占解析时间的 11%，剩余主要是 pulldown-cmark 事件流 + 每块 `String`/`WidgetId` 的堆分配（见 §5.B2）。

### 4.3 首屏 layout 与 shaping

| 指标 | 值 |
| --- | --- |
| `doc.layout#1`（首屏 19 块，760px 栏宽） | **13.6 ms**（13.2 – 15.7） |
| └ 从 layout 入口到首次 `materialize_range` 结束（含 `sync` + shaping + 表格 + 图片解码） | 13.3 – 15.6 ms |
| └ 其中 2 张本地 PNG 同步解码 | **7.7 ms**（0.8ms + 7.0ms，1400×1025 的 `docs/settings.png`） |
| 单块中英混排（~500 字）首排 | 0.5 – 0.8 ms |
| 全文档 shaping 次数（180 帧滚动期间） | 2,360 – 2,363 次 / 71.9 – 86.8 ms（≈ 31–37 µs/次） |
| 表格排版次数（180 帧滚动期间） | 19 次 / 33.7 – 44.4 ms（≈ 2.2 ms/次） |
| 重排最多的块 | `block30=7`、`block13=6`（HTML 合并单元格表，7 行 × 5 列 31 格） |

### 4.4 滚动单帧

自动压测：每帧滚动 96px 共 120 帧，再反向 138px × 60 帧，然后 5 次 Ctrl+F。

| 指标 | 中位数 | 区间 |
| --- | --- | --- |
| `view+layout+draw` **p50** | **0.12 ms** | 0.11 – 0.13 |
| `view+layout+draw` **p99** | **6.59 ms** | 5.84 – 7.32 |
| `view+layout+draw` max | 10.4 ms | 9.6 – 12.3 |
| 呈现间隔 **p50** | **16.68 ms** | 16.64 – 16.69（= 60Hz vsync） |
| 呈现间隔 **p99** | **33.15 ms** | 32.51 – 33.51（≈ 掉 1 帧） |
| 呈现间隔 max | 38.5 ms | 36.7 – 44.5 |

解读：应用自身每帧只花 0.12ms，**尖峰（p99 6.6ms、max 10–12ms）来自离屏块重新 materialize**：一张表 2.2ms、一张 1400×1025 PNG 5–9ms、一次搜索态重排 5ms 量级。60Hz 下 16.7ms 的帧预算足够，但 p99 33ms 意味着约 1% 的滚动帧掉一帧。

### 4.5 Ctrl+F 全文搜索

| 样本 | 每次按键 |
| --- | --- |
| 1MB / 5,285 块 | **9.97 ms**（8.99 – 11.41），命中 3359 / 195 / 0 / 172 / 836 |
| 4.2KB / 47 块 | 0.07 ms |
| 无 GUI 基准 7 次 | p50 8.60 – 9.17 ms |

除扫描本身外，每次按键还会让**所有可见块**重新 shaping（`search_rev` 失效）：小文档 47 块、5 次输入 → 表格块重排 6 次、`text.shape` 378 次（`perf/final_small1.log`）。

### 4.6 内存与体积

| 指标 | 1MB 文档 | 4.2KB 文档 |
| --- | --- | --- |
| 常驻内存 RSS | **235 MB** | **187.5 MB** |
| 文档模型（5,285 块 + 1MB `source` + 每块 `raw`） | ≈ 3 MB 文本副本 | — |
| 可执行文件 | 12.31 MB（`dist/sudu-tiny.exe` 7.4 MB，tiny-skia 旧构建） | |

空文档就要 187MB，说明大头是 wgpu 与 iced 的常驻（见 §4.7）。

### 4.7 对照实验：wgpu vs tiny-skia（同一份代码、同一台机器）

```powershell
$env:CARGO_TARGET_DIR='D:/AI/sudu-target-tiny'
cargo build --release --no-default-features --features backend-tiny
```

| 指标 | wgpu（默认） | tiny-skia | 差值 |
| --- | --- | --- | --- |
| TTFF（1MB） | 899 ms | **167 ms** | −732 ms |
| `run()` → `view()` | 736 ms | **11 ms** | −725 ms |
| RSS（1MB） | 235 MB | **59 MB** | −176 MB |
| RSS（4.2KB） | 187.5 MB | — | — |
| 底层帧成本 p50 / p99 | 0.12 / 6.6 ms | 0.12 / 5.3 ms | 持平 |
| 呈现间隔 p50 | 16.7 ms（vsync 60fps） | **43 ms（≈23fps）** | CPU 光栅化撑不住 |

结论：**启动的 725ms 是 wgpu（实例/适配器/设备/通道/管线）初始化，不是字体、不是 winit 窗口、也不是文档解析**（tiny 下窗口 + compositor + 字体系统合计 ≤ 12ms）。反过来，tiny-skia 的滚动呈现只有 ~23fps，当前不适合做默认后端，但可作为"快速启动模式"的候选。

## 5. 根因审计

编号后括号是证据行/日志。所有行号对应当前工作树。

### A. 启动路径

**A1｜wgpu 初始化同步阻塞在窗口创建事件里，占 TTFF 82%（`src/main.rs:78-108`，`iced_winit-0.14.1/src/lib.rs:617-629`）**
`WindowCreated` 时 `runtime.block_on(create_compositor)` 同步创建 wgpu 实例/适配器/设备，之后才 `boot()` 与首帧。证据：三后端对照 §4.7。方向：GPU 就绪前先显示窗口骨架/上一帧快照；或把 tiny-skia 做成"启动后端"再切换；或至少把 `HighPerformance` 偏好降级测试（见 A2）。

**A2｜未显式配置渲染参数：默认 MSAA（antialiasing=true）与 AutoVsync（`src/main.rs:78`）**
`iced::application(...)` 未调用 `.antialiasing(false)`；`iced_core::Settings.antialiasing` 默认 true → MSAA 4x 作用于所有 `fill_quad`（分隔线、选区块、表格线、搜索高亮、圆角边框）；present mode 默认 `AutoVsync`（`iced_wgpu/src/settings.rs:47-51`）。可用环境变量 `ICED_PRESENT_MODE=mailbox|immediate|no_vsync` 立刻做对照（`iced_wgpu/src/settings.rs:72`）。方向：阅读器里四边形的抗锯齿几乎不可见，建议关 MSAA 做 A/B。

**A3｜字体探测便宜，系统字体扫描在 compositor 内（`src/theme.rs:72-90`）**
`has_font` 只做 3 次文件存在性检查（0.13–0.39ms）。真正的系统字体目录扫描在 cosmic-text `FontSystem::new()`（随 compositor 创建）。tiny 对照显示"窗口 + compositor + 字体系统"合计 ≤ 12ms，**字体不是启动瓶颈**。但 `Font::with_name` 在字体缺失时静默回落（`Microsoft YaHei UI` → `Segoe UI`），会让行宽/字形改变，属正确性隐患而非性能。

**A4｜启动期同步 I/O 全部在 boot 闭包里（`src/main.rs:37`、`src/main.rs:158`、`src/app.rs:141-186` → `src/doc.rs:102`）**
session 读取 0.03ms、图标 PNG 解码 0.5ms、文档读取+解析 21ms：合计 ~22ms 直接推后首帧。对 1MB 文档是可接受的，但它发生在"窗口还没出现"之前，用户看到的是 900ms 白屏。

### B. 解析与表格引擎

**B1｜解析 20.5ms 里表格只占 2.3ms（`src/doc.rs:116`，`src/table.rs:42`、`324`）**
表格解析不是瓶颈；瓶颈是 pulldown-cmark 事件流 + Builder 里的逐块分配（B2）。

**B2｜每块至少 3 次堆分配 + 全文两份副本（`src/doc.rs:26`、`864`、`867`、`951`、`968`）**
`WidgetId::from(format!("block-{index}"))`（5,285 次 `format!` + String + 哈希）、`Block.raw: Option<String>`（每块再存一份源码切片）、`Doc.source: String`（整份 1MB 副本）。1MB 文档额外常驻 ≈ 2MB 文本 + 5,285 个小 String。方向：`WidgetId` 用块序号；`raw`/`source` 改 `Arc<str>` + `Range<usize>` 切片。

**B3｜`find_matches` 每块重建 3 个映射 Vec（`src/doc.rs:1075`、`1099-1121`）**
每个块都新建 `lower`（小写展开）、`char_starts`、`char_ends` 三个 `Vec`，容量按字节数预分配；5,285 块 → 每次按键约 1.6 万次分配/释放。实测 9–11ms，与命中数无关（0 命中也 9ms）。方向：`Doc` 内缓存一份"整篇小写 + 字节偏移映射"，或对无命中块用 `memchr`/`contains` 先短路。

**B4｜表格每格 shaping 两遍（`src/doc_widget.rs:2168` 与 `2245`）**
第一遍用 `Wrapping::None` 且 `bounds.width=100_000` 量无约束宽度，第二遍用最终列宽重新 shaping；622 格 → 1,244 次 shaping，单表 1.8–2.4ms，占滚动期表格重排成本的主体。方向：量宽只取单行 `min_bounds().width`（或 `Shaping::Basic`），最终宽度才做完整 shaping；或按 `(text, font, size, align)` 缓存 shaping 结果复用两遍。

**B5｜高亮切分是 O(runs × matches)（`src/doc_widget.rs:1837`）**
`shape_runs` 对每个 run 都遍历 `search.matches`（全文档匹配表）。3,359 命中时，每个 run 扫 3,359 项；表格单元还会再走一遍。方向：让 `App` 预先按 block 分组命中（`doc::find_matches` 已带 block 索引），`shape_runs` 只查本块的命中列表；或维护 `block_id -> Vec<TextMatch>` 索引。

### C. DocWidget 热路径

**C1｜每次 `update` 都全块扫描做淘汰（`src/doc_widget.rs:689` → `543`）**
`evict_outside` 遍历 5,285 个块，且 `update` 对每个事件（含 `CursorMoved`）都会执行。粗算每事件 5–15µs；高频鼠标移动时是可测量的常数开销。方向：只在可见区间变化（滚动/布局）时执行，或用 `prefix_ys` 二分得到区间后只扫边界带。

**C2｜`search_rev` 变化 = 所有可见块重新 shaping（`src/doc_widget.rs:504`）**
高亮颜色被烘焙进 `Span`/`Paragraph`，所以搜索状态一变，所有缓存块都 `needs_measure`。证据：小文档 5 次按键 → 表格块重排 6 次（`table.re-render block23=6`）、`text.shape` 378 次；1MB 文档每次按键重排全部可见块。方向：把"命中区间"从 shaping 里拆出来，绘制时叠加高亮矩形（`span_bounds` 已在用）；或只失效命中块。

**C3｜全局 `view()` 每次消息重建整棵树（`src/app.rs:1147`）**
顶栏、侧栏（43 个标题按钮）、状态栏、覆盖层每帧重建；`lazy` feature 已在 `Cargo.toml:14` 启用但源码 0 处使用 `Lazy`。当前代价低（p50 帧 0.12ms 已包含它），但侧栏按钮数随标题数线性增长（万行文档 1,000+ 标题会线性放大）。方向：侧栏 `lazy`，或仅在 `current_heading`/`sidebar_open`/文档变化时重建。

**C4｜`draw` 里即时 shaping（`src/doc_widget.rs:966`、`2430`、`2582`、`2020`）**
列表标记、图片说明、图片占位符、表格标题区在 `draw` 内直接 `Paragraph::with_text`，每帧重新 shaping。样本里标记块不多，但含大量列表的文档会线性放大。方向：把标记 paragraph 缓存进 `BlockContent`。

**C5｜图片解码阻塞主线程，且持全局锁（`src/doc_widget.rs:2520` → `src/images.rs:38`、`77`）**
`get_or_load` 在 `draw` 路径上同步 `std::fs::read` + `image::load_from_memory` + `to_rgba8`；`Arc<Mutex<HashMap>>` 每次命中都要 `lock()`。实测单张 1400×1025 PNG 5.4–8.8ms（首次 4.3–8.3ms），8 张共 17–22ms；首屏 15.7ms 里 7.7ms 是两张图解码。方向：解码移到 `Task::perform` + 回填 `Task`（或独立线程 + 消息）；缓存换 `RwLock`。

**C6｜一次滚轮 = 2–3 次整树遍历（`src/smooth.rs:83` → `src/app.rs:944` → `src/offsets.rs:72` → `Message::Scroll` → `src/app.rs:965`）**
`SmoothScroll` 拦截滚轮发 `Message::Wheel`，`scroll_by` 用 `operation::scroll_to`（整树 operate）定位；`scrollable` 滚动后回发 `Message::Scroll`，触发大纲扫描，且 `offsets` 为空时再发一次 `measure()`（又一次整树 operate）。当前帧成本仍低，但这是"每个滚轮事件 3 次全树遍历"的结构。方向：直接改 `scrollable` 的 `AbsoluteOffset`，或缓存 viewport 后同步算。

**C7｜`theme::all()` 重复构造（`src/app.rs:269`、`1150`、`1562`）**
每次 `theme()`（iced 每帧调用）与每次 `view()` 都重建 `[Theme; 4]`（4 × ~800B 拷贝，无堆分配）。可忽略，但可直接返回 `&'static [Theme;4]`（`OnceLock`）。

**C8｜首屏单块 shaping 0.5–0.8ms，`Shaping::Advanced`（`src/doc_widget.rs:1965`）**
14.0pt 中英混排 ~500 字/块。中文无复杂连字，`Shaping::Basic` 可能更快（未测，见 §6）。这是"滚动到新内容时 p99 尖峰"的基数。

### D. 依赖、构建与分配器

**D1｜release profile 已有 `lto="thin"` / `codegen-units=1` / `panic="abort"` / `strip=true`（`Cargo.toml:20-25`）**
可试 `lto="fat"`（体积/编译时权衡，未测）；`panic="abort"` 让崩溃无栈可查，建议配 `std::panic::set_hook` 落盘（钩子在 abort 前仍会执行）。`debug`/`incremental` 已是 release 默认值，无需显式写。

**D2｜未使用自定义分配器（全仓库无 `#[global_allocator]`）**
解析期 5,285 块 × 每块多次 `String` 分配 + 每次搜索约 1.6 万次小分配，属于"分配密集但单线程"的形态。`mimalloc` 在 Windows 上通常能减少小对象分配开销（+1 依赖、+1 行），是否有效需 A/B 实测，本报告未验证。

**D3｜工具链与产物（`rust-toolchain.toml`、`.cargo/config.toml`）**
`stable-x86_64-pc-windows-gnu`（MinGW/UCRT），链接器指向 WinGet 安装的 mingw64 gcc，`target-dir` 外置到 `D:/AI/sudu-target`（该配置文件已 gitignore）。GNU 工具链下未启用 `-C target-cpu=native`；如发布目标固定，可评估（会牺牲可移植性）。

**D4｜`lazy` / `crisp` / `web-colors` 已启用（`Cargo.toml:14`）**
`lazy` 未被源码使用（见 C3）；`crisp` 影响文字像素对齐（与性能无关，但影响截图对比）。

### E. 测量工具本身的坑（重要，影响历史数据可信度）

**E1｜`iced::window::events()` 永远收不到 `RedrawRequested`（`iced_futures-0.14.0/src/event.rs:39-43`）**
`listen_with` 明确把 `Event::Window(RedrawRequested)` 过滤成 `None`。因此 `src/app.rs:1890` 的 `window_event_probe` 中 `RedrawRequested` 分支是死代码，`tools/measure.ps1` 的 `probe_ms` 实际测的是**窗口获得焦点**的时间，不是首帧。本次 TTFF 改用 `iced::window::frames()`（`listen_raw` 语义，`iced_runtime-0.14.0/src/window.rs:208`）并读取事件自带时间戳（`src/prof.rs:present_at`）。建议同步修正 `tools/measure.ps1` 的字段命名。

**E2｜`window.opened` 不是"启动完成"**
实测 `Opened`（1000ms）晚于首帧 `view()`（870ms）与 TTFF（899–1019ms），不能作为启动指标。

## 6. 下一阶段建议（按收益/成本排序）

| 优先级 | 动作 | 预期收益 | 依据 |
| --- | --- | --- | --- |
| P0 | 图片解码移出 UI 线程（异步 + 回填） | 首屏 −7.7ms；滚动 p99 尖峰 −5ms 量级 | C5、§4.3 |
| P0 | 搜索高亮与 shaping 解耦（或只失效命中块） | 每次按键省掉全可见块重排；小文档实测 5 次按键触发 5 轮全量重排 | C2、§4.5 |
| P0 | 表格去掉一遍 shaping（量宽用单行测量） | 表格重排 2.2ms → 约 1.1ms（未验证，按双 pass 估算） | B4 |
| P1 | `find_matches` 一次性小写缓冲 + 无命中短路 | 9–11ms → 2–3ms（未验证） | B3 |
| P1 | 启动体验：GPU 就绪前先显示骨架/上次内容；评估 tiny-skia 启动后端 | TTFF 899ms → 首屏可见 <100ms；内存 235→59MB（如做双后端） | A1、§4.7 |
| P1 | `evict_outside` 只在滚动/布局变化时执行 | 每鼠标事件省 5–15µs | C1 |
| P1 | 侧栏 `lazy` | 标题数线性项消失（1MB 样本 43 标题时无感） | C3 |
| P2 | `.antialiasing(false)`、`ICED_PRESENT_MODE` A/B | 未知，需实测；先测再改 | A2 |
| P2 | `mimalloc` A/B | 未知，需实测 | D2 |
| P2 | `Block.raw` / `Doc.source` 共享、`WidgetId` 用索引 | 1MB 文档省 ≈ 2MB 常驻与 5,285 次分配 | B2 |
| P2 | `Shaping::Basic` 对照（中文场景） | 未知，需实测 | C8 |

## 7. 局限与未验证

- **未测 GPU 侧耗时**：没有 GPU timestamp query，`present_interval` 是"相邻重绘事件的间隔"，含 vsync 等待；GPU 实际渲染时间未知。
- **合成输入**：自动压测每帧固定 96px，真实滚轮/触控板惯性的事件频率与位移不同；鼠标移动路径（C1）未被压测覆盖。
- **单机单环境**：n=3（1MB）/ n=2（4.2KB）/ n=3（tiny-skia）；双显卡笔记本的 wgpu 初始化绝对值不具备普适性，结论依赖同机对照。
- **未测**：编辑态输入帧率、Ctrl+S 保存（`doc::serialize` 全量重建）、4K/200% 缩放、超长单块（10 万字一段）、1 万+ 标题的侧栏、`assets/big.md` 旧样本。
- **未验证的建议**：§6 中标"未验证"的收益估算（B4、B3、A2、D2、C8）均需改动后实测。

## 8. 证据

原始日志（已提交）：`perf/final_big1.log`、`perf/final_big2.log`、`perf/final_big3.log`（1MB, wgpu）、`perf/final_small1.log`、`perf/final_small2.log`（4.2KB）、`perf/tiny1.log` … `perf/tiny3.log`（1MB, tiny-skia）、`perf/bench.log`（无 GUI 基准，7 次）、`perf/confirm1.log`、`perf/confirm2.log`（最终构建复核）。

复核（最终构建，TTFF 885 / 919 ms，解析 18.6 / 21.8 ms，帧 p50 0.12 ms、p99 5.7 ms，RSS 234–235 MB）与基线偏差 < 3%，基线可复现。

`perf/final_big1.log` 节选：

```
[prof] t=    1.394ms  main.setup                   1.157ms  main() entry -> iced::application(..).run()
[prof] t=    5.817ms  doc.io.read                  0.547ms  bytes=1048671 path=...\tools\bench_1mb.md
[prof] t=   30.423ms  doc.parse                   20.925ms  bytes=1048671 blocks=5285 headings=43 tables=20 words=205189
[prof] t=  870.556ms  app.view#1                            renderer + font system ready
[prof] t=  961.381ms  image.load                   0.775ms  .../assets/icon-preview.png raster 256x256
[prof] t=  968.492ms  image.load                   6.956ms  .../docs/settings.png raster 1400x1025
[prof] t=  971.196ms  doc.layout#1                15.669ms  height=400651.0
[prof] t= 1033.806ms  window.first_redraw                  TTFF=1019.380ms (event timestamp)
[prof] stat   frames.view+layout+draw   n=   180  p50=   0.11ms  p99=   7.32ms  max=  10.41ms
[prof] stat   frames.scroll             n=   180  p50=   0.11ms  p99=   7.32ms  max=  10.41ms
[prof] stat   frames.present_interval   n=   186  p50=  16.69ms  p99=  33.15ms  max=  38.50ms
[prof] stat   table.re-render            n=    19  top: block30=7 block13=6 block47=2 block64=2 block81=1 block98=1
[prof] agg    doc.parse               n=     1  total=   20.860ms  avg=  20.860ms
[prof] agg    table.parse             n=    20  total=    1.802ms  avg=   0.090ms
[prof] agg    table.render            n=    19  total=   44.407ms  avg=   2.337ms
[prof] agg    text.shape              n=  2360  total=   82.960ms  avg=   0.035ms
[prof] agg    image.decode            n=     8  total=   22.534ms  avg=   2.817ms
[prof] agg    find                    n=     5  total=   50.358ms  avg=  10.072ms
```

`perf/bench.log`（无 GUI，7 次）：

```
[prof] bench doc.load n=7 min=16.828ms p50=18.380ms max=23.319ms
[prof] bench find query="的" matches=3359 min=8.943ms p50=9.166ms max=9.527ms
[prof] bench find query="阅读" matches=195 min=8.259ms p50=8.665ms max=9.501ms
[prof] bench find query="Table" matches=0 min=8.463ms p50=8.671ms max=9.074ms
[prof] bench find query="中英文" matches=172 min=8.478ms p50=8.597ms max=8.750ms
[prof] bench find query="0123" matches=836 min=8.597ms p50=8.688ms max=9.225ms
```

`perf/tiny1.log`（1MB，tiny-skia 后端）：

```
[prof] t=   27.541ms  doc.parse                   18.252ms  bytes=1048671 blocks=5285 tables=20
[prof] t=   39.346ms  app.view#1                            renderer + font system ready
[prof] t=  165.634ms  window.first_redraw                  TTFF=152.331ms (event timestamp)
[prof] stat   frames.present_interval   n=   186  p50=  43.01ms  p99=  72.73ms  max=  96.88ms
```

## 9. Phase 1 优化前后完整对比表

分支 `perf/phase1-speedup`，基线 `79a3ac7`，优化后同一台机器、同一份 `tools/bench_1mb.md`、同一套 `SUDU_PROFILE_AUTO` 压测序列（滚动 180 帧 → 5 次 Ctrl+F → 中段插入 40 字）。
统计口径：`pwsh -File tools/perf-run.ps1 -Runs 5`，取中位数；日志见 `perf/final-wgpu_*.log`、`perf/final-tiny_*.log`、`perf/mx-*.log`。

### 9.1 总表

| 指标 | wgpu 前（Phase 0） | wgpu 后 | 变化 | tiny-skia 前 | tiny-skia 后 | 变化 |
| --- | --- | --- | --- | --- | --- | --- |
| TTFF | 899 ms | **380 ms** | −58% | 167 ms | **140 ms** | −16% |
| 文档解析（1 MiB） | 20.5 ms | **15.2 ms** | −26% | 18.3 ms | **14.8 ms** | −19% |
| 首屏 layout（19 块） | 13.6 ms | **5.2 ms** | −62% | 11.6 ms | **5.2 ms** | −55% |
| 滚动帧 p50（view+layout+draw） | 0.12 ms | **0.07 ms** | −42% | 0.12 ms | **0.08 ms** | −33% |
| 滚动帧 p99 | 6.59 ms | **5.39 ms** | −18% | 5.37 ms | **4.35 ms** | −19% |
| 滚动帧 max | 10.4 ms | **5.77 ms** | −45% | 9.7 ms | **5.28 ms** | −46% |
| frame_interval p50 | 16.68 ms | 16.62 ms | vsync 锁定 | 43.0 ms | **41.6 ms** | CPU 光栅化仍为 ~24fps |
| frame_interval p99 | 33.15 ms | **23.21 ms** | −30%（丢帧率显著下降） | 72.7 ms | **73.2 ms** | 持平 |
| Ctrl+F 单次查找 | 10.0 ms | **0.49 ms** | −95% | — | 0.61 ms | — |
| 编辑敲字（输入→呈现） | 未测 | **11.9 ms**（等待 7.0 + 帧 4.6） | — | 未测 | **11.9 ms**（等待 7.9 + 帧 3.9） | — |
| 编辑单帧 CPU | 未测 | **4.63 ms** | — | 未测 | 3.94 ms | — |
| 常驻内存 RSS | 235 MB | 246.9 MB | +5%（换用 iGPU Vulkan 后端） | 59 MB | 59.9 MB | 持平 |

RSS 上升是后端选择的结果（Vulkan + 低功耗首选走核显），不是优化引入的泄漏；`SUDU_GPU=off` 时仍为 236 MB。

### 9.2 后端矩阵（优化后代码，n=3，中位数）

| 配置 | TTFF | RSS | 帧 p50 / p99 | frame_interval p99 |
| --- | --- | --- | --- | --- |
| a. 默认（全后端 + HighPerformance） | 852 ms | 236 MB | 0.09 / 4.57 ms | 27.7 ms |
| b. `WGPU_BACKEND=dx12` + `WGPU_POWER_PREF=low` | 824 ms | 223 MB | 0.17 / 4.47 ms | 33.7 ms |
| c. `WGPU_BACKEND=vulkan` + `WGPU_POWER_PREF=low` | **377 ms** | 246 MB | 0.10 / 5.35 ms | **21.9 ms** |
| d. `WGPU_BACKEND=gl` + `WGPU_POWER_PREF=low` | 307 ms | **130 MB** | 0.13 / 4.71 ms | **81.7 ms（明显卡顿）** |
| e. `backend-tiny`（tiny-skia） | 139.5 ms | **60 MB** | 0.08 / 4.35 ms | 73.2 ms（≈24fps） |

注意：环境变量名是 `WGPU_POWER_PREF`（`low|high|none`），不是 `WGPU_POWER_PREFERENCE`；两者都在 `iced_wgpu/src/window/compositor.rs:85,275` 读取。

结论与注入：`vulkan + low` 的 TTFF 是默认配置的 44%，且稳态帧节奏最好，故在 `src/main.rs:112` 的 `tune_graphics()` 中默认注入 `WGPU_POWER_PREF=low` 与 `WGPU_BACKEND=vulkan`（仅当 `%WINDIR%\System32\vulkan-1.dll` 存在时；用户已有的 `WGPU_*` 环境变量优先，`SUDU_GPU=off` 可完全关闭注入）。`gl` 虽然启动更快、内存更低，但 frame_interval p99 达 82 ms，不采用。

### 9.3 逐项改动与实测

| 项 | 改动 | 实测效果 |
| --- | --- | --- |
| 打点盲区 | `frames.edit_keystroke / edit_wait / edit_frame`；`present_interval` 更名 `frame_interval`；删除 `window_event_probe` 的 `RedrawRequested` 死分支 | tiny 下完整输出帧间隔：p50 41.6 ms ≈ 24fps |
| P0-1 图片 | `src/images.rs` 全部重写：文件头测宽高（PNG/GIF/BMP/WEBP/JPEG/SVG，≤64KB 读取，<0.05ms）→ 立即占位；`ImageJob` 后台解码 + 按版心宽降采样 → 有界 LRU（64 张）；`draw` 只查缓存 | 首屏 layout 13.6→6.0 ms；图片解码移出主线程（0.07–4.8 ms/张）；滚动 p99 6.6→5.2 ms |
| P0-2 搜索 | `SearchIndex`（按块分组的命中 + O(1) 取块命中）；shaping 与搜索彻底解耦；高亮改为绘制阶段 `fill_quad`（`selection_rects` 复用），按块缓存矩形 | 每次按键重排可见块 → **0 次**；`text.shape` 2360→1576 次；Ctrl+F 10.0→0.49 ms |
| P0-3 表格 | 左对齐且自然宽度不超列的单元格复用首遍 `Paragraph`（跳过第二遍 shaping）；整表缓存（`doc_rev`+宽+字号+主题 为键，上限 24 张） | 单表首次 1.8–2.4→1.25 ms；重入 0 次 shaping（`table.re-render` 19→7 次，且仅因编辑失效） |
| P0-4 查找 | 零分配大小写不敏感匹配：稀有字母锚点 + `memchr/memchr2/memmem` + ASCII 快路径 | 10.0→0.49 ms（0 命中 0.58 ms / 带命中 0.30–0.63 ms） |
| P0-5 淘汰 | 维护 `resident: Vec<usize>` 驻留集，`evict_outside` 只遍历活跃块（~40） | 每次鼠标事件的全量 5,285 块扫描消失 |
| P0-6 内存 | `Doc.source: Arc<str>`；`Block.raw: Option<Range<usize>>` + `raw_text()`（不再为每块存一份原文） | 1 MiB 文档少一份全文副本（≈1 MB）与 5,285 个字符串分配 |
| P0-7 编译 | 实测 `lto="fat"` 与 `mimalloc`，`Shaping::Basic` | **保留**：`mimalloc`（layout −20%、帧 p99 −26%、编辑 −19%、查找 −26%；RSS +2 MB）；**回退**：`lto="fat"`（交错的 4+4 轮 A/B 无差异，构建时间 45 s → 3 m 44 s）、`Shaping::Basic`（layout 5.46→5.48 ms，无收益且有复杂脚本风险）。A/B 用 `tools/perf-run.ps1` 交错跑 4+4 轮，脚本与口径已入库，可复现 |

### 9.4 未达标项与原因

- **首屏 layout 5.2 ms（目标 <5 ms）**：剩余成本是 19 个中英混排块的首次 shaping（≈0.2 ms/块）+ 首块 GFM 表 1.8–2.0 ms。进一步压需要增量 shaping 或表内懒排版，收益/风险比不如当前。
- **滚动 p99 5.4 ms（目标 <2 ms）**：p99 尖峰仍来自"块进入视口时的一次性 shaping"（掉出 EVICT 带后重入）。要让 p99 进入 2 ms，需要在滚动时对入视口块做限帧预排版（每帧最多 N 块），这会改变滚动节奏，留给下一阶段。
- **帧间隔 p99 23 ms**：已从 33 ms 降到 23 ms；距离"零丢帧"（p99 < 16.7 ms）还差约 1 帧的 jitter，主要是 GPU present 与后台解码线程的偶发争用。
- **编辑单帧 4.6 ms**：`Arc::make_mut` 在 UI 树仍持有 `Arc<Doc>` 时会深拷贝整个文档（5,285 块）。本轮未改结构，属下一阶段（`Doc` 块级 `Arc` 共享或 `Rc<RefCell<Doc>>`）。

## 10. Phase 1.5：两个结构热点收尾

同分支 `perf/phase1-speedup`，Phase 1 结束时点（`f4e699f`）为基线，同一份 `tools/bench_1mb.md`、同一套 `SUDU_PROFILE_AUTO` 序列。
量测口径：`pwsh -File tools/perf-run.ps1 -Runs 5`，取中位数；日志 `perf/phase15-final*_*.log`。

### 10.1 编辑延迟：深拷贝 → 按块写时复制

根因有三层，逐层剥掉才达标（`edit.action` = 一次按键在 update 里的总耗时，`edit_frame` = 随后的 view+layout+draw）：

| 层级 | 问题 | 处理 | `edit.action` | `edit_frame` |
| --- | --- | --- | --- | --- |
| 起点（Phase 1） | 每次按键 `Doc::clone` + `rebuild_metadata` 全量重排 5,285 块（含 1 MiB 字数重扫） | — | — | 4.62 ms |
| ① 结构 | `Doc.blocks: Vec<Block>`，`Arc::make_mut` 深拷贝全部块 | 改 `Vec<Arc<Block>>`；撤销快照也只存指针数组；`insert_text` 改走 `apply_inline_edit`（只更新字数增量与标题） | 0.12–0.15 ms | 4.38 ms（无变化） |
| ② 缓存 | 每次 doc 变更清空表格/高亮缓存 | 只失效被编辑的那一块（结构性变更才全清） | 0.12 ms | 4.30 ms（无变化） |
| ③ 布局 | `materialize_hint`（跳转遗留）每帧强制排版 16 个远端块，随即又被淘汰 —— 每帧重复 3.5 ms | hint 与编辑光标只在其与可见带重叠（±32 块）时才排版；编辑时清空 hint | 0.12 ms | **0.38–0.55 ms** |

关键实测：① 单独并不够（`Doc::clone` 只占 0.1 ms），真正吃掉 3.5 ms 的是 ③ —— 40 帧里重复排版 640 个块。修掉后整轮 `text.shape` 从 1,576 次降到 1,339 次（且本轮编辑真正发生在文档中部），编辑帧从 4.6 ms 降到 0.4 ms。

| 指标 | Phase 1 | Phase 1.5 | 变化 |
| --- | --- | --- | --- |
| 输入→呈现（`frames.edit_keystroke` p50） | 11.90 ms | **0.72–0.92 ms** | −93% |
| 其中等待下一帧（`edit_wait` p50） | 7.04 ms | 0.22–0.35 ms | −96% |
| 编辑帧 CPU（`edit_frame` p50） | 4.63 ms | **0.38–0.55 ms** | −91% |
| 编辑帧 p99 | 5.97 ms | 0.83–1.48 ms | −83% |

### 10.2 滚动 p99 与帧间隔

| 指标 | Phase 1 | Phase 1.5 | 变化 |
| --- | --- | --- | --- |
| 滚动帧 p50（view+layout+draw） | 0.07 ms | 0.08–0.10 ms | 持平（多做了预排版） |
| 滚动帧 p99 | 5.39 ms | **0.79–1.12 ms** | −82% |
| 滚动帧 max | 5.77 ms | 2.70–4.21 ms | −35% |
| frame_interval p99 | 23.21 ms | **20.6–24.1 ms** | −4% |
| frame_interval max | 26.08 ms | 23.1–33.1 ms | 5 轮中 4 轮 ≤25 ms，1 轮出现 1 帧 33.1 ms（1/213 ≈ 0.5%） |
| 常驻内存 RSS | 246.9 MB | 248.6–249.7 MB | +1%（淘汰带从 2.6k 增到 4.2k px） |

做法的两条：`EVICT_PX` 2,600 → 4,200（滞回，滚过边缘不再立刻丢弃重排版）；`DocWidgetState::prefetch` 在滚动方向上按「每帧最多 3 块、2 ms 预算」把即将入屏的块提前排版，预算按块粒度结算，遇到表格这种 1–2 ms 的大块会自然停在预算边界。

`frame_interval p99` 仍有 21–24 ms（vsync 16.7 ms）。它不再是"每帧都在丢"：5 轮 × 213 帧里只有 1 帧到达 33.1 ms（2 个周期），其余轮的 max 都在 23–25 ms，也就是 present 抖动而非 CPU 追赶（CPU 侧 p99 只有 0.8 ms）。试过 `ICED_PRESENT_MODE=no_vsync`（p99 12–14 ms，但无 vsync、可能撕裂，不作默认）、`mailbox`/`fifo_relaxed`（本机 Vulkan/核显建面失败，设成默认会启动不起来，未采用）。

### 10.3 顺带修掉的跳转缺陷

排查编辑延迟时发现：搜索/大纲跳转从不生效。原因是 `pending_jump` 被**先到的、`target_y` 为空的** `Message::Offsets`（`measure()` 的回包）消费掉，随后真正的跳转回包到达时已无待处理跳转。改为「拿到 y 才消费」，并在跳转时打一行 `jump.applied`。实测 `jump.applied block=2642 y=207085`，视口随即到 207077。

遗留（本轮未修，已记录）：跳转落位后 1–2 帧视口被拉回顶部。探针证据：`jump.applied block=2642 dest=207077` → 滚动事件确实报告了 `207077` → 数毫秒后 `AdjustScrollY dy=128 current=0`，即那一刻滚动容器报告的偏移已经是 0，于是「保持内容不动」的补偿把视口留在了 128。是滚动容器在其内容高度/子树变化后偏移归零，还是高度估计修正，本轮没有定位到根因，单独列为下一项。

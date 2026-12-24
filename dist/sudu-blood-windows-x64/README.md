# 素读 Sudu · Blood Edition

> 纯 **Blood** 主程序 + 极薄 C++ 原生平台层重写的 Markdown / TXT / YAML 阅读与所见即所得编辑器。
> 追求：**好用、美观、快速、轻量**。

## 实测对比（同一台 Windows x64 机器）

| 指标 | 原版 Rust + iced / wgpu (Vulkan) | Sudu Blood Edition | 变化 |
| :--- | :--- | :--- | :--- |
| 可执行文件体积 | 12.12 MB | **1.43 MB** | **小 88%**（单文件绿色 exe，无外部 DLL 依赖） |
| 峰值工作集内存 | 174 MB | **54.5 MB** | **省 69%** |
| 冷启动首帧（TTFF） | 343–345 ms | **217–233 ms** | **快约 36%** |
| 滚动整帧 CPU（1 MB / 4893 块大文档） | 0.03 / 0.73 ms (p50/p99) | **1.13 ms avg（含完整 D2D 绘制与提交）** | 稳定 120fps+ 帧预算内 |
| 单次按键编辑模型开销（原地零拷贝） | 0.70 / 2.95 ms (p50/p99) | **0.002 ms（2 µs）** | **零整文档深拷贝** |
| Markdown 引擎 | Rust 解析器 | MD4C (C, MIT) + 原生 HTML 表格解析 | 1 MB 全文解析建模 16.7 ms |

## 核心特性

### 原版能力完整保留
- **五种主题**：纯白、纸感（Paper）、夜间、暖米黄、纯黑 OLED；切换主题带 180ms sRGB 色彩插值过渡，无需重新整形文字。
- **大纲侧边栏**：实时高亮当前章节、点击平滑滚动跳转（弹簧物理动效）。
- **所见即所得编辑**：即点即改、Markdown 快捷触发（`# ` 标题、`- ` 列表、`> ` 引用、`- [ ] ` 任务列表）、`Ctrl+B/I/K/X` 行内样式、富文本选区复制粘贴、IME 中文输入预编辑下划线与候选框定位。
- **表格全家桶**：GFM 表格、HTML `<table>`（含 `colspan` / `rowspan` 跨行跨列合并、行内 Markdown、表格内链接与代码），超宽表格 `Shift + 滚轮` 横向滚动，表格专属工具栏（增删行、增删列、对齐方式）。
- **代码块**：语法配色、右上角悬停一键复制、语言标签。
- **搜索与替换**：`Ctrl+F` 浮动搜索栏（当前匹配计数、上一个/下一个、大小写开关、`Ctrl+H` 替换/全部替换、匹配高亮）。
- **快速打开与最近文件**：`Ctrl+P` / 快速打开弹层（模糊过滤 + 最近文件列表）。
- **会话与数据安全**：
  - 自动记忆窗口尺寸/位置、主题、字号、版心宽度、侧边栏与行号开关、最近打开文件与滚动位置；
  - 1.5 秒无操作自动保存（可开关）与失焦自动保存；
  - 外部文件变更检测：干净时保持滚动位置自动热重载，有未保存修改时弹出冲突确认框；
  - 未保存离开弹「保存 / 不保存 / 取消」保护框，内部链接跳转前同样做脏检查；
  - 原子写盘（临时文件 + `MoveFileExW` 替换），避免断电/崩溃写坏文件。
- **网络与本地图片**：后台线程 WinHTTP 下载 HTTPS 图片、FNV-1a 磁盘缓存、支持 PNG/JPG/GIF/BMP (WIC)、WebP (libwebp) 与 SVG (Direct2D SVG 文档)、图片淡入动效、图注排版，支持离线模式。

### 本次新增（用户需求重点）
1. **TXT 纯文本兼容**：打开 `.txt` 时按纯文本逐行呈现，不把 `**`、反引号、`#` 等符号解析成 Markdown 样式，保持原文格式与行号对应。
2. **YAML 配置兼容**：打开 `.yaml` / `.yml` 时以等宽字体 + YAML 结构配色（键名高亮、数字/字符串分色）显示，原文无损保留与编辑；Markdown 文件顶部的 YAML Frontmatter 也会自动剥离正文显示并在保存时完整保留。
3. **侧边行号开关（可开关）**：
   - 默认关闭（纯净阅读）；
   - 开启方式：右上角齿轮 ⚙ 设置面板 →「显示行号」开关，或环境变量 `SUDU_LINENUM=1` 启动；
   - 设置项持久化到会话配置，行号独立列于正文 gutter 内，代码块逐行编号。
4. **中英文双语界面（i18n）**：设置面板一键切换「中文 / English」，界面菜单、弹窗、状态提示、模式胶囊实时切换，并记住语言偏好。
5. **Tone UI 风格与弹簧动效**：克制的 1px 细边框、柔和表面层次、主题色过渡、模式胶囊滑动弹簧、悬停微交互、滚动平滑弹簧（遵循系统动画偏好）。

## 架构与目录

```
sudu-blood/
├── src/                  # 100% Blood 业务与界面代码 (namespace app / doc / editor / view / action ...)
│   ├── main.blood        # 入口 sudu.main，主事件循环、定时器、弹簧步进
│   ├── app.blood         # App 状态模型、版心宽度计算、欢迎文档
│   ├── doc.blood         # 文档模型、Fenwick 树高度前缀索引、MD4C 结果映射、TXT/YAML 模式、原文切片序列化
│   ├── editor.blood      # 光标/grapheme 簇步进、行内样式、表格操作、Undo/Redo、原地零拷贝编辑
│   ├── layout.blood      # DirectWrite 富文本布局缓存 (view 借用零深拷贝) 与表格几何测算
│   ├── view*.blood       # 顶栏、侧边栏、正文、表格、编辑工具栏、搜索框、设置弹层、快速打开、模态框绘制
│   ├── input.blood       # 键盘快捷键、鼠标、IME、模态点击、零拷贝编辑入口
│   ├── mouse.blood       # 点选、拖选、双击选词、行号/大纲点击、表格单元格定位
│   ├── images.blood      # 图片预加载、生命周期与绘制
│   ├── theme.blood       # 5 套主题调色板与色彩插值
│   ├── i18n.blood        # 中英文文案表
│   ├── session.blood     # 会话 JSON 持久化
│   ├── motion.blood      # 弹簧物理 (Spring) 与缓动函数
│   └── update.blood      # 文件读写/原子保存/热重载/主题与查找动作
├── native/               # 极薄 C++ 原生层：Win32 窗口、D3D11/D2D/DirectWrite、WIC/WebP、WinHTTP、MD4C 解析
├── vendor/               # 第三方源码：md4c (MIT)、libwebp (BSD-3-Clause)、nanosvg (zlib)
├── tools/embed_res.cpp   # 构建后嵌入应用图标与 PerMonitorV2 manifest 的小工具
├── assets/               # 图标、样例文档 (sample.md / sample.txt / sample.yaml / netimg.md)
├── package.blood         # Blood 包与 FFI 链接清单
└── build.ps1             # 一键清理语法 + release 构建 + 嵌入图标资源
```

## 构建与运行

依赖：Windows 10/11、PowerShell 7、LLVM Clang 16+、MSVC C++ Build Tools、Windows SDK，以及 Blood 0.0.22。

```powershell
# 一键构建（输出 sudu.exe 并嵌入图标与 manifest）
pwsh -NoProfile -File .\build.ps1

# 手动运行
.\sudu.exe
.\sudu.exe .\assets\sample.md
.\sudu.exe .\assets\sample.txt

# 质量门禁
blood check
blood lint
blood test --all-reaching
```

## 快捷键速查

| 操作 | 快捷键 |
| :--- | :--- |
| 阅读 / 编辑模式切换 | `Ctrl+E` 或顶栏「阅读 / 编辑」胶囊 |
| 打开文件 | `Ctrl+O` |
| 快速打开 / 最近文件 | `Ctrl+P` |
| 保存 | `Ctrl+S` |
| 查找 / 替换 | `Ctrl+F` / `Ctrl+H` |
| 撤销 / 重做 | `Ctrl+Z` / `Ctrl+Y`（或 `Ctrl+Shift+Z`） |
| 加粗 / 斜体 / 行内代码 / 删除线 | `Ctrl+B` / `Ctrl+I` / `Ctrl+K` / `Ctrl+X` |
| 主题切换 | 右上角 ⚙ 设置面板 |
| 行号显示开关 | 右上角 ⚙ 设置面板 →「显示行号」 |
| 中英文界面切换 | 右上角 ⚙ 设置面板 →「中文 / English」 |
| 宽表格横向滚动 | `Shift` + 滚轮 |

## 第三方与许可

见 [THIRD_PARTY_NOTICES.md](./THIRD_PARTY_NOTICES.md)。数据安全与交互流程参考了同作者的 rmdv 设计思路（独立实现，未复制 GPL 源码）。

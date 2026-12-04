# 素读 UI_BRIEF

> 给 UI 设计专家的最小上下文。只保留：目录树、主题色值结构、五大界面区域结构、`DocWidget` 绘制入口签名。
> 不含实现细节；需要改行为时先读对应文件。

## 1. src/ 目录树

```
src/
├─ main.rs          215  进程入口：GPU 默认配置、窗口设置、默认字体、run()
├─ app.rs          2413  应用状态 App、Message、update、view 及各栏构造函数
├─ doc_widget.rs   4143  主画布控件 DocWidget：虚拟化、layout/shaping、高亮、draw、命中测试
├─ editor.rs       2043  编辑态模型：DocPos、选区、撤销栈、表格操作（按块写时复制）
├─ doc.rs          1642  Markdown → Doc/Block/Run/Table（blocks 为 Arc<Block>），零分配查找
├─ table.rs        1713  表格解析（GFM + HTML colspan/rowspan）与序列化
├─ table_widget.rs  727  独立表格控件 TableView + 列宽分配 allocate_column_widths
├─ theme.rs         196  四套主题与字体选择
├─ images.rs        463  图片：文件头测尺寸 → 占位 → 后台解码 → 有界 LRU
├─ smooth.rs        152  滚轮平滑外壳 SmoothScroll
├─ offsets.rs        91  offset 采集 Operation（大纲跳转/滚动）
├─ session.rs       434  会话：上次文件、窗口位置、滚动比例
└─ prof.rs          430  性能打点（SUDU_PROFILE，默认关闭）
```

依赖：iced 0.14（features: image-without-codecs, advanced, lazy, crisp, web-colors, svg, thread-pool；后端 wgpu，可选 tiny-skia）、pulldown-cmark 0.12、rfd 0.18、image 0.25、open 5。

## 2. 主题色值结构（src/theme.rs:5-29）

```rust
#[derive(Clone, Copy)]
pub struct Palette {
    pub bg: Color,                 // 窗口/正文底色
    pub panel: Color,              // 顶栏、侧栏、状态栏、菜单底色
    pub text: Color,               // 正文与图标主色
    pub muted: Color,              // 次要文字（标题副信息、快捷键、字数）
    pub accent: Color,             // 强调：选中项、链接、激活图标、插入符
    pub selection: Color,          // 文本选区 / 激活按钮底色
    pub highlight: Color,          // 普通搜索命中底色
    pub highlight_current: Color,  // 当前搜索命中底色
    pub code_bg: Color,            // 行内代码底、悬停底、输入框底
    pub border: Color,             // 1px 分隔线、输入框描边、表格线
}

#[derive(Clone)]
pub struct Theme {
    pub name: &'static str,
    pub dark: bool,
    pub pal: Palette,
    pub body: Font,
    pub mono: Font,
    pub size: f32,   // 正文字号
    pub line: f32,   // 行高倍数
    pub width: f32,  // 正文最大栏宽
}
```

### 四套主题实值（src/theme.rs:100-183）

| 字段 | 白 (0, light) | 纸 (1, light) | 夜 (2, dark) | 米黄 (3, light) |
| --- | --- | --- | --- | --- |
| bg | `#FFFFFF` | `#FAF7EF` | `#15171C` | `#F4EBD8` |
| panel | `#F5F6F8` | `#F3EDE1` | `#1B1E25` | `#EDE2CA` |
| text | `#1B1D21` | `#2B2620` | `#D9DCE2` | `#3A3226` |
| muted | `#6A7078` | `#7A6F60` | `#8B929E` | `#7D6F58` |
| accent | `#2F6F8F` | `#A4552F` | `#D08A5A` | `#8A6A3F` |
| selection | `#CFE8F3` | `#EBD9C9` | `#2E3A46` | `#E3D3B4` |
| highlight | `#EAF3F8` | `#F1E6D6` | `#26313A` | `#EBDDC6` |
| highlight_current | `#C9E4F2` | `#E2C8A6` | `#3C5563` | `#DCC198` |
| code_bg | `#F2F3F5` | `#F1E9DA` | `#1E222A` | `#EDE1C9` |
| border | `#E3E6EA` | `#E2D7C5` | `#2A2F38` | `#DCCBA8` |
| size / line | 17.0 / 1.85 | 18.0 / 1.95 | 17.0 / 1.90 | 18.0 / 1.95 |
| width | 760 | 740 | 760 | 740 |

字体（src/theme.rs:72-90）：`body` 与 `ui` 同为 `Microsoft YaHei UI`（缺失回落 `Segoe UI`）；`mono` 依次尝试 `Consolas` → `Cascadia Mono` → `Courier New`。用户字号系数 `font_scale` ∈ [0.8, 1.6]，实际字号 = `theme.size * font_scale`。

## 3. 布局常量与骨架

```
HEADER_HEIGHT 40   SIDEBAR_WIDTH 260   STATUS_HEIGHT 26   MIN_CONTENT 420
正文栏宽 = clamp(window.width - 侧栏(0|260) - 120, 420, theme.width)
正文纸面 padding = 24 / 0 / 40 / 0（上右下左）
```

整体骨架（`App::view`，src/app.rs:1147）：

```
container(stack([
    column([
        header            // 40px
        edit_toolbar      // 32px，仅编辑态
        row([sidebar, content]).height(Fill)
        status            // 26px
    ])
    settings_overlay      // 可选
    about_overlay         // 可选
    quick_overlay         // 可选
    8 × resize_strip      // 非最大化时贴边
]))
```

### 3.1 顶栏 `App::header`（src/app.rs:1185）

自左向右：`[侧栏图标] [标题·拖拽区] [保存(仅编辑/脏)] [编辑] [查找] [设置] | [最小化] [最大化/还原] [关闭]`。
普通图标按钮 34×40，窗口按钮 42×40；关闭键悬停底色 `#E81123` + 白字；标题 12px `muted`，整块可拖拽、双击最大化；底部分隔线 `hline(border, 1)`。

### 3.2 大纲侧栏 `App::sidebar`（src/app.rs:1340）

宽 259（= 260 - 1px 分隔线），底 `panel`。
- 头部行：`大纲` (12px muted) + 右对齐标题条数 (11px muted)，padding 10/12。
- 分隔线后为 `scrollable` 列表：每个标题一个整宽按钮，缩进 `10 + (level-1)*14`，字号 13，`Wrapping::Word`。
- 选中态：底 `selection`、字 `accent`；悬停态：底 `code_bg`；其余透明。
- 空文档时显示 `本文没有标题`（12px muted）。

### 3.3 查找栏 `App::find_bar`（src/app.rs:1476）

浮在正文右上角的 380 宽卡片（`.padding(8,10)`，底 `panel`，描边 1px `border`，圆角 8）：
`[输入框 200px] [计数 11px muted] [↑] [↓] [✕]`，行间距 6。计数文案：空输入 `输入关键词` / 无命中 `0 / 0` / 有命中 `当前 / 总数`。
外层容器右对齐、上 12、右 16。输入框样式：底 `code_bg`、描边 `border`、圆角 6。

### 3.4 设置菜单 `App::settings_menu`（src/app.rs:1559）

250 宽面板（右对齐、顶栏下 6px、右 8px，底 `panel`，描边 `border`，圆角 10，padding 6）：
1. `section_label("主题")`（11px muted，padding 8/8/4/8）
2. 四行主题：`● 名称` / `  名称`，选中 `accent`，整行按钮，padding 6/8
3. 分隔线
4. `大纲侧栏 Ctrl+B`、`所见即所得编辑 Ctrl+E`、`在本文中查找 Ctrl+F`、`打开文件… Ctrl+O`、`打开文件夹… Ctrl+Shift+O`、`放大字号 Ctrl+=`、`缩小字号 Ctrl+-`、`重读文件 Ctrl+R`
5. 分隔线 + `关于素读`

`menu_row` 一致结构：`标签(13px text) | Fill | ✓(12px accent) | 快捷键(11px muted)`，padding 7/8，悬停底 `code_bg`。
覆盖层：全屏 `mouse_area` 遮罩点击关闭，菜单本体点击不穿透。

其余覆盖层：`about_overlay` 420 宽居中卡片（标题 24、副标题 13、三行快捷键说明 11、关闭按钮）；`quick_overlay` 560 宽卡片贴顶 80px（输入框 + 分隔线 + 240 高结果列表 + 文件计数 11px）。

### 3.5 编辑工具栏 `App::edit_toolbar`（src/app.rs:1249）

高 32、底 `panel`、下部分隔线，水平 padding 12，控件间距 4：
- 格式：`B` `I` `</>` `S`
- 分隔线 | `撤销` `重做` `+表格`
- 光标在表格内时追加：分隔线 | `表 R{row}·C{col}`（11px muted） | `+行` `+上行` `-行` `+列` `-列` | `左` `中` `右`（当前对齐高亮）
- 末尾 `Space(Fill)` + 提示 `直接点击排版文字即可编辑 · Tab 跳格 · Ctrl+S 保存`（11px muted）

`flat_button`：12px 文字，padding 4/8，激活底 `selection` + 字 `accent`，悬停底 `code_bg`，字 `muted`。

### 3.6 状态栏 `App::status`（src/app.rs:1771）

高 26，顶部分隔线，底 `panel`，水平 padding 14，间距 14，11px `muted`：
`[进度 % 或 编辑·块 n/m] [n 字] [n 行] <Fill> [notice/最近链接] [文件名]`。

## 4. DocWidget 绘制入口（src/doc_widget.rs:77-105, 566-1080）

```rust
pub struct DocWidget<'a> {
    pub id: iced::widget::Id,
    pub doc: Arc<Doc>,
    pub doc_rev: u64,
    pub edited_block: Option<usize>,
    pub materialize_hint: Option<usize>,
    pub images: Arc<ImageStore>,
    pub pal: Palette,
    pub theme_idx: usize,
    pub body_font: Font,
    pub mono_font: Font,
    pub size: f32,
    pub line: f32,
    pub content_width: f32,
    pub editing: bool,
    pub overlay_open: bool,
    pub caret: DocPos,
    pub anchor: Option<DocPos>,
    pub search: Option<Arc<SearchIndex>>,   // 按块分组的命中（SearchIndex::block_matches）
    pub search_current: Option<usize>,
    pub search_rev: u64,
    pub renders: Arc<AtomicU32>,
    pub on_action: Box<dyn Fn(DocAction) -> crate::app::Message + 'a>,
}

impl DocWidget<'a> {
    pub fn into_element(self) -> Element<'a, crate::app::Message>;
}

impl Widget<Message, iced::Theme, iced::Renderer> for DocWidget<'_> {
    fn size(&self) -> Size<Length>;                       // Fixed(content_width) × Shrink
    fn layout(&mut self, tree, renderer, limits) -> layout::Node;
    fn update(&mut self, tree, event, layout, cursor, renderer,
              clipboard, shell, viewport: &Rectangle);
    fn draw(&self, tree: &Tree, renderer: &mut iced::Renderer,
            theme: &iced::Theme, defaults: &renderer::Style,
            layout: Layout<'_>, cursor: mouse::Cursor, viewport: &Rectangle);
}
```

`draw` 内部按块分派（src/doc_widget.rs:891-1078）：`BlockContent::Text{shaped,text_rect,marker,checkbox_rect,..}` → `draw_block_chrome` + `draw_shaped_text`；`BlockContent::Image{image,draw_rect,caption,..}` → `draw_cached_image`；`BlockContent::Table(mat)` → `draw_materialized_table` + `draw_table_scrollbar`；`BlockContent::Rule` → 1px `fill_quad`。块的外框由 `bounds.y + prefix_ys[idx]` 与 `cached.height` 给出。

控件与外部唯一交互通道：`on_action: Fn(DocAction) -> Message`（`DocAction` 定义见 src/doc_widget.rs:37-70，含选区、插入、Enter/Tab、删除、移动、格式、表格操作、撤销重做、链接、滚动）。

三条数据通路（改 UI 时不要绕开）：

- **搜索高亮**：`SearchIndex` 按块给命中区间；`DocWidgetState` 在 layout 阶段用 `selection_rects` 算出块内矩形并缓存，`draw` 阶段只 `fill_quad`。文本 shaping 结果与搜索词无关——不要为了高亮再去改 span 颜色。
- **图片**：`ImageStore::probe` 只读文件头（<0.05ms）拿宽高，立刻画出等尺寸占位；真实解码由 `DocAction::RequestImages` → 后台 `ImageJob` 完成，`draw` 只 `ImageStore::get`。任何路径都不允许在 layout/draw 里同步解码。
- **表格**：整表在 `DocWidgetState.tables` 里按 `(doc_rev, 宽度, 字号, 主题)` 缓存；左对齐且不折行的单元格复用测宽那遍的 `Paragraph`。
- **编辑写时复制**：`doc.blocks` 是 `Vec<Arc<Block>>`，改单个块一律用 `doc.block_mut(i)`（内部 `Arc::make_mut`，只克隆那一块），改完调 `doc::apply_inline_edit(doc, i, 字数增量)`；只有增删块这类结构变更才调 `doc::rebuild_metadata`（它重排 id、全量重算字数，别放进每次按键的路径）。
- **滚动预排版**：可见带 ±900px 当帧排版；每帧最多 3 块、2ms 预算向前预排版；块离开可见带 ±4200px 才淘汰。

## 5. 改 UI 时必须知道的三个约束

1. `Palette` 是 `Copy` 值，所有样式闭包按值捕获；新增颜色字段会波及全部四套主题与 `app.rs` 的样式闭包。
2. 正文不是 iced 的 `text`，而是自绘控件 `DocWidget`：改正文外观要动 `draw_block_chrome` / `draw_shaped_text` / `draw_materialized_table`，改外观不影响布局，改间距/字号则会触发全量 `shaping`。
3. 顶栏、侧栏、菜单、状态栏都是每帧重建的普通 iced 组件：在这里加动画或用 `lazy` 需自行验证帧耗时（当前 `view + layout + draw` 中位数 0.10ms、p99 0.8ms，见 PERF_BASELINE.md）。

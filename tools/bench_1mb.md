# 素读 1MB 混合压测样本

本文件由 `tools/gen-bench.mjs` 确定性生成，用于测量读取、解析、表格引擎、首屏排版与滚动的耗时。不要手工编辑。

## 0. 说明

样本包含：中英文混排段落、H1–H6 标题、代码块、20 个复杂表格（GFM 宽表 + HTML rowspan/colspan 表）、本地图片引用、缺失图片与网络图片。

## 1. 章节 1：混排与表格

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

![界面预览](../assets/icon-preview.png)

![设置菜单](../docs/settings.png)

```python
def percentile(values, fraction):
    if not values:
        return 0
    ordered = sorted(values)
    index = round((len(ordered) - 1) * fraction)
    return ordered[index]

print("p50", percentile([3, 5, 8, 13, 21], 0.5))
```

### 1.1 GFM 宽表

|编号|术语|英文对照|权重|备注|P50|P99|最大值|
| :--- | :---: | :--- | ---: | :--- | ---: | ---: | :---: |
| 0100 | 字形缓存0 | glyph cache 0 | 0.10 | 第 0 行 `key=0` 命中 | 1.5 | 9.2 | 是 |
| 0101 | 字形缓存1 | glyph cache 1 | 0.20 | 第 1 行 `key=1` 命中 | 2.2 | 10.2 | 否 |
| 0102 | 字形缓存2 | glyph cache 2 | 0.30 | 第 2 行 `key=2` 命中 | 2.9 | 11.2 | 是 |
| 0103 | 字形缓存3 | glyph cache 3 | 0.40 | 第 3 行 `key=3` 命中 | 3.6 | 12.2 | 否 |
| 0104 | 字形缓存4 | glyph cache 4 | 0.50 | 第 4 行 `key=4` 命中 | 4.3 | 13.2 | 是 |
| 0105 | 字形缓存5 | glyph cache 5 | 0.60 | 第 5 行 `key=5` 命中 | 5.0 | 14.2 | 否 |
| 0106 | 字形缓存6 | glyph cache 6 | 0.70 | 第 6 行 `key=6` 命中 | 5.7 | 15.2 | 是 |
| 0107 | 字形缓存7 | glyph cache 7 | 0.80 | 第 7 行 `key=7` 命中 | 6.4 | 16.2 | 否 |
| 0108 | 字形缓存8 | glyph cache 8 | 0.90 | 第 8 行 `key=8` 命中 | 7.1 | 17.2 | 是 |

- 列表项 A：阅读态快速滚动
- 列表项 B：`code` 与 **加粗**
  - 嵌套项：中文 English 混排

- [ ] 待办：测量首屏
- [x] 已完成：建立基线

> 引用块：性能基线必须可复现，否则优化就成了猜谜。

---

### 2. 章节 2：混排与表格

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

![阅读态](../docs/reading.png)

![矢量图标](../assets/icons/settings.svg)

```js
const frames = [];
requestAnimationFrame(function tick(now) {
  frames.push(now);
  if (frames.length < 240) requestAnimationFrame(tick);
  else console.log("frames", frames.length);
});
```

### 2.1 HTML 合并单元格表

<table>
<thead>
<tr><th rowspan="2">模块</th><th colspan="3">耗时（ms）</th><th rowspan="2">结论</th></tr>
<tr><th>P50</th><th>P99</th><th>最大</th></tr>
</thead>
<tbody>
<tr><td rowspan="1"><strong>阶段 2.0</strong><br><code>fn stage_0()</code></td><td align="right">0.4</td><td align="right">2.1</td><td align="right">5.5</td><td>第 0 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 2.1</strong><br><code>fn stage_1()</code></td><td align="right">0.7</td><td align="right">3.1</td><td align="right">7.5</td><td>第 1 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 2.2</strong><br><code>fn stage_2()</code></td><td align="right">1.0</td><td align="right">4.1</td><td align="right">9.5</td><td>第 2 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 2.3</strong><br><code>fn stage_3()</code></td><td align="right">1.3</td><td align="right">5.1</td><td align="right">11.5</td><td>第 3 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 2.4</strong><br><code>fn stage_4()</code></td><td align="right">1.6</td><td align="right">6.1</td><td align="right">13.5</td><td>第 4 行可接受</td></tr>
</tbody>
</table>

- 列表项 A：阅读态快速滚动
- 列表项 B：`code` 与 **加粗**
  - 嵌套项：中文 English 混排

- [ ] 待办：测量首屏
- [x] 已完成：建立基线

> 引用块：性能基线必须可复现，否则优化就成了猜谜。

---

#### 3. 章节 3：混排与表格

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

![夜间主题](../docs/night.png)

![缺失的本地图片](../assets/does-not-exist.png)

```bash
cargo build --release
SUDU_PROFILE=1 SUDU_PROFILE_LOG=perf.log ./target/release/sudu.exe tools/bench_1mb.md
```

### 3.1 GFM 宽表

|编号|术语|英文对照|权重|备注|P50|P99|最大值|
| :--- | :---: | :--- | ---: | :--- | ---: | ---: | :---: |
| 0300 | 字形缓存0 | glyph cache 0 | 0.10 | 第 0 行 `key=0` 命中 | 1.5 | 9.2 | 是 |
| 0301 | 字形缓存1 | glyph cache 1 | 0.20 | 第 1 行 `key=1` 命中 | 2.2 | 10.2 | 否 |
| 0302 | 字形缓存2 | glyph cache 2 | 0.30 | 第 2 行 `key=2` 命中 | 2.9 | 11.2 | 是 |
| 0303 | 字形缓存3 | glyph cache 3 | 0.40 | 第 3 行 `key=3` 命中 | 3.6 | 12.2 | 否 |
| 0304 | 字形缓存4 | glyph cache 4 | 0.50 | 第 4 行 `key=4` 命中 | 4.3 | 13.2 | 是 |
| 0305 | 字形缓存5 | glyph cache 5 | 0.60 | 第 5 行 `key=5` 命中 | 5.0 | 14.2 | 否 |
| 0306 | 字形缓存6 | glyph cache 6 | 0.70 | 第 6 行 `key=6` 命中 | 5.7 | 15.2 | 是 |
| 0307 | 字形缓存7 | glyph cache 7 | 0.80 | 第 7 行 `key=7` 命中 | 6.4 | 16.2 | 否 |
| 0308 | 字形缓存8 | glyph cache 8 | 0.90 | 第 8 行 `key=8` 命中 | 7.1 | 17.2 | 是 |
| 0309 | 字形缓存9 | glyph cache 9 | 1.00 | 第 9 行 `key=9` 命中 | 7.8 | 18.2 | 否 |
| 0310 | 字形缓存10 | glyph cache 10 | 1.10 | 第 10 行 `key=10` 命中 | 8.5 | 19.2 | 是 |

- 列表项 A：阅读态快速滚动
- 列表项 B：`code` 与 **加粗**
  - 嵌套项：中文 English 混排

- [ ] 待办：测量首屏
- [x] 已完成：建立基线

> 引用块：性能基线必须可复现，否则优化就成了猜谜。

---

##### 4. 章节 4：混排与表格

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

![设置菜单](../docs/settings.png)

![网络图片](https://example.com/bench.png)

```text
plain text block
  keeps leading spaces and wide characters １２３４
  no highlighting is applied on purpose
```

### 4.1 HTML 合并单元格表

<table>
<thead>
<tr><th rowspan="2">模块</th><th colspan="3">耗时（ms）</th><th rowspan="2">结论</th></tr>
<tr><th>P50</th><th>P99</th><th>最大</th></tr>
</thead>
<tbody>
<tr><td rowspan="1"><strong>阶段 4.0</strong><br><code>fn stage_0()</code></td><td align="right">0.4</td><td align="right">2.1</td><td align="right">5.5</td><td>第 0 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 4.1</strong><br><code>fn stage_1()</code></td><td align="right">0.7</td><td align="right">3.1</td><td align="right">7.5</td><td>第 1 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 4.2</strong><br><code>fn stage_2()</code></td><td align="right">1.0</td><td align="right">4.1</td><td align="right">9.5</td><td>第 2 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 4.3</strong><br><code>fn stage_3()</code></td><td align="right">1.3</td><td align="right">5.1</td><td align="right">11.5</td><td>第 3 行可接受</td></tr>
</tbody>
</table>

- 列表项 A：阅读态快速滚动
- 列表项 B：`code` 与 **加粗**
  - 嵌套项：中文 English 混排

- [ ] 待办：测量首屏
- [x] 已完成：建立基线

> 引用块：性能基线必须可复现，否则优化就成了猜谜。

---

###### 5. 章节 5：混排与表格

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

![矢量图标](../assets/icons/settings.svg)

![素读图标](../assets/icon-256.png)

```rust
#[derive(Debug, Clone, Copy)]
struct CacheKey {
    width_q: u16,
    size_q: u16,
    theme: u8,
}

impl CacheKey {
    fn of(width: f32, size: f32, theme: u8) -> Self {
        Self {
            width_q: (width * 2.0).round() as u16,
            size_q: (size * 10.0).round() as u16,
            theme,
        }
    }
}
```

### 5.1 GFM 宽表

|编号|术语|英文对照|权重|备注|P50|P99|最大值|
| :--- | :---: | :--- | ---: | :--- | ---: | ---: | :---: |
| 0500 | 字形缓存0 | glyph cache 0 | 0.10 | 第 0 行 `key=0` 命中 | 1.5 | 9.2 | 是 |
| 0501 | 字形缓存1 | glyph cache 1 | 0.20 | 第 1 行 `key=1` 命中 | 2.2 | 10.2 | 否 |
| 0502 | 字形缓存2 | glyph cache 2 | 0.30 | 第 2 行 `key=2` 命中 | 2.9 | 11.2 | 是 |
| 0503 | 字形缓存3 | glyph cache 3 | 0.40 | 第 3 行 `key=3` 命中 | 3.6 | 12.2 | 否 |
| 0504 | 字形缓存4 | glyph cache 4 | 0.50 | 第 4 行 `key=4` 命中 | 4.3 | 13.2 | 是 |
| 0505 | 字形缓存5 | glyph cache 5 | 0.60 | 第 5 行 `key=5` 命中 | 5.0 | 14.2 | 否 |
| 0506 | 字形缓存6 | glyph cache 6 | 0.70 | 第 6 行 `key=6` 命中 | 5.7 | 15.2 | 是 |
| 0507 | 字形缓存7 | glyph cache 7 | 0.80 | 第 7 行 `key=7` 命中 | 6.4 | 16.2 | 否 |
| 0508 | 字形缓存8 | glyph cache 8 | 0.90 | 第 8 行 `key=8` 命中 | 7.1 | 17.2 | 是 |

- 列表项 A：阅读态快速滚动
- 列表项 B：`code` 与 **加粗**
  - 嵌套项：中文 English 混排

- [ ] 待办：测量首屏
- [x] 已完成：建立基线

> 引用块：性能基线必须可复现，否则优化就成了猜谜。

---

## 6. 章节 6：混排与表格

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

![缺失的本地图片](../assets/does-not-exist.png)

![界面预览](../assets/icon-preview.png)

```python
def percentile(values, fraction):
    if not values:
        return 0
    ordered = sorted(values)
    index = round((len(ordered) - 1) * fraction)
    return ordered[index]

print("p50", percentile([3, 5, 8, 13, 21], 0.5))
```

### 6.1 HTML 合并单元格表

<table>
<thead>
<tr><th rowspan="2">模块</th><th colspan="3">耗时（ms）</th><th rowspan="2">结论</th></tr>
<tr><th>P50</th><th>P99</th><th>最大</th></tr>
</thead>
<tbody>
<tr><td rowspan="1"><strong>阶段 6.0</strong><br><code>fn stage_0()</code></td><td align="right">0.4</td><td align="right">2.1</td><td align="right">5.5</td><td>第 0 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 6.1</strong><br><code>fn stage_1()</code></td><td align="right">0.7</td><td align="right">3.1</td><td align="right">7.5</td><td>第 1 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 6.2</strong><br><code>fn stage_2()</code></td><td align="right">1.0</td><td align="right">4.1</td><td align="right">9.5</td><td>第 2 行可接受</td></tr>
</tbody>
</table>

- 列表项 A：阅读态快速滚动
- 列表项 B：`code` 与 **加粗**
  - 嵌套项：中文 English 混排

- [ ] 待办：测量首屏
- [x] 已完成：建立基线

> 引用块：性能基线必须可复现，否则优化就成了猜谜。

---

### 7. 章节 7：混排与表格

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

![网络图片](https://example.com/bench.png)

![阅读态](../docs/reading.png)

```js
const frames = [];
requestAnimationFrame(function tick(now) {
  frames.push(now);
  if (frames.length < 240) requestAnimationFrame(tick);
  else console.log("frames", frames.length);
});
```

### 7.1 GFM 宽表

|编号|术语|英文对照|权重|备注|P50|P99|最大值|
| :--- | :---: | :--- | ---: | :--- | ---: | ---: | :---: |
| 0700 | 字形缓存0 | glyph cache 0 | 0.10 | 第 0 行 `key=0` 命中 | 1.5 | 9.2 | 是 |
| 0701 | 字形缓存1 | glyph cache 1 | 0.20 | 第 1 行 `key=1` 命中 | 2.2 | 10.2 | 否 |
| 0702 | 字形缓存2 | glyph cache 2 | 0.30 | 第 2 行 `key=2` 命中 | 2.9 | 11.2 | 是 |
| 0703 | 字形缓存3 | glyph cache 3 | 0.40 | 第 3 行 `key=3` 命中 | 3.6 | 12.2 | 否 |
| 0704 | 字形缓存4 | glyph cache 4 | 0.50 | 第 4 行 `key=4` 命中 | 4.3 | 13.2 | 是 |
| 0705 | 字形缓存5 | glyph cache 5 | 0.60 | 第 5 行 `key=5` 命中 | 5.0 | 14.2 | 否 |
| 0706 | 字形缓存6 | glyph cache 6 | 0.70 | 第 6 行 `key=6` 命中 | 5.7 | 15.2 | 是 |
| 0707 | 字形缓存7 | glyph cache 7 | 0.80 | 第 7 行 `key=7` 命中 | 6.4 | 16.2 | 否 |
| 0708 | 字形缓存8 | glyph cache 8 | 0.90 | 第 8 行 `key=8` 命中 | 7.1 | 17.2 | 是 |
| 0709 | 字形缓存9 | glyph cache 9 | 1.00 | 第 9 行 `key=9` 命中 | 7.8 | 18.2 | 否 |
| 0710 | 字形缓存10 | glyph cache 10 | 1.10 | 第 10 行 `key=10` 命中 | 8.5 | 19.2 | 是 |

- 列表项 A：阅读态快速滚动
- 列表项 B：`code` 与 **加粗**
  - 嵌套项：中文 English 混排

- [ ] 待办：测量首屏
- [x] 已完成：建立基线

> 引用块：性能基线必须可复现，否则优化就成了猜谜。

---

#### 8. 章节 8：混排与表格

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

![素读图标](../assets/icon-256.png)

![夜间主题](../docs/night.png)

```bash
cargo build --release
SUDU_PROFILE=1 SUDU_PROFILE_LOG=perf.log ./target/release/sudu.exe tools/bench_1mb.md
```

### 8.1 HTML 合并单元格表

<table>
<thead>
<tr><th rowspan="2">模块</th><th colspan="3">耗时（ms）</th><th rowspan="2">结论</th></tr>
<tr><th>P50</th><th>P99</th><th>最大</th></tr>
</thead>
<tbody>
<tr><td rowspan="1"><strong>阶段 8.0</strong><br><code>fn stage_0()</code></td><td align="right">0.4</td><td align="right">2.1</td><td align="right">5.5</td><td>第 0 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 8.1</strong><br><code>fn stage_1()</code></td><td align="right">0.7</td><td align="right">3.1</td><td align="right">7.5</td><td>第 1 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 8.2</strong><br><code>fn stage_2()</code></td><td align="right">1.0</td><td align="right">4.1</td><td align="right">9.5</td><td>第 2 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 8.3</strong><br><code>fn stage_3()</code></td><td align="right">1.3</td><td align="right">5.1</td><td align="right">11.5</td><td>第 3 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 8.4</strong><br><code>fn stage_4()</code></td><td align="right">1.6</td><td align="right">6.1</td><td align="right">13.5</td><td>第 4 行可接受</td></tr>
</tbody>
</table>

- 列表项 A：阅读态快速滚动
- 列表项 B：`code` 与 **加粗**
  - 嵌套项：中文 English 混排

- [ ] 待办：测量首屏
- [x] 已完成：建立基线

> 引用块：性能基线必须可复现，否则优化就成了猜谜。

---

##### 9. 章节 9：混排与表格

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

![界面预览](../assets/icon-preview.png)

![设置菜单](../docs/settings.png)

```text
plain text block
  keeps leading spaces and wide characters １２３４
  no highlighting is applied on purpose
```

### 9.1 GFM 宽表

|编号|术语|英文对照|权重|备注|P50|P99|最大值|
| :--- | :---: | :--- | ---: | :--- | ---: | ---: | :---: |
| 0900 | 字形缓存0 | glyph cache 0 | 0.10 | 第 0 行 `key=0` 命中 | 1.5 | 9.2 | 是 |
| 0901 | 字形缓存1 | glyph cache 1 | 0.20 | 第 1 行 `key=1` 命中 | 2.2 | 10.2 | 否 |
| 0902 | 字形缓存2 | glyph cache 2 | 0.30 | 第 2 行 `key=2` 命中 | 2.9 | 11.2 | 是 |
| 0903 | 字形缓存3 | glyph cache 3 | 0.40 | 第 3 行 `key=3` 命中 | 3.6 | 12.2 | 否 |
| 0904 | 字形缓存4 | glyph cache 4 | 0.50 | 第 4 行 `key=4` 命中 | 4.3 | 13.2 | 是 |
| 0905 | 字形缓存5 | glyph cache 5 | 0.60 | 第 5 行 `key=5` 命中 | 5.0 | 14.2 | 否 |
| 0906 | 字形缓存6 | glyph cache 6 | 0.70 | 第 6 行 `key=6` 命中 | 5.7 | 15.2 | 是 |
| 0907 | 字形缓存7 | glyph cache 7 | 0.80 | 第 7 行 `key=7` 命中 | 6.4 | 16.2 | 否 |
| 0908 | 字形缓存8 | glyph cache 8 | 0.90 | 第 8 行 `key=8` 命中 | 7.1 | 17.2 | 是 |

- 列表项 A：阅读态快速滚动
- 列表项 B：`code` 与 **加粗**
  - 嵌套项：中文 English 混排

- [ ] 待办：测量首屏
- [x] 已完成：建立基线

> 引用块：性能基线必须可复现，否则优化就成了猜谜。

---

###### 10. 章节 10：混排与表格

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

![阅读态](../docs/reading.png)

![矢量图标](../assets/icons/settings.svg)

```rust
#[derive(Debug, Clone, Copy)]
struct CacheKey {
    width_q: u16,
    size_q: u16,
    theme: u8,
}

impl CacheKey {
    fn of(width: f32, size: f32, theme: u8) -> Self {
        Self {
            width_q: (width * 2.0).round() as u16,
            size_q: (size * 10.0).round() as u16,
            theme,
        }
    }
}
```

### 10.1 HTML 合并单元格表

<table>
<thead>
<tr><th rowspan="2">模块</th><th colspan="3">耗时（ms）</th><th rowspan="2">结论</th></tr>
<tr><th>P50</th><th>P99</th><th>最大</th></tr>
</thead>
<tbody>
<tr><td rowspan="1"><strong>阶段 10.0</strong><br><code>fn stage_0()</code></td><td align="right">0.4</td><td align="right">2.1</td><td align="right">5.5</td><td>第 0 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 10.1</strong><br><code>fn stage_1()</code></td><td align="right">0.7</td><td align="right">3.1</td><td align="right">7.5</td><td>第 1 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 10.2</strong><br><code>fn stage_2()</code></td><td align="right">1.0</td><td align="right">4.1</td><td align="right">9.5</td><td>第 2 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 10.3</strong><br><code>fn stage_3()</code></td><td align="right">1.3</td><td align="right">5.1</td><td align="right">11.5</td><td>第 3 行可接受</td></tr>
</tbody>
</table>

- 列表项 A：阅读态快速滚动
- 列表项 B：`code` 与 **加粗**
  - 嵌套项：中文 English 混排

- [ ] 待办：测量首屏
- [x] 已完成：建立基线

> 引用块：性能基线必须可复现，否则优化就成了猜谜。

---

## 11. 章节 11：混排与表格

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

![夜间主题](../docs/night.png)

![缺失的本地图片](../assets/does-not-exist.png)

```python
def percentile(values, fraction):
    if not values:
        return 0
    ordered = sorted(values)
    index = round((len(ordered) - 1) * fraction)
    return ordered[index]

print("p50", percentile([3, 5, 8, 13, 21], 0.5))
```

### 11.1 GFM 宽表

|编号|术语|英文对照|权重|备注|P50|P99|最大值|
| :--- | :---: | :--- | ---: | :--- | ---: | ---: | :---: |
| 1100 | 字形缓存0 | glyph cache 0 | 0.10 | 第 0 行 `key=0` 命中 | 1.5 | 9.2 | 是 |
| 1101 | 字形缓存1 | glyph cache 1 | 0.20 | 第 1 行 `key=1` 命中 | 2.2 | 10.2 | 否 |
| 1102 | 字形缓存2 | glyph cache 2 | 0.30 | 第 2 行 `key=2` 命中 | 2.9 | 11.2 | 是 |
| 1103 | 字形缓存3 | glyph cache 3 | 0.40 | 第 3 行 `key=3` 命中 | 3.6 | 12.2 | 否 |
| 1104 | 字形缓存4 | glyph cache 4 | 0.50 | 第 4 行 `key=4` 命中 | 4.3 | 13.2 | 是 |
| 1105 | 字形缓存5 | glyph cache 5 | 0.60 | 第 5 行 `key=5` 命中 | 5.0 | 14.2 | 否 |
| 1106 | 字形缓存6 | glyph cache 6 | 0.70 | 第 6 行 `key=6` 命中 | 5.7 | 15.2 | 是 |
| 1107 | 字形缓存7 | glyph cache 7 | 0.80 | 第 7 行 `key=7` 命中 | 6.4 | 16.2 | 否 |
| 1108 | 字形缓存8 | glyph cache 8 | 0.90 | 第 8 行 `key=8` 命中 | 7.1 | 17.2 | 是 |
| 1109 | 字形缓存9 | glyph cache 9 | 1.00 | 第 9 行 `key=9` 命中 | 7.8 | 18.2 | 否 |
| 1110 | 字形缓存10 | glyph cache 10 | 1.10 | 第 10 行 `key=10` 命中 | 8.5 | 19.2 | 是 |

- 列表项 A：阅读态快速滚动
- 列表项 B：`code` 与 **加粗**
  - 嵌套项：中文 English 混排

- [ ] 待办：测量首屏
- [x] 已完成：建立基线

> 引用块：性能基线必须可复现，否则优化就成了猜谜。

---

### 12. 章节 12：混排与表格

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

![设置菜单](../docs/settings.png)

![网络图片](https://example.com/bench.png)

```js
const frames = [];
requestAnimationFrame(function tick(now) {
  frames.push(now);
  if (frames.length < 240) requestAnimationFrame(tick);
  else console.log("frames", frames.length);
});
```

### 12.1 HTML 合并单元格表

<table>
<thead>
<tr><th rowspan="2">模块</th><th colspan="3">耗时（ms）</th><th rowspan="2">结论</th></tr>
<tr><th>P50</th><th>P99</th><th>最大</th></tr>
</thead>
<tbody>
<tr><td rowspan="1"><strong>阶段 12.0</strong><br><code>fn stage_0()</code></td><td align="right">0.4</td><td align="right">2.1</td><td align="right">5.5</td><td>第 0 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 12.1</strong><br><code>fn stage_1()</code></td><td align="right">0.7</td><td align="right">3.1</td><td align="right">7.5</td><td>第 1 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 12.2</strong><br><code>fn stage_2()</code></td><td align="right">1.0</td><td align="right">4.1</td><td align="right">9.5</td><td>第 2 行可接受</td></tr>
</tbody>
</table>

- 列表项 A：阅读态快速滚动
- 列表项 B：`code` 与 **加粗**
  - 嵌套项：中文 English 混排

- [ ] 待办：测量首屏
- [x] 已完成：建立基线

> 引用块：性能基线必须可复现，否则优化就成了猜谜。

---

#### 13. 章节 13：混排与表格

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

![矢量图标](../assets/icons/settings.svg)

![素读图标](../assets/icon-256.png)

```bash
cargo build --release
SUDU_PROFILE=1 SUDU_PROFILE_LOG=perf.log ./target/release/sudu.exe tools/bench_1mb.md
```

### 13.1 GFM 宽表

|编号|术语|英文对照|权重|备注|P50|P99|最大值|
| :--- | :---: | :--- | ---: | :--- | ---: | ---: | :---: |
| 1300 | 字形缓存0 | glyph cache 0 | 0.10 | 第 0 行 `key=0` 命中 | 1.5 | 9.2 | 是 |
| 1301 | 字形缓存1 | glyph cache 1 | 0.20 | 第 1 行 `key=1` 命中 | 2.2 | 10.2 | 否 |
| 1302 | 字形缓存2 | glyph cache 2 | 0.30 | 第 2 行 `key=2` 命中 | 2.9 | 11.2 | 是 |
| 1303 | 字形缓存3 | glyph cache 3 | 0.40 | 第 3 行 `key=3` 命中 | 3.6 | 12.2 | 否 |
| 1304 | 字形缓存4 | glyph cache 4 | 0.50 | 第 4 行 `key=4` 命中 | 4.3 | 13.2 | 是 |
| 1305 | 字形缓存5 | glyph cache 5 | 0.60 | 第 5 行 `key=5` 命中 | 5.0 | 14.2 | 否 |
| 1306 | 字形缓存6 | glyph cache 6 | 0.70 | 第 6 行 `key=6` 命中 | 5.7 | 15.2 | 是 |
| 1307 | 字形缓存7 | glyph cache 7 | 0.80 | 第 7 行 `key=7` 命中 | 6.4 | 16.2 | 否 |
| 1308 | 字形缓存8 | glyph cache 8 | 0.90 | 第 8 行 `key=8` 命中 | 7.1 | 17.2 | 是 |

- 列表项 A：阅读态快速滚动
- 列表项 B：`code` 与 **加粗**
  - 嵌套项：中文 English 混排

- [ ] 待办：测量首屏
- [x] 已完成：建立基线

> 引用块：性能基线必须可复现，否则优化就成了猜谜。

---

##### 14. 章节 14：混排与表格

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

![缺失的本地图片](../assets/does-not-exist.png)

![界面预览](../assets/icon-preview.png)

```text
plain text block
  keeps leading spaces and wide characters １２３４
  no highlighting is applied on purpose
```

### 14.1 HTML 合并单元格表

<table>
<thead>
<tr><th rowspan="2">模块</th><th colspan="3">耗时（ms）</th><th rowspan="2">结论</th></tr>
<tr><th>P50</th><th>P99</th><th>最大</th></tr>
</thead>
<tbody>
<tr><td rowspan="1"><strong>阶段 14.0</strong><br><code>fn stage_0()</code></td><td align="right">0.4</td><td align="right">2.1</td><td align="right">5.5</td><td>第 0 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 14.1</strong><br><code>fn stage_1()</code></td><td align="right">0.7</td><td align="right">3.1</td><td align="right">7.5</td><td>第 1 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 14.2</strong><br><code>fn stage_2()</code></td><td align="right">1.0</td><td align="right">4.1</td><td align="right">9.5</td><td>第 2 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 14.3</strong><br><code>fn stage_3()</code></td><td align="right">1.3</td><td align="right">5.1</td><td align="right">11.5</td><td>第 3 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 14.4</strong><br><code>fn stage_4()</code></td><td align="right">1.6</td><td align="right">6.1</td><td align="right">13.5</td><td>第 4 行可接受</td></tr>
</tbody>
</table>

- 列表项 A：阅读态快速滚动
- 列表项 B：`code` 与 **加粗**
  - 嵌套项：中文 English 混排

- [ ] 待办：测量首屏
- [x] 已完成：建立基线

> 引用块：性能基线必须可复现，否则优化就成了猜谜。

---

###### 15. 章节 15：混排与表格

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

![网络图片](https://example.com/bench.png)

![阅读态](../docs/reading.png)

```rust
#[derive(Debug, Clone, Copy)]
struct CacheKey {
    width_q: u16,
    size_q: u16,
    theme: u8,
}

impl CacheKey {
    fn of(width: f32, size: f32, theme: u8) -> Self {
        Self {
            width_q: (width * 2.0).round() as u16,
            size_q: (size * 10.0).round() as u16,
            theme,
        }
    }
}
```

### 15.1 GFM 宽表

|编号|术语|英文对照|权重|备注|P50|P99|最大值|
| :--- | :---: | :--- | ---: | :--- | ---: | ---: | :---: |
| 1500 | 字形缓存0 | glyph cache 0 | 0.10 | 第 0 行 `key=0` 命中 | 1.5 | 9.2 | 是 |
| 1501 | 字形缓存1 | glyph cache 1 | 0.20 | 第 1 行 `key=1` 命中 | 2.2 | 10.2 | 否 |
| 1502 | 字形缓存2 | glyph cache 2 | 0.30 | 第 2 行 `key=2` 命中 | 2.9 | 11.2 | 是 |
| 1503 | 字形缓存3 | glyph cache 3 | 0.40 | 第 3 行 `key=3` 命中 | 3.6 | 12.2 | 否 |
| 1504 | 字形缓存4 | glyph cache 4 | 0.50 | 第 4 行 `key=4` 命中 | 4.3 | 13.2 | 是 |
| 1505 | 字形缓存5 | glyph cache 5 | 0.60 | 第 5 行 `key=5` 命中 | 5.0 | 14.2 | 否 |
| 1506 | 字形缓存6 | glyph cache 6 | 0.70 | 第 6 行 `key=6` 命中 | 5.7 | 15.2 | 是 |
| 1507 | 字形缓存7 | glyph cache 7 | 0.80 | 第 7 行 `key=7` 命中 | 6.4 | 16.2 | 否 |
| 1508 | 字形缓存8 | glyph cache 8 | 0.90 | 第 8 行 `key=8` 命中 | 7.1 | 17.2 | 是 |
| 1509 | 字形缓存9 | glyph cache 9 | 1.00 | 第 9 行 `key=9` 命中 | 7.8 | 18.2 | 否 |
| 1510 | 字形缓存10 | glyph cache 10 | 1.10 | 第 10 行 `key=10` 命中 | 8.5 | 19.2 | 是 |

- 列表项 A：阅读态快速滚动
- 列表项 B：`code` 与 **加粗**
  - 嵌套项：中文 English 混排

- [ ] 待办：测量首屏
- [x] 已完成：建立基线

> 引用块：性能基线必须可复现，否则优化就成了猜谜。

---

## 16. 章节 16：混排与表格

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

![素读图标](../assets/icon-256.png)

![夜间主题](../docs/night.png)

```python
def percentile(values, fraction):
    if not values:
        return 0
    ordered = sorted(values)
    index = round((len(ordered) - 1) * fraction)
    return ordered[index]

print("p50", percentile([3, 5, 8, 13, 21], 0.5))
```

### 16.1 HTML 合并单元格表

<table>
<thead>
<tr><th rowspan="2">模块</th><th colspan="3">耗时（ms）</th><th rowspan="2">结论</th></tr>
<tr><th>P50</th><th>P99</th><th>最大</th></tr>
</thead>
<tbody>
<tr><td rowspan="1"><strong>阶段 16.0</strong><br><code>fn stage_0()</code></td><td align="right">0.4</td><td align="right">2.1</td><td align="right">5.5</td><td>第 0 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 16.1</strong><br><code>fn stage_1()</code></td><td align="right">0.7</td><td align="right">3.1</td><td align="right">7.5</td><td>第 1 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 16.2</strong><br><code>fn stage_2()</code></td><td align="right">1.0</td><td align="right">4.1</td><td align="right">9.5</td><td>第 2 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 16.3</strong><br><code>fn stage_3()</code></td><td align="right">1.3</td><td align="right">5.1</td><td align="right">11.5</td><td>第 3 行可接受</td></tr>
</tbody>
</table>

- 列表项 A：阅读态快速滚动
- 列表项 B：`code` 与 **加粗**
  - 嵌套项：中文 English 混排

- [ ] 待办：测量首屏
- [x] 已完成：建立基线

> 引用块：性能基线必须可复现，否则优化就成了猜谜。

---

### 17. 章节 17：混排与表格

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

![界面预览](../assets/icon-preview.png)

![设置菜单](../docs/settings.png)

```js
const frames = [];
requestAnimationFrame(function tick(now) {
  frames.push(now);
  if (frames.length < 240) requestAnimationFrame(tick);
  else console.log("frames", frames.length);
});
```

### 17.1 GFM 宽表

|编号|术语|英文对照|权重|备注|P50|P99|最大值|
| :--- | :---: | :--- | ---: | :--- | ---: | ---: | :---: |
| 1700 | 字形缓存0 | glyph cache 0 | 0.10 | 第 0 行 `key=0` 命中 | 1.5 | 9.2 | 是 |
| 1701 | 字形缓存1 | glyph cache 1 | 0.20 | 第 1 行 `key=1` 命中 | 2.2 | 10.2 | 否 |
| 1702 | 字形缓存2 | glyph cache 2 | 0.30 | 第 2 行 `key=2` 命中 | 2.9 | 11.2 | 是 |
| 1703 | 字形缓存3 | glyph cache 3 | 0.40 | 第 3 行 `key=3` 命中 | 3.6 | 12.2 | 否 |
| 1704 | 字形缓存4 | glyph cache 4 | 0.50 | 第 4 行 `key=4` 命中 | 4.3 | 13.2 | 是 |
| 1705 | 字形缓存5 | glyph cache 5 | 0.60 | 第 5 行 `key=5` 命中 | 5.0 | 14.2 | 否 |
| 1706 | 字形缓存6 | glyph cache 6 | 0.70 | 第 6 行 `key=6` 命中 | 5.7 | 15.2 | 是 |
| 1707 | 字形缓存7 | glyph cache 7 | 0.80 | 第 7 行 `key=7` 命中 | 6.4 | 16.2 | 否 |
| 1708 | 字形缓存8 | glyph cache 8 | 0.90 | 第 8 行 `key=8` 命中 | 7.1 | 17.2 | 是 |

- 列表项 A：阅读态快速滚动
- 列表项 B：`code` 与 **加粗**
  - 嵌套项：中文 English 混排

- [ ] 待办：测量首屏
- [x] 已完成：建立基线

> 引用块：性能基线必须可复现，否则优化就成了猜谜。

---

#### 18. 章节 18：混排与表格

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

![阅读态](../docs/reading.png)

![矢量图标](../assets/icons/settings.svg)

```bash
cargo build --release
SUDU_PROFILE=1 SUDU_PROFILE_LOG=perf.log ./target/release/sudu.exe tools/bench_1mb.md
```

### 18.1 HTML 合并单元格表

<table>
<thead>
<tr><th rowspan="2">模块</th><th colspan="3">耗时（ms）</th><th rowspan="2">结论</th></tr>
<tr><th>P50</th><th>P99</th><th>最大</th></tr>
</thead>
<tbody>
<tr><td rowspan="1"><strong>阶段 18.0</strong><br><code>fn stage_0()</code></td><td align="right">0.4</td><td align="right">2.1</td><td align="right">5.5</td><td>第 0 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 18.1</strong><br><code>fn stage_1()</code></td><td align="right">0.7</td><td align="right">3.1</td><td align="right">7.5</td><td>第 1 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 18.2</strong><br><code>fn stage_2()</code></td><td align="right">1.0</td><td align="right">4.1</td><td align="right">9.5</td><td>第 2 行可接受</td></tr>
</tbody>
</table>

- 列表项 A：阅读态快速滚动
- 列表项 B：`code` 与 **加粗**
  - 嵌套项：中文 English 混排

- [ ] 待办：测量首屏
- [x] 已完成：建立基线

> 引用块：性能基线必须可复现，否则优化就成了猜谜。

---

##### 19. 章节 19：混排与表格

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

![夜间主题](../docs/night.png)

![缺失的本地图片](../assets/does-not-exist.png)

```text
plain text block
  keeps leading spaces and wide characters １２３４
  no highlighting is applied on purpose
```

### 19.1 GFM 宽表

|编号|术语|英文对照|权重|备注|P50|P99|最大值|
| :--- | :---: | :--- | ---: | :--- | ---: | ---: | :---: |
| 1900 | 字形缓存0 | glyph cache 0 | 0.10 | 第 0 行 `key=0` 命中 | 1.5 | 9.2 | 是 |
| 1901 | 字形缓存1 | glyph cache 1 | 0.20 | 第 1 行 `key=1` 命中 | 2.2 | 10.2 | 否 |
| 1902 | 字形缓存2 | glyph cache 2 | 0.30 | 第 2 行 `key=2` 命中 | 2.9 | 11.2 | 是 |
| 1903 | 字形缓存3 | glyph cache 3 | 0.40 | 第 3 行 `key=3` 命中 | 3.6 | 12.2 | 否 |
| 1904 | 字形缓存4 | glyph cache 4 | 0.50 | 第 4 行 `key=4` 命中 | 4.3 | 13.2 | 是 |
| 1905 | 字形缓存5 | glyph cache 5 | 0.60 | 第 5 行 `key=5` 命中 | 5.0 | 14.2 | 否 |
| 1906 | 字形缓存6 | glyph cache 6 | 0.70 | 第 6 行 `key=6` 命中 | 5.7 | 15.2 | 是 |
| 1907 | 字形缓存7 | glyph cache 7 | 0.80 | 第 7 行 `key=7` 命中 | 6.4 | 16.2 | 否 |
| 1908 | 字形缓存8 | glyph cache 8 | 0.90 | 第 8 行 `key=8` 命中 | 7.1 | 17.2 | 是 |
| 1909 | 字形缓存9 | glyph cache 9 | 1.00 | 第 9 行 `key=9` 命中 | 7.8 | 18.2 | 否 |
| 1910 | 字形缓存10 | glyph cache 10 | 1.10 | 第 10 行 `key=10` 命中 | 8.5 | 19.2 | 是 |

- 列表项 A：阅读态快速滚动
- 列表项 B：`code` 与 **加粗**
  - 嵌套项：中文 English 混排

- [ ] 待办：测量首屏
- [x] 已完成：建立基线

> 引用块：性能基线必须可复现，否则优化就成了猜谜。

---

###### 20. 章节 20：混排与表格

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

![设置菜单](../docs/settings.png)

![网络图片](https://example.com/bench.png)

```rust
#[derive(Debug, Clone, Copy)]
struct CacheKey {
    width_q: u16,
    size_q: u16,
    theme: u8,
}

impl CacheKey {
    fn of(width: f32, size: f32, theme: u8) -> Self {
        Self {
            width_q: (width * 2.0).round() as u16,
            size_q: (size * 10.0).round() as u16,
            theme,
        }
    }
}
```

### 20.1 HTML 合并单元格表

<table>
<thead>
<tr><th rowspan="2">模块</th><th colspan="3">耗时（ms）</th><th rowspan="2">结论</th></tr>
<tr><th>P50</th><th>P99</th><th>最大</th></tr>
</thead>
<tbody>
<tr><td rowspan="1"><strong>阶段 20.0</strong><br><code>fn stage_0()</code></td><td align="right">0.4</td><td align="right">2.1</td><td align="right">5.5</td><td>第 0 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 20.1</strong><br><code>fn stage_1()</code></td><td align="right">0.7</td><td align="right">3.1</td><td align="right">7.5</td><td>第 1 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 20.2</strong><br><code>fn stage_2()</code></td><td align="right">1.0</td><td align="right">4.1</td><td align="right">9.5</td><td>第 2 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 20.3</strong><br><code>fn stage_3()</code></td><td align="right">1.3</td><td align="right">5.1</td><td align="right">11.5</td><td>第 3 行可接受</td></tr>
<tr><td rowspan="1"><strong>阶段 20.4</strong><br><code>fn stage_4()</code></td><td align="right">1.6</td><td align="right">6.1</td><td align="right">13.5</td><td>第 4 行可接受</td></tr>
</tbody>
</table>

- 列表项 A：阅读态快速滚动
- 列表项 B：`code` 与 **加粗**
  - 嵌套项：中文 English 混排

- [ ] 待办：测量首屏
- [x] 已完成：建立基线

> 引用块：性能基线必须可复现，否则优化就成了猜谜。

---

## 附录：长文填充

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.

图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.

混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。

虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.

Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.

表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.

Another paragraph with `code pipes \| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.


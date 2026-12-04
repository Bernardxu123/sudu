import { writeFileSync } from "node:fs";

const out = process.argv[2] || "tools/bench_1mb.md";
const target = Number(process.argv[3] || 1048576);

const zh = [
  "阅读器的性能问题很少来自语法着色，更多来自布局与字形的重复计算：同一段文字在一次滚动里可能被 shaping 三到四次。",
  "中英文混排时，断行必须同时考虑汉字边界与西文单词边界，行宽变化会把整段缓存全部作废。",
  "表格是压力的集中点：列宽分配要先量一遍无约束宽度，再按最终列宽重新 shaping 一遍，这意味着一格里有两份排版结果。",
  "滚动路径上任何一次字符串拼接都会被放大到每一帧，尤其是把整段拼接为纯文本用于查找的高亮切分。",
  "虚拟化只解决“不可见内容不排版”，却不解决“可见内容重复排版”，后者往往才是掉帧的主因。",
  "字号与行高的小数缩放会让宽度量取结果抖动，从而绕过缓存键，造成看起来毫无原因的重复 layout。",
  "图片解码应当离开主线程，因为一个 4000×3000 的照片解码可以轻松吃掉一帧预算的四分之三。",
  "测量先于优化：没有基线的改动只是把瓶颈换了个位置，然后在别处制造新的卡顿。",
  "字体回退链越长，单次 shaping 的成本越高；系统字体扫描本身就是启动阶段的一大笔固定开销。",
  "行内公式、脚注、任务列表这些“小特性”会让块结构变复杂，进而让增量布局的判定条件难以收敛。",
  "主题切换应当只影响颜色，不应让整篇文档的字形缓存失效，否则一次换肤等于一次全量排版。",
  "当文档达到一兆字节，按块索引的前缀和数组本身也会成为一次可观的内存写入。",
  "搜索的高亮被烘焙进段落里，这意味着搜索状态一变，所有可见段落都要重新 shaping。",
  "拖选与命中测试需要把像素坐标映射回字符偏移，二分查找写错时的表现通常不是崩溃，而是错位。",
  "窗口缩放会同时改变内容宽度与行数，最稳妥的做法是节流到 resize 结束后再重排一次。",
];

const en = [
  "A reader that re-shapes every visible paragraph on each frame will drop frames long before the GPU becomes the bottleneck.",
  "Text shaping is deterministic but not free: it walks the grapheme clusters, consults the font fallback chain, and caches nothing across calls.",
  "Column width allocation is a two-pass problem: first you measure unbounded intrinsic widths, then you re-shape against the final column width.",
  "Virtualization only removes work for off-screen blocks; the visible band is still re-laid out whenever the cache key changes.",
  "Decoding a large photograph on the UI thread burns a frame budget that no amount of GPU parallelism can win back.",
  "Measure first: an optimization without a baseline usually moves the bottleneck rather than removing it.",
  "Font fallback chains make shaping more expensive per grapheme, and scanning the system font directory is a fixed startup cost.",
  "Small features - task lists, footnotes, inline code - complicate block structure and make incremental layout harder to prove correct.",
  "Switching a theme should only change colors; invalidating the glyph cache turns a repaint into a full re-layout.",
  "At one megabyte, maintaining a prefix-sum array of block heights is itself a measurable memory write.",
  "Search highlights are baked into the shaped paragraph, so every keystroke re-shapes the whole visible band.",
  "Selection hit testing maps pixels back to byte offsets; a wrong binary search shows up as a misplaced caret, not a crash.",
  "Throttle resize to the end of the gesture, then re-layout once, instead of fighting the OS frame by frame.",
  "The cheapest optimization here is usually an early return keyed on a cheap cache fingerprint.",
  "Keep the hot path allocation-free: one String per span per frame is already a megabyte of churn per second.",
];

const mixed = [
  "混合段落：中文叙述 followed by an English clause, 数字 0123456789, 标点：，。；：？！「」『』（）【】—— 以及 `inline code` 与 **加粗**、*斜体*、~~删除线~~。",
  "Reference: [Rust](https://www.rust-lang.org/) and [iced](https://github.com/iced-rs/iced) are linked here so the parser must build link runs.",
  "Another paragraph with `code pipes \\| escaped` and a footnote-looking marker [^1] that the parser treats as literal text.",
];

function mixedPara(index) {
  const a = zh[index % zh.length];
  const b = en[(index * 7 + 3) % en.length];
  const c = mixed[index % mixed.length];
  return `${a}${b}\n\n${c}\n\n`;
}

function gfmTable(index) {
  const cols = ["编号", "术语", "英文对照", "权重", "备注", "P50", "P99", "最大值"];
  const align = [" :--- ", " :---: ", " :--- ", " ---: ", " :--- ", " ---: ", " ---: ", " :---: "];
  const rows = 8 + (index % 4);
  let body = `|${cols.join("|")}|\n|${align.join("|")}|\n`;
  for (let r = 0; r < rows; r += 1) {
    const n = String(index * 100 + r).padStart(4, "0");
    body += `| ${n} | 字形缓存${r} | glyph cache ${r} | ${(0.1 * (r + 1)).toFixed(2)} | 第 ${r} 行 \`key=${r}\` 命中 | ${(1.5 + r * 0.7).toFixed(1)} | ${(9.2 + r).toFixed(1)} | ${r % 2 === 0 ? "是" : "否"} |\n`;
  }
  return body;
}

function htmlTable(index) {
  const rows = 3 + (index % 3);
  let body = `<table>\n<thead>\n<tr><th rowspan="2">模块</th><th colspan="3">耗时（ms）</th><th rowspan="2">结论</th></tr>\n<tr><th>P50</th><th>P99</th><th>最大</th></tr>\n</thead>\n<tbody>\n`;
  for (let r = 0; r < rows; r += 1) {
    body += `<tr><td rowspan="1"><strong>阶段 ${index}.${r}</strong><br><code>fn stage_${r}()</code></td><td align="right">${(0.4 + r * 0.3).toFixed(1)}</td><td align="right">${(2.1 + r).toFixed(1)}</td><td align="right">${(5.5 + r * 2).toFixed(1)}</td><td>第 ${r} 行可接受</td></tr>\n`;
  }
  if (index % 2 === 1) {
    body += `<tr><td colspan="2">跨列合并 · colspan="2"</td><td>3.3</td><td>跨行示例</td><td rowspan="2">合并单元格需要 rowspan 高度分配</td></tr>\n<tr><td>补充</td><td>4.0</td><td>4.4</td><td>6.0</td></tr>\n`;
  }
  body += `</tbody>\n</table>\n\n`;
  return body;
}

const code = [
  ["rust", `#[derive(Debug, Clone, Copy)]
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
}`],
  ["python", `def percentile(values, fraction):
    if not values:
        return 0
    ordered = sorted(values)
    index = round((len(ordered) - 1) * fraction)
    return ordered[index]

print("p50", percentile([3, 5, 8, 13, 21], 0.5))`],
  ["js", `const frames = [];
requestAnimationFrame(function tick(now) {
  frames.push(now);
  if (frames.length < 240) requestAnimationFrame(tick);
  else console.log("frames", frames.length);
});`],
  ["bash", `cargo build --release
SUDU_PROFILE=1 SUDU_PROFILE_LOG=perf.log ./target/release/sudu.exe tools/bench_1mb.md`],
  ["text", `plain text block
  keeps leading spaces and wide characters １２３４
  no highlighting is applied on purpose`],
];

function codeBlock(index) {
  const [lang, source] = code[index % code.length];
  return "```" + lang + "\n" + source + "\n```\n\n";
}

const images = [
  "![素读图标](../assets/icon-256.png)",
  "![界面预览](../assets/icon-preview.png)",
  "![阅读态](../docs/reading.png)",
  "![夜间主题](../docs/night.png)",
  "![设置菜单](../docs/settings.png)",
  "![矢量图标](../assets/icons/settings.svg)",
  "![缺失的本地图片](../assets/does-not-exist.png)",
  "![网络图片](https://example.com/bench.png)",
];

let text = "# 素读 1MB 混合压测样本\n\n";
text += "本文件由 `tools/gen-bench.mjs` 确定性生成，用于测量读取、解析、表格引擎、首屏排版与滚动的耗时。不要手工编辑。\n\n";
text += "## 0. 说明\n\n";
text += "样本包含：中英文混排段落、H1–H6 标题、代码块、20 个复杂表格（GFM 宽表 + HTML rowspan/colspan 表）、本地图片引用、缺失图片与网络图片。\n\n";

for (let s = 1; s <= 20; s += 1) {
  const level = s % 5 === 1 ? 2 : s % 5 === 2 ? 3 : s % 5 === 3 ? 4 : s % 5 === 4 ? 5 : 6;
  text += `${"#".repeat(level)} ${s}. 章节 ${s}：混排与表格\n\n`;
  for (let p = 0; p < 2; p += 1) {
    text += mixedPara(s * 10 + p);
  }
  text += images[s % images.length] + "\n\n";
  text += images[(s + 3) % images.length] + "\n\n";
  text += codeBlock(s);
  if (s % 2 === 1) {
    text += `### ${s}.1 GFM 宽表\n\n`;
    text += gfmTable(s);
    text += "\n";
  } else {
    text += `### ${s}.1 HTML 合并单元格表\n\n`;
    text += htmlTable(s);
  }
  text += "- 列表项 A：阅读态快速滚动\n- 列表项 B：`code` 与 **加粗**\n  - 嵌套项：中文 English 混排\n";
  text += "\n- [ ] 待办：测量首屏\n- [x] 已完成：建立基线\n\n";
  text += "> 引用块：性能基线必须可复现，否则优化就成了猜谜。\n\n";
  text += "---\n\n";
}

text += "## 附录：长文填充\n\n";
let filler = 1;
while (Buffer.byteLength(text, "utf8") < target) {
  text += mixedPara(filler * 13 + 7);
  filler += 1;
}

writeFileSync(out, text);
console.log(`${out} ${Buffer.byteLength(text, "utf8")} bytes, ${filler - 1} filler paragraphs`);

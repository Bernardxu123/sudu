use std::cell::Cell;
use std::collections::HashMap;
use std::fs::File;
use std::io::Write;
use std::sync::atomic::{AtomicBool, AtomicU32, AtomicU64, AtomicU8, Ordering};
use std::sync::{Mutex, OnceLock};
use std::time::{Duration, Instant};

const UNKNOWN: u8 = 0;
const OFF: u8 = 1;
const ON: u8 = 2;

static STATE: AtomicU8 = AtomicU8::new(UNKNOWN);
static AUTO: AtomicU8 = AtomicU8::new(UNKNOWN);
static START: OnceLock<Instant> = OnceLock::new();
static SINK: OnceLock<Option<Mutex<File>>> = OnceLock::new();

static SCROLL_AT_NS: AtomicU64 = AtomicU64::new(u64::MAX);
static OPENED: AtomicBool = AtomicBool::new(false);
static VIEWED: AtomicBool = AtomicBool::new(false);
static PRESENTED: AtomicBool = AtomicBool::new(false);

static TABLE_PARSE_NS: AtomicU64 = AtomicU64::new(0);
static TABLE_PARSE_N: AtomicU32 = AtomicU32::new(0);
static TABLE_RENDER_NS: AtomicU64 = AtomicU64::new(0);
static TABLE_RENDER_N: AtomicU32 = AtomicU32::new(0);
static TEXT_SHAPE_NS: AtomicU64 = AtomicU64::new(0);
static TEXT_SHAPE_N: AtomicU32 = AtomicU32::new(0);
static IMAGE_NS: AtomicU64 = AtomicU64::new(0);
static IMAGE_N: AtomicU32 = AtomicU32::new(0);
static FIND_NS: AtomicU64 = AtomicU64::new(0);
static FIND_N: AtomicU32 = AtomicU32::new(0);
static PARSE_NS: AtomicU64 = AtomicU64::new(0);
static PARSE_N: AtomicU32 = AtomicU32::new(0);
static BLOCK_RENDERS: OnceLock<Mutex<HashMap<usize, u32>>> = OnceLock::new();

const SCROLL_WINDOW_NS: u64 = 200_000_000;

thread_local! {
    static FRAME: Cell<Option<Instant>> = const { Cell::new(None) };
    static LAST_PRESENT: Cell<Option<Instant>> = const { Cell::new(None) };
    static EDIT_AT: Cell<Option<Instant>> = const { Cell::new(None) };
}

#[derive(Clone, Copy)]
pub enum Bucket {
    TableParse,
    TableRender,
    TextShape,
    ImageDecode,
    Find,
    DocParse,
}

pub struct Span(Option<Instant>);

#[inline]
pub fn on() -> bool {
    match STATE.load(Ordering::Relaxed) {
        ON => true,
        OFF => false,
        _ => resolve(),
    }
}

#[inline]
pub fn auto() -> bool {
    match AUTO.load(Ordering::Relaxed) {
        ON => true,
        OFF => false,
        _ => resolve_auto(),
    }
}

#[cold]
fn resolve() -> bool {
    let enabled = std::env::var_os("SUDU_PROFILE").is_some_and(|value| value != "0");
    STATE.store(if enabled { ON } else { OFF }, Ordering::Relaxed);
    if enabled {
        if std::env::var_os("SUDU_PROFILE_LOG").is_none() {
            emit(format_args!(
                "[prof] set SUDU_PROFILE_LOG=<path> to capture this output in a file"
            ));
        }
        emit(format_args!(
            "[prof] start pid={} exe={}",
            std::process::id(),
            std::env::current_exe()
                .map(|p| p.display().to_string())
                .unwrap_or_default()
        ));
    }
    enabled
}

#[cold]
fn resolve_auto() -> bool {
    let enabled = std::env::var_os("SUDU_PROFILE_AUTO").is_some_and(|value| value != "0");
    AUTO.store(if enabled { ON } else { OFF }, Ordering::Relaxed);
    enabled
}

pub fn init() {
    let _ = START.set(Instant::now());
    let enabled = std::env::var_os("SUDU_PROFILE").is_some_and(|value| value != "0")
        || std::env::var_os("SUDU_PROFILE_BENCH").is_some_and(|value| value != "0");
    STATE.store(if enabled { ON } else { OFF }, Ordering::Relaxed);
    if enabled {
        let auto = std::env::var_os("SUDU_PROFILE_AUTO").is_some_and(|value| value != "0");
        AUTO.store(if auto { ON } else { OFF }, Ordering::Relaxed);
        emit(format_args!(
            "[prof] start pid={} auto={}",
            std::process::id(),
            auto
        ));
    }
}

#[inline]
pub fn start_instant() -> Instant {
    *START.get_or_init(Instant::now)
}

pub fn elapsed_ms() -> f64 {
    start_instant().elapsed().as_secs_f64() * 1000.0
}

#[inline]
fn now_ns() -> u64 {
    start_instant().elapsed().as_nanos() as u64
}

fn sink() -> &'static Option<Mutex<File>> {
    SINK.get_or_init(|| {
        let path = std::env::var_os("SUDU_PROFILE_LOG")?;
        let file = std::fs::OpenOptions::new()
            .create(true)
            .write(true)
            .truncate(true)
            .open(path)
            .ok()?;
        Some(Mutex::new(file))
    })
}

pub fn emit(args: std::fmt::Arguments<'_>) {
    match sink() {
        Some(file) => {
            if let Ok(mut file) = file.lock() {
                let _ = writeln!(file, "{args}");
                let _ = file.flush();
            }
        }
        None => {
            let _ = writeln!(std::io::stdout().lock(), "{args}");
        }
    }
}

pub fn mark(label: &str, detail: &str) {
    if !on() {
        return;
    }
    emit(format_args!(
        "[prof] t={:9.3}ms  {:24}  {}",
        elapsed_ms(),
        label,
        detail
    ));
}

pub fn window_opened() {
    if !on() || OPENED.swap(true, Ordering::Relaxed) {
        return;
    }
    mark("window.opened", "winit window created");
}

pub fn first_view() {
    if !on() || VIEWED.swap(true, Ordering::Relaxed) {
        return;
    }
    mark("app.view#1", "renderer + font system ready");
}

pub fn present_at(at: Instant) {
    if !on() {
        return;
    }
    let since = at
        .saturating_duration_since(start_instant())
        .as_secs_f64()
        * 1000.0;
    if !PRESENTED.swap(true, Ordering::Relaxed) {
        mark(
            "window.first_redraw",
            &format!("TTFF={since:.3}ms (event timestamp)"),
        );
    }
    LAST_PRESENT.with(|cell| {
        if let Some(previous) = cell.replace(Some(at)) {
            if in_scroll_window() {
                push_us(&PRESENT_US, at.saturating_duration_since(previous));
            }
        }
    });
}

#[inline]
pub fn span() -> Span {
    Span(if on() { Some(Instant::now()) } else { None })
}

impl Span {
    #[inline]
    pub fn active(&self) -> bool {
        self.0.is_some()
    }

    #[inline]
    pub fn elapsed(&self) -> Option<Duration> {
        self.0.map(|start| start.elapsed())
    }
}

pub fn report(label: &str, span: &Span, detail: &str) {
    let Some(start) = span.0 else {
        return;
    };
    emit(format_args!(
        "[prof] t={:9.3}ms  {:24}  {:8.3}ms  {}",
        elapsed_ms(),
        label,
        start.elapsed().as_secs_f64() * 1000.0,
        detail
    ));
}

#[inline]
pub fn scroll_input() {
    if on() {
        SCROLL_AT_NS.store(now_ns(), Ordering::Relaxed);
    }
}

fn in_scroll_window() -> bool {
    let at = SCROLL_AT_NS.load(Ordering::Relaxed);
    at != u64::MAX && now_ns().saturating_sub(at) < SCROLL_WINDOW_NS
}

#[inline]
pub fn frame_begin() {
    if !on() {
        return;
    }
    let now = Instant::now();
    EDIT_AT.with(|cell| {
        if let Some(start) = cell.get() {
            push_us(&EDIT_WAIT_US, now.saturating_duration_since(start));
        }
    });
    FRAME.with(|cell| cell.set(Some(now)));
}

pub fn frame_end() {
    if !on() {
        return;
    }
    let mut editing = false;
    EDIT_AT.with(|cell| {
        if let Some(start) = cell.take() {
            editing = true;
            push_us(&EDIT_US, start.elapsed());
        }
    });
    let Some(start) = FRAME.with(|cell| cell.take()) else {
        return;
    };
    let elapsed = start.elapsed();
    push_us(&FRAME_US, elapsed);
    if editing {
        push_us(&EDIT_FRAME_US, elapsed);
    }
    if in_scroll_window() {
        push_us(&SCROLL_FRAME_US, elapsed);
    }
}

#[inline]
pub fn edit_input() {
    if on() {
        EDIT_AT.with(|cell| cell.set(Some(Instant::now())));
    }
}

#[inline]
pub fn edit_pending() -> bool {
    on() && EDIT_AT.with(|cell| cell.get().is_some())
}

fn push_us(slot: &'static OnceLock<Mutex<Vec<u32>>>, elapsed: Duration) {
    let list = slot.get_or_init(|| Mutex::new(Vec::with_capacity(4096)));
    if let Ok(mut list) = list.lock() {
        if list.len() < 200_000 {
            list.push(elapsed.as_micros().min(u32::MAX as u128) as u32);
        }
    }
}

pub fn add(bucket: Bucket, elapsed: Duration, extra: u64) {
    if !on() {
        return;
    }
    let nanos = elapsed.as_nanos().min(u64::MAX as u128) as u64;
    let (ns, count) = match bucket {
        Bucket::TableParse => (&TABLE_PARSE_NS, &TABLE_PARSE_N),
        Bucket::TableRender => (&TABLE_RENDER_NS, &TABLE_RENDER_N),
        Bucket::TextShape => (&TEXT_SHAPE_NS, &TEXT_SHAPE_N),
        Bucket::ImageDecode => (&IMAGE_NS, &IMAGE_N),
        Bucket::Find => (&FIND_NS, &FIND_N),
        Bucket::DocParse => (&PARSE_NS, &PARSE_N),
    };
    ns.fetch_add(nanos, Ordering::Relaxed);
    count.fetch_add(extra.max(1).min(u32::MAX as u64) as u32, Ordering::Relaxed);
}

pub fn count_block_render(block: usize) {
    if !on() {
        return;
    }
    let map = BLOCK_RENDERS.get_or_init(|| Mutex::new(HashMap::new()));
    if let Ok(mut map) = map.lock() {
        *map.entry(block).or_insert(0) += 1;
    }
}

fn percentile(sorted: &[u32], fraction: f64) -> u32 {
    if sorted.is_empty() {
        return 0;
    }
    let index = (((sorted.len() - 1) as f64) * fraction).round() as usize;
    sorted[index.min(sorted.len() - 1)]
}

fn summarize(slot: &'static OnceLock<Mutex<Vec<u32>>>) -> (usize, u32, u32, u32) {
    let Some(list) = slot.get() else {
        return (0, 0, 0, 0);
    };
    let Ok(list) = list.lock() else {
        return (0, 0, 0, 0);
    };
    let mut values = list.clone();
    values.sort_unstable();
    (
        values.len(),
        percentile(&values, 0.5),
        percentile(&values, 0.99),
        values.last().copied().unwrap_or(0),
    )
}

pub fn report_frames() {
    if !on() {
        return;
    }
    paint("frames.view+layout+draw", &FRAME_US);
    paint("frames.scroll", &SCROLL_FRAME_US);
    paint("frame_interval", &PRESENT_US);
    paint("frames.edit_keystroke", &EDIT_US);
    paint("frames.edit_wait", &EDIT_WAIT_US);
    paint("frames.edit_frame", &EDIT_FRAME_US);
    if let Some(map) = BLOCK_RENDERS.get() {
        if let Ok(map) = map.lock() {
            let mut top: Vec<(usize, u32)> = map.iter().map(|(k, v)| (*k, *v)).collect();
            top.sort_by_key(|(_, count)| std::cmp::Reverse(*count));
            let summary: Vec<String> = top
                .iter()
                .take(6)
                .map(|(block, count)| format!("block{block}={count}"))
                .collect();
            let total: u32 = top.iter().map(|(_, count)| *count).sum();
            emit(format_args!(
                "[prof] stat   table.re-render            n={total:6}  top: {}",
                summary.join(" ")
            ));
        }
    }
    let agg = |name: &str, ns: &AtomicU64, n: &AtomicU32| {
        let count = n.load(Ordering::Relaxed);
        if count == 0 {
            return;
        }
        let total = ns.load(Ordering::Relaxed) as f64 / 1_000_000.0;
        emit(format_args!(
            "[prof] agg    {:22}  n={:6}  total={:9.3}ms  avg={:8.3}ms",
            name,
            count,
            total,
            total / count as f64
        ));
    };
    agg("doc.parse", &PARSE_NS, &PARSE_N);
    agg("table.parse", &TABLE_PARSE_NS, &TABLE_PARSE_N);
    agg("table.render", &TABLE_RENDER_NS, &TABLE_RENDER_N);
    agg("text.shape", &TEXT_SHAPE_NS, &TEXT_SHAPE_N);
    agg("image.decode", &IMAGE_NS, &IMAGE_N);
    agg("find", &FIND_NS, &FIND_N);
}

fn paint(name: &str, slot: &'static OnceLock<Mutex<Vec<u32>>>) {
    let (count, p50, p99, max) = summarize(slot);
    if count == 0 {
        return;
    }
    emit(format_args!(
        "[prof] stat   {:24}  n={:6}  p50={:7.2}ms  p99={:7.2}ms  max={:7.2}ms",
        name,
        count,
        p50 as f64 / 1000.0,
        p99 as f64 / 1000.0,
        max as f64 / 1000.0
    ));
}

static FRAME_US: OnceLock<Mutex<Vec<u32>>> = OnceLock::new();
static SCROLL_FRAME_US: OnceLock<Mutex<Vec<u32>>> = OnceLock::new();
static PRESENT_US: OnceLock<Mutex<Vec<u32>>> = OnceLock::new();
static EDIT_US: OnceLock<Mutex<Vec<u32>>> = OnceLock::new();
static EDIT_WAIT_US: OnceLock<Mutex<Vec<u32>>> = OnceLock::new();
static EDIT_FRAME_US: OnceLock<Mutex<Vec<u32>>> = OnceLock::new();

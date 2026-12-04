use crate::doc::resolve_image_path;
use iced::widget::{image as iced_image, svg as iced_svg};
use std::collections::{HashMap, VecDeque};
use std::io::Read;
use std::path::{Path, PathBuf};
use std::sync::{Arc, Mutex};

const CACHE_LIMIT: usize = 64;
const HEADER_BYTES: usize = 64 * 1024;
const FALLBACK_DIMS: ImageDims = ImageDims {
    width: 800,
    height: 450,
};

#[derive(Clone)]
pub enum CachedImage {
    Raster {
        handle: iced_image::Handle,
        width: u32,
        height: u32,
    },
    Svg {
        handle: iced_svg::Handle,
        width: u32,
        height: u32,
    },
}

impl CachedImage {
    pub fn dims(&self) -> ImageDims {
        match self {
            CachedImage::Raster { width, height, .. } | CachedImage::Svg { width, height, .. } => {
                ImageDims {
                    width: *width,
                    height: *height,
                }
            }
        }
    }
}

#[derive(Clone, Copy, Debug)]
pub struct ImageDims {
    pub width: u32,
    pub height: u32,
}

pub struct Probe {
    pub key: String,
    pub dims: ImageDims,
    pub missing: Option<String>,
    pub ready: bool,
}

pub struct ImageJob {
    store: Arc<Mutex<Store>>,
    key: String,
    path: Option<PathBuf>,
    target_width: u32,
    svg: bool,
}

struct Slot {
    path: Option<PathBuf>,
    dims: ImageDims,
    svg: bool,
    missing: Option<String>,
    requested: bool,
    ready: Option<CachedImage>,
}

#[derive(Default)]
struct Store {
    slots: HashMap<String, Slot>,
    order: VecDeque<String>,
}

impl Store {
    fn touch(&mut self, key: &str) {
        if let Some(position) = self.order.iter().position(|item| item == key) {
            self.order.remove(position);
        }
        self.order.push_back(String::from(key));
        while self.order.len() > CACHE_LIMIT {
            if let Some(evicted) = self.order.pop_front() {
                if let Some(slot) = self.slots.get_mut(&evicted) {
                    slot.ready = None;
                    slot.requested = false;
                }
            }
        }
    }
}

#[derive(Clone, Default)]
pub struct ImageStore {
    inner: Arc<Mutex<Store>>,
}

impl ImageStore {
    pub fn new() -> Self {
        Self::default()
    }

    pub fn clear(&self) {
        if let Ok(mut store) = self.inner.lock() {
            store.slots.clear();
            store.order.clear();
        }
    }

    pub fn probe(&self, src: &str, doc_path: Option<&Path>, alt: &str) -> Probe {
        let resolved = resolve_image_path(src, doc_path);
        let key = resolved
            .as_ref()
            .map(|path| path.to_string_lossy().into_owned())
            .unwrap_or_else(|| format!("remote:{src}"));
        {
            if let Ok(store) = self.inner.lock() {
                if let Some(slot) = store.slots.get(&key) {
                    return Probe {
                        key,
                        dims: slot.dims,
                        missing: slot.missing.clone(),
                        ready: slot.ready.is_some(),
                    };
                }
            }
        }
        let (dims, missing, svg) = probe_file(src, resolved.as_deref(), alt);
        if let Ok(mut store) = self.inner.lock() {
            store.slots.entry(key.clone()).or_insert(Slot {
                path: resolved,
                dims,
                svg,
                missing: missing.clone(),
                requested: false,
                ready: None,
            });
        }
        Probe {
            key,
            dims,
            missing,
            ready: false,
        }
    }

    pub fn request(&self, key: &str, target_width: u32) -> Option<ImageJob> {
        let mut store = self.inner.lock().ok()?;
        let slot = store.slots.get_mut(key)?;
        if slot.ready.is_some() || slot.requested || slot.missing.is_some() {
            return None;
        }
        slot.requested = true;
        Some(ImageJob {
            store: self.inner.clone(),
            key: String::from(key),
            path: slot.path.clone(),
            target_width: target_width.max(64),
            svg: slot.svg,
        })
    }

    pub fn get(&self, key: &str) -> Option<CachedImage> {
        let mut store = self.inner.lock().ok()?;
        let image = store.slots.get(key)?.ready.clone()?;
        store.touch(key);
        Some(image)
    }
}

impl ImageJob {
    pub fn run(self) {
        let span = crate::prof::span();
        let decoded = decode(&self.path, self.target_width, self.svg);
        if let Some(elapsed) = span.elapsed() {
            crate::prof::add(crate::prof::Bucket::ImageDecode, elapsed, 1);
            crate::prof::report(
                "image.decode",
                &span,
                &format!(
                    "key={} target_w={} ok={}",
                    self.key,
                    self.target_width,
                    decoded.is_some()
                ),
            );
        }
        let Ok(mut store) = self.store.lock() else {
            return;
        };
        let failed = decoded.is_none();
        if let Some(slot) = store.slots.get_mut(&self.key) {
            slot.requested = false;
            match decoded {
                Some(image) => {
                    slot.dims = image.dims();
                    slot.ready = Some(image);
                }
                None => {
                    if slot.missing.is_none() {
                        slot.missing = Some(String::from("[图片：无法解码]"));
                    }
                }
            }
        }
        if failed {
            store.slots.remove(&self.key);
        }
        store.touch(&self.key);
    }
}

fn probe_file(src: &str, path: Option<&Path>, alt: &str) -> (ImageDims, Option<String>, bool) {
    let label = alt.trim();
    let with_label = |suffix: &str| {
        if label.is_empty() {
            format!("[图片{suffix}]")
        } else {
            format!("[图片：{label}{suffix}]")
        }
    };
    let Some(path) = path else {
        let lower = src.trim().to_ascii_lowercase();
        if lower.starts_with("http://") || lower.starts_with("https://") {
            return (FALLBACK_DIMS, Some(with_label("（网络图片）")), false);
        }
        return (FALLBACK_DIMS, Some(with_label("")), false);
    };
    let ext = path
        .extension()
        .and_then(|extension| extension.to_str())
        .map(|value| value.to_ascii_lowercase())
        .unwrap_or_default();
    if ext == "svg" {
        return (svg_dims(path).unwrap_or(FALLBACK_DIMS), None, true);
    }
    match read_header(path) {
        Ok(bytes) => match image_dims(&bytes) {
            Some(dims) => (dims, None, false),
            None => (FALLBACK_DIMS, None, false),
        },
        Err(_) => (FALLBACK_DIMS, Some(with_label("（未找到）")), false),
    }
}

fn read_header(path: &Path) -> std::io::Result<Vec<u8>> {
    let mut file = std::fs::File::open(path)?;
    let size = file
        .metadata()
        .map(|meta| (meta.len() as usize).min(HEADER_BYTES))
        .unwrap_or(HEADER_BYTES);
    let mut buffer = vec![0u8; size.max(64)];
    let read = file.read(&mut buffer)?;
    buffer.truncate(read);
    Ok(buffer)
}

fn svg_dims(path: &Path) -> Option<ImageDims> {
    let bytes = read_header(path).ok()?;
    let (width, height) = parse_svg_dimensions(&bytes)?;
    Some(ImageDims { width, height })
}

fn image_dims(bytes: &[u8]) -> Option<ImageDims> {
    if bytes.len() >= 24 && bytes.starts_with(b"\x89PNG\r\n\x1a\n") {
        let width = u32::from_be_bytes(bytes[16..20].try_into().ok()?);
        let height = u32::from_be_bytes(bytes[20..24].try_into().ok()?);
        return positive(width, height);
    }
    if bytes.len() >= 10 && (bytes.starts_with(b"GIF87a") || bytes.starts_with(b"GIF89a")) {
        let width = u16::from_le_bytes(bytes[6..8].try_into().ok()?) as u32;
        let height = u16::from_le_bytes(bytes[8..10].try_into().ok()?) as u32;
        return positive(width, height);
    }
    if bytes.len() >= 26 && bytes.starts_with(b"BM") {
        let width = i32::from_le_bytes(bytes[18..22].try_into().ok()?);
        let height = i32::from_le_bytes(bytes[22..26].try_into().ok()?);
        return positive(width.unsigned_abs(), height.unsigned_abs());
    }
    if bytes.len() >= 30 && bytes.starts_with(b"RIFF") && &bytes[8..12] == b"WEBP" {
        return webp_dims(bytes);
    }
    if bytes.len() >= 4 && bytes.starts_with(&[0xFF, 0xD8]) {
        return jpeg_dims(bytes);
    }
    None
}

fn webp_dims(bytes: &[u8]) -> Option<ImageDims> {
    match &bytes[12..16] {
        b"VP8 " if bytes.len() >= 30 => {
            let width = u16::from_le_bytes(bytes[26..28].try_into().ok()?) as u32 & 0x3fff;
            let height = u16::from_le_bytes(bytes[28..30].try_into().ok()?) as u32 & 0x3fff;
            positive(width, height)
        }
        b"VP8L" if bytes.len() >= 25 => {
            let bits = u32::from_le_bytes(bytes[21..25].try_into().ok()?);
            positive((bits & 0x3fff) + 1, ((bits >> 14) & 0x3fff) + 1)
        }
        b"VP8X" if bytes.len() >= 30 => {
            let width = 1 + u32::from_le_bytes([bytes[24], bytes[25], bytes[26], 0]);
            let height = 1 + u32::from_le_bytes([bytes[27], bytes[28], bytes[29], 0]);
            positive(width, height)
        }
        _ => None,
    }
}

fn jpeg_dims(bytes: &[u8]) -> Option<ImageDims> {
    let mut index = 2usize;
    while index + 9 < bytes.len() {
        if bytes[index] != 0xFF {
            index += 1;
            continue;
        }
        let marker = bytes[index + 1];
        if (0xC0..=0xCF).contains(&marker)
            && marker != 0xC4
            && marker != 0xC8
            && marker != 0xCC
        {
            let height = u16::from_be_bytes(bytes[index + 5..index + 7].try_into().ok()?) as u32;
            let width = u16::from_be_bytes(bytes[index + 7..index + 9].try_into().ok()?) as u32;
            return positive(width, height);
        }
        let length = u16::from_be_bytes(bytes[index + 2..index + 4].try_into().ok()?) as usize;
        if length < 2 {
            return None;
        }
        index += 2 + length;
    }
    None
}

fn positive(width: u32, height: u32) -> Option<ImageDims> {
    (width > 0 && height > 0).then_some(ImageDims { width, height })
}

fn decode(path: &Option<PathBuf>, target_width: u32, svg: bool) -> Option<CachedImage> {
    let path = path.as_ref()?;
    let bytes = std::fs::read(path).ok()?;
    if svg {
        let (width, height) = parse_svg_dimensions(&bytes).unwrap_or((320, 200));
        return Some(CachedImage::Svg {
            handle: iced_svg::Handle::from_memory(bytes),
            width: width.max(1),
            height: height.max(1),
        });
    }
    let image = image::load_from_memory(&bytes).ok()?;
    let (source_w, source_h) = (image.width().max(1), image.height().max(1));
    let scale = (target_width as f32 / source_w as f32).clamp(0.05, 1.0);
    let target_h = ((source_h as f32 * scale).round() as u32).max(1);
    let image = if scale < 0.999 {
        image.thumbnail(target_width.max(1), target_h)
    } else {
        image
    };
    let rgba = image.to_rgba8();
    let (width, height) = rgba.dimensions();
    if width == 0 || height == 0 {
        return None;
    }
    Some(CachedImage::Raster {
        handle: iced_image::Handle::from_rgba(width, height, rgba.into_raw()),
        width,
        height,
    })
}

fn parse_svg_dimensions(bytes: &[u8]) -> Option<(u32, u32)> {
    let head = std::str::from_utf8(&bytes[..bytes.len().min(2048)]).ok()?;
    let start = head.find("<svg")?;
    let end = head[start..].find('>')?;
    let tag = &head[start..start + end];
    let width = extract_svg_num(tag, "width");
    let height = extract_svg_num(tag, "height");
    if let (Some(width), Some(height)) = (width, height) {
        return Some((width.max(16), height.max(16)));
    }
    if let Some(view_box) = extract_svg_attr(tag, "viewBox") {
        let numbers: Vec<f32> = view_box
            .split(|c: char| c.is_whitespace() || c == ',')
            .filter(|value| !value.is_empty())
            .filter_map(|value| value.parse::<f32>().ok())
            .collect();
        if numbers.len() == 4 && numbers[2] > 0.0 && numbers[3] > 0.0 {
            return Some((numbers[2].round() as u32, numbers[3].round() as u32));
        }
    }
    None
}

fn extract_svg_attr<'a>(tag: &'a str, attr: &str) -> Option<&'a str> {
    let needle = format!("{attr}=");
    let pos = tag.find(&needle)?;
    let rest = tag[pos + needle.len()..].trim_start();
    let quote = rest.as_bytes().first().copied()?;
    if quote == b'"' || quote == b'\'' {
        let inner = &rest[1..];
        let end = inner.find(quote as char)?;
        Some(&inner[..end])
    } else {
        None
    }
}

fn extract_svg_num(tag: &str, attr: &str) -> Option<u32> {
    let value = extract_svg_attr(tag, attr)?;
    let digits: String = value
        .trim()
        .chars()
        .take_while(|c| c.is_ascii_digit() || *c == '.')
        .collect();
    digits.parse::<f32>().ok().map(|value| value.round() as u32)
}

#[cfg(test)]
mod tests {
    use super::*;

    fn bench_doc() -> PathBuf {
        PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("tools/bench_1mb.md")
    }

    #[test]
    fn probe_reads_png_header_without_decoding() {
        let store = ImageStore::new();
        let probe = store.probe("../assets/icon-256.png", Some(&bench_doc()), "图标");
        assert_eq!(probe.dims.width, 256);
        assert_eq!(probe.dims.height, 256);
        assert!(probe.missing.is_none());
        assert!(!probe.ready);
    }

    #[test]
    fn missing_and_remote_images_fall_back_to_labels() {
        let store = ImageStore::new();
        let missing = store.probe("../assets/no-such-file.png", Some(&bench_doc()), "图");
        assert!(missing.missing.is_some());
        assert!(store.request(&missing.key, 640).is_none());
        let remote = store.probe("https://example.com/a.png", Some(&bench_doc()), "网图");
        assert!(remote.missing.as_deref().unwrap_or_default().contains("网络图片"));
    }

    #[test]
    fn job_decodes_and_downscales_into_cache() {
        let store = ImageStore::new();
        let doc_path = PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("README.md");
        let probe = store.probe("assets/icon-256.png", Some(&doc_path), "图标");
        let job = store.request(&probe.key, 128).expect("job");
        job.run();
        let image = store.get(&probe.key).expect("decoded");
        match image {
            CachedImage::Raster { width, height, .. } => {
                assert!(width <= 128 && height <= 128, "{width}x{height}");
            }
            _ => panic!("expected raster"),
        }
    }
}

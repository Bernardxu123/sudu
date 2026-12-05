use iced::advanced::graphics::text::font_system;
use iced::font::{Family, Weight};
use iced::Font;
use std::borrow::Cow;
use std::collections::{HashMap, HashSet};
use std::ffi::OsStr;
use std::io::{Read, Seek, SeekFrom};
use std::path::{Path, PathBuf};
use std::sync::{Mutex, OnceLock};

pub const BODY_CANDIDATES: &[&str] = &[
    "Microsoft YaHei UI",
    "MiSans",
    "HarmonyOS Sans SC",
    "PingFang SC",
    "Source Han Sans SC",
    "Noto Sans CJK SC",
    "Segoe UI",
];

pub const CODE_CANDIDATES: &[&str] = &[
    "Consolas",
    "OpenMono",
    "OpenMono Nerd",
    "Cascadia Mono",
    "Cascadia Code",
    "JetBrains Mono",
    "Fira Code",
    "Sarasa Mono SC",
];

pub struct Catalog {
    pub body: Vec<String>,
    pub code: Vec<String>,
}

struct ExternalFont {
    family: String,
    monospaced: bool,
    path: PathBuf,
}

impl Catalog {
    pub fn scan() -> Catalog {
        let installed = installed_families();
        let mut body = pick_available(BODY_CANDIDATES, &installed);
        let mut code = pick_available(CODE_CANDIDATES, &installed);
        for font in external_fonts() {
            if font.monospaced {
                push_unique(&mut code, font.family);
            } else {
                push_unique(&mut body, font.family);
            }
        }
        Catalog { body, code }
    }
}

fn push_unique(list: &mut Vec<String>, value: String) {
    if !list.iter().any(|item| item.eq_ignore_ascii_case(&value)) {
        list.push(value);
    }
}

fn pick_available(candidates: &[&str], installed: &HashSet<String>) -> Vec<String> {
    candidates
        .iter()
        .filter(|name| installed.contains(&name.to_ascii_lowercase()))
        .map(|name| (*name).to_string())
        .collect()
}

fn installed_families() -> HashSet<String> {
    let mut out = HashSet::new();
    if let Ok(mut guard) = font_system().write() {
        for face in guard.raw().db().faces() {
            for (family, _) in &face.families {
                out.insert(family.to_lowercase());
            }
        }
    }
    out
}

pub fn external_dir() -> Option<PathBuf> {
    let exe = std::env::current_exe().ok()?;
    Some(exe.parent()?.join("fonts"))
}

fn external_fonts() -> Vec<ExternalFont> {
    let Some(dir) = external_dir() else {
        return Vec::new();
    };
    if !dir.is_dir() {
        return Vec::new();
    }
    let Ok(entries) = std::fs::read_dir(&dir) else {
        return Vec::new();
    };
    let mut out = Vec::new();
    for entry in entries.flatten() {
        let path = entry.path();
        if !is_font_file(&path) {
            continue;
        }
        if let Some((family, monospaced)) = read_face(&path) {
            out.push(ExternalFont {
                family,
                monospaced,
                path,
            });
        }
    }
    out.sort_by_key(|font| font.family.to_lowercase());
    out
}

fn is_font_file(path: &Path) -> bool {
    path.extension()
        .and_then(OsStr::to_str)
        .map(|ext| ext.eq_ignore_ascii_case("ttf") || ext.eq_ignore_ascii_case("otf"))
        .unwrap_or(false)
}

pub fn startup_fonts(session: &crate::session::Session) -> Vec<Vec<u8>> {
    let wanted: Vec<&str> = [session.body_font.as_deref(), session.code_font.as_deref()]
        .into_iter()
        .flatten()
        .collect();
    if wanted.is_empty() {
        return Vec::new();
    }
    let Some(dir) = external_dir() else {
        return Vec::new();
    };
    if !dir.is_dir() {
        return Vec::new();
    }
    let mut loaded: Vec<String> = Vec::new();
    let mut bytes = Vec::new();
    for font in external_fonts() {
        if loaded.iter().any(|item| item.eq_ignore_ascii_case(&font.family)) {
            continue;
        }
        if !wanted.iter().any(|name| name.eq_ignore_ascii_case(&font.family)) {
            continue;
        }
        if let Ok(data) = std::fs::read(&font.path) {
            loaded.push(font.family.clone());
            bytes.push(data);
        }
    }
    bytes
}

pub fn load_external(family: &str) -> bool {
    static LOADED: OnceLock<Mutex<HashSet<PathBuf>>> = OnceLock::new();
    let loaded = LOADED.get_or_init(|| Mutex::new(HashSet::new()));
    let Some(font) = external_fonts()
        .into_iter()
        .find(|font| font.family.eq_ignore_ascii_case(family))
    else {
        return false;
    };
    if loaded.lock().map(|set| set.contains(&font.path)).unwrap_or(false) {
        return true;
    }
    let Ok(bytes) = std::fs::read(&font.path) else {
        return false;
    };
    let Ok(mut guard) = font_system().write() else {
        return false;
    };
    guard.load_font(Cow::Owned(bytes));
    drop(guard);
    if let Ok(mut set) = loaded.lock() {
        set.insert(font.path);
    }
    true
}

pub fn is_external_family(family: &str) -> bool {
    external_fonts()
        .iter()
        .any(|font| font.family.eq_ignore_ascii_case(family))
}

pub fn font(family: &str, weight: Weight, style: iced::font::Style) -> Font {
    Font {
        family: Family::Name(intern(family)),
        weight,
        style,
        ..Font::DEFAULT
    }
}

pub fn intern(name: &str) -> &'static str {
    static INTERNED: OnceLock<Mutex<HashMap<String, &'static str>>> = OnceLock::new();
    let cache = INTERNED.get_or_init(|| Mutex::new(HashMap::new()));
    if let Ok(map) = cache.lock() {
        if let Some(value) = map.get(name) {
            return value;
        }
    }
    let leaked: &'static str = Box::leak(name.to_string().into_boxed_str());
    if let Ok(mut map) = cache.lock() {
        map.insert(name.to_string(), leaked);
    }
    leaked
}

pub fn cycle(current: Option<&str>, options: &[String], default_name: &str, step: i8) -> Option<String> {
    if options.is_empty() {
        return current.map(str::to_string);
    }
    let anchor = current.unwrap_or(default_name);
    let index = options
        .iter()
        .position(|item| item.eq_ignore_ascii_case(anchor))
        .unwrap_or(0);
    let len = options.len() as isize;
    let next = (index as isize + step as isize).rem_euclid(len) as usize;
    Some(options[next].clone())
}

fn read_face(path: &Path) -> Option<(String, bool)> {
    let mut file = std::fs::File::open(path).ok()?;
    let mut header = [0u8; 12];
    file.read_exact(&mut header).ok()?;
    if &header[0..4] != b"\x00\x01\x00\x00" && &header[0..4] != b"OTTO" && &header[0..4] != b"true" {
        return None;
    }
    let count = u16::from_be_bytes([header[4], header[5]]) as usize;
    if count == 0 || count > 1024 {
        return None;
    }
    let mut records = vec![0u8; count * 16];
    file.read_exact(&mut records).ok()?;
    let mut name_offset = None;
    let mut name_length = 0usize;
    let mut post_offset = None;
    for index in 0..count {
        let record = &records[index * 16..index * 16 + 16];
        let offset = u32::from_be_bytes([record[8], record[9], record[10], record[11]]) as u64;
        let length = u32::from_be_bytes([record[12], record[13], record[14], record[15]]) as usize;
        match &record[0..4] {
            b"name" => {
                name_offset = Some(offset);
                name_length = length;
            }
            b"post" => post_offset = Some(offset),
            _ => {}
        }
    }
    let offset = name_offset?;
    if name_length < 6 || name_length > 1 << 20 {
        return None;
    }
    file.seek(SeekFrom::Start(offset)).ok()?;
    let mut name = vec![0u8; name_length];
    file.read_exact(&mut name).ok()?;
    let family = family_from_name_table(&name)?;
    let mut monospaced = false;
    if let Some(offset) = post_offset {
        file.seek(SeekFrom::Start(offset)).ok()?;
        let mut post = [0u8; 16];
        if file.read_exact(&mut post).is_ok() {
            monospaced = u32::from_be_bytes([post[12], post[13], post[14], post[15]]) != 0;
        }
    }
    if !monospaced {
        monospaced = looks_monospaced(&family);
    }
    Some((family, monospaced))
}

fn family_from_name_table(data: &[u8]) -> Option<String> {
    if data.len() < 6 {
        return None;
    }
    let count = u16::from_be_bytes([data[2], data[3]]) as usize;
    let strings = u16::from_be_bytes([data[4], data[5]]) as usize;
    let mut best: Option<(u8, String)> = None;
    for index in 0..count.min(512) {
        let base = 6 + index * 12;
        if base + 12 > data.len() {
            break;
        }
        let platform = u16::from_be_bytes([data[base], data[base + 1]]);
        let language = u16::from_be_bytes([data[base + 4], data[base + 5]]);
        let name_id = u16::from_be_bytes([data[base + 6], data[base + 7]]);
        let length = u16::from_be_bytes([data[base + 8], data[base + 9]]) as usize;
        let offset = u16::from_be_bytes([data[base + 10], data[base + 11]]) as usize;
        if name_id != 1 && name_id != 16 {
            continue;
        }
        let start = strings.saturating_add(offset);
        let end = start.saturating_add(length);
        if end > data.len() {
            continue;
        }
        let raw = &data[start..end];
        let text = match platform {
            3 | 0 => decode_utf16_be(raw),
            _ => decode_latin1(raw),
        };
        let text = text.trim().to_string();
        if text.is_empty() || !text.chars().any(|ch| ch.is_ascii_alphabetic()) {
            continue;
        }
        let mut score = if name_id == 1 { 0 } else { 8 };
        score += match platform {
            3 => 0,
            0 => 1,
            1 => 2,
            _ => 4,
        };
        if language != 0x0409 && platform == 3 {
            score += 3;
        }
        if best.as_ref().map(|(best_score, _)| score < *best_score).unwrap_or(true) {
            best = Some((score, text));
        }
    }
    best.map(|(_, text)| text)
}

fn decode_utf16_be(raw: &[u8]) -> String {
    let units: Vec<u16> = raw
        .chunks_exact(2)
        .map(|pair| u16::from_be_bytes([pair[0], pair[1]]))
        .collect();
    String::from_utf16_lossy(&units)
}

fn decode_latin1(raw: &[u8]) -> String {
    raw.iter().map(|byte| *byte as char).collect()
}

fn looks_monospaced(family: &str) -> bool {
    let name = family.to_lowercase();
    ["mono", "code", "fixed", "console", "term", "等宽"]
        .iter()
        .any(|hint| name.contains(hint))
}

#[cfg(test)]
mod tests {
    use super::*;

    fn name_table_multi(records: &[(u16, u16, u16, &str)]) -> Vec<u8> {
        let mut strings = Vec::new();
        let mut entries = Vec::new();
        for &(platform, language, name_id, text) in records {
            let bytes: Vec<u8> = if platform == 3 || platform == 0 {
                text.encode_utf16()
                    .flat_map(|unit| unit.to_be_bytes())
                    .collect()
            } else {
                text.as_bytes().to_vec()
            };
            entries.push((
                platform,
                language,
                name_id,
                bytes.len() as u16,
                strings.len() as u16,
            ));
            strings.extend_from_slice(&bytes);
        }
        let mut out = Vec::new();
        out.extend_from_slice(&0u16.to_be_bytes());
        out.extend_from_slice(&(entries.len() as u16).to_be_bytes());
        out.extend_from_slice(&((6 + 12 * entries.len()) as u16).to_be_bytes());
        for (platform, language, name_id, length, offset) in entries {
            out.extend_from_slice(&platform.to_be_bytes());
            out.extend_from_slice(&(if platform == 3 { 1u16 } else { 0u16 }).to_be_bytes());
            out.extend_from_slice(&language.to_be_bytes());
            out.extend_from_slice(&name_id.to_be_bytes());
            out.extend_from_slice(&length.to_be_bytes());
            out.extend_from_slice(&offset.to_be_bytes());
        }
        out.extend_from_slice(&strings);
        out
    }

    #[test]
    fn reads_windows_family_name() {
        let table = name_table_multi(&[(3, 0x0409, 1, "MiSans")]);
        assert_eq!(family_from_name_table(&table).as_deref(), Some("MiSans"));
    }

    #[test]
    fn prefers_windows_family_over_mac() {
        let table = name_table_multi(&[
            (1, 0, 1, "Mac Family"),
            (3, 0x0409, 1, "Windows Family"),
        ]);
        assert_eq!(
            family_from_name_table(&table).as_deref(),
            Some("Windows Family")
        );
    }

    #[test]
    fn falls_back_to_typographic_family() {
        let table = name_table_multi(&[(3, 0x0409, 16, "Some Typographic Family")]);
        assert_eq!(
            family_from_name_table(&table).as_deref(),
            Some("Some Typographic Family")
        );
    }

    #[test]
    fn rejects_empty_or_broken_tables() {
        assert!(family_from_name_table(&[]).is_none());
        assert!(family_from_name_table(&[0, 0, 0, 1, 0, 6]).is_none());
    }

    #[test]
    fn picks_only_installed_candidates() {
        let installed: HashSet<String> = ["microsoft yahei ui", "consolas", "segoe ui"]
            .iter()
            .map(|name| name.to_string())
            .collect();
        let body = pick_available(BODY_CANDIDATES, &installed);
        let code = pick_available(CODE_CANDIDATES, &installed);
        assert_eq!(body, vec!["Microsoft YaHei UI", "Segoe UI"]);
        assert_eq!(code, vec!["Consolas"]);
    }

    #[test]
    fn cycle_wraps_and_seeds_from_default() {
        let options = vec![
            "Microsoft YaHei UI".to_string(),
            "MiSans".to_string(),
            "Segoe UI".to_string(),
        ];
        assert_eq!(
            cycle(None, &options, "Microsoft YaHei UI", 1).as_deref(),
            Some("MiSans")
        );
        assert_eq!(
            cycle(None, &options, "Microsoft YaHei UI", -1).as_deref(),
            Some("Segoe UI")
        );
        assert_eq!(
            cycle(Some("Segoe UI"), &options, "Microsoft YaHei UI", 1).as_deref(),
            Some("Microsoft YaHei UI")
        );
        assert_eq!(cycle(Some("MiSans"), &[], "Microsoft YaHei UI", 1).as_deref(), Some("MiSans"));
    }

    #[test]
    fn monospace_hint_matches_common_names() {
        assert!(looks_monospaced("Cascadia Mono"));
        assert!(looks_monospaced("JetBrains Mono NL"));
        assert!(looks_monospaced("Sarasa Term SC"));
        assert!(!looks_monospaced("MiSans"));
        assert!(!looks_monospaced("Segoe UI"));
    }
}

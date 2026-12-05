use iced::{Color, Font};
use std::path::PathBuf;
use std::sync::OnceLock;

pub const COUNT: usize = 5;
pub const UI_THEME_ORDER: [usize; COUNT] = [0, 1, 3, 2, 4];

pub const RADIUS_SM: f32 = 6.0;
pub const RADIUS_MD: f32 = 10.0;
pub const RADIUS_LG: f32 = 12.0;
pub const RADIUS_PILL: f32 = 999.0;

#[allow(dead_code)]
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum ThemeId {
    White = 0,
    Paper = 1,
    Night = 2,
    Warm = 3,
    PureBlack = 4,
}

#[allow(dead_code)]
impl ThemeId {
    pub fn from_index(index: usize) -> Self {
        match index % COUNT {
            0 => Self::White,
            1 => Self::Paper,
            2 => Self::Night,
            3 => Self::Warm,
            _ => Self::PureBlack,
        }
    }

    pub fn index(self) -> usize {
        self as usize
    }
}

#[derive(Clone, Copy)]
pub struct Palette {
    pub bg_canvas: Color,
    pub bg_sidebar: Color,
    pub bg_surface: Color,
    pub bg_code: Color,
    pub bg_hover: Color,
    pub bg_active: Color,
    pub text_primary: Color,
    pub text_secondary: Color,
    pub text_muted: Color,
    pub accent: Color,
    pub selection: Color,
    pub highlight: Color,
    pub highlight_current: Color,
    pub badge_bg: Color,
    pub badge_text: Color,
    pub warning: Color,
    pub border_subtle: Color,
    pub border_strong: Color,
    pub swatch: Color,
}

#[allow(dead_code)]
#[derive(Clone)]
pub struct Theme {
    pub id: ThemeId,
    pub name: &'static str,
    pub dark: bool,
    pub pal: Palette,
    pub body: Font,
    pub mono: Font,
    pub size: f32,
    pub line: f32,
    pub width: f32,
}

struct Fonts {
    sans: Font,
    mono: Font,
    ui: Font,
}

const fn rgb(r: u8, g: u8, b: u8) -> Color {
    Color {
        r: r as f32 / 255.0,
        g: g as f32 / 255.0,
        b: b as f32 / 255.0,
        a: 1.0,
    }
}

const fn rgba(r: u8, g: u8, b: u8, a: f32) -> Color {
    Color {
        r: r as f32 / 255.0,
        g: g as f32 / 255.0,
        b: b as f32 / 255.0,
        a,
    }
}

pub fn mix_rgb(a: Color, b: Color, t: f32) -> Color {
    let t = t.clamp(0.0, 1.0);
    Color {
        r: a.r + (b.r - a.r) * t,
        g: a.g + (b.g - a.g) * t,
        b: a.b + (b.b - a.b) * t,
        a: 1.0,
    }
}

fn font_dirs() -> Vec<PathBuf> {
    let mut out = Vec::new();
    if let Some(w) = std::env::var_os("WINDIR") {
        out.push(PathBuf::from(w).join("Fonts"));
    }
    if let Some(l) = std::env::var_os("LOCALAPPDATA") {
        out.push(
            PathBuf::from(l)
                .join("Microsoft")
                .join("Windows")
                .join("Fonts"),
        );
    }
    out
}

fn has_font(files: &[&str]) -> bool {
    let dirs = font_dirs();
    files
        .iter()
        .any(|name| dirs.iter().any(|dir| dir.join(name).exists()))
}

fn pick(files: &[&str], family: &'static str, fallback: &'static str) -> Font {
    if has_font(files) {
        Font::with_name(family)
    } else {
        Font::with_name(fallback)
    }
}

fn fonts() -> &'static Fonts {
    static FONTS: OnceLock<Fonts> = OnceLock::new();
    FONTS.get_or_init(|| {
        let span = crate::prof::span();
        let sans = pick(&["msyh.ttc"], "Microsoft YaHei UI", "Segoe UI");
        let ui = pick(&["msyh.ttc"], "Microsoft YaHei UI", "Segoe UI");
        let mono = if has_font(&["consola.ttf"]) {
            Font::with_name("Consolas")
        } else if has_font(&["CascadiaMono.ttf"]) {
            Font::with_name("Cascadia Mono")
        } else {
            Font::with_name("Courier New")
        };
        if span.active() {
            crate::prof::report(
                "theme.fonts.locate",
                &span,
                &format!("sans={:?} mono={:?}", sans, mono),
            );
        }
        Fonts { sans, mono, ui }
    })
}

pub fn ui_font() -> Font {
    fonts().ui
}

pub fn body_font_name() -> &'static str {
    match fonts().sans.family {
        iced::font::Family::Name(name) => name,
        _ => "Sans Serif",
    }
}

pub fn mono_font_name() -> &'static str {
    match fonts().mono.family {
        iced::font::Family::Name(name) => name,
        _ => "Monospace",
    }
}

pub fn all() -> &'static [Theme; COUNT] {
    static THEMES: OnceLock<[Theme; COUNT]> = OnceLock::new();
    THEMES.get_or_init(|| {
        let f = fonts();
        [
            Theme {
                id: ThemeId::White,
                name: "白",
                dark: false,
                pal: Palette {
                    bg_canvas: rgb(0xFF, 0xFF, 0xFF),
                    bg_sidebar: rgb(0xF6, 0xF6, 0xF7),
                    bg_surface: rgb(0xFF, 0xFF, 0xFF),
                    bg_code: rgb(0xF5, 0xF6, 0xF8),
                    bg_hover: rgb(0xEC, 0xEE, 0xF1),
                    bg_active: rgb(0xE6, 0xEF, 0xF6),
                    text_primary: rgb(0x1D, 0x1D, 0x1F),
                    text_secondary: rgb(0x57, 0x5B, 0x62),
                    text_muted: rgb(0x86, 0x8B, 0x94),
                    accent: rgb(0x2A, 0x6E, 0x91),
                    selection: rgb(0xD4, 0xE8, 0xF5),
                    highlight: rgb(0xFD, 0xF0, 0xBE),
                    highlight_current: rgb(0xFF, 0xBE, 0x6B),
                    badge_bg: rgb(0xFD, 0xF1, 0xD6),
                    badge_text: rgb(0x9E, 0x5D, 0x12),
                    warning: rgb(0xE0, 0x91, 0x2B),
                    border_subtle: rgb(0xEA, 0xEC, 0xEF),
                    border_strong: rgb(0xD8, 0xDC, 0xE2),
                    swatch: rgb(0xFF, 0xFF, 0xFF),
                },
                body: f.sans,
                mono: f.mono,
                size: 17.0,
                line: 1.85,
                width: 760.0,
            },
            Theme {
                id: ThemeId::Paper,
                name: "纸",
                dark: false,
                pal: Palette {
                    bg_canvas: rgb(0xFA, 0xF7, 0xF0),
                    bg_sidebar: rgb(0xF3, 0xEF, 0xE5),
                    bg_surface: rgb(0xFD, 0xFB, 0xF7),
                    bg_code: rgb(0xF3, 0xED, 0xE1),
                    bg_hover: rgb(0xEA, 0xE2, 0xD2),
                    bg_active: rgb(0xEF, 0xE2, 0xD5),
                    text_primary: rgb(0x2B, 0x26, 0x20),
                    text_secondary: rgb(0x66, 0x5C, 0x4F),
                    text_muted: rgb(0x8D, 0x81, 0x71),
                    accent: rgb(0xA8, 0x54, 0x2D),
                    selection: rgb(0xEE, 0xDA, 0xC8),
                    highlight: rgb(0xFC, 0xEC, 0xB8),
                    highlight_current: rgb(0xF7, 0xB4, 0x5C),
                    badge_bg: rgb(0xF8, 0xE8, 0xCB),
                    badge_text: rgb(0x8F, 0x4F, 0x14),
                    warning: rgb(0xD9, 0x82, 0x2B),
                    border_subtle: rgb(0xE8, 0xDF, 0xD0),
                    border_strong: rgb(0xD6, 0xC9, 0xB4),
                    swatch: rgb(0xFA, 0xF5, 0xE8),
                },
                body: f.sans,
                mono: f.mono,
                size: 18.0,
                line: 1.95,
                width: 740.0,
            },
            Theme {
                id: ThemeId::Night,
                name: "夜",
                dark: true,
                pal: Palette {
                    bg_canvas: rgb(0x16, 0x18, 0x1D),
                    bg_sidebar: rgb(0x1C, 0x1F, 0x26),
                    bg_surface: rgb(0x22, 0x26, 0x2F),
                    bg_code: rgb(0x1D, 0x20, 0x28),
                    bg_hover: rgb(0x29, 0x2D, 0x38),
                    bg_active: rgb(0x2B, 0x33, 0x3F),
                    text_primary: rgb(0xDC, 0xDF, 0xE6),
                    text_secondary: rgb(0x9C, 0xA3, 0xB0),
                    text_muted: rgb(0x6E, 0x75, 0x82),
                    accent: rgb(0xD4, 0x91, 0x5F),
                    selection: rgb(0x2D, 0x3C, 0x4B),
                    highlight: rgb(0x47, 0x3A, 0x18),
                    highlight_current: rgb(0x9A, 0x57, 0x1A),
                    badge_bg: rgb(0x3A, 0x2D, 0x18),
                    badge_text: rgb(0xF2, 0xBA, 0x68),
                    warning: rgb(0xEC, 0xA0, 0x42),
                    border_subtle: rgb(0x27, 0x2B, 0x35),
                    border_strong: rgb(0x36, 0x3C, 0x4A),
                    swatch: rgb(0x1C, 0x1F, 0x26),
                },
                body: f.sans,
                mono: f.mono,
                size: 17.0,
                line: 1.9,
                width: 760.0,
            },
            Theme {
                id: ThemeId::Warm,
                name: "米黄",
                dark: false,
                pal: Palette {
                    bg_canvas: rgb(0xF4, 0xEC, 0xD8),
                    bg_sidebar: rgb(0xEC, 0xE2, 0xC9),
                    bg_surface: rgb(0xF8, 0xF1, 0xE0),
                    bg_code: rgb(0xEB, 0xE0, 0xC6),
                    bg_hover: rgb(0xE2, 0xD4, 0xB5),
                    bg_active: rgb(0xE5, 0xD7, 0xBA),
                    text_primary: rgb(0x38, 0x2F, 0x23),
                    text_secondary: rgb(0x6B, 0x5E, 0x4A),
                    text_muted: rgb(0x8E, 0x7F, 0x68),
                    accent: rgb(0x8C, 0x67, 0x38),
                    selection: rgb(0xE3, 0xD2, 0xB1),
                    highlight: rgb(0xFC, 0xE7, 0x9C),
                    highlight_current: rgb(0xF2, 0xA6, 0x49),
                    badge_bg: rgb(0xEF, 0xE0, 0xB9),
                    badge_text: rgb(0x7D, 0x52, 0x16),
                    warning: rgb(0xD4, 0x80, 0x24),
                    border_subtle: rgb(0xE2, 0xD3, 0xB2),
                    border_strong: rgb(0xCE, 0xBC, 0x96),
                    swatch: rgb(0xEF, 0xE3, 0xC6),
                },
                body: f.sans,
                mono: f.mono,
                size: 18.0,
                line: 1.95,
                width: 740.0,
            },
            Theme {
                id: ThemeId::PureBlack,
                name: "纯黑",
                dark: true,
                pal: Palette {
                    bg_canvas: rgb(0x00, 0x00, 0x00),
                    bg_sidebar: rgb(0x0A, 0x0A, 0x0C),
                    bg_surface: rgb(0x14, 0x14, 0x16),
                    bg_code: rgb(0x0E, 0x0E, 0x10),
                    bg_hover: rgb(0x1B, 0x1B, 0x1F),
                    bg_active: rgb(0x18, 0x24, 0x36),
                    text_primary: rgb(0xE2, 0xE2, 0xE7),
                    text_secondary: rgb(0x8E, 0x8E, 0x93),
                    text_muted: rgb(0x5C, 0x5C, 0x62),
                    accent: rgb(0x0A, 0x84, 0xFF),
                    selection: rgb(0x16, 0x38, 0x5C),
                    highlight: rgb(0x3D, 0x31, 0x12),
                    highlight_current: rgb(0x8C, 0x4E, 0x12),
                    badge_bg: rgb(0x2E, 0x23, 0x12),
                    badge_text: rgb(0xF5, 0xB8, 0x64),
                    warning: rgb(0xF5, 0xA6, 0x23),
                    border_subtle: rgba(0xFF, 0xFF, 0xFF, 0.08),
                    border_strong: rgba(0xFF, 0xFF, 0xFF, 0.12),
                    swatch: rgb(0x00, 0x00, 0x00),
                },
                body: f.sans,
                mono: f.mono,
                size: 17.0,
                line: 1.9,
                width: 760.0,
            },
        ]
    })
}

pub fn base_theme(theme: &Theme) -> iced::Theme {
    if theme.dark {
        iced::Theme::Dark
    } else {
        iced::Theme::Light
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn five_themes_and_pure_black_tokens_match_spec() {
        let themes = all();
        assert_eq!(themes.len(), COUNT);
        assert_eq!(themes[4].id, ThemeId::PureBlack);
        assert_eq!(themes[4].name, "纯黑");
        assert!(themes[4].dark);
        let p = themes[4].pal;
        assert_eq!(p.bg_canvas, Color::BLACK);
        assert_eq!(p.bg_sidebar, rgb(0x0A, 0x0A, 0x0C));
        assert_eq!(p.bg_surface, rgb(0x14, 0x14, 0x16));
        assert_eq!(p.bg_code, rgb(0x0E, 0x0E, 0x10));
        assert_eq!(p.text_primary, rgb(0xE2, 0xE2, 0xE7));
        assert_eq!(p.text_secondary, rgb(0x8E, 0x8E, 0x93));
        assert_eq!(p.text_muted, rgb(0x5C, 0x5C, 0x62));
        assert_eq!(p.accent, rgb(0x0A, 0x84, 0xFF));
        assert!((p.border_strong.a - 0.12).abs() < 0.001);
        for (i, theme) in themes.iter().enumerate() {
            assert_eq!(ThemeId::from_index(i).index(), i);
            assert_eq!(theme.id.index(), i);
        }
    }
}

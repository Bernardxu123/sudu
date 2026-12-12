#![cfg_attr(not(debug_assertions), windows_subsystem = "windows")]
#![allow(unused_crate_dependencies)]

mod app;
mod doc;
mod doc_widget;
mod editor;
mod fonts;
mod images;
mod offsets;
mod prof;
mod session;
mod smooth;
mod table;
mod table_widget;
mod theme;
mod ui;
mod win;

use std::path::{Path, PathBuf};

#[global_allocator]
static ALLOCATOR: mimalloc::MiMalloc = mimalloc::MiMalloc;

fn main() -> iced::Result {
    prof::init();
    tune_graphics();
    let setup = prof::span();
    let start = prof::start_instant();
    let mut initial = None;
    let mut start_edit = false;
    for arg in std::env::args_os().skip(1) {
        if arg == "--edit" {
            start_edit = true;
        } else if initial.is_none() {
            initial = Some(PathBuf::from(arg));
        }
    }
    if std::env::var_os("SUDU_PROFILE_BENCH").is_some() {
        bench(initial.as_deref());
        return Ok(());
    }
    let probe = std::env::var_os("SUDU_PROBE").map(PathBuf::from);
    let session_span = prof::span();
    let restored = if std::env::var_os("SUDU_NO_SESSION").is_none() {
        session::load()
    } else {
        session::Session::default()
    };
    prof::report(
        "main.session",
        &session_span,
        &format!(
            "theme={} size={:?} last_path={}",
            restored.theme_idx,
            restored.window_size,
            restored.last_path.as_deref().unwrap_or("-")
        ),
    );
    let position = restored
        .window_pos
        .filter(|[x, y]| x.is_finite() && y.is_finite() && *x > -4000.0 && *y > -4000.0)
        .map(|[x, y]| iced::window::Position::Specific(iced::Point::new(x, y)))
        .unwrap_or(iced::window::Position::Centered);
    let icon_span = prof::span();
    let icon = window_icon();
    prof::report(
        "main.window_icon",
        &icon_span,
        &format!("decoded={}", icon.is_some()),
    );
    let window = iced::window::Settings {
        size: iced::Size::new(
            restored.window_size[0].clamp(720.0, 3840.0),
            restored.window_size[1].clamp(480.0, 2160.0),
        ),
        min_size: Some(iced::Size::new(720.0, 480.0)),
        position,
        maximized: restored.maximized,
        decorations: false,
        exit_on_close_request: false,
        resizable: true,
        icon,
        ..Default::default()
    };
    let font_span = prof::span();
    let external_fonts = fonts::startup_fonts(&restored);
    prof::report(
        "main.fonts",
        &font_span,
        &format!("external={}", external_fonts.len()),
    );
    let app = iced::application(
        move || {
            let (mut app_state, startup_task) =
                app::App::new(initial.clone(), restored.clone(), start, probe.clone());
            if start_edit {
                app_state.enter_edit_on_start();
            }
            (
                app_state,
                iced::Task::batch([
                    iced::window::latest().map(app::Message::WindowId),
                    startup_task,
                ]),
            )
        },
        app::App::update,
        app::App::view,
    )
    .title(app::App::title)
    .theme(app::App::theme)
    .subscription(app::App::subscription)
    .window(window)
    .default_font(theme::ui_font());
    let app = external_fonts
        .into_iter()
        .fold(app, |app, bytes| app.font(bytes));
    prof::report(
        "main.setup",
        &setup,
        "main() entry -> iced::application(..).run()",
    );
    prof::mark("run.enter", "handing control to iced");
    app.run()
}

fn tune_graphics() {
    if std::env::var_os("SUDU_GPU").is_some_and(|value| value == "off") {
        prof::mark("gpu.tuning", "disabled by SUDU_GPU=off");
        return;
    }
    if std::env::var_os("WGPU_POWER_PREF").is_none() {
        std::env::set_var("WGPU_POWER_PREF", "low");
    }
    if std::env::var_os("WGPU_BACKEND").is_none() && vulkan_loader_present() {
        std::env::set_var("WGPU_BACKEND", "vulkan");
    }
    prof::mark(
        "gpu.tuning",
        &format!(
            "backend={} power={}",
            std::env::var("WGPU_BACKEND").unwrap_or_else(|_| String::from("auto")),
            std::env::var("WGPU_POWER_PREF").unwrap_or_else(|_| String::from("auto"))
        ),
    );
}

fn vulkan_loader_present() -> bool {
    let Some(windir) = std::env::var_os("WINDIR") else {
        return false;
    };
    std::path::Path::new(&windir)
        .join("System32")
        .join("vulkan-1.dll")
        .exists()
}

fn bench(path: Option<&Path>) {
    let path = path
        .map(PathBuf::from)
        .unwrap_or_else(|| PathBuf::from("tools/bench_1mb.md"));
    let runs = 9;
    let mut load = Vec::with_capacity(runs);
    let mut parsed = None;
    for _ in 0..runs {
        let started = std::time::Instant::now();
        match doc::load(&path) {
            Ok(doc) => {
                load.push(started.elapsed());
                parsed = Some(doc);
            }
            Err(error) => {
                prof::emit(format_args!("[prof] bench load failed: {error}"));
                return;
            }
        }
    }
    load.sort_unstable();
    prof::emit(format_args!(
        "[prof] bench doc.load n={runs} min={:.3}ms p50={:.3}ms max={:.3}ms",
        load[0].as_secs_f64() * 1000.0,
        load[load.len() / 2].as_secs_f64() * 1000.0,
        load[load.len() - 1].as_secs_f64() * 1000.0
    ));
    let Some(doc) = parsed else {
        return;
    };
    let mut floor = Vec::with_capacity(runs);
    for _ in 0..runs {
        let started = std::time::Instant::now();
        let mut hits = 0usize;
        for block in &doc.blocks {
            hits += memchr::memchr(b'z', block.plain.as_bytes()).is_some() as usize;
        }
        floor.push(started.elapsed());
        std::hint::black_box(hits);
    }
    floor.sort_unstable();
    prof::emit(format_args!(
        "[prof] bench scan_floor min={:.3}ms p50={:.3}ms",
        floor[0].as_secs_f64() * 1000.0,
        floor[floor.len() / 2].as_secs_f64() * 1000.0
    ));
    for query in ["的", "阅读", "Table", "中英文", "0123"] {
        let mut current = Vec::with_capacity(runs);
        let mut found = 0usize;
        for _ in 0..runs {
            let started = std::time::Instant::now();
            found = doc::find_matches(&doc, query).len();
            current.push(started.elapsed());
        }
        current.sort_unstable();
        prof::emit(format_args!(
            "[prof] bench find query={query:?} matches={found} min={:.3}ms p50={:.3}ms max={:.3}ms",
            current[0].as_secs_f64() * 1000.0,
            current[current.len() / 2].as_secs_f64() * 1000.0,
            current[current.len() - 1].as_secs_f64() * 1000.0
        ));
    }
}

fn window_icon() -> Option<iced::window::Icon> {
    let image = image::load_from_memory(include_bytes!("../assets/icon-256.png")).ok()?;
    let image = image.to_rgba8();
    let (width, height) = image.dimensions();
    iced::window::icon::from_rgba(image.into_raw(), width, height).ok()
}

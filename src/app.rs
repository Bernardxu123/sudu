use crate::doc::{self, BlockKind, Doc, Link, TextMatch};
use crate::doc_widget::{DocAction, DocWidget, SearchIndex};
use crate::editor::{clamp_pos, DocPos, EditorState, FormatKind, TableOp};
use crate::fonts;
use crate::images::ImageStore;
use crate::offsets;
use crate::session::{self, Session};
use crate::table::CellAlign;
use crate::theme::{
    self, Palette, Theme, RADIUS_PILL, UI_THEME_ORDER,
};
use crate::ui::{icons, styles};
use iced::alignment::{Horizontal, Vertical};
use iced::widget::button::Button;
use iced::widget::text::Wrapping;
use iced::widget::{
    button, column, container, mouse_area, operation, row, scrollable, stack, svg, text,
    text_input, Column, Row, Space,
};
use iced::{Alignment, Border, Color, Element, Length, Padding, Point, Size, Task};
use std::collections::HashMap;
use std::path::{Path, PathBuf};
use std::sync::atomic::AtomicU32;
use std::sync::Arc;
use std::time::Instant;

const SIDEBAR_WIDTH: f32 = 260.0;
const HEADER_HEIGHT: f32 = 40.0;
const STATUS_HEIGHT: f32 = 26.0;
const MIN_CONTENT: f32 = 420.0;

#[derive(Clone)]
pub struct QuickState {
    pub root: PathBuf,
    pub files: Arc<Vec<PathBuf>>,
    pub query: String,
}

#[derive(Clone)]
pub enum Message {
    NextTheme,
    SetTheme(usize),
    SetWidthMode(usize),
    FontInc,
    FontDec,
    CycleBodyFont(i8),
    CycleCodeFont(i8),
    DragAutoScrollTick,
    ToggleSidebar,
    ToggleSettings,
    ToggleEdit,
    SetEditing(bool),
    Save,
    CloseSettings,
    ToggleAbout,
    CloseAbout,
    OpenFind,
    OpenReplace,
    CloseFind,
    FindInput(String),
    ToggleFindCase,
    ToggleReplaceRow,
    ReplaceInput(String),
    ReplaceCurrent,
    ReplaceAll,
    FindNext,
    FindPrev,
    OpenFile,
    OpenFolder,
    Reload,
    Minimize,
    ToggleMaximize,
    CloseWindow,
    DragWindow,
    Resize(iced::window::Direction),
    WindowId(Option<iced::window::Id>),
    WindowOpened(iced::window::Id, Size),
    WindowMoved(Point),
    WindowResized(Size),
    WindowCloseRequested(iced::window::Id),
    Measure,
    Offsets {
        map: HashMap<usize, f32>,
        target_y: Option<f32>,
        visible_block: Option<usize>,
    },
    Jump(usize),
    Scroll(scrollable::Viewport),
    Wheel(f32),
    WheelPixels(f32),
    PageUp,
    PageDown,
    ScrollHome,
    ScrollEnd,
    LineUp,
    LineDown,
    ProbeFrame,
    ProfileFrame(iced::time::Instant),
    ImageDecoded,
    QuickInput(String),
    QuickOpen(PathBuf),
    QuickOpenFirst,
    QuickClose,
    Escape,
    KeyEnter,
    KeyShiftEnter,
    KeyF3,
    KeyShiftF3,
    ShiftChanged(bool),
    Doc(DocAction),
    Noop,
}

pub struct App {
    doc: Arc<Doc>,
    doc_rev: u64,
    edited_block: Option<usize>,
    materialize_hint: Option<usize>,
    images: Arc<ImageStore>,
    path: Option<PathBuf>,
    root: Option<PathBuf>,
    session: Session,
    theme_idx: usize,
    font_scale: f32,
    width_mode: usize,
    body_font: Option<String>,
    code_font: Option<String>,
    fonts_rev: u64,
    font_catalog: Option<fonts::Catalog>,
    sidebar_open: bool,
    settings_open: bool,
    editing: bool,
    editor: EditorState,
    pending_edit_focus: bool,
    about_open: bool,
    find_open: bool,
    find_input: String,
    find_case_sensitive: bool,
    replace_open: bool,
    replace_input: String,
    matches: Arc<Vec<TextMatch>>,
    search: Option<Arc<SearchIndex>>,
    current_match: Option<usize>,
    search_rev: u64,
    current_heading: Option<usize>,
    offsets: HashMap<usize, f32>,
    pending_jump: Option<usize>,
    pending_anchor: Option<String>,
    viewport: Option<scrollable::Viewport>,
    scroll_ratio: f32,
    anim_current: f32,
    notice: Option<String>,
    last_link: Option<String>,
    quick: Option<QuickState>,
    window_id: Option<iced::window::Id>,
    window_size: Size,
    window_pos: Option<Point>,
    maximized: bool,
    shift_held: bool,
    start: Instant,
    probe: Option<PathBuf>,
    renders: Arc<AtomicU32>,
    doc_drag: Option<DragScroll>,
    drag_cancel_rev: u64,
    drag_extend: Option<DragExtend>,
    drag_extend_rev: u64,
    drag_tick_at: Option<Instant>,
    window_hwnd: Option<isize>,
}

#[derive(Clone, Copy)]
struct DragScroll {
    vp_top: f32,
    vp_bottom: f32,
    max_y: f32,
    last_x: f32,
    last_y: f32,
}

#[derive(Clone, Copy)]
struct DragExtend {
    rev: u64,
    win_x: f32,
    win_y: f32,
    target_y: f32,
}

impl App {
    pub fn new(
        initial: Option<PathBuf>,
        restored: Session,
        start: Instant,
        probe: Option<PathBuf>,
    ) -> (Self, Task<Message>) {
        let mut notice = None;
        let mut initial_ratio = 0.0f32;
        let (text_doc, path) = match initial.as_deref() {
            Some(path) => match doc::load(path) {
                Ok(loaded) => {
                    initial_ratio = restored.ratio_for(path).unwrap_or(0.0);
                    (loaded, Some(path.to_path_buf()))
                }
                Err(error) => {
                    notice = Some(error);
                    (doc::quickstart(), None)
                }
            },
            None => {
                let candidate = if std::env::var_os("SUDU_NO_SESSION").is_none() {
                    restored
                        .last_path
                        .as_deref()
                        .map(PathBuf::from)
                        .filter(|p| p.exists())
                } else {
                    None
                };
                if let Some(last) = candidate {
                    match doc::load(&last) {
                        Ok(loaded) => {
                            initial_ratio = restored
                                .ratio_for(&last)
                                .unwrap_or(restored.scroll_ratio);
                            (loaded, Some(last))
                        }
                        Err(error) => {
                            notice = Some(error);
                            (doc::quickstart(), None)
                        }
                    }
                } else {
                    (doc::quickstart(), None)
                }
            }
        };

        let env_theme = std::env::var("SUDU_THEME")
            .ok()
            .and_then(|value| value.parse::<usize>().ok());
        let theme_idx = env_theme.unwrap_or(restored.theme_idx) % theme::COUNT;
        let font_scale = restored.font_scale.clamp(0.8, 1.6);
        let width_mode = restored.width_mode.min(2);
        let sidebar_open = restored.sidebar_open;
        let body_font = restored.body_font.clone();
        let code_font = restored.code_font.clone();
        let window_size = Size::new(
            restored.window_size[0].clamp(720.0, 3840.0),
            restored.window_size[1].clamp(480.0, 2160.0),
        );
        let window_pos = restored.window_pos.map(|[x, y]| Point::new(x, y));
        let maximized = restored.maximized;

        let mut editor = EditorState::new();
        editor.reset(&text_doc);

        let app = Self {
            doc: Arc::new(text_doc),
            doc_rev: 1,
            edited_block: None,
            materialize_hint: None,
            images: Arc::new(ImageStore::new()),
            path,
            root: None,
            session: restored,
            theme_idx,
            font_scale,
            width_mode,
            body_font,
            code_font,
            fonts_rev: 0,
            font_catalog: None,
            sidebar_open,
            settings_open: false,
            editing: false,
            editor,
            pending_edit_focus: false,
            about_open: false,
            find_open: false,
            find_input: String::new(),
            find_case_sensitive: false,
            replace_open: false,
            replace_input: String::new(),
            matches: Arc::new(Vec::new()),
            search: None,
            current_match: None,
            search_rev: 0,
            current_heading: None,
            offsets: HashMap::new(),
            pending_jump: None,
            pending_anchor: None,
            viewport: None,
            scroll_ratio: initial_ratio.clamp(0.0, 1.0),
            anim_current: 0.0,
            notice,
            last_link: None,
            quick: None,
            window_id: None,
            window_size,
            window_pos,
            maximized,
            shift_held: false,
            start,
            probe,
            renders: Arc::new(AtomicU32::new(0)),
            doc_drag: None,
            drag_cancel_rev: 0,
            drag_extend: None,
            drag_extend_rev: 0,
            drag_tick_at: None,
            window_hwnd: None,
        };

        let task = if initial_ratio > 0.001 {
            offsets::snap_to_ratio(initial_ratio)
        } else {
            Task::none()
        };
        (app, task)
    }

    pub fn enter_edit_on_start(&mut self) {
        self.editing = true;
        self.editor.clamp(&self.doc);
    }

    pub fn title(&self) -> String {
        if self.editor.dirty {
            format!("素读 — {} *", self.source_name())
        } else {
            format!("素读 — {}", self.source_name())
        }
    }

    pub fn theme(&self) -> iced::Theme {
        let all = theme::all();
        theme::base_theme(&all[self.theme_idx])
    }

    fn source_name(&self) -> String {
        self.path
            .as_ref()
            .and_then(|path| path.file_name())
            .map(|name| name.to_string_lossy().to_string())
            .unwrap_or_else(|| String::from("快速入门.md"))
    }

    pub fn subscription(&self) -> iced::Subscription<Message> {
        let keys = iced::event::listen_with(key_event);
        let windows = if self.probe.is_some() {
            iced::window::events().filter_map(window_event_probe)
        } else if crate::prof::on() {
            iced::window::events().filter_map(window_event_profile)
        } else {
            iced::window::events().filter_map(window_event)
        };
        let mut subscriptions = vec![keys, windows];
        if crate::prof::on() {
            subscriptions.push(iced::window::frames().map(Message::ProfileFrame));
        }
        if self.doc_drag.is_some() {
            subscriptions.push(drag_tick_subscription());
        }
        iced::Subscription::batch(subscriptions)
    }

    pub fn update(&mut self, message: Message) -> Task<Message> {
        match message {
            Message::NextTheme => {
                self.theme_idx = (self.theme_idx + 1) % theme::COUNT;
                self.persist_session();
                self.measure()
            }
            Message::SetTheme(index) => {
                if index < theme::COUNT {
                    self.theme_idx = index;
                }
                self.persist_session();
                self.measure()
            }
            Message::SetWidthMode(mode) => {
                self.width_mode = mode.min(2);
                self.persist_session();
                self.after_metrics_change()
            }
            Message::FontInc => {
                self.font_scale = (self.font_scale + 0.05).min(1.6);
                self.persist_session();
                self.after_metrics_change()
            }
            Message::FontDec => {
                self.font_scale = (self.font_scale - 0.05).max(0.8);
                self.persist_session();
                self.after_metrics_change()
            }
            Message::CycleBodyFont(step) => {
                self.cycle_body_font(step);
                self.after_metrics_change()
            }
            Message::CycleCodeFont(step) => {
                self.cycle_code_font(step);
                self.after_metrics_change()
            }
            Message::DragAutoScrollTick => self.drag_autoscroll_tick(),
            Message::ToggleSidebar => {
                self.sidebar_open = !self.sidebar_open;
                self.offsets.clear();
                self.current_heading = None;
                self.persist_session();
                self.measure()
            }
            Message::ToggleSettings => {
                self.settings_open = !self.settings_open;
                self.about_open = false;
                self.quick = None;
                if self.settings_open {
                    self.ensure_font_catalog();
                }
                Task::none()
            }
            Message::ToggleEdit => self.toggle_edit_mode(),
            Message::SetEditing(want) => {
                if want == self.editing {
                    Task::none()
                } else {
                    self.toggle_edit_mode()
                }
            }
            Message::Save => self.save_doc(false),
            Message::CloseSettings => {
                self.settings_open = false;
                Task::none()
            }
            Message::ToggleAbout => {
                self.about_open = !self.about_open;
                self.settings_open = false;
                Task::none()
            }
            Message::CloseAbout => {
                self.about_open = false;
                Task::none()
            }
            Message::OpenFind => {
                self.find_open = true;
                self.settings_open = false;
                let focus = operation::focus(find_input_id());
                if !self.find_input.is_empty() {
                    self.recompute_matches();
                    return Task::batch([focus, self.jump_current_match()]);
                }
                focus
            }
            Message::OpenReplace => {
                self.find_open = true;
                self.settings_open = false;
                if self.editing {
                    self.replace_open = true;
                }
                let focus_target = if self.editing && !self.find_input.is_empty() {
                    replace_input_id()
                } else {
                    find_input_id()
                };
                let focus = operation::focus(focus_target);
                if !self.find_input.is_empty() {
                    self.recompute_matches();
                    return Task::batch([focus, self.jump_current_match()]);
                }
                focus
            }
            Message::CloseFind => {
                self.find_open = false;
                self.replace_open = false;
                self.matches = Arc::new(Vec::new());
                self.search = None;
                self.current_match = None;
                self.search_rev += 1;
                Task::none()
            }
            Message::FindInput(query) => {
                self.find_input = query;
                self.recompute_matches();
                self.jump_current_match()
            }
            Message::ToggleFindCase => {
                self.find_case_sensitive = !self.find_case_sensitive;
                if !self.find_input.is_empty() {
                    self.recompute_matches();
                    return self.jump_current_match();
                }
                Task::none()
            }
            Message::ToggleReplaceRow => {
                if self.editing {
                    self.replace_open = !self.replace_open;
                    if self.replace_open {
                        return operation::focus(replace_input_id());
                    }
                }
                Task::none()
            }
            Message::ReplaceInput(text) => {
                self.replace_input = text;
                Task::none()
            }
            Message::ReplaceCurrent => {
                if !self.editing || self.matches.is_empty() {
                    return Task::none();
                }
                let idx = self.current_match.unwrap_or(0);
                let Some(found) = self.matches.get(idx).cloned() else {
                    return Task::none();
                };
                let changed = {
                    let doc_mut = Arc::make_mut(&mut self.doc);
                    self.editor
                        .replace_match(doc_mut, &found, &self.replace_input)
                };
                if !changed {
                    return Task::none();
                }
                self.edited_block = Some(found.block);
                self.materialize_hint = None;
                self.doc_rev += 1;
                self.offsets.clear();
                self.recompute_matches();
                if !self.matches.is_empty() {
                    self.current_match = Some(idx.min(self.matches.len() - 1));
                    return self.jump_current_match();
                }
                Task::none()
            }
            Message::ReplaceAll => {
                if !self.editing || self.matches.is_empty() {
                    return Task::none();
                }
                let count = {
                    let doc_mut = Arc::make_mut(&mut self.doc);
                    self.editor
                        .replace_all(doc_mut, &self.matches, &self.replace_input)
                };
                if count == 0 {
                    return Task::none();
                }
                self.edited_block = None;
                self.materialize_hint = None;
                self.doc_rev += 1;
                self.offsets.clear();
                self.recompute_matches();
                self.notice = Some(format!("已替换 {count} 处"));
                Task::none()
            }
            Message::FindNext => {
                if self.matches.is_empty() {
                    return Task::none();
                }
                let len = self.matches.len();
                self.current_match = Some(match self.current_match {
                    Some(index) => (index + 1) % len,
                    None => 0,
                });
                self.jump_current_match()
            }
            Message::FindPrev => {
                if self.matches.is_empty() {
                    return Task::none();
                }
                let len = self.matches.len();
                self.current_match = Some(match self.current_match {
                    Some(0) | None => len - 1,
                    Some(index) => index - 1,
                });
                self.jump_current_match()
            }
            Message::OpenFile => {
                if !self.can_leave_document() {
                    return Task::none();
                }
                self.settings_open = false;
                if let Some(path) = rfd::FileDialog::new()
                    .add_filter("Markdown", &["md", "markdown", "mdx"])
                    .pick_file()
                {
                    self.pending_anchor = None;
                    let ratio = self.session.ratio_for(&path);
                    return self.open_path(path, ratio);
                }
                Task::none()
            }
            Message::OpenFolder => {
                if !self.can_leave_document() {
                    return Task::none();
                }
                self.settings_open = false;
                if let Some(root) = rfd::FileDialog::new().pick_folder() {
                    let files = scan_markdown(&root);
                    self.notice = if files.is_empty() {
                        Some(String::from("这个文件夹里没有 Markdown 文件"))
                    } else {
                        None
                    };
                    self.quick = Some(QuickState {
                        root,
                        files: Arc::new(files),
                        query: String::new(),
                    });
                    return operation::focus(quick_input_id());
                }
                Task::none()
            }
            Message::Reload => {
                if !self.can_leave_document() {
                    return Task::none();
                }
                self.images.clear();
                if let Some(path) = self.path.clone() {
                    let ratio = self.scroll_ratio;
                    return self.open_path(path, Some(ratio));
                }
                Task::none()
            }
            Message::Minimize => self.win(|id| iced::window::minimize(id, true)),
            Message::ToggleMaximize => {
                self.maximized = !self.maximized;
                self.persist_session();
                self.win(iced::window::toggle_maximize)
            }
            Message::CloseWindow => {
                if self.editor.dirty {
                    self.notice = Some(String::from("有未保存修改，按 Ctrl+S 保存后再关闭"));
                    Task::none()
                } else {
                    crate::prof::report_frames();
                    self.persist_session();
                    self.win(iced::window::close)
                }
            }
            Message::DragWindow => self.win(iced::window::drag),
            Message::Resize(direction) => self.win(|id| iced::window::drag_resize(id, direction)),
            Message::WindowId(id) => {
                if let Some(id) = id {
                    self.window_id = Some(id);
                }
                Task::none()
            }
            Message::WindowOpened(id, size) => {
                self.window_id = Some(id);
                self.window_size = size;
                self.write_probe();
                self.measure()
            }
            Message::WindowMoved(pos) => {
                if !self.maximized {
                    self.window_pos = Some(pos);
                }
                Task::none()
            }
            Message::WindowResized(size) => {
                if size != self.window_size {
                    self.window_size = size;
                    self.offsets.clear();
                }
                Task::none()
            }
            Message::WindowCloseRequested(id) => {
                if self.editor.dirty {
                    self.notice = Some(String::from("有未保存修改，按 Ctrl+S 保存后再关闭"));
                    Task::none()
                } else {
                    crate::prof::report_frames();
                    self.persist_session();
                    iced::window::close(id)
                }
            }
            Message::Measure => self.measure(),
            Message::Offsets {
                map,
                target_y,
                visible_block,
            } => {
                self.offsets = map;
                self.refresh_heading(
                    self.viewport
                        .map(|viewport| viewport.absolute_offset().y)
                        .unwrap_or(0.0),
                );
                if self.pending_edit_focus {
                    self.pending_edit_focus = false;
                    if let Some(vb) = visible_block {
                        let clamped = clamp_pos(&self.doc, DocPos::new(vb, 0, 0));
                        self.editor.caret = clamped;
                        self.editor.anchor = None;
                    }
                }
                if let Some(index) = self.pending_jump {
                    if let Some(y) = target_y.or_else(|| self.offsets.get(&index).copied()) {
                        self.pending_jump = None;
                        self.materialize_hint = None;
                        let dest = (y - 8.0).max(0.0);
                        self.anim_current = dest;
                        crate::prof::mark(
                            "jump.applied",
                            &format!("block={index} y={y:.1} dest={dest:.1}"),
                        );
                        return offsets::scroll_to_y(dest);
                    }
                }
                Task::none()
            }
            Message::Jump(index) => self.jump_block(index),
            Message::Scroll(viewport) => {
                let offset = viewport.absolute_offset().y;
                crate::prof::scroll_input();
                self.viewport = Some(viewport);
                self.anim_current = offset;
                self.sync_ratio(offset);
                self.refresh_heading(offset);
                if self.offsets.is_empty() && !self.doc.headings.is_empty() {
                    return self.measure();
                }
                Task::none()
            }
            Message::Wheel(dy) => self.scroll_by(dy),
            Message::WheelPixels(dy) => self.scroll_by(dy),
            Message::PageUp => {
                if self.editing || self.modal_open() {
                    return Task::none();
                }
                let step = self
                    .viewport
                    .map(|v| (v.bounds().height * 0.88).max(160.0))
                    .unwrap_or(560.0);
                self.scroll_by(-step)
            }
            Message::PageDown => {
                if self.editing || self.modal_open() {
                    return Task::none();
                }
                let step = self
                    .viewport
                    .map(|v| (v.bounds().height * 0.88).max(160.0))
                    .unwrap_or(560.0);
                self.scroll_by(step)
            }
            Message::ScrollHome => {
                if self.editing || self.modal_open() {
                    return Task::none();
                }
                self.anim_current = 0.0;
                self.sync_ratio(0.0);
                offsets::scroll_to_y(0.0)
            }
            Message::ScrollEnd => {
                if self.editing || self.modal_open() {
                    return Task::none();
                }
                let max = self
                    .viewport
                    .map(|v| (v.content_bounds().height - v.bounds().height).max(0.0))
                    .unwrap_or(0.0);
                self.anim_current = max;
                self.sync_ratio(max);
                offsets::scroll_to_y(max)
            }
            Message::LineUp => {
                if self.editing || self.modal_open() {
                    return Task::none();
                }
                self.scroll_by(-84.0)
            }
            Message::LineDown => {
                if self.editing || self.modal_open() {
                    return Task::none();
                }
                self.scroll_by(84.0)
            }
            Message::ProbeFrame => {
                self.write_probe();
                Task::none()
            }
            Message::ProfileFrame(at) => {
                crate::prof::present_at(at);
                if crate::prof::auto() {
                    self.profile_tick()
                } else {
                    Task::none()
                }
            }
            Message::QuickInput(query) => {
                if let Some(quick) = self.quick.as_mut() {
                    quick.query = query;
                }
                Task::none()
            }
            Message::QuickOpen(path) => {
                if !self.can_leave_document() {
                    return Task::none();
                }
                self.quick = None;
                self.pending_anchor = None;
                let ratio = self.session.ratio_for(&path);
                self.open_path(path, ratio)
            }
            Message::QuickOpenFirst => {
                if !self.can_leave_document() {
                    return Task::none();
                }
                if let Some((path, _)) = self.quick_matches().into_iter().next() {
                    self.quick = None;
                    self.pending_anchor = None;
                    let ratio = self.session.ratio_for(&path);
                    return self.open_path(path, ratio);
                }
                Task::none()
            }
            Message::QuickClose => {
                self.quick = None;
                Task::none()
            }
            Message::Escape => {
                if self.quick.is_some() {
                    self.quick = None;
                } else if self.about_open {
                    self.about_open = false;
                } else if self.settings_open {
                    self.settings_open = false;
                } else if self.find_open {
                    self.find_open = false;
                    self.replace_open = false;
                    self.matches = Arc::new(Vec::new());
                    self.search = None;
                    self.current_match = None;
                    self.search_rev += 1;
                } else if self.editing {
                    if self.editor.dirty {
                        self.notice = Some(String::from("有未保存修改，按 Ctrl+S 保存"));
                    } else {
                        self.editing = false;
                        self.notice = None;
                    }
                }
                Task::none()
            }
            Message::KeyEnter => {
                if self.quick.is_some() {
                    return self.update(Message::QuickOpenFirst);
                }
                if self.find_open {
                    return self.update(Message::FindNext);
                }
                Task::none()
            }
            Message::KeyShiftEnter => {
                if self.find_open {
                    return self.update(Message::FindPrev);
                }
                Task::none()
            }
            Message::KeyF3 => {
                if self.find_open {
                    return self.update(Message::FindNext);
                }
                Task::none()
            }
            Message::KeyShiftF3 => {
                if self.find_open {
                    return self.update(Message::FindPrev);
                }
                Task::none()
            }
            Message::ShiftChanged(held) => {
                self.shift_held = held;
                Task::none()
            }
            Message::Doc(action) => self.handle_doc_action(action),
            Message::ImageDecoded => Task::none(),
            Message::Noop => Task::none(),
        }
    }

    fn handle_doc_action(&mut self, action: DocAction) -> Task<Message> {
        if matches!(&action, DocAction::InsertText(_)) {
            crate::prof::edit_input();
        }
        let action_span = crate::prof::span();
        match action {
            DocAction::SetSelection { caret, anchor } => {
                self.editor.caret = clamp_pos(&self.doc, caret);
                self.editor.anchor = anchor.map(|a| clamp_pos(&self.doc, a));
                Task::none()
            }
            DocAction::MoveWord { left, extend } => {
                if left {
                    self.editor.move_word_left(&self.doc, extend);
                } else {
                    self.editor.move_word_right(&self.doc, extend);
                }
                Task::none()
            }
            DocAction::MoveDocEdge { end, extend } => {
                if end {
                    self.editor.move_doc_end(&self.doc, extend);
                } else {
                    self.editor.move_doc_start(&self.doc, extend);
                }
                Task::none()
            }
            DocAction::SelectAll => {
                self.editor.select_all(&self.doc);
                Task::none()
            }
            DocAction::FollowLink(link) => self.follow_link(link),
            DocAction::CopyCode(text) => iced::clipboard::write(text),
            DocAction::DragState {
                active,
                vp_top,
                vp_bottom,
                max_y,
                win_x,
                win_y,
            } => {
                if active {
                    self.doc_drag = Some(DragScroll {
                        vp_top,
                        vp_bottom,
                        max_y,
                        last_x: win_x,
                        last_y: win_y,
                    });
                    self.drag_tick_at = Some(Instant::now());
                } else {
                    self.doc_drag = None;
                    self.drag_tick_at = None;
                }
                Task::none()
            }
            DocAction::ScrollToY(y) => offsets::scroll_to_y(y),
            DocAction::RequestImages(requests) => {
                let jobs: Vec<crate::images::ImageJob> = requests
                    .iter()
                    .filter_map(|(key, width)| self.images.request(key, *width))
                    .collect();
                Task::batch(jobs.into_iter().map(|job| {
                    Task::perform(async move { job.run() }, |_| Message::ImageDecoded)
                }))
            }
            DocAction::AdjustScrollY(dy) => {
                let seen = self.viewport.map(|v| v.absolute_offset().y).unwrap_or(0.0);
                let current = scroll_adjust_base(seen, self.anim_current);
                let target = (current + dy).max(0.0);
                self.anim_current = target;
                offsets::scroll_to_y(target)
            }
            mutating => {
                let prev_len = self.doc.blocks.len();
                let prev_block = self.editor.caret.block;
                let doc_path = self.path.clone();
                let changed = {
                    let doc_mut = Arc::make_mut(&mut self.doc);
                    match mutating {
                        DocAction::InsertText(text) => {
                            self.editor.insert_text(doc_mut, &text, doc_path.as_deref())
                        }
                        DocAction::Enter { shift } => {
                            self.editor.enter(doc_mut, shift, doc_path.as_deref())
                        }
                        DocAction::Tab { shift } => self.editor.tab(doc_mut, shift),
                        DocAction::Backspace => self.editor.backspace(doc_mut),
                        DocAction::Delete => self.editor.delete_forward(doc_mut),
                        DocAction::DeleteSelection => self.editor.delete_selection(doc_mut),
                        DocAction::ToggleFormat(fmt) => self.editor.toggle_format(doc_mut, fmt),
                        DocAction::InsertTable => self.editor.insert_table(doc_mut, 3, 3),
                        DocAction::TableOp(op) => self.editor.table_op(doc_mut, op),
                        DocAction::ToggleCheckbox(block_idx) => {
                            let ok = self.editor.toggle_task_checkbox(doc_mut, block_idx);
                            if ok && !self.editing {
                                self.notice = Some(String::from("有勾选改动，按 Ctrl+S 保存"));
                            }
                            ok
                        }
                        DocAction::Undo => self.editor.undo(doc_mut),
                        DocAction::Redo => self.editor.redo(doc_mut),
                        _ => false,
                    }
                };
                if changed {
                    let new_len = self.doc.blocks.len();
                    let new_block = self.editor.caret.block;
                    self.materialize_hint = None;
                    self.edited_block = if prev_len == new_len && prev_block == new_block {
                        Some(new_block)
                    } else {
                        None
                    };
                    self.doc_rev += 1;
                    self.offsets.clear();
                    if self.find_open && !self.find_input.is_empty() {
                        self.recompute_matches();
                    }
                }
                if crate::prof::edit_pending() {
                    crate::prof::report(
                        "edit.action",
                        &action_span,
                        &format!("blocks={} changed={changed}", self.doc.blocks.len()),
                    );
                }
                Task::none()
            }
        }
    }

    fn modal_open(&self) -> bool {
        self.quick.is_some() || self.about_open || self.settings_open
    }

    fn win<F>(&self, action: F) -> Task<Message>
    where
        F: FnOnce(iced::window::Id) -> Task<Message>,
    {
        match self.window_id {
            Some(id) => action(id),
            None => Task::none(),
        }
    }

    fn write_probe(&mut self) {
        if let Some(path) = self.probe.take() {
            let _ = std::fs::write(path, self.start.elapsed().as_millis().to_string());
        }
    }

    fn profile_tick(&mut self) -> Task<Message> {
        use std::sync::atomic::{AtomicU32, Ordering};
        static STEP: AtomicU32 = AtomicU32::new(0);
        let step = STEP.fetch_add(1, Ordering::Relaxed);
        match step {
            0 => {
                crate::prof::mark("auto.scroll", "down 120 x 96px then up 60 x 138px");
                self.scroll_by(96.0)
            }
            1..=119 => self.scroll_by(96.0),
            120..=179 => self.scroll_by(-138.0),
            180 => self.update(Message::OpenFind),
            181..=185 => {
                let query = ["的", "阅读", "Table", "中英文", "0123"][(step - 181) as usize];
                self.update(Message::FindInput(String::from(query)))
            }
            186 => {
                crate::prof::mark(
                    "auto.search",
                    &format!("query={:?} matches={}", self.find_input, self.matches.len()),
                );
                self.update(Message::CloseFind)
            }
            187 => {
                self.update(Message::ToggleEdit)
            }
            188 => {
                crate::prof::mark("auto.edit", "insert 40 chars in a mid-document block");
                let middle = self.doc.blocks.len() / 2;
                self.editor.caret = clamp_pos(&self.doc, DocPos::new(middle, 0, 4));
                self.jump_block(middle)
            }
            189 => Task::none(),
            190..=229 => self.update(Message::Doc(DocAction::InsertText(String::from("测")))),
            230 => Task::none(),
            231 => {
                crate::prof::mark(
                    "auto.edit.done",
                    &format!(
                        "block={} dirty={}",
                        self.editor.caret.block, self.editor.dirty
                    ),
                );
                crate::prof::report_frames();
                match self.window_id {
                    Some(id) => iced::window::close(id),
                    None => Task::none(),
                }
            }
            _ => Task::none(),
        }
    }

    fn persist_session(&mut self) {
        if std::env::var_os("SUDU_NO_SESSION").is_some() {
            return;
        }
        self.session.last_path = self.path.as_ref().map(|p| p.to_string_lossy().to_string());
        self.session.scroll_ratio = self.scroll_ratio;
        if let Some(path) = self.path.clone() {
            self.session.record_ratio(&path, self.scroll_ratio);
        }
        self.session.theme_idx = self.theme_idx;
        self.session.font_scale = self.font_scale;
        self.session.width_mode = self.width_mode;
        self.session.body_font = self.body_font.clone();
        self.session.code_font = self.code_font.clone();
        self.session.sidebar_open = self.sidebar_open;
        self.session.window_size = [self.window_size.width, self.window_size.height];
        if !self.maximized {
            if let Some(pos) = self.window_pos {
                self.session.window_pos = Some([pos.x, pos.y]);
            }
        }
        self.session.maximized = self.maximized;
        session::save(&self.session);
    }

    fn after_metrics_change(&mut self) -> Task<Message> {
        self.offsets.clear();
        self.current_heading = None;
        offsets::snap_to_ratio(self.scroll_ratio)
    }

    fn can_leave_document(&mut self) -> bool {
        if self.editor.dirty {
            self.notice = Some(String::from("有未保存修改，按 Ctrl+S 保存后再切换"));
            false
        } else {
            true
        }
    }

    fn toggle_edit_mode(&mut self) -> Task<Message> {
        if self.editing {
            if self.editor.dirty {
                self.save_doc(true)
            } else {
                self.editing = false;
                self.replace_open = false;
                self.notice = None;
                Task::none()
            }
        } else {
            self.begin_edit()
        }
    }

    fn begin_edit(&mut self) -> Task<Message> {
        self.editing = true;
        self.settings_open = false;
        self.quick = None;
        self.notice = None;
        self.editor.clamp(&self.doc);
        self.pending_edit_focus = true;
        self.measure()
    }

    fn save_doc(&mut self, exit_after: bool) -> Task<Message> {
        if !self.editing && !self.editor.dirty {
            return Task::none();
        }
        let source = doc::serialize(&self.doc);
        let path = match self.path.clone() {
            Some(path) => path,
            None => match rfd::FileDialog::new()
                .add_filter("Markdown", &["md", "markdown", "mdx"])
                .set_file_name("快速入门.md")
                .save_file()
            {
                Some(path) => path,
                None => return Task::none(),
            },
        };
        if let Err(error) = std::fs::write(&path, &source) {
            self.notice = Some(format!("保存失败：{error}"));
            return Task::none();
        }
        let mut saved_doc = doc::parse(&source, Some(&path));
        doc::rebuild_metadata(&mut saved_doc);
        self.doc = Arc::new(saved_doc);
        self.path = Some(path.clone());
        if self.root.is_none() {
            self.root = path.parent().map(Path::to_path_buf);
        }
        self.edited_block = None;
        self.doc_rev += 1;
        self.offsets.clear();
        self.editor.dirty = false;
        self.editor.clamp(&self.doc);
        self.notice = Some(String::from("已保存"));
        if exit_after {
            self.editing = false;
        }
        self.persist_session();
        self.measure()
    }

    fn sync_ratio(&mut self, offset: f32) {
        if let Some(viewport) = self.viewport {
            let content = viewport.content_bounds().height;
            let view = viewport.bounds().height;
            self.scroll_ratio = if content > view {
                (offset / (content - view)).clamp(0.0, 1.0)
            } else {
                0.0
            };
        }
    }

    fn body_face(&self, t: &Theme) -> iced::Font {
        custom_face(self.body_font.as_deref()).unwrap_or(t.body)
    }

    fn code_face(&self, t: &Theme) -> iced::Font {
        custom_face(self.code_font.as_deref()).unwrap_or(t.mono)
    }

    fn body_font_label(&self) -> String {
        self.body_font
            .clone()
            .unwrap_or_else(|| String::from(theme::body_font_name()))
    }

    fn code_font_label(&self) -> String {
        self.code_font
            .clone()
            .unwrap_or_else(|| String::from(theme::mono_font_name()))
    }

    fn ensure_font_catalog(&mut self) {
        if self.font_catalog.is_some() {
            return;
        }
        let span = crate::prof::span();
        let catalog = crate::fonts::Catalog::scan();
        crate::prof::report(
            "fonts.scan",
            &span,
            &format!(
                "body={} code={} [{}] / [{}]",
                catalog.body.len(),
                catalog.code.len(),
                catalog.body.join(","),
                catalog.code.join(",")
            ),
        );
        self.font_catalog = Some(catalog);
    }

    fn cycle_body_font(&mut self, step: i8) {
        self.ensure_font_catalog();
        let options = self
            .font_catalog
            .as_ref()
            .map(|catalog| catalog.body.clone())
            .unwrap_or_default();
        let next = crate::fonts::cycle(
            self.body_font.as_deref(),
            &options,
            theme::body_font_name(),
            step,
        );
        self.apply_fonts(next, self.code_font.clone());
    }

    fn cycle_code_font(&mut self, step: i8) {
        self.ensure_font_catalog();
        let options = self
            .font_catalog
            .as_ref()
            .map(|catalog| catalog.code.clone())
            .unwrap_or_default();
        let next = crate::fonts::cycle(
            self.code_font.as_deref(),
            &options,
            theme::mono_font_name(),
            step,
        );
        self.apply_fonts(self.body_font.clone(), next);
    }

    fn drag_autoscroll_tick(&mut self) -> Task<Message> {
        let Some(last) = self.doc_drag else {
            return Task::none();
        };
        if !crate::win::primary_mouse_down() {
            self.doc_drag = None;
            self.drag_tick_at = None;
            self.drag_cancel_rev += 1;
            return Task::none();
        }
        let hwnd = match self.window_hwnd.or_else(|| {
            let found = crate::win::find_main_window();
            self.window_hwnd = found;
            found
        }) {
            Some(hwnd) => hwnd,
            None => return Task::none(),
        };
        let (win_x, win_y) = crate::win::cursor_client_logical(hwnd, self.window_size.width)
            .filter(|(x, y)| x.is_finite() && y.is_finite())
            .unwrap_or((last.last_x, last.last_y));
        let now = Instant::now();
        let dt = self
            .drag_tick_at
            .map(|at| now.saturating_duration_since(at).as_secs_f32())
            .unwrap_or(0.016);
        self.drag_tick_at = Some(now);
        if let Some(drag) = self.doc_drag.as_mut() {
            drag.last_x = win_x;
            drag.last_y = win_y;
        }
        let velocity = autoscroll_velocity(win_y, last.vp_top, last.vp_bottom);
        let (current, max) = self.live_scroll_bounds();
        let Some(target) = autoscroll_target(velocity, dt, current, max) else {
            return Task::none();
        };
        self.anim_current = target;
        self.scroll_ratio = if max > 0.0 { target / max } else { 0.0 };
        self.drag_extend_rev += 1;
        self.drag_extend = Some(DragExtend {
            rev: self.drag_extend_rev,
            win_x,
            win_y,
            target_y: target,
        });
        crate::prof::mark(
            "autoscroll",
            &format!("y={target:.0} v={velocity:.0} dt={dt:.3}"),
        );
        offsets::scroll_to_y(target)
    }

    fn live_scroll_bounds(&self) -> (f32, f32) {
        match self.viewport {
            Some(viewport) => {
                let max = (viewport.content_bounds().height - viewport.bounds().height).max(0.0);
                let current = viewport.absolute_offset().y.clamp(0.0, max);
                (current, max)
            }
            None => (self.anim_current.max(0.0), self.doc_drag.map(|drag| drag.max_y).unwrap_or(0.0)),
        }
    }

    fn apply_fonts(&mut self, body: Option<String>, code: Option<String>) {
        if self.body_font == body && self.code_font == code {
            return;
        }
        for name in [body.as_deref(), code.as_deref()].into_iter().flatten() {
            if crate::fonts::is_external_family(name) {
                crate::fonts::load_external(name);
            }
        }
        self.body_font = body;
        self.code_font = code;
        self.fonts_rev += 1;
        self.persist_session();
    }

    fn scroll_by(&mut self, delta: f32) -> Task<Message> {
        crate::prof::scroll_input();
        let current = self
            .viewport
            .map(|viewport| viewport.absolute_offset().y)
            .unwrap_or(self.anim_current);
        let max = self
            .viewport
            .map(|viewport| (viewport.content_bounds().height - viewport.bounds().height).max(0.0));
        let target = match max {
            Some(max) => (current + delta).clamp(0.0, max),
            None => (current + delta).max(0.0),
        };
        if (target - current).abs() < 0.1 {
            return Task::none();
        }
        self.anim_current = target;
        self.sync_ratio(target);
        offsets::scroll_to_y(target)
    }

    fn refresh_heading(&mut self, offset: f32) {
        let probe = offset + 80.0;
        self.current_heading = self
            .doc
            .headings
            .iter()
            .enumerate()
            .rev()
            .find(|(_, heading)| {
                self.offsets
                    .get(&heading.block)
                    .is_some_and(|y| *y <= probe)
            })
            .map(|(index, _)| index);
    }

    fn recompute_matches(&mut self) {
        let span = crate::prof::span();
        let mut found = doc::find_matches(&self.doc, &self.find_input);
        if self.find_case_sensitive && !self.find_input.is_empty() {
            let needle = self.find_input.as_str();
            found.retain(|m| {
                self.doc
                    .blocks
                    .get(m.block)
                    .and_then(|b| b.plain.get(m.start..m.end))
                    .is_some_and(|slice| slice == needle)
            });
        }
        self.matches = Arc::new(found);
        self.search = if self.matches.is_empty() {
            None
        } else {
            Some(Arc::new(SearchIndex::new(
                self.matches.clone(),
                self.doc.blocks.len(),
            )))
        };
        if let Some(elapsed) = span.elapsed() {
            crate::prof::add(crate::prof::Bucket::Find, elapsed, 1);
            crate::prof::report(
                "find.full_text",
                &span,
                &format!(
                    "query={:?} source_bytes={} blocks={} matches={}",
                    self.find_input,
                    self.doc.source.len(),
                    self.doc.blocks.len(),
                    self.matches.len()
                ),
            );
        }
        self.current_match = if self.matches.is_empty() {
            None
        } else {
            Some(0)
        };
        self.search_rev += 1;
    }

    fn jump_current_match(&mut self) -> Task<Message> {
        match self.current_match.and_then(|index| self.matches.get(index)) {
            Some(found) => self.jump_block(found.block),
            None => Task::none(),
        }
    }

    fn jump_block(&mut self, index: usize) -> Task<Message> {
        self.pending_jump = Some(index);
        self.materialize_hint = Some(index);
        self.measure_target(Some(index))
    }

    fn follow_link(&mut self, link: Link) -> Task<Message> {
        match link {
            Link::External(url) => {
                if std::env::var_os("SUDU_NO_OPEN").is_none() {
                    let _ = open::that(&url);
                }
                self.last_link = Some(url);
                Task::none()
            }
            Link::Internal { path, anchor, .. } => {
                let same = self.path.as_ref().is_some_and(|current| current == &path);
                if same {
                    if let Some(anchor) = anchor {
                        self.jump_anchor(&anchor)
                    } else {
                        self.jump_block(0)
                    }
                } else {
                    self.pending_anchor = anchor;
                    let ratio = self.session.ratio_for(&path);
                    self.open_path(path, ratio)
                }
            }
        }
    }

    fn jump_anchor(&mut self, anchor: &str) -> Task<Message> {
        let anchor = doc::percent_decode(anchor);
        let block = self
            .doc
            .headings
            .iter()
            .find(|heading| heading.slug == anchor || heading.text == anchor)
            .map(|heading| heading.block);
        match block {
            Some(block) => self.jump_block(block),
            None => Task::none(),
        }
    }

    fn open_path(&mut self, path: PathBuf, ratio: Option<f32>) -> Task<Message> {
        self.persist_session();
        match doc::load(&path) {
            Ok(loaded) => {
                self.doc = Arc::new(loaded);
                if self.root.is_none() {
                    self.root = path.parent().map(Path::to_path_buf);
                }
                self.path = Some(path);
                self.edited_block = None;
                self.materialize_hint = None;
                self.doc_rev += 1;
                self.offsets.clear();
                self.current_heading = None;
                self.pending_jump = None;
                self.find_open = false;
                self.find_input.clear();
                self.matches = Arc::new(Vec::new());
                self.search = None;
                self.current_match = None;
                self.search_rev += 1;
                self.quick = None;
                self.notice = None;
                self.editing = false;
                self.editor.reset(&self.doc);
                self.anim_current = 0.0;
                self.scroll_ratio = ratio.unwrap_or(0.0).clamp(0.0, 1.0);
                let mut tasks = vec![offsets::snap_to_ratio(self.scroll_ratio), self.measure()];
                if let Some(anchor) = self.pending_anchor.take() {
                    if let Some(block) = self
                        .doc
                        .headings
                        .iter()
                        .find(|heading| heading.slug == anchor || heading.text == anchor)
                        .map(|heading| heading.block)
                    {
                        tasks.push(self.jump_block(block));
                    }
                }
                self.persist_session();
                Task::batch(tasks)
            }
            Err(error) => {
                self.notice = Some(error);
                Task::none()
            }
        }
    }

    fn measure(&self) -> Task<Message> {
        self.measure_target(self.pending_jump)
    }

    fn measure_target(&self, target: Option<usize>) -> Task<Message> {
        let headings = self.doc.headings.iter().map(|h| h.block).collect();
        offsets::collect(headings, target)
    }

    fn content_width(&self, max_width: f32) -> f32 {
        let sidebar = if self.sidebar_open {
            SIDEBAR_WIDTH
        } else {
            0.0
        };
        (self.window_size.width - sidebar - 120.0).clamp(MIN_CONTENT, max_width)
    }

    fn quick_matches(&self) -> Vec<(PathBuf, String)> {
        let Some(quick) = &self.quick else {
            return Vec::new();
        };
        let needle = quick.query.to_lowercase();
        let mut out = Vec::new();
        for file in quick.files.iter() {
            let relative = file
                .strip_prefix(&quick.root)
                .unwrap_or(file)
                .to_string_lossy()
                .replace('\\', "/");
            if needle.is_empty() || relative.to_lowercase().contains(&needle) {
                out.push((file.clone(), relative));
                if out.len() >= 8 {
                    break;
                }
            }
        }
        out
    }

    pub fn view(&self) -> Element<'_, Message> {
        let view_span = crate::prof::span();
        crate::prof::first_view();
        crate::prof::frame_begin();
        let all = theme::all();
        let t = &all[self.theme_idx];
        let pal = t.pal;
        let mut main_col = vec![self.header(t, pal)];
        if self.editing {
            main_col.push(self.edit_toolbar(pal));
        }
        main_col.push(row![self.sidebar(t, pal), self.content(t, pal)].height(Length::Fill).into());
        main_col.push(self.status(t, pal));
        let main = Column::with_children(main_col).height(Length::Fill);

        let mut layers: Vec<Element<'_, Message>> = vec![main.into()];
        if self.settings_open {
            layers.push(self.settings_overlay(t, pal));
        }
        if self.about_open {
            layers.push(self.about_overlay(t, pal));
        }
        if self.quick.is_some() {
            layers.push(self.quick_overlay(t, pal));
        }
        if !self.maximized {
            layers.extend(self.resize_edges());
        }
        let root: Element<'_, Message> = container(stack(layers))
            .width(Length::Fill)
            .height(Length::Fill)
            .style(move |_| styles::surface_canvas(pal))
            .into();
        if crate::prof::edit_pending() {
            crate::prof::report("edit.view", &view_span, "app.view");
        }
        root
    }

    fn header(&self, _t: &Theme, pal: Palette) -> Element<'_, Message> {
        let sidebar = icon_button(
            icons::sidebar(),
            16.0,
            self.sidebar_open,
            pal,
            Message::ToggleSidebar,
        );
        let mut title_items: Vec<Element<'_, Message>> = vec![
            text(self.source_name())
                .size(12)
                .color(pal.text_secondary)
                .wrapping(Wrapping::None)
                .into(),
        ];
        if self.editor.dirty {
            title_items.push(
                container(Space::new().width(6.0).height(6.0))
                    .style(move |_| container::Style {
                        background: Some(pal.warning.into()),
                        border: iced::border::rounded(RADIUS_PILL),
                        ..Default::default()
                    })
                    .into(),
            );
        }
        let title = mouse_area(
            container(
                Row::with_children(title_items)
                    .spacing(7)
                    .align_y(Alignment::Center),
            )
            .width(Length::Fill)
            .height(Length::Fill)
            .align_y(Vertical::Center)
            .clip(true)
            .padding(Padding {
                top: 0.0,
                right: 10.0,
                bottom: 0.0,
                left: 6.0,
            }),
        )
        .on_press(Message::DragWindow)
        .on_double_click(Message::ToggleMaximize);

        let save_btn: Element<'_, Message> = if self.editing || self.editor.dirty {
            icon_button(icons::save(), 15.0, self.editor.dirty, pal, Message::Save).into()
        } else {
            Space::new().width(Length::Fixed(0.0)).into()
        };

        let mode_pill = container(
            row![
                mode_pill_segment("阅读", icons::book(), !self.editing, pal, Message::SetEditing(false)),
                mode_pill_segment("编辑", icons::edit(), self.editing, pal, Message::SetEditing(true)),
            ]
            .spacing(2)
            .align_y(Alignment::Center),
        )
        .padding(2.0)
        .style(move |_| styles::surface_pill_group(pal));

        let search = icon_button(
            icons::search(),
            15.5,
            self.find_open,
            pal,
            Message::OpenFind,
        );
        let settings = icon_button(
            icons::settings(),
            15.5,
            self.settings_open,
            pal,
            Message::ToggleSettings,
        );
        let sep = container(Space::new().width(1.0).height(16.0)).style(move |_| container::Style {
            background: Some(pal.border_subtle.into()),
            ..Default::default()
        });
        let min = window_icon_button(icons::minimize(), false, pal, Message::Minimize);
        let max_icon = if self.maximized {
            icons::restore()
        } else {
            icons::maximize()
        };
        let max = window_icon_button(max_icon, false, pal, Message::ToggleMaximize);
        let close = window_icon_button(icons::close(), true, pal, Message::CloseWindow);
        column![
            container(
                row![
                    Space::new().width(6.0),
                    sidebar,
                    title,
                    save_btn,
                    Space::new().width(4.0),
                    mode_pill,
                    Space::new().width(4.0),
                    search,
                    settings,
                    Space::new().width(4.0),
                    sep,
                    Space::new().width(2.0),
                    min,
                    max,
                    close,
                ]
                .spacing(2)
                .height(Length::Fill)
                .align_y(Alignment::Center)
            )
            .height(Length::Fixed(HEADER_HEIGHT))
            .width(Length::Fill)
            .style(move |_| styles::surface_sidebar(pal)),
            hline(pal.border_subtle, 1.0)
        ]
        .into()
    }

    fn edit_toolbar(&self, pal: Palette) -> Element<'_, Message> {
        let mut items: Vec<Element<'_, Message>> = vec![
            toolbar_icon_btn(
                icons::bold(),
                false,
                pal,
                Message::Doc(DocAction::ToggleFormat(FormatKind::Bold)),
            ),
            toolbar_icon_btn(
                icons::italic(),
                false,
                pal,
                Message::Doc(DocAction::ToggleFormat(FormatKind::Italic)),
            ),
            toolbar_icon_btn(
                icons::code(),
                false,
                pal,
                Message::Doc(DocAction::ToggleFormat(FormatKind::Code)),
            ),
            toolbar_icon_btn(
                icons::strike(),
                false,
                pal,
                Message::Doc(DocAction::ToggleFormat(FormatKind::Strike)),
            ),
            toolbar_sep(pal),
            toolbar_icon_btn(icons::undo(), false, pal, Message::Doc(DocAction::Undo)),
            toolbar_icon_btn(icons::redo(), false, pal, Message::Doc(DocAction::Redo)),
            toolbar_icon_btn(
                icons::table(),
                false,
                pal,
                Message::Doc(DocAction::InsertTable),
            ),
        ];

        if let Some(block) = self.doc.blocks.get(self.editor.caret.block) {
            if let BlockKind::Table(tbl) = &block.kind {
                let cur_cell = tbl.cells.get(self.editor.caret.cell);
                let cell_info = cur_cell
                    .map(|c| format!("表 R{}·C{}", c.row + 1, c.col + 1))
                    .unwrap_or_else(|| String::from("表格"));
                items.extend([
                    toolbar_sep(pal),
                    text(cell_info).size(11).color(pal.text_muted).into(),
                    flat_button("+行", false, pal)
                        .on_press(Message::Doc(DocAction::TableOp(TableOp::InsertRowBelow)))
                        .into(),
                    flat_button("+上行", false, pal)
                        .on_press(Message::Doc(DocAction::TableOp(TableOp::InsertRowAbove)))
                        .into(),
                    flat_button("-行", false, pal)
                        .on_press(Message::Doc(DocAction::TableOp(TableOp::DeleteRow)))
                        .into(),
                    flat_button("+列", false, pal)
                        .on_press(Message::Doc(DocAction::TableOp(TableOp::InsertColRight)))
                        .into(),
                    flat_button("-列", false, pal)
                        .on_press(Message::Doc(DocAction::TableOp(TableOp::DeleteCol)))
                        .into(),
                    toolbar_icon_btn(
                        icons::align_left(),
                        cur_cell.is_some_and(|c| c.align == CellAlign::Left),
                        pal,
                        Message::Doc(DocAction::TableOp(TableOp::Align(CellAlign::Left))),
                    ),
                    toolbar_icon_btn(
                        icons::align_center(),
                        cur_cell.is_some_and(|c| c.align == CellAlign::Center),
                        pal,
                        Message::Doc(DocAction::TableOp(TableOp::Align(CellAlign::Center))),
                    ),
                    toolbar_icon_btn(
                        icons::align_right(),
                        cur_cell.is_some_and(|c| c.align == CellAlign::Right),
                        pal,
                        Message::Doc(DocAction::TableOp(TableOp::Align(CellAlign::Right))),
                    ),
                ]);
            }
        }

        items.push(Space::new().width(Length::Fill).into());
        items.push(
            text("点击正文编辑 · Tab 跳格 · Ctrl+S 保存")
                .size(11)
                .color(pal.text_muted)
                .into(),
        );

        column![
            container(
                Row::with_children(items)
                    .spacing(3)
                    .align_y(Alignment::Center)
                    .height(Length::Fill)
            )
            .height(Length::Fixed(32.0))
            .width(Length::Fill)
            .padding(Padding::from([0.0, 12.0]))
            .style(move |_| styles::surface_sidebar(pal)),
            hline(pal.border_subtle, 1.0)
        ]
        .into()
    }

    fn sidebar(&self, _t: &Theme, pal: Palette) -> Element<'_, Message> {
        if !self.sidebar_open {
            return Space::new().into();
        }
        let mut list = Column::new().spacing(2).width(Length::Fill);
        if self.doc.headings.is_empty() {
            list = list.push(
                container(text("本文没有标题").size(12).color(pal.text_muted))
                    .padding(Padding::from([14.0, 14.0])),
            );
        }
        for (index, heading) in self.doc.headings.iter().enumerate() {
            let selected = self.current_heading == Some(index);
            let level_indent = (heading.level.saturating_sub(1) as f32) * 12.0;
            let avail_px = (SIDEBAR_WIDTH - 1.0 - 16.0 - 18.0 - 9.0 - level_indent).max(60.0);
            let display_text = truncate_single_line(&heading.text, avail_px, 12.5);
            let text_color = if selected {
                pal.accent
            } else if heading.level == 1 {
                pal.text_primary
            } else {
                pal.text_secondary
            };
            let bar_color = if selected {
                pal.accent
            } else {
                Color::TRANSPARENT
            };
            let indicator = container(Space::new().width(3.0).height(14.0)).style(move |_| {
                container::Style {
                    background: Some(bar_color.into()),
                    border: iced::border::rounded(1.5),
                    ..Default::default()
                }
            });
            let label = container(
                text(display_text)
                    .size(12.5)
                    .wrapping(Wrapping::None)
                    .color(text_color),
            )
            .width(Length::Fill)
            .clip(true);
            let row_content = row![
                indicator,
                Space::new().width(6.0 + level_indent),
                label,
            ]
            .align_y(Alignment::Center)
            .width(Length::Fill);
            let item = button(row_content)
                .width(Length::Fill)
                .padding(Padding {
                    top: 5.5,
                    right: 10.0,
                    bottom: 5.5,
                    left: 6.0,
                })
                .on_press(Message::Jump(heading.block))
                .style(move |_, status| styles::sidebar_item_style(pal, selected, status));
            list = list.push(container(item).padding(Padding::from([0.0, 8.0])));
        }
        let header = row![
            text("大纲").size(12).color(pal.text_secondary),
            Space::new().width(Length::Fill),
            text(format!("{}", self.doc.headings.len()))
                .size(11)
                .color(pal.text_muted)
        ]
        .padding(Padding::from([10.0, 14.0]))
        .align_y(Alignment::Center);
        let body = container(list).padding(Padding {
            top: 6.0,
            right: 0.0,
            bottom: 16.0,
            left: 0.0,
        });
        let panel = container(column![
            header,
            hline(pal.border_subtle, 1.0),
            scrollable(body)
                .height(Length::Fill)
                .direction(scrollable::Direction::Vertical(styles::thin_scrollbar()))
                .style(move |_, status| styles::scrollable_style(pal, pal.bg_sidebar, status))
        ])
        .width(Length::Fixed(SIDEBAR_WIDTH - 1.0))
        .height(Length::Fill)
        .style(move |_| styles::surface_sidebar(pal));
        row![panel, vline(pal.border_subtle, 1.0)]
            .height(Length::Fill)
            .into()
    }

    fn content(&self, t: &Theme, pal: Palette) -> Element<'_, Message> {
        let width = self.content_width(effective_max_width(self.width_mode, t.width));
        let search = if self.find_open {
            self.search.clone()
        } else {
            None
        };
        let doc_widget = DocWidget {
            id: offsets::doc_id(),
            doc: self.doc.clone(),
            doc_rev: self.doc_rev,
            edited_block: self.edited_block,
            materialize_hint: self.materialize_hint,
            images: self.images.clone(),
            pal,
            theme_idx: self.theme_idx,
            body_font: self.body_face(t),
            mono_font: self.code_face(t),
            fonts_rev: self.fonts_rev,
            drag_extend: self
                .drag_extend
                .map(|extend| (extend.rev, extend.win_x, extend.win_y, extend.target_y)),
            drag_cancel_rev: self.drag_cancel_rev,
            size: t.size * self.font_scale,
            line: t.line,
            content_width: width,
            editing: self.editing,
            overlay_open: self.modal_open(),
            caret: self.editor.caret,
            anchor: self.editor.anchor,
            search,
            search_current: self.current_match,
            search_rev: self.search_rev,
            renders: self.renders.clone(),
            on_action: Box::new(Message::Doc),
        }
        .into_element();

        let paper = container(doc_widget)
            .width(Length::Fixed(width))
            .padding(Padding {
                top: 24.0,
                right: 0.0,
                bottom: 40.0,
                left: 0.0,
            });
        let centered = container(paper).width(Length::Fill).center_x(Length::Fill);
        let scroller = crate::smooth::SmoothScroll::new(
            scrollable(centered)
                .id(offsets::body_id())
                .on_scroll(Message::Scroll)
                .height(Length::Fill)
                .direction(scrollable::Direction::Vertical(styles::thin_scrollbar()))
                .style(move |_, status| styles::scrollable_style(pal, pal.bg_canvas, status)),
            t.size * self.font_scale * t.line,
            self.shift_held,
        );
        let base: Element<'_, Message> = scroller.into();
        let layers = if self.find_open {
            vec![base, self.find_bar(t, pal)]
        } else {
            vec![base]
        };
        stack(layers).into()
    }

    fn find_bar(&self, _t: &Theme, pal: Palette) -> Element<'_, Message> {
        let has_hits = !self.find_input.is_empty() && !self.matches.is_empty();
        let count = if has_hits {
            format!(
                "{} / {}",
                self.current_match.map(|index| index + 1).unwrap_or(0),
                self.matches.len()
            )
        } else {
            String::from("0 / 0")
        };
        let search_input = container(
            row![
                svg_icon(icons::search(), 14.0, pal.text_muted),
                text_input("查找…", &self.find_input)
                    .id(find_input_id())
                    .on_input(Message::FindInput)
                    .on_submit(Message::FindNext)
                    .size(12.5)
                    .padding(Padding::from([4.0, 2.0]))
                    .width(Length::Fill)
                    .style(move |_, _| styles::transparent_input(pal)),
            ]
            .spacing(6)
            .align_y(Alignment::Center),
        )
        .width(Length::Fixed(186.0))
        .padding(Padding::from([2.0, 8.0]))
        .style(move |_| styles::surface_input_box(pal));

        let case_btn = button(
            container(svg_icon(
                icons::match_case(),
                15.0,
                if self.find_case_sensitive {
                    pal.accent
                } else {
                    pal.text_secondary
                },
            ))
            .center_x(Length::Fill)
            .center_y(Length::Fill),
        )
        .width(Length::Fixed(26.0))
        .height(Length::Fixed(26.0))
        .padding(0.0)
        .on_press(Message::ToggleFindCase)
        .style(move |_, status| styles::square_toggle_style(pal, self.find_case_sensitive, status));

        let (badge_bg, badge_fg) = if has_hits {
            (pal.badge_bg, pal.badge_text)
        } else {
            (pal.bg_code, pal.text_muted)
        };
        let count_pill = container(text(count).size(11).color(badge_fg))
            .padding(Padding::from([3.0, 8.0]))
            .style(move |_| styles::surface_badge(badge_bg, badge_fg));

        let mut top_row = vec![
            search_input.into(),
            case_btn.into(),
            count_pill.into(),
            compact_icon_btn(icons::chevron_up(), 14.0, false, pal, Message::FindPrev),
            compact_icon_btn(icons::chevron_down(), 14.0, false, pal, Message::FindNext),
        ];
        if self.editing {
            top_row.push(compact_icon_btn(
                icons::replace(),
                13.5,
                self.replace_open,
                pal,
                Message::ToggleReplaceRow,
            ));
        }
        top_row.push(compact_icon_btn(
            icons::close(),
            13.5,
            false,
            pal,
            Message::CloseFind,
        ));

        let mut card_rows: Vec<Element<'_, Message>> = vec![
            Row::with_children(top_row)
                .spacing(5)
                .align_y(Alignment::Center)
                .into(),
        ];

        if self.editing && self.replace_open {
            let replace_input = container(
                row![
                    svg_icon(icons::replace(), 13.0, pal.text_muted),
                    text_input("替换为…", &self.replace_input)
                        .id(replace_input_id())
                        .on_input(Message::ReplaceInput)
                        .on_submit(Message::ReplaceCurrent)
                        .size(12.5)
                        .padding(Padding::from([4.0, 2.0]))
                        .width(Length::Fill)
                        .style(move |_, _| styles::transparent_input(pal)),
                ]
                .spacing(6)
                .align_y(Alignment::Center),
            )
            .width(Length::Fixed(186.0))
            .padding(Padding::from([2.0, 8.0]))
            .style(move |_| styles::surface_input_box(pal));
            card_rows.push(
                row![
                    replace_input,
                    flat_button("替换", false, pal).on_press(Message::ReplaceCurrent),
                    flat_button("全部", false, pal).on_press(Message::ReplaceAll),
                ]
                .spacing(6)
                .align_y(Alignment::Center)
                .into(),
            );
        }

        let bar = mouse_area(
            container(Column::with_children(card_rows).spacing(7))
                .padding(Padding::from([8.0, 10.0]))
                .style(move |_| styles::surface_popover(pal)),
        )
        .on_press(Message::Noop);
        container(bar)
            .width(Length::Fill)
            .height(Length::Fill)
            .align_x(Horizontal::Right)
            .align_y(Vertical::Top)
            .padding(Padding {
                top: 12.0,
                right: 18.0,
                bottom: 0.0,
                left: 0.0,
            })
            .into()
    }

    fn settings_overlay(&self, t: &Theme, pal: Palette) -> Element<'_, Message> {
        let scrim = mouse_area(
            container(Space::new())
                .width(Length::Fill)
                .height(Length::Fill),
        )
        .on_press(Message::CloseSettings);
        let menu = mouse_area(self.settings_menu(t, pal)).on_press(Message::Noop);
        stack(vec![
            scrim.into(),
            container(menu)
                .width(Length::Fill)
                .height(Length::Fill)
                .align_x(Horizontal::Right)
                .align_y(Vertical::Top)
                .padding(Padding {
                    top: HEADER_HEIGHT + 6.0,
                    right: 8.0,
                    bottom: 0.0,
                    left: 0.0,
                })
                .into(),
        ])
        .into()
    }

    fn settings_menu(&self, t: &Theme, pal: Palette) -> Element<'_, Message> {
        let all = theme::all();
        let mut swatch_row = Row::new().spacing(8).align_y(Alignment::Center);
        for &idx in &UI_THEME_ORDER {
            let item_theme = &all[idx];
            let selected = idx == self.theme_idx;
            let swatch_fill = item_theme.pal.swatch;
            let swatch_edge = if item_theme.dark {
                Color::from_rgba(1.0, 1.0, 1.0, 0.22)
            } else {
                Color::from_rgba(0.0, 0.0, 0.0, 0.14)
            };
            let dot = container(Space::new().width(24.0).height(24.0)).style(move |_| {
                container::Style {
                    background: Some(swatch_fill.into()),
                    border: Border {
                        color: swatch_edge,
                        width: 1.0,
                        radius: RADIUS_PILL.into(),
                    },
                    ..Default::default()
                }
            });
            let ring = button(container(dot).center_x(Length::Fill).center_y(Length::Fill))
                .width(Length::Fixed(34.0))
                .height(Length::Fixed(34.0))
                .padding(3.0)
                .on_press(Message::SetTheme(idx))
                .style(move |_, status| styles::swatch_ring_style(pal, selected, status));
            let label = text(item_theme.name)
                .size(10.5)
                .color(if selected { pal.accent } else { pal.text_muted });
            swatch_row = swatch_row.push(
                column![ring, label]
                    .spacing(4)
                    .align_x(Alignment::Center),
            );
        }

        let font_px = format!("{:.0}px", t.size * self.font_scale);
        let stepper = container(
            row![
                icon_button(icons::minus(), 14.0, false, pal, Message::FontDec),
                container(text(font_px).size(12).color(pal.text_primary))
                    .width(Length::Fixed(42.0))
                    .center_x(Length::Fixed(42.0)),
                icon_button(icons::plus(), 14.0, false, pal, Message::FontInc),
            ]
            .spacing(2)
            .align_y(Alignment::Center),
        )
        .padding(2.0)
        .style(move |_| styles::surface_segment_group(pal));

        let font_row = row![
            text("字号").size(12.5).color(pal.text_primary),
            Space::new().width(Length::Fill),
            stepper,
        ]
        .padding(Padding::from([4.0, 6.0]))
        .align_y(Alignment::Center);

        let width_seg = container(
            row![
                width_segment("窄", 0, self.width_mode == 0, pal),
                width_segment("适中", 1, self.width_mode == 1, pal),
                width_segment("宽", 2, self.width_mode == 2, pal),
            ]
            .spacing(2)
            .align_y(Alignment::Center),
        )
        .padding(2.0)
        .style(move |_| styles::surface_segment_group(pal));

        let width_row = row![
            text("版心").size(12.5).color(pal.text_primary),
            Space::new().width(Length::Fill),
            width_seg,
        ]
        .padding(Padding::from([4.0, 6.0]))
        .align_y(Alignment::Center);

        let body_row = font_cycle_row(
            "正文",
            &self.body_font_label(),
            pal,
            Message::CycleBodyFont(-1),
            Message::CycleBodyFont(1),
        );
        let code_row = font_cycle_row(
            "代码",
            &self.code_font_label(),
            pal,
            Message::CycleCodeFont(-1),
            Message::CycleCodeFont(1),
        );

        let menu = column![
            section_label("主题", pal),
            container(swatch_row)
                .width(Length::Fill)
                .padding(Padding::from([4.0, 6.0]))
                .center_x(Length::Fill),
            Space::new().height(4.0),
            hline(pal.border_subtle, 1.0),
            Space::new().height(4.0),
            font_row,
            width_row,
            body_row,
            code_row,
            Space::new().height(4.0),
            hline(pal.border_subtle, 1.0),
            Space::new().height(2.0),
            menu_row(
                "大纲侧栏",
                "Ctrl+B",
                Some(self.sidebar_open),
                Message::ToggleSidebar,
                pal,
            ),
            menu_row(
                "所见即所得编辑",
                "Ctrl+E",
                Some(self.editing),
                Message::ToggleEdit,
                pal,
            ),
            menu_row(
                "在本文中查找",
                "Ctrl+F",
                Some(self.find_open),
                Message::OpenFind,
                pal,
            ),
            menu_row("打开文件…", "Ctrl+O", None, Message::OpenFile, pal),
            menu_row(
                "打开文件夹…",
                "Ctrl+Shift+O",
                None,
                Message::OpenFolder,
                pal,
            ),
            menu_row("重读文件", "Ctrl+R", None, Message::Reload, pal),
            Space::new().height(2.0),
            hline(pal.border_subtle, 1.0),
            Space::new().height(2.0),
            menu_row("关于素读", "", None, Message::ToggleAbout, pal),
        ]
        .spacing(2)
        .width(Length::Fill);

        container(menu.padding(Padding::from([8.0, 10.0])))
            .width(Length::Fixed(268.0))
            .style(move |_| styles::surface_popover(pal))
            .into()
    }

    fn about_overlay(&self, t: &Theme, pal: Palette) -> Element<'_, Message> {
        let scrim = mouse_area(
            container(Space::new())
                .width(Length::Fill)
                .height(Length::Fill),
        )
        .on_press(Message::CloseAbout);
        let card = mouse_area(
            container(
                column![
                    text("素读").size(24).font(t.body).color(pal.text_primary),
                    text("轻量中文 Markdown 阅读与所见即所得编辑器")
                        .size(13)
                        .color(pal.text_secondary),
                    hline(pal.border_subtle, 1.0),
                    text("阅读：PageUp/PageDown 翻页 · 拖选跨段跨表复制 · Ctrl+F 查找")
                        .size(11)
                        .color(pal.text_muted),
                    text("编辑：Ctrl+E 进入所见即所得 · Tab 跳表单元格 · Alt+方向键 增删行列")
                        .size(11)
                        .color(pal.text_muted),
                    text("格式：Ctrl+Shift+B/I/K/X 粗斜码删 · Ctrl+Z/Y 撤销重做 · Ctrl+S 保存")
                        .size(11)
                        .color(pal.text_muted),
                    flat_button("关闭", false, pal).on_press(Message::CloseAbout),
                ]
                .spacing(10)
                .padding(Padding::from([20.0, 22.0]))
                .align_x(Alignment::Center),
            )
            .width(Length::Fixed(420.0))
            .style(move |_| styles::surface_popover(pal)),
        )
        .on_press(Message::Noop);
        stack(vec![
            scrim.into(),
            container(card)
                .width(Length::Fill)
                .height(Length::Fill)
                .align_x(Horizontal::Center)
                .align_y(Vertical::Center)
                .into(),
        ])
        .into()
    }

    fn quick_overlay(&self, _t: &Theme, pal: Palette) -> Element<'_, Message> {
        let scrim = mouse_area(
            container(Space::new())
                .width(Length::Fill)
                .height(Length::Fill),
        )
        .on_press(Message::QuickClose);
        let input = container(
            row![
                svg_icon(icons::folder(), 14.5, pal.text_muted),
                text_input(
                    "搜索文件…",
                    &self
                        .quick
                        .as_ref()
                        .map(|q| q.query.clone())
                        .unwrap_or_default(),
                )
                .id(quick_input_id())
                .on_input(Message::QuickInput)
                .on_submit(Message::QuickOpenFirst)
                .size(13)
                .padding(Padding::from([6.0, 4.0]))
                .width(Length::Fill)
                .style(move |_, _| styles::transparent_input(pal)),
            ]
            .spacing(8)
            .align_y(Alignment::Center),
        )
        .padding(Padding::from([2.0, 10.0]))
        .width(Length::Fill)
        .style(move |_| styles::surface_input_box(pal));

        let mut list = Column::new().spacing(2).width(Length::Fill);
        for (path, relative) in self.quick_matches() {
            list = list.push(
                button(text(relative).size(12).color(pal.text_primary))
                    .width(Length::Fill)
                    .padding(Padding::from([6.0, 8.0]))
                    .on_press(Message::QuickOpen(path))
                    .style(move |_, status| styles::menu_row_style(pal, status)),
            );
        }
        if self.quick_matches().is_empty() {
            list = list.push(
                container(text("没有匹配的文件").size(12).color(pal.text_muted))
                    .padding(Padding::from([10.0, 8.0])),
            );
        }
        let card = mouse_area(
            container(
                column![
                    input,
                    hline(pal.border_subtle, 1.0),
                    scrollable(list)
                        .height(Length::Fixed(240.0))
                        .direction(scrollable::Direction::Vertical(styles::thin_scrollbar()))
                        .style(move |_, status| styles::scrollable_style(pal, pal.bg_surface, status)),
                    text(
                        self.quick
                            .as_ref()
                            .map(|quick| format!("共 {} 个 Markdown 文件", quick.files.len()))
                            .unwrap_or_default()
                    )
                    .size(11)
                    .color(pal.text_muted),
                ]
                .spacing(8)
                .padding(Padding::from([14.0, 14.0])),
            )
            .width(Length::Fixed(560.0))
            .style(move |_| styles::surface_popover(pal)),
        )
        .on_press(Message::Noop);
        stack(vec![
            scrim.into(),
            container(card)
                .width(Length::Fill)
                .height(Length::Fill)
                .align_x(Horizontal::Center)
                .align_y(Vertical::Top)
                .padding(Padding {
                    top: 80.0,
                    right: 0.0,
                    bottom: 0.0,
                    left: 0.0,
                })
                .into(),
        ])
        .into()
    }

    fn status(&self, _t: &Theme, pal: Palette) -> Element<'_, Message> {
        let notice = self
            .notice
            .clone()
            .or_else(|| self.last_link.clone())
            .unwrap_or_default();
        let progress = if self.editing {
            format!("编辑 · 块 {}/{}", self.editor.caret.block + 1, self.doc.blocks.len().max(1))
        } else {
            format!("{:.0}%", self.scroll_ratio * 100.0)
        };
        let words = format!("{} 字", self.doc.words);
        let lines = format!("{} 行", self.doc.lines);
        column![
            hline(pal.border_subtle, 1.0),
            container(
                row![
                    text(progress).size(11).color(pal.text_muted),
                    text(words).size(11).color(pal.text_muted),
                    text(lines).size(11).color(pal.text_muted),
                    Space::new().width(Length::Fill),
                    text(notice).size(11).color(pal.text_muted),
                    text(self.source_name()).size(11).color(pal.text_muted),
                ]
                .spacing(14)
                .align_y(Alignment::Center)
            )
            .height(Length::Fixed(STATUS_HEIGHT))
            .width(Length::Fill)
            .padding(Padding::from([0.0, 14.0]))
            .style(move |_| styles::surface_sidebar(pal))
        ]
        .into()
    }

    fn resize_edges(&self) -> Vec<Element<'_, Message>> {
        vec![
            resize_strip(
                iced::window::Direction::North,
                Length::Fill,
                Length::Fixed(4.0),
                Horizontal::Center,
                Vertical::Top,
                iced::mouse::Interaction::ResizingVertically,
            ),
            resize_strip(
                iced::window::Direction::South,
                Length::Fill,
                Length::Fixed(4.0),
                Horizontal::Center,
                Vertical::Bottom,
                iced::mouse::Interaction::ResizingVertically,
            ),
            resize_strip(
                iced::window::Direction::West,
                Length::Fixed(4.0),
                Length::Fill,
                Horizontal::Left,
                Vertical::Center,
                iced::mouse::Interaction::ResizingHorizontally,
            ),
            resize_strip(
                iced::window::Direction::East,
                Length::Fixed(4.0),
                Length::Fill,
                Horizontal::Right,
                Vertical::Center,
                iced::mouse::Interaction::ResizingHorizontally,
            ),
            resize_strip(
                iced::window::Direction::NorthWest,
                Length::Fixed(8.0),
                Length::Fixed(8.0),
                Horizontal::Left,
                Vertical::Top,
                iced::mouse::Interaction::ResizingDiagonallyDown,
            ),
            resize_strip(
                iced::window::Direction::NorthEast,
                Length::Fixed(8.0),
                Length::Fixed(8.0),
                Horizontal::Right,
                Vertical::Top,
                iced::mouse::Interaction::ResizingDiagonallyUp,
            ),
            resize_strip(
                iced::window::Direction::SouthWest,
                Length::Fixed(8.0),
                Length::Fixed(8.0),
                Horizontal::Left,
                Vertical::Bottom,
                iced::mouse::Interaction::ResizingDiagonallyUp,
            ),
            resize_strip(
                iced::window::Direction::SouthEast,
                Length::Fixed(8.0),
                Length::Fixed(8.0),
                Horizontal::Right,
                Vertical::Bottom,
                iced::mouse::Interaction::ResizingDiagonallyDown,
            ),
        ]
    }
}

fn window_event((id, event): (iced::window::Id, iced::window::Event)) -> Option<Message> {
    match event {
        iced::window::Event::Opened { size, .. } => Some(Message::WindowOpened(id, size)),
        iced::window::Event::Moved(pos) => Some(Message::WindowMoved(pos)),
        iced::window::Event::Resized(size) => Some(Message::WindowResized(size)),
        iced::window::Event::CloseRequested => Some(Message::WindowCloseRequested(id)),
        _ => None,
    }
}

fn window_event_probe((id, event): (iced::window::Id, iced::window::Event)) -> Option<Message> {
    match event {
        iced::window::Event::Focused => Some(Message::ProbeFrame),
        other => window_event((id, other)),
    }
}

fn window_event_profile((id, event): (iced::window::Id, iced::window::Event)) -> Option<Message> {
    match &event {
        iced::window::Event::Opened { .. } => crate::prof::window_opened(),
        _ => {}
    }
    window_event((id, event))
}

fn key_event(
    event: iced::Event,
    status: iced::event::Status,
    _window: iced::window::Id,
) -> Option<Message> {
    if let iced::Event::Keyboard(iced::keyboard::Event::ModifiersChanged(modifiers)) = event {
        return Some(Message::ShiftChanged(modifiers.shift()));
    }
    if status == iced::event::Status::Captured {
        return None;
    }
    let iced::Event::Keyboard(iced::keyboard::Event::KeyPressed { key, modifiers, .. }) = event
    else {
        return None;
    };
    let command = modifiers.command();
    let shift = modifiers.shift();
    match key {
        iced::keyboard::Key::Named(iced::keyboard::key::Named::Escape) => Some(Message::Escape),
        iced::keyboard::Key::Named(iced::keyboard::key::Named::Enter) if shift => {
            Some(Message::KeyShiftEnter)
        }
        iced::keyboard::Key::Named(iced::keyboard::key::Named::Enter) => Some(Message::KeyEnter),
        iced::keyboard::Key::Named(iced::keyboard::key::Named::F3) if shift => {
            Some(Message::KeyShiftF3)
        }
        iced::keyboard::Key::Named(iced::keyboard::key::Named::F3) => Some(Message::KeyF3),
        iced::keyboard::Key::Named(iced::keyboard::key::Named::PageUp) => Some(Message::PageUp),
        iced::keyboard::Key::Named(iced::keyboard::key::Named::PageDown) => {
            Some(Message::PageDown)
        }
        iced::keyboard::Key::Named(iced::keyboard::key::Named::Home) if !command => {
            Some(Message::ScrollHome)
        }
        iced::keyboard::Key::Named(iced::keyboard::key::Named::End) if !command => {
            Some(Message::ScrollEnd)
        }
        iced::keyboard::Key::Named(iced::keyboard::key::Named::ArrowUp) if !command => {
            Some(Message::LineUp)
        }
        iced::keyboard::Key::Named(iced::keyboard::key::Named::ArrowDown) if !command => {
            Some(Message::LineDown)
        }
        iced::keyboard::Key::Character(c) if command => match c.to_ascii_lowercase().as_str() {
            "b" if !shift => Some(Message::ToggleSidebar),
            "f" => Some(Message::OpenFind),
            "h" => Some(Message::OpenReplace),
            "e" => Some(Message::ToggleEdit),
            "s" => Some(Message::Save),
            "o" if shift => Some(Message::OpenFolder),
            "o" => Some(Message::OpenFile),
            "p" => Some(Message::OpenFolder),
            "t" => Some(Message::NextTheme),
            "r" => Some(Message::Reload),
            "=" | "+" => Some(Message::FontInc),
            "-" => Some(Message::FontDec),
            _ => None,
        },
        _ => None,
    }
}

fn find_input_id() -> iced::widget::Id {
    iced::widget::Id::new("find-input")
}

fn replace_input_id() -> iced::widget::Id {
    iced::widget::Id::new("replace-input")
}

fn quick_input_id() -> iced::widget::Id {
    iced::widget::Id::new("quick-input")
}

fn effective_max_width(width_mode: usize, theme_width: f32) -> f32 {
    match width_mode {
        0 => 640.0,
        2 => 920.0,
        _ => theme_width,
    }
}

const AUTOSCROLL_ZONE: f32 = 36.0;
const AUTOSCROLL_REACH: f32 = 160.0;
const AUTOSCROLL_INNER_MIN: f32 = 180.0;
const AUTOSCROLL_INNER_MAX: f32 = 520.0;
const AUTOSCROLL_OUTER_MAX: f32 = 2800.0;
const AUTOSCROLL_CAP: f32 = 3200.0;
const AUTOSCROLL_DT_MAX: f32 = 0.05;

fn autoscroll_velocity(win_y: f32, vp_top: f32, vp_bottom: f32) -> f32 {
    if win_y < vp_top {
        let t = ((vp_top - win_y) / AUTOSCROLL_REACH).min(1.0);
        -(AUTOSCROLL_INNER_MAX + (AUTOSCROLL_OUTER_MAX - AUTOSCROLL_INNER_MAX) * t * t)
            .min(AUTOSCROLL_CAP)
    } else if win_y > vp_bottom {
        let t = ((win_y - vp_bottom) / AUTOSCROLL_REACH).min(1.0);
        (AUTOSCROLL_INNER_MAX + (AUTOSCROLL_OUTER_MAX - AUTOSCROLL_INNER_MAX) * t * t)
            .min(AUTOSCROLL_CAP)
    } else if win_y <= vp_top + AUTOSCROLL_ZONE {
        let t = (vp_top + AUTOSCROLL_ZONE - win_y) / AUTOSCROLL_ZONE;
        -(AUTOSCROLL_INNER_MIN + (AUTOSCROLL_INNER_MAX - AUTOSCROLL_INNER_MIN) * t)
    } else if win_y >= vp_bottom - AUTOSCROLL_ZONE {
        let t = (win_y - (vp_bottom - AUTOSCROLL_ZONE)) / AUTOSCROLL_ZONE;
        AUTOSCROLL_INNER_MIN + (AUTOSCROLL_INNER_MAX - AUTOSCROLL_INNER_MIN) * t
    } else {
        0.0
    }
}

fn autoscroll_target(velocity: f32, dt: f32, current: f32, max: f32) -> Option<f32> {
    if velocity == 0.0 || max <= 0.5 {
        return None;
    }
    let dy = velocity * dt.clamp(0.0, AUTOSCROLL_DT_MAX);
    let target = (current + dy).clamp(0.0, max);
    ((target - current).abs() > 0.25).then_some(target)
}

fn drag_tick_subscription() -> iced::Subscription<Message> {
    iced::Subscription::run(|| {
        iced::stream::channel(8, |mut sender: iced::futures::channel::mpsc::Sender<Message>| async move {
            std::thread::spawn(move || loop {
                std::thread::sleep(std::time::Duration::from_millis(16));
                if sender.try_send(Message::DragAutoScrollTick).is_err() {
                    break;
                }
            });
            std::future::pending::<()>().await;
        })
    })
}
fn custom_face(name: Option<&str>) -> Option<iced::Font> {
    let name = name.filter(|value| !value.is_empty())?;
    Some(crate::fonts::font(
        name,
        iced::font::Weight::Normal,
        iced::font::Style::Normal,
    ))
}

fn font_cycle_row(
    label: &'static str,
    name: &str,
    pal: Palette,
    previous: Message,
    next: Message,
) -> Element<'static, Message> {
    let shown = truncate_single_line(name, 132.0, 12.0);
    let cycler = container(
        row![
            icon_button(icons::chevron_left(), 13.0, false, pal, previous),
            container(text(shown).size(12).color(pal.text_primary))
                .width(Length::Fixed(140.0))
                .center_x(Length::Fixed(140.0)),
            icon_button(icons::chevron_right(), 13.0, false, pal, next),
        ]
        .align_y(Alignment::Center),
    )
    .padding(2.0)
    .style(move |_| styles::surface_segment_group(pal));

    row![
        text(label).size(12.5).color(pal.text_primary),
        Space::new().width(Length::Fill),
        cycler,
    ]
    .padding(Padding::from([4.0, 6.0]))
    .align_y(Alignment::Center)
    .into()
}

fn scroll_adjust_base(seen: f32, intended: f32) -> f32 {
    if (seen - intended).abs() > 0.5 {
        intended
    } else {
        seen
    }
}

fn truncate_single_line(input: &str, max_px: f32, font_size: f32) -> String {
    let mut used = 0.0f32;
    let limit = (max_px - font_size * 0.9).max(font_size);
    for (idx, ch) in input.char_indices() {
        let w = if ch.is_ascii() {
            if ch.is_ascii_uppercase() || ch.is_ascii_digit() {
                font_size * 0.62
            } else {
                font_size * 0.52
            }
        } else {
            font_size * 1.0
        };
        if used + w > limit {
            let mut out = input[..idx].trim_end().to_string();
            out.push('…');
            return out;
        }
        used += w;
    }
    input.to_string()
}

fn scan_markdown(root: &Path) -> Vec<PathBuf> {
    fn walk(dir: &Path, out: &mut Vec<PathBuf>) {
        if out.len() >= 3000 {
            return;
        }
        let Ok(entries) = std::fs::read_dir(dir) else {
            return;
        };
        for entry in entries.flatten() {
            let path = entry.path();
            let Ok(file_type) = entry.file_type() else {
                continue;
            };
            if file_type.is_dir() {
                let name = path
                    .file_name()
                    .and_then(|name| name.to_str())
                    .unwrap_or("");
                if name.starts_with('.')
                    || matches!(name, "node_modules" | "target" | "dist" | "build")
                {
                    continue;
                }
                walk(&path, out);
            } else if file_type.is_file() {
                if let Some(extension) = path.extension().and_then(|ext| ext.to_str()) {
                    if matches!(
                        extension.to_ascii_lowercase().as_str(),
                        "md" | "markdown" | "mdx"
                    ) {
                        out.push(path);
                    }
                }
            }
        }
    }
    let mut out = Vec::new();
    walk(root, &mut out);
    out.sort_by(|left, right| {
        left.to_string_lossy()
            .to_lowercase()
            .cmp(&right.to_string_lossy().to_lowercase())
    });
    out
}

fn flat_button(label: &str, active: bool, pal: Palette) -> Button<'static, Message> {
    button(text(label.to_string()).size(11.5))
        .padding(Padding::from([4.0, 8.0]))
        .style(move |_, status| styles::flat_btn_style(pal, active, status))
}

fn svg_icon(handle: svg::Handle, size: f32, color: Color) -> Element<'static, Message> {
    svg(handle)
        .width(Length::Fixed(size))
        .height(Length::Fixed(size))
        .style(move |_, _| svg::Style { color: Some(color) })
        .into()
}

fn icon_button(
    handle: svg::Handle,
    icon_size: f32,
    active: bool,
    pal: Palette,
    message: Message,
) -> Button<'static, Message> {
    let icon = svg(handle)
        .width(Length::Fixed(icon_size))
        .height(Length::Fixed(icon_size))
        .style(move |_, status| svg::Style {
            color: Some(if active {
                pal.accent
            } else if matches!(status, svg::Status::Hovered) {
                pal.text_primary
            } else {
                pal.text_secondary
            }),
        });
    let content = container(icon)
        .width(Length::Fill)
        .height(Length::Fill)
        .center_x(Length::Fill)
        .center_y(Length::Fill);
    button(content)
        .width(Length::Fixed(30.0))
        .height(Length::Fixed(28.0))
        .padding(Padding::from(0.0))
        .on_press(message)
        .style(move |_, status| styles::icon_btn_style(pal, active, status))
}

fn compact_icon_btn(
    handle: svg::Handle,
    icon_size: f32,
    active: bool,
    pal: Palette,
    message: Message,
) -> Element<'static, Message> {
    let icon = svg(handle)
        .width(Length::Fixed(icon_size))
        .height(Length::Fixed(icon_size))
        .style(move |_, status| svg::Style {
            color: Some(if active {
                pal.accent
            } else if matches!(status, svg::Status::Hovered) {
                pal.text_primary
            } else {
                pal.text_secondary
            }),
        });
    button(
        container(icon)
            .center_x(Length::Fixed(24.0))
            .center_y(Length::Fixed(22.0)),
    )
    .width(Length::Fixed(26.0))
    .height(Length::Fixed(26.0))
    .padding(0.0)
    .on_press(message)
    .style(move |_, status| styles::icon_btn_style(pal, active, status))
    .into()
}

fn toolbar_icon_btn(
    handle: svg::Handle,
    active: bool,
    pal: Palette,
    message: Message,
) -> Element<'static, Message> {
    let icon = svg(handle)
        .width(Length::Fixed(14.5))
        .height(Length::Fixed(14.5))
        .style(move |_, status| svg::Style {
            color: Some(if active {
                pal.accent
            } else if matches!(status, svg::Status::Hovered) {
                pal.text_primary
            } else {
                pal.text_secondary
            }),
        });
    button(
        container(icon)
            .width(Length::Fill)
            .height(Length::Fill)
            .center_x(Length::Fill)
            .center_y(Length::Fill),
    )
    .width(Length::Fixed(26.0))
    .height(Length::Fixed(24.0))
    .padding(0.0)
    .on_press(message)
    .style(move |_, status| styles::icon_btn_style(pal, active, status))
    .into()
}

fn toolbar_sep(pal: Palette) -> Element<'static, Message> {
    container(
        container(Space::new().width(1.0).height(15.0)).style(move |_| container::Style {
            background: Some(pal.border_subtle.into()),
            ..Default::default()
        }),
    )
    .padding(Padding::from([0.0, 4.0]))
    .into()
}

fn mode_pill_segment(
    label: &str,
    handle: svg::Handle,
    active: bool,
    pal: Palette,
    message: Message,
) -> Element<'static, Message> {
    let icon_color = if active { pal.accent } else { pal.text_secondary };
    let text_color = if active { pal.text_primary } else { pal.text_secondary };
    let content = row![
        svg_icon(handle, 12.5, icon_color),
        text(label.to_string()).size(11.5).color(text_color),
    ]
    .spacing(4)
    .align_y(Alignment::Center);
    button(content)
        .padding(Padding::from([3.0, 9.0]))
        .on_press(message)
        .style(move |_, status| styles::segment_btn_style(pal, active, true, status))
        .into()
}

fn width_segment(
    label: &str,
    mode: usize,
    active: bool,
    pal: Palette,
) -> Element<'static, Message> {
    let color = if active { pal.accent } else { pal.text_secondary };
    button(text(label.to_string()).size(11.5).color(color))
        .padding(Padding::from([3.0, 9.0]))
        .on_press(Message::SetWidthMode(mode))
        .style(move |_, status| styles::segment_btn_style(pal, active, false, status))
        .into()
}

fn window_icon_button(
    handle: svg::Handle,
    close: bool,
    pal: Palette,
    message: Message,
) -> Button<'static, Message> {
    let icon = svg(handle)
        .width(Length::Fixed(14.0))
        .height(Length::Fixed(14.0))
        .style(move |_, status| svg::Style {
            color: Some(if matches!(status, svg::Status::Hovered) {
                if close {
                    Color::WHITE
                } else {
                    pal.text_primary
                }
            } else {
                pal.text_secondary
            }),
        });
    let content = container(icon)
        .width(Length::Fill)
        .height(Length::Fill)
        .center_x(Length::Fill)
        .center_y(Length::Fill);
    button(content)
        .width(Length::Fixed(40.0))
        .height(Length::Fixed(HEADER_HEIGHT))
        .padding(Padding::from(0.0))
        .on_press(message)
        .style(move |_, status| styles::window_btn_style(pal, close, status))
}

fn menu_row(
    label: &str,
    shortcut: &str,
    checked: Option<bool>,
    message: Message,
    pal: Palette,
) -> Button<'static, Message> {
    let check_slot: Element<'static, Message> = if checked == Some(true) {
        svg_icon(icons::check(), 13.0, pal.accent)
    } else {
        Space::new().width(13.0).into()
    };
    let row = row![
        text(label.to_string()).size(12.5).color(pal.text_primary),
        Space::new().width(Length::Fill),
        check_slot,
        text(shortcut.to_string()).size(11).color(pal.text_muted),
    ]
    .spacing(8)
    .align_y(Alignment::Center);
    button(row)
        .width(Length::Fill)
        .padding(Padding::from([6.5, 8.0]))
        .on_press(message)
        .style(move |_, status| styles::menu_row_style(pal, status))
}

fn section_label(label: &str, pal: Palette) -> Element<'static, Message> {
    container(text(label.to_string()).size(11).color(pal.text_muted))
        .padding(Padding {
            top: 4.0,
            right: 6.0,
            bottom: 4.0,
            left: 6.0,
        })
        .into()
}

fn hline(color: Color, height: f32) -> Element<'static, Message> {
    container(Space::new().height(Length::Fixed(height)))
        .width(Length::Fill)
        .style(move |_| container::Style {
            background: Some(color.into()),
            ..Default::default()
        })
        .into()
}

fn vline(color: Color, width: f32) -> Element<'static, Message> {
    container(Space::new().width(Length::Fixed(width)))
        .height(Length::Fill)
        .style(move |_| container::Style {
            background: Some(color.into()),
            ..Default::default()
        })
        .into()
}

fn resize_strip(
    direction: iced::window::Direction,
    width: Length,
    height: Length,
    horizontal: Horizontal,
    vertical: Vertical,
    interaction: iced::mouse::Interaction,
) -> Element<'static, Message> {
    let strip = mouse_area(
        container(Space::new().width(width).height(height))
            .width(width)
            .height(height),
    )
    .on_press(Message::Resize(direction))
    .interaction(interaction);
    container(strip)
        .width(Length::Fill)
        .height(Length::Fill)
        .align_x(horizontal)
        .align_y(vertical)
        .into()
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn content_width_stays_positive() {
        let (mut app, _) = App::new(None, Session::default(), Instant::now(), None);
        app.window_size = Size::new(720.0, 800.0);
        app.sidebar_open = true;
        assert!(app.content_width(760.0) >= MIN_CONTENT);
    }

    #[test]
    fn autoscroll_velocity_curve() {
        let top = 50.0;
        let bottom = 900.0;
        assert_eq!(autoscroll_velocity(400.0, top, bottom), 0.0);
        assert_eq!(autoscroll_velocity(top + AUTOSCROLL_ZONE + 1.0, top, bottom), 0.0);

        let inner_top = autoscroll_velocity(top + AUTOSCROLL_ZONE, top, bottom);
        let inner_bottom = autoscroll_velocity(bottom - AUTOSCROLL_ZONE, top, bottom);
        assert!((inner_top + AUTOSCROLL_INNER_MIN).abs() < 0.01);
        assert!((inner_bottom - AUTOSCROLL_INNER_MIN).abs() < 0.01);

        let near_top = autoscroll_velocity(top + 1.0, top, bottom);
        let near_bottom = autoscroll_velocity(bottom - 1.0, top, bottom);
        assert!(near_top < -500.0 && near_top >= -AUTOSCROLL_INNER_MAX);
        assert!(near_bottom > 500.0 && near_bottom <= AUTOSCROLL_INNER_MAX);

        let just_out = autoscroll_velocity(bottom + 1.0, top, bottom);
        assert!((just_out - AUTOSCROLL_INNER_MAX).abs() < 3.0);

        let far_out = autoscroll_velocity(bottom + AUTOSCROLL_REACH, top, bottom);
        assert!((far_out - AUTOSCROLL_OUTER_MAX).abs() < 1.0);
        let beyond = autoscroll_velocity(bottom + AUTOSCROLL_REACH * 3.0, top, bottom);
        assert!((beyond - AUTOSCROLL_OUTER_MAX).abs() < 1.0);

        let above = autoscroll_velocity(top - AUTOSCROLL_REACH, top, bottom);
        assert!((above + AUTOSCROLL_OUTER_MAX).abs() < 1.0);
        assert!(AUTOSCROLL_OUTER_MAX < AUTOSCROLL_CAP);
    }

    #[test]
    fn autoscroll_target_clamps_and_stops_at_bounds() {
        assert_eq!(autoscroll_target(0.0, 0.016, 100.0, 5000.0), None);
        assert_eq!(autoscroll_target(500.0, 0.016, 5000.0, 5000.0), None);
        assert_eq!(autoscroll_target(-500.0, 0.016, 0.0, 5000.0), None);
        assert_eq!(autoscroll_target(500.0, 0.016, 100.0, 0.0), None);

        let down = autoscroll_target(AUTOSCROLL_INNER_MIN, 0.016, 1000.0, 5000.0).expect("down");
        assert!((down - (1000.0 + AUTOSCROLL_INNER_MIN * 0.016)).abs() < 0.01);

        let clamped_dt = autoscroll_target(1000.0, 1.0, 1000.0, 5000.0).expect("dt clamp");
        assert!((clamped_dt - (1000.0 + 1000.0 * AUTOSCROLL_DT_MAX)).abs() < 0.01);

        let clamped_bottom = autoscroll_target(3000.0, 0.05, 4900.0, 5000.0).expect("clamp");
        assert!((clamped_bottom - 5000.0).abs() < 0.001);

        let up = autoscroll_target(-AUTOSCROLL_INNER_MIN, 0.016, 50.0, 5000.0).expect("up");
        assert!((up - (50.0 - AUTOSCROLL_INNER_MIN * 0.016)).abs() < 0.01);
        assert_eq!(autoscroll_target(-AUTOSCROLL_INNER_MIN, 0.001, 0.1, 5000.0), None);
    }
    #[test]
    fn scroll_adjust_ignores_stale_viewport_while_jump_is_in_flight() {
        assert_eq!(scroll_adjust_base(0.0, 26_961.0), 26_961.0);
        assert_eq!(scroll_adjust_base(26_961.0, 26_961.0), 26_961.0);
        assert_eq!(scroll_adjust_base(1_240.0, 1_240.4), 1_240.0);
    }

    #[test]
    fn session_restores_theme_scale_and_last_file() {
        let dir = std::env::temp_dir().join("sudu_test_app_restore");
        let _ = std::fs::create_dir_all(&dir);
        let md = dir.join("note.md");
        std::fs::write(&md, "# 标题\n\n正文内容").expect("write md");

        let mut sess = Session::default();
        sess.last_path = Some(md.to_string_lossy().to_string());
        sess.theme_idx = 2;
        sess.font_scale = 1.25;
        sess.sidebar_open = true;
        sess.record_ratio(&md, 0.42);

        let prev_no = std::env::var_os("SUDU_NO_SESSION");
        let prev_theme = std::env::var_os("SUDU_THEME");
        unsafe {
            std::env::remove_var("SUDU_NO_SESSION");
            std::env::remove_var("SUDU_THEME");
        }
        let (app, _) = App::new(None, sess, Instant::now(), None);
        assert_eq!(app.path.as_deref(), Some(md.as_path()));
        assert_eq!(app.theme_idx, 2);
        assert!((app.font_scale - 1.25).abs() < 0.01);
        assert!(app.sidebar_open);
        assert!((app.scroll_ratio - 0.42).abs() < 0.01);

        if let Some(v) = prev_no {
            unsafe { std::env::set_var("SUDU_NO_SESSION", v) };
        }
        if let Some(v) = prev_theme {
            unsafe { std::env::set_var("SUDU_THEME", v) };
        }
        let _ = std::fs::remove_dir_all(&dir);
    }

    #[test]
    fn find_and_escape_keep_edit_and_scroll_intact() {
        let (mut app, _) = App::new(None, Session::default(), Instant::now(), None);
        app.scroll_ratio = 0.55;
        let _ = app.update(Message::ToggleEdit);
        assert!(app.editing);
        let _ = app.update(Message::Doc(DocAction::InsertText(String::from("测试插入"))));
        assert!(app.editor.dirty);
        let _ = app.update(Message::OpenFind);
        assert!(app.find_open);
        let _ = app.update(Message::Escape);
        assert!(!app.find_open);
        assert!(app.editing);
        assert!((app.scroll_ratio - 0.55).abs() < 0.001);
    }

    #[test]
    fn pure_black_theme_width_preset_and_case_find_work() {
        let (mut app, _) = App::new(None, Session::default(), Instant::now(), None);
        let _ = app.update(Message::SetTheme(4));
        assert_eq!(app.theme_idx, 4);
        assert_eq!(theme::all()[app.theme_idx].name, "纯黑");

        let _ = app.update(Message::SetWidthMode(0));
        assert_eq!(app.width_mode, 0);
        let _ = app.update(Message::SetWidthMode(2));
        assert_eq!(app.width_mode, 2);

        app.doc = Arc::new(doc::parse("Alpha alpha ALPHA", None));
        let _ = app.update(Message::OpenFind);
        let _ = app.update(Message::FindInput(String::from("Alpha")));
        assert_eq!(app.matches.len(), 3);
        let _ = app.update(Message::ToggleFindCase);
        assert_eq!(app.matches.len(), 1);
    }
}

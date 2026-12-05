#![allow(dead_code)]
use iced::widget::svg;
use std::sync::OnceLock;

macro_rules! icon_fn {
    ($name:ident, $body:expr) => {
        pub fn $name() -> svg::Handle {
            static HANDLE: OnceLock<svg::Handle> = OnceLock::new();
            HANDLE
                .get_or_init(|| {
                    svg::Handle::from_memory(
                        concat!(
                            r##"<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#000000" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round">"##,
                            $body,
                            "</svg>"
                        )
                        .as_bytes(),
                    )
                })
                .clone()
        }
    };
}

icon_fn!(
    sidebar,
    r#"<rect x="3" y="4" width="18" height="16" rx="2.5"/><path d="M9 4v16"/><path d="M5.5 8.5h1.5M5.5 12h1.5"/>"#
);

icon_fn!(
    folder,
    r#"<path d="M3 7.5a2 2 0 0 1 2-2h4.2l1.8 2H19a2 2 0 0 1 2 2V17a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2V7.5z"/>"#
);

icon_fn!(
    book,
    r#"<path d="M2.5 6.5A2.5 2.5 0 0 1 5 4h5a2 2 0 0 1 2 2v13.5a1.5 1.5 0 0 0-1.5-1.5H5a2.5 2.5 0 0 1-2.5-2.5v-9z"/><path d="M21.5 6.5A2.5 2.5 0 0 0 19 4h-5a2 2 0 0 0-2 2v13.5a1.5 1.5 0 0 1 1.5-1.5H19a2.5 2.5 0 0 0 2.5-2.5v-9z"/>"#
);

icon_fn!(
    edit,
    r#"<path d="M12 20h8"/><path d="M16.5 3.5a2.12 2.12 0 0 1 3 3L7 19l-4 1 1-4L16.5 3.5z"/>"#
);

icon_fn!(
    search,
    r#"<circle cx="10.8" cy="10.8" r="6.3"/><path d="M20 20l-4.4-4.4"/>"#
);

icon_fn!(
    match_case,
    r#"<path d="M3.5 17.5L7.5 6.5l4 11"/><path d="M4.8 14h5.4"/><circle cx="16.8" cy="14.5" r="2.8"/><path d="M19.6 11.7v5.8"/>"#
);

icon_fn!(
    settings,
    r#"<circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.65 1.65 0 0 0 .33 1.82l.06.06a2 2 0 1 1-2.83 2.83l-.06-.06a1.65 1.65 0 0 0-1.82-.33 1.65 1.65 0 0 0-1 1.51V21a2 2 0 1 1-4 0v-.09A1.65 1.65 0 0 0 9 19.4a1.65 1.65 0 0 0-1.82.33l-.06.06a2 2 0 1 1-2.83-2.83l.06-.06a1.65 1.65 0 0 0 .33-1.82 1.65 1.65 0 0 0-1.51-1H3a2 2 0 1 1 0-4h.09A1.65 1.65 0 0 0 4.6 9a1.65 1.65 0 0 0-.33-1.82l-.06-.06a2 2 0 1 1 2.83-2.83l.06.06a1.65 1.65 0 0 0 1.82.33H9a1.65 1.65 0 0 0 1-1.51V3a2 2 0 1 1 4 0v.09a1.65 1.65 0 0 0 1 1.51 1.65 1.65 0 0 0 1.82-.33l.06-.06a2 2 0 1 1 2.83 2.83l-.06.06a1.65 1.65 0 0 0-.33 1.82V9a1.65 1.65 0 0 0 1.51 1H21a2 2 0 1 1 0 4h-.09a1.65 1.65 0 0 0-1.51 1z"/>"#
);

icon_fn!(
    save,
    r#"<path d="M19 20H5a2 2 0 0 1-2-2V6a2 2 0 0 1 2-2h11l5 5v9a2 2 0 0 1-2 2z"/><polyline points="17 20 17 13 7 13 7 20"/><polyline points="7 4 7 8 14 8"/>"#
);

icon_fn!(
    bold,
    r#"<path d="M7 5h6a3.5 3.5 0 0 1 0 7H7z"/><path d="M7 12h7a3.5 3.5 0 0 1 0 7H7z"/>"#
);

icon_fn!(
    italic,
    r#"<line x1="17" y1="5" x2="10" y2="5"/><line x1="14" y1="19" x2="7" y2="19"/><line x1="13.5" y1="5" x2="10.5" y2="19"/>"#
);

icon_fn!(
    code,
    r#"<polyline points="16 17.5 21 12 16 6.5"/><polyline points="8 6.5 3 12 8 17.5"/>"#
);

icon_fn!(
    strike,
    r#"<path d="M16 7.5C15.5 6 13.8 5 12 5c-2.5 0-4 1.3-4 3 0 1.3.8 2.2 2.2 2.7"/><path d="M8 16.5C8.5 18 10.2 19 12.2 19c2.5 0 4.3-1.3 4.3-3.2 0-1.1-.6-2-1.7-2.6"/><line x1="4" y1="12" x2="20" y2="12"/>"#
);

icon_fn!(
    link,
    r#"<path d="M10 13a5 5 0 0 0 7.54.54l3-3a5 5 0 0 0-7.07-7.07l-1.72 1.71"/><path d="M14 11a5 5 0 0 0-7.54-.54l-3 3a5 5 0 0 0 7.07 7.07l1.71-1.71"/>"#
);

icon_fn!(
    table,
    r#"<rect x="3" y="4" width="18" height="16" rx="2"/><line x1="3" y1="10" x2="21" y2="10"/><line x1="9" y1="10" x2="9" y2="20"/><line x1="15" y1="10" x2="15" y2="20"/>"#
);

icon_fn!(
    undo,
    r#"<path d="M9 14L4 9l5-5"/><path d="M4 9h10.5a5.5 5.5 0 0 1 5.5 5.5 5.5 5.5 0 0 1-5.5 5.5H11"/>"#
);

icon_fn!(
    redo,
    r#"<path d="M15 14l5-5-5-5"/><path d="M20 9H9.5A5.5 5.5 0 0 0 4 14.5 5.5 5.5 0 0 0 9.5 20H13"/>"#
);

icon_fn!(
    copy,
    r#"<rect x="9" y="9" width="11" height="11" rx="2"/><path d="M5 15H4a2 2 0 0 1-2-2V4a2 2 0 0 1 2-2h9a2 2 0 0 1 2 2v1"/>"#
);

icon_fn!(
    check,
    r#"<polyline points="5 12.5 10 17.5 19 7"/>"#
);

icon_fn!(
    close,
    r#"<line x1="6" y1="6" x2="18" y2="18"/><line x1="18" y1="6" x2="6" y2="18"/>"#
);

icon_fn!(
    chevron_up,
    r#"<polyline points="6 15 12 9 18 15"/>"#
);

icon_fn!(
    chevron_down,
    r#"<polyline points="6 9 12 15 18 9"/>"#
);

icon_fn!(
    chevron_right,
    r#"<polyline points="9 6 15 12 9 18"/>"#
);

icon_fn!(
    chevron_left,
    r#"<polyline points="15 6 9 12 15 18"/>"#
);

icon_fn!(
    plus,
    r#"<line x1="12" y1="5" x2="12" y2="19"/><line x1="5" y1="12" x2="19" y2="12"/>"#
);

icon_fn!(
    minus,
    r#"<line x1="5" y1="12" x2="19" y2="12"/>"#
);

icon_fn!(
    replace,
    r#"<path d="M17 4l3 3-3 3"/><path d="M4 7h16"/><path d="M7 20l-3-3 3-3"/><path d="M20 17H4"/>"#
);

icon_fn!(
    align_left,
    r#"<line x1="4" y1="6" x2="20" y2="6"/><line x1="4" y1="12" x2="14" y2="12"/><line x1="4" y1="18" x2="17" y2="18"/>"#
);

icon_fn!(
    align_center,
    r#"<line x1="4" y1="6" x2="20" y2="6"/><line x1="7" y1="12" x2="17" y2="12"/><line x1="5" y1="18" x2="19" y2="18"/>"#
);

icon_fn!(
    align_right,
    r#"<line x1="4" y1="6" x2="20" y2="6"/><line x1="10" y1="12" x2="20" y2="12"/><line x1="7" y1="18" x2="20" y2="18"/>"#
);

icon_fn!(
    minimize,
    r#"<line x1="5" y1="12" x2="19" y2="12"/>"#
);

icon_fn!(
    maximize,
    r#"<rect x="5" y="5" width="14" height="14" rx="1.5"/>"#
);

icon_fn!(
    restore,
    r#"<rect x="7" y="7" width="12" height="12" rx="1.5"/><path d="M5 15V6.5A1.5 1.5 0 0 1 6.5 5H15"/>"#
);

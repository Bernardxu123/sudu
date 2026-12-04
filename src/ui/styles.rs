#![allow(dead_code)]
use crate::theme::{mix_rgb, Palette, RADIUS_LG, RADIUS_MD, RADIUS_PILL, RADIUS_SM};
use iced::widget::{button, container, scrollable, text_input};
use iced::{border, Border, Color, Shadow, Vector};

pub fn surface_canvas(pal: Palette) -> container::Style {
    container::Style {
        background: Some(pal.bg_canvas.into()),
        text_color: Some(pal.text_primary),
        ..Default::default()
    }
}

pub fn surface_sidebar(pal: Palette) -> container::Style {
    container::Style {
        background: Some(pal.bg_sidebar.into()),
        text_color: Some(pal.text_primary),
        ..Default::default()
    }
}

pub fn surface_popover(pal: Palette) -> container::Style {
    container::Style {
        background: Some(pal.bg_surface.into()),
        text_color: Some(pal.text_primary),
        border: Border {
            color: pal.border_strong,
            width: 1.0,
            radius: RADIUS_LG.into(),
        },
        shadow: Shadow::default(),
        ..Default::default()
    }
}

pub fn surface_input_box(pal: Palette) -> container::Style {
    container::Style {
        background: Some(pal.bg_code.into()),
        text_color: Some(pal.text_primary),
        border: Border {
            color: pal.border_subtle,
            width: 1.0,
            radius: 8.0.into(),
        },
        shadow: Shadow::default(),
        ..Default::default()
    }
}

pub fn surface_pill_group(pal: Palette) -> container::Style {
    container::Style {
        background: Some(pal.bg_code.into()),
        border: Border {
            color: pal.border_subtle,
            width: 1.0,
            radius: RADIUS_PILL.into(),
        },
        shadow: Shadow::default(),
        ..Default::default()
    }
}

pub fn surface_segment_group(pal: Palette) -> container::Style {
    container::Style {
        background: Some(pal.bg_code.into()),
        border: Border {
            color: pal.border_subtle,
            width: 1.0,
            radius: 8.0.into(),
        },
        shadow: Shadow::default(),
        ..Default::default()
    }
}

pub fn surface_badge(bg: Color, text_color: Color) -> container::Style {
    container::Style {
        background: Some(bg.into()),
        text_color: Some(text_color),
        border: border::rounded(RADIUS_PILL),
        shadow: Shadow::default(),
        ..Default::default()
    }
}

pub fn transparent_input(pal: Palette) -> text_input::Style {
    text_input::Style {
        background: Color::TRANSPARENT.into(),
        border: Border::default(),
        icon: pal.text_muted,
        placeholder: pal.text_muted,
        value: pal.text_primary,
        selection: pal.selection,
    }
}

pub fn outlined_input(pal: Palette, status: text_input::Status) -> text_input::Style {
    let focused = matches!(status, text_input::Status::Focused { .. });
    text_input::Style {
        background: pal.bg_code.into(),
        border: Border {
            color: if focused {
                pal.accent
            } else {
                pal.border_subtle
            },
            width: 1.0,
            radius: RADIUS_SM.into(),
        },
        icon: pal.text_muted,
        placeholder: pal.text_muted,
        value: pal.text_primary,
        selection: pal.selection,
    }
}

pub fn icon_btn_style(pal: Palette, active: bool, status: button::Status) -> button::Style {
    let hovered = matches!(status, button::Status::Hovered | button::Status::Pressed);
    button::Style {
        background: if active {
            Some(pal.bg_active.into())
        } else if hovered {
            Some(pal.bg_hover.into())
        } else {
            None
        },
        text_color: if active {
            pal.accent
        } else if hovered {
            pal.text_primary
        } else {
            pal.text_secondary
        },
        border: Border {
            radius: RADIUS_SM.into(),
            ..Border::default()
        },
        shadow: Shadow::default(),
        ..Default::default()
    }
}

pub fn square_toggle_style(
    pal: Palette,
    active: bool,
    status: button::Status,
) -> button::Style {
    let hovered = matches!(status, button::Status::Hovered | button::Status::Pressed);
    button::Style {
        background: if active {
            Some(pal.bg_active.into())
        } else if hovered {
            Some(pal.bg_hover.into())
        } else {
            Some(pal.bg_code.into())
        },
        text_color: if active {
            pal.accent
        } else {
            pal.text_secondary
        },
        border: Border {
            color: if active {
                pal.accent
            } else {
                pal.border_subtle
            },
            width: 1.0,
            radius: RADIUS_SM.into(),
        },
        shadow: Shadow::default(),
        ..Default::default()
    }
}

pub fn segment_btn_style(
    pal: Palette,
    active: bool,
    pill: bool,
    status: button::Status,
) -> button::Style {
    let hovered = matches!(status, button::Status::Hovered | button::Status::Pressed);
    let radius = if pill { RADIUS_PILL } else { RADIUS_SM };
    button::Style {
        background: if active {
            Some(pal.bg_surface.into())
        } else if hovered {
            Some(pal.bg_hover.into())
        } else {
            None
        },
        text_color: if active {
            pal.accent
        } else if hovered {
            pal.text_primary
        } else {
            pal.text_secondary
        },
        border: Border {
            color: if active {
                pal.border_subtle
            } else {
                Color::TRANSPARENT
            },
            width: if active { 1.0 } else { 0.0 },
            radius: radius.into(),
        },
        shadow: Shadow::default(),
        ..Default::default()
    }
}

pub fn window_btn_style(pal: Palette, close: bool, status: button::Status) -> button::Style {
    let hovered = matches!(status, button::Status::Hovered | button::Status::Pressed);
    let background = if hovered {
        if close {
            Color::from_rgb8(0xE8, 0x11, 0x23)
        } else {
            pal.bg_hover
        }
    } else {
        pal.bg_sidebar
    };
    button::Style {
        background: Some(background.into()),
        text_color: if hovered && close {
            Color::WHITE
        } else {
            pal.text_secondary
        },
        border: Border::default(),
        shadow: Shadow::default(),
        ..Default::default()
    }
}

pub fn menu_row_style(pal: Palette, status: button::Status) -> button::Style {
    let hovered = matches!(status, button::Status::Hovered | button::Status::Pressed);
    button::Style {
        background: if hovered {
            Some(pal.bg_hover.into())
        } else {
            None
        },
        text_color: pal.text_primary,
        border: Border {
            radius: RADIUS_SM.into(),
            ..Border::default()
        },
        shadow: Shadow::default(),
        ..Default::default()
    }
}

pub fn sidebar_item_style(pal: Palette, selected: bool, status: button::Status) -> button::Style {
    let hovered = matches!(status, button::Status::Hovered | button::Status::Pressed);
    button::Style {
        background: if selected {
            Some(pal.bg_active.into())
        } else if hovered {
            Some(pal.bg_hover.into())
        } else {
            None
        },
        text_color: if selected {
            pal.accent
        } else {
            pal.text_primary
        },
        border: Border {
            radius: 7.0.into(),
            ..Border::default()
        },
        shadow: Shadow::default(),
        ..Default::default()
    }
}

pub fn flat_btn_style(pal: Palette, active: bool, status: button::Status) -> button::Style {
    let hovered = matches!(status, button::Status::Hovered | button::Status::Pressed);
    button::Style {
        background: if active {
            Some(pal.bg_active.into())
        } else if hovered {
            Some(pal.bg_hover.into())
        } else {
            None
        },
        text_color: if active {
            pal.accent
        } else if hovered {
            pal.text_primary
        } else {
            pal.text_secondary
        },
        border: Border {
            radius: RADIUS_SM.into(),
            ..Border::default()
        },
        shadow: Shadow::default(),
        ..Default::default()
    }
}

pub fn swatch_ring_style(pal: Palette, selected: bool, status: button::Status) -> button::Style {
    let hovered = matches!(status, button::Status::Hovered | button::Status::Pressed);
    button::Style {
        background: None,
        border: Border {
            color: if selected {
                pal.accent
            } else if hovered {
                pal.border_strong
            } else {
                Color::TRANSPARENT
            },
            width: if selected { 2.0 } else { 1.5 },
            radius: RADIUS_PILL.into(),
        },
        shadow: Shadow::default(),
        ..Default::default()
    }
}

pub fn thin_scrollbar() -> scrollable::Scrollbar {
    scrollable::Scrollbar::new()
        .width(6.0)
        .scroller_width(6.0)
        .margin(2.0)
}

pub fn scrollable_style(pal: Palette, base_bg: Color, status: scrollable::Status) -> scrollable::Style {
    let idle_thumb = mix_rgb(base_bg, pal.text_muted, 0.36);
    let hover_thumb = mix_rgb(base_bg, pal.text_muted, 0.65);
    let drag_thumb = mix_rgb(base_bg, pal.text_secondary, 0.85);

    let make_rail = |thumb: Color| scrollable::Rail {
        background: None,
        border: Border::default(),
        scroller: scrollable::Scroller {
            background: thumb.into(),
            border: border::rounded(RADIUS_PILL),
        },
    };

    let (v_thumb, h_thumb) = match status {
        scrollable::Status::Active { .. } => (idle_thumb, idle_thumb),
        scrollable::Status::Hovered {
            is_vertical_scrollbar_hovered,
            is_horizontal_scrollbar_hovered,
            ..
        } => (
            if is_vertical_scrollbar_hovered {
                hover_thumb
            } else {
                idle_thumb
            },
            if is_horizontal_scrollbar_hovered {
                hover_thumb
            } else {
                idle_thumb
            },
        ),
        scrollable::Status::Dragged {
            is_vertical_scrollbar_dragged,
            is_horizontal_scrollbar_dragged,
            ..
        } => (
            if is_vertical_scrollbar_dragged {
                drag_thumb
            } else {
                idle_thumb
            },
            if is_horizontal_scrollbar_dragged {
                drag_thumb
            } else {
                idle_thumb
            },
        ),
    };

    let auto_scroll = scrollable::AutoScroll {
        background: pal.bg_surface.into(),
        border: Border {
            color: pal.border_strong,
            width: 1.0,
            radius: RADIUS_PILL.into(),
        },
        shadow: Shadow {
            color: Color::TRANSPARENT,
            offset: Vector::ZERO,
            blur_radius: 0.0,
        },
        icon: pal.text_secondary,
    };

    scrollable::Style {
        container: container::Style::default(),
        vertical_rail: make_rail(v_thumb),
        horizontal_rail: make_rail(h_thumb),
        gap: None,
        auto_scroll,
    }
}

pub fn radius_card() -> f32 {
    RADIUS_MD
}

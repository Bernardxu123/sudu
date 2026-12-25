// Sudu Blood native host ABI (Windows).
// Bridges Blood business logic with Win32, Direct3D 11, Direct2D, DirectWrite,
// WIC + libwebp image decoding, WinHTTP downloads and the MIT-licensed MD4C parser.
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// ---- Events ----
enum SuduEvKind : uint32_t {
    SEV_NONE = 0,
    SEV_OPENED = 1,
    SEV_CLOSE = 2,
    SEV_RESIZE = 3,
    SEV_MOVE = 4,
    SEV_KEY = 5,         // a = VK code, b = modifier bitmask, c = char (for Ctrl+letter / printable)
    SEV_CHAR = 6,        // a = UTF-32 codepoint (printable text input)
    SEV_MOUSE_DOWN = 7,  // a = x (low 32 signed), b = y packed? Use struct fields
    SEV_MOUSE_UP = 8,
    SEV_MOUSE_MOVE = 9,
    SEV_MOUSE_WHEEL = 10,
    SEV_MOUSE_DOUBLE = 11,
    SEV_MOUSE_RBUTTON_DOWN = 12,
    SEV_MOUSE_RBUTTON_UP = 13,
    SEV_MOUSE_XBUTTON = 14,
    SEV_FOCUS = 15,      // a = 1 focused / 0 unfocused
    SEV_DROP_FILE = 16,  // a = index into pending dropped-file list
    SEV_IMAGE_READY = 17,// a = task_id, b = 1 success (cached or downloaded) / 0 failed
    SEV_IME_COMMIT = 18, // text buffer holds committed UTF-8 string
    SEV_IME_PREEDIT = 19,// text buffer holds current preedit UTF-8 string; a = cursor position in UTF-8 bytes
    SEV_IME_END = 20,
    SEV_RBUTTON_MENU = 21,
};

// Mouse buttons in SEV_MOUSE_*: a = button (0 left, 1 middle, 2 right)
// Wheel: a = x, b = y (in event struct px, py), wheel = delta (-120/120 multiples)

#pragma pack(push, 8)
typedef struct SuduEvent {
    uint32_t kind;
    uint32_t button;   // mouse button or key virtual-key code
    uint32_t mods;     // bit0 ctrl, bit1 shift, bit2 alt, bit3 win
    uint32_t a;        // kind-specific payload (task_id, char code, drop index, focus bool)
    int32_t x;         // mouse x in logical px, or resize width, or move x
    int32_t y;         // mouse y in logical px, or resize height, or move y
    int32_t wheel;     // wheel delta in 120-unit notches (float scaled x100 -> delta*100)
    int32_t extra;     // IME cursor pos in UTF-8 bytes, or extra payload
} SuduEvent;

typedef struct SuduRectF {
    float x;
    float y;
    float w;
    float h;
} SuduRectF;

// Text span styles from Markdown parser -> DirectWrite layout builder
typedef struct SuduTextSpan {
    uint32_t start;     // UTF-8 byte start in the layout's source text
    uint32_t end;       // UTF-8 byte end
    uint32_t flags;     // bit0 bold, bit1 italic, bit2 inline-code, bit3 strike, bit4 link, bit5 preedit
    uint32_t align;     // optional alignment override: 0 none
    uint32_t color;     // packed RGBA (0 = inherit default_color)
    uint32_t mono_font; // mono font family id (reserved)
} SuduTextSpan;

// Parsed Markdown block (fixed 64-byte record)
typedef struct SuduParseBlock {
    uint32_t kind;       // 1=P, 2=Heading, 3=Quote, 4=Code, 5=Rule, 6=ListItem, 7=Image, 8=Table, 9=HtmlRaw
    uint32_t level;      // heading level 1..6, or list indent (0-based)
    uint32_t flags;      // list ordered(1), task(2), checked(4), bullet char index, etc.
    uint32_t number;     // ordered list start number, or table cols
    uint32_t src_start;  // byte offset into original document for verbatim raw slice
    uint32_t src_end;    // byte offset end (exclusive) for verbatim raw slice
    uint32_t text_start; // byte offset into plain pool
    uint32_t text_len;   // byte length in plain pool
    uint32_t span_start; // index into spans array
    uint32_t span_count; // count in spans array
    uint32_t extra_start;// index into cells array (tables) or extra string index
    uint32_t extra_count;// count of cells
    uint32_t table_rows; // table row count
    uint32_t marker_pos; // offset in text to task checkbox or 0
    uint32_t reserved1;
    uint32_t reserved2;
} SuduParseBlock;

typedef struct SuduParseSpan {
    uint32_t start;     // byte offset into block.plain
    uint32_t end;       // byte offset into block.plain
    uint32_t flags;     // bit0 bold, bit1 italic, bit2 code, bit3 strike, bit4 link
    uint32_t dest_off;  // byte offset into link pool (for links)
    uint32_t dest_len;  // byte length in link pool
    uint32_t reserved;
} SuduParseSpan;

typedef struct SuduTableCell {
    uint32_t row;
    uint32_t col;
    uint32_t colspan;
    uint32_t rowspan;
    uint32_t header;     // 1 if header cell
    uint32_t align;      // 0 default, 1 left, 2 center, 3 right
    uint32_t text_start; // byte offset into plain pool
    uint32_t text_len;
    uint32_t span_start; // spans index
    uint32_t span_count;
    uint32_t src_start;  // byte offset in source (for inline cell edits)
    uint32_t src_end;
} SuduTableCell;

typedef struct SuduParseOut {
    uint64_t block_count;
    uint64_t span_count;
    uint64_t cell_count;
    uint64_t text_bytes;   // plain pool size
    uint64_t link_bytes;   // link pool size
    uint64_t words;
    uint64_t lines;
    uint64_t fm_start;     // frontmatter source range (0..0 if none)
    uint64_t fm_end;
} SuduParseOut;

#pragma pack(pop)

// Rich layout handle methods
uint64_t sudu_rich_create(
    const uint8_t *text, size_t text_len,
    const SuduTextSpan *spans, size_t span_count,
    float max_w, float size_pt, float line_height,
    uint32_t default_color, uint32_t font_kind, uint64_t mono_font_id,
    uint32_t lang_id // 0 = zh-CN, 1 = en-US
);
void sudu_rich_release(uint64_t h);
float sudu_rich_height(uint64_t h);
float sudu_rich_width(uint64_t h);
uint64_t sudu_rich_u16_to_u8(uint64_t h, uint32_t u16pos);
uint32_t sudu_rich_u8_to_u16(uint64_t h, uint64_t u8pos);
uint64_t sudu_rich_hit_test(uint64_t h, float x, float y, float *out_rect4, uint64_t *out_trailing);
uint64_t sudu_rich_caret_rect(uint64_t h, uint64_t u8pos, uint32_t trailing, float *out_rect4);
uint32_t sudu_rich_range_rects(uint64_t h, uint64_t start_u8, uint64_t end_u8, SuduRectF *out_rects, uint32_t max_rects);
uint32_t sudu_rich_line_count(uint64_t h);
uint64_t sudu_rich_line_info(uint64_t h, uint32_t line_idx, float *out_rect4, uint64_t *out_start_end_u8);
float sudu_rich_first_baseline(uint64_t h);

// Window & render lifecycle
uint64_t sudu_open_window(double w, double h, double x, double y, uint64_t maximized, uint32_t dark, uint32_t client_lang);
uint64_t sudu_run_event_loop(); // pumps messages? We use manual pump: poll events + draw
uint32_t sudu_poll_event(uint64_t win, SuduEvent *out, uint32_t wait_ms);
uint32_t sudu_peek_event(uint64_t win, SuduEvent *out);
void sudu_wake(uint64_t win);
void sudu_begin_frame(uint64_t win);
void sudu_end_frame(uint64_t win);
void sudu_clear(uint64_t win, uint32_t rgba);
void sudu_close_window(uint64_t win);
void sudu_set_title(uint64_t win, const uint8_t *s, size_t n);
void sudu_set_dark_mode(uint64_t win, uint32_t dark);
uint64_t sudu_is_maximized(uint64_t win);
void sudu_minimize(uint64_t win);
void sudu_toggle_maximize(uint64_t win);
void sudu_start_drag_move(uint64_t win);
void sudu_start_drag_resize(uint64_t win, uint32_t edge_code); // 1 L, 2 R, 3 T, 4 B, 5 TL, 6 TR, 7 BL, 8 BR
void sudu_set_cursor(uint64_t win, uint32_t cursor_kind); // 0 arrow, 1 ibeam, 2 hand, 3 size_we, 4 size_ns, 5 size_nwse, 6 size_nesw
void sudu_set_size(uint64_t win, float w_pt, float h_pt);
float sudu_dpi_scale(uint64_t win);
uint64_t sudu_query_anim_pref(); // 1 if client area animations enabled, 0 if reduced motion preferred
uint64_t sudu_system_dark_mode(); // 1 if Windows apps use dark mode

// Drawing primitives
void sudu_fill_rect(uint64_t win, float x, float y, float w, float h, uint32_t rgba);
void sudu_stroke_rect(uint64_t win, float x, float y, float w, float h, uint32_t rgba, float thickness);
void sudu_fill_round_rect(uint64_t win, float x, float y, float w, float h, float r, uint32_t rgba);
void sudu_stroke_round_rect(uint64_t win, float x, float y, float w, float h, float r, uint32_t rgba, float thickness);
void sudu_draw_line(uint64_t win, float x1, float y1, float x2, float y2, uint32_t rgba, float thickness);
void sudu_push_clip(uint64_t win, float x, float y, float w, float h);
void sudu_pop_clip(uint64_t win);
void sudu_draw_circle(uint64_t win, float cx, float cy, float r, uint32_t rgba);
void sudu_draw_icon(uint64_t win, uint32_t icon_id, float x, float y, float size, uint32_t rgba, float alpha);
uint32_t sudu_draw_text(uint64_t win, const uint8_t *s, size_t n, float x, float y, float max_w, float size_pt, uint32_t rgba, uint32_t font_kind, uint32_t weight, uint32_t align, uint32_t vertical_center);
uint32_t sudu_draw_text_baseline(uint64_t win, const uint8_t *s, size_t n, float x, float baseline_y, float max_w, float size_pt, uint32_t rgba, uint32_t font_kind, uint32_t weight, uint32_t align);
uint32_t sudu_measure_text(uint64_t win, const uint8_t *s, size_t n, float max_w, float size_pt, uint32_t font_kind, uint32_t weight, float *out_h);
void sudu_draw_rich(uint64_t win, uint64_t layout, float x, float y, float alpha);
void sudu_draw_rich_bg_range(uint64_t win, uint64_t layout, float x, float y, uint64_t s0, uint64_t s1, uint32_t rgba, float radius);
void sudu_draw_rich_code_pills(uint64_t win, uint64_t layout, float x, float y, uint32_t rgba, float radius);
uint32_t sudu_rich_underline_color_range(uint64_t h, uint64_t s0, uint64_t s1, uint32_t rgba);

// Font enumeration & custom font loading
uint64_t sudu_enum_fonts(const uint8_t *body_candidates_json, size_t n); // returns count of installed font families from candidates
uint64_t sudu_get_font_name(uint64_t idx, uint8_t *out, size_t cap); // returns length written (UTF-8)
uint32_t sudu_is_mono_font(uint64_t idx); // 1 if monospace, 0 otherwise
uint32_t sudu_load_font_file(const uint8_t *path, size_t n); // load external font into DirectWrite factory

// Images & network
// Background load: local path (non-http) or http(s) URL. Decodes off-thread, wakes window via SEV_IMAGE_READY.
uint32_t sudu_probe_image_dims(const uint8_t *path, size_t n, uint32_t *out_w, uint32_t *out_h);
uint64_t sudu_image_request(uint64_t win, uint64_t task_id, const uint8_t *src, size_t src_len, const uint8_t *base_dir, size_t base_len, uint32_t target_w);
uint64_t sudu_take_decoded_image(uint64_t win, uint64_t task_id, float *out_dims2); // returns GPU image handle (0 = failed/missing), sets out_dims2 to logical pixel w,h
void sudu_draw_image(uint64_t win, uint64_t img, float x, float y, float w, float h, float alpha);
void sudu_free_image(uint64_t img);

// File IO (UTF-8 paths) & dialogs
uint64_t sudu_read_file(const uint8_t *path, size_t n, uint8_t *out, size_t cap);
uint32_t sudu_write_file_atomic(const uint8_t *path, size_t n, const uint8_t *data, size_t data_n);
uint64_t sudu_get_file_mtime(const uint8_t *path, size_t n);
uint32_t sudu_open_dialog(uint64_t win, uint8_t *out, size_t cap); // returns byte length or 0
uint32_t sudu_open_folder_dialog(uint64_t win, uint8_t *out, size_t cap);
uint32_t sudu_save_dialog(uint64_t win, const uint8_t *def_name, size_t dn, uint8_t *out, size_t cap);
uint32_t sudu_clipboard_set(uint64_t win, const uint8_t *s, size_t n);
uint32_t sudu_clipboard_get(uint64_t win, uint8_t *out, size_t cap);
uint32_t sudu_shell_open(uint64_t win, const uint8_t *s, size_t n);
uint32_t sudu_reveal_in_explorer(const uint8_t *path, size_t n);
void sudu_enable_dropfiles(uint64_t win);
uint64_t sudu_scan_folder_md(const uint8_t *root, size_t n, uint8_t *out_buf, size_t cap); // newline separated paths, returns count

// Clipboard & IME
void sudu_ime_set_cursor(uint64_t win, float x, float y, float h);
uint64_t sudu_ime_is_composing(uint64_t win);
uint64_t sudu_get_system_locale_lang(); // 0 zh, 1 en

// Markdown parsing (MD4C)
uint64_t sudu_md_parse(const uint8_t *src, size_t len, uint64_t parse_html_tables); // returns handle
uint32_t sudu_md_get_info(uint64_t h, SuduParseOut *out_info); // returns 1
uint64_t sudu_md_copy(uint64_t h, uint64_t field, uint8_t *out, size_t cap); // field: 0=blocks, 1=spans, 2=cells, 3=text, 4=links
void sudu_md_free(uint64_t h);

// Perf helper
uint64_t sudu_now_ns();

#ifdef __cplusplus
}
#endif

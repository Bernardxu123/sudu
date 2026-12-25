// Internal shared declarations for the Sudu native host (C++).
#pragma once
#include "sudu_native.h"
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_3.h>
#include <d2d1_3.h>
#include <d2d1svg.h>
#include <dwrite_3.h>
#include <wincodec.h>
#include <shobjidl.h>
#include <shlwapi.h>

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#define SUDU_WM_WAKE (WM_APP + 101)
#define SUDU_WM_IMAGE_READY (WM_APP + 102)

struct PendingImageResult {
    uint64_t task_id = 0;
    bool ok = false;
    bool is_svg = false;
    int w = 0, h = 0;          // original or downscaled pixel width/height
    int orig_w = 0, orig_h = 0;
    float aspect_w = 0, aspect_h = 0; // logical display dims
    std::vector<uint8_t> bgra; // premultiplied or straight? We output premultiplied BGRA for D2D
    std::vector<uint8_t> svg_bytes; // when is_svg
};

struct GpuImage {
    ID2D1Bitmap1 *bmp = nullptr;
    ID2D1SvgDocument *svg_doc = nullptr;
    float w = 0, h = 0;
};

struct RichLayout {
    IDWriteTextLayout *layout = nullptr;
    std::vector<uint32_t> u8_to_u16; // length = text_bytes + 1
    std::vector<uint32_t> u16_to_u8; // length = text_u16_len + 1
    uint32_t default_color = 0xFF1D1D1F;
    uint32_t link_color = 0xFF2A6E91;
    uint32_t code_bg = 0xFFF5F6F8;
    uint32_t code_fg = 0xFFA8542D;
    uint32_t preedit_color = 0xFFA8542D;
    uint32_t muted_color = 0xFF868B94;
    uint32_t str_color = 0xFF2E7D32;
    uint32_t num_color = 0xFFB26A00;
    float size_pt = 17.0f;
    float line_h = 31.0f;
    float max_w = 760.0f;
    std::vector<ID2D1SolidColorBrush*> extra_brushes;
    struct RoleSpan { uint32_t ws, we, role; };
    std::vector<RoleSpan> role_spans;
};

struct WindowCtx {
    bool capture_pending = false;
    std::wstring capture_path;
    uint32_t capture_result = 0;
    HWND hwnd = nullptr;
    ID3D11Device *d3d = nullptr;
    ID3D11DeviceContext *d3d_ctx = nullptr;
    IDXGISwapChain1 *swapchain = nullptr;
    ID2D1Factory1 *d2d_fac = nullptr;
    ID2D1Device *d2d_dev = nullptr;
    ID2D1DeviceContext *dc = nullptr;
    ID2D1Bitmap1 *target_bmp = nullptr;
    ID2D1SolidColorBrush *solid = nullptr;
    IDWriteFactory *dw_fac = nullptr;
    IDWriteFactory3 *dw_fac3 = nullptr;
    IDWriteFontFallback *font_fallback = nullptr;
    IWICImagingFactory *wic = nullptr;

    std::unordered_map<uint64_t, IDWriteTextFormat*> format_cache; // key: size*100 + font_kind*1e7 + weight*1e11
    std::vector<IDWriteTextFormat*> custom_format_cache;

    std::vector<SuduEvent> events;
    std::vector<std::string> pending_texts; // for IME commit/preedit strings in events (indexed by event.a)
    std::vector<std::string> dropped_files;
    std::mutex mu;
    std::condition_variable cv;
    bool running = true;
    bool in_frame = false;
    bool minimized = false;
    bool maximized = false;
    bool custom_resizing = false;
    int resize_hit = 0;
    POINT resize_start_pt = {0, 0};
    RECT resize_start_rc = {0, 0, 0, 0};
    float dpi_scale = 1.0f;
    int win_w = 1120, win_h = 820;
    uint32_t saved_style = 0;
    RECT saved_rect = {0,0,0,0};
    POINT mouse_pos = {0, 0};

    std::unordered_map<uint64_t, GpuImage> images;
    uint64_t next_image_handle = 100;
    std::unordered_map<uint64_t, PendingImageResult> completed_images;
    std::mutex img_mu;

    std::unordered_map<uint32_t, ID2D1PathGeometry*> icon_geos; // geometry already scaled to 24x24 base units
};

WindowCtx* ctx_from_u64(uint64_t w);
extern std::mutex g_ctx_mu;
extern std::vector<WindowCtx*> g_ctxs;

void ensure_format(WindowCtx *c, float size_pt, uint32_t font_kind, uint32_t weight);
std::wstring utf8_to_wide(const uint8_t *s, size_t n);
std::string wide_to_utf8(const wchar_t *w, int n);
void push_event(WindowCtx *c, const SuduEvent &ev);
void update_target_bitmap(WindowCtx *c);
WindowCtx* get_shared_ctx_for_factory();
bool decode_bytes_to_bgra(const uint8_t *data, size_t n, uint32_t target_w, int &out_w, int &out_h, int &out_orig_w, int &out_orig_h, std::vector<uint8_t> &out_bgra);
std::string percent_decode_str(const std::string &s);
std::wstring utf8_path_to_wide(const std::string &p);

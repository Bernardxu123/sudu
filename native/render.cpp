// Win32 + D3D11 + Direct2D + DirectWrite host for Sudu Blood.
#include "internal.h"
#include <imm.h>
#include <dwmapi.h>
#include <commdlg.h>
#include <uxtheme.h>
#include <shellapi.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cwctype>
#include <shlobj.h>

#ifndef DWMWA_WINDOW_CORNER_PREFERENCE
#define DWMWA_WINDOW_CORNER_PREFERENCE 33
#endif
#ifndef DWMWCP_ROUND
#define DWMWCP_ROUND 2
#endif

std::mutex g_ctx_mu;
std::vector<WindowCtx*> g_ctxs;

WindowCtx* ctx_from_u64(uint64_t w) {
    if (!w) return nullptr;
    std::lock_guard<std::mutex> lk(g_ctx_mu);
    for (auto *p : g_ctxs) if (reinterpret_cast<uint64_t>(p) == w) return p;
    return nullptr;
}

std::wstring utf8_to_wide(const uint8_t *s, size_t n) {
    if (!s || n == 0) return L"";
    int cnt = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, reinterpret_cast<const char*>(s), (int)n, nullptr, 0);
    if (cnt <= 0) {
        cnt = MultiByteToWideChar(CP_UTF8, 0, reinterpret_cast<const char*>(s), (int)n, nullptr, 0);
        if (cnt <= 0) return L"";
        std::wstring w(cnt, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, reinterpret_cast<const char*>(s), (int)n, &w[0], cnt);
        return w;
    }
    std::wstring w(cnt, L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, reinterpret_cast<const char*>(s), (int)n, &w[0], cnt);
    return w;
}

std::string wide_to_utf8(const wchar_t *w, int n) {
    if (!w || n == 0) return "";
    int cnt = WideCharToMultiByte(CP_UTF8, 0, w, n, nullptr, 0, nullptr, nullptr);
    if (cnt <= 0) return "";
    std::string s(cnt, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w, n, &s[0], cnt, nullptr, nullptr);
    return s;
}

std::wstring utf8_path_to_wide(const std::string &p) {
    std::string norm = p;
    for (char &c : norm) if (c == '/') c = '\\';
    std::wstring w = utf8_to_wide((const uint8_t*)norm.data(), norm.size());
    if (w.rfind(L"\\\\?\\", 0) != 0 && w.size() > 3) w = L"\\\\?\\" + w;
    return w;
}

std::string percent_decode_str(const std::string &s) {
    std::string out;
    out.reserve(s.size());
    auto hex = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '%' && i + 2 < s.size()) {
            int h = hex(s[i + 1]), l = hex(s[i + 2]);
            if (h >= 0 && l >= 0) { out.push_back((char)((h << 4) | l)); i += 2; continue; }
        }
        out.push_back(s[i]);
    }
    return out;
}

static std::mutex g_factory_mu;
static IDWriteFactory *g_shared_dw = nullptr;
static IDWriteFontFallback *g_shared_ff = nullptr;

static void ensure_init_static_resources() {
    std::lock_guard<std::mutex> lk(g_factory_mu);
    if (g_shared_dw) return;
    DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), (IUnknown**)&g_shared_dw);
    if (g_shared_dw) {
        IDWriteFactory2 *f2 = nullptr;
        if (g_shared_dw->QueryInterface(__uuidof(IDWriteFactory2), (void**)&f2) == S_OK) {
            f2->GetSystemFontFallback(&g_shared_ff);
            f2->Release();
        }
    }
}
WindowCtx* get_static_res_ctx(); // forward not used; factory accessed via shared ptr below

static void update_target_bitmap(WindowCtx *c) {
    if (!c || !c->dc || !c->swapchain) return;
    if (c->target_bmp) { c->target_bmp->Release(); c->target_bmp = nullptr; }
    IDXGISurface *surface = nullptr;
    if (c->swapchain->GetBuffer(0, __uuidof(IDXGISurface), (void**)&surface) == S_OK) {
        D2D1_BITMAP_PROPERTIES1 bp = D2D1::BitmapProperties1(
            D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
        c->dc->CreateBitmapFromDxgiSurface(surface, &bp, &c->target_bmp);
        surface->Release();
    }
    if (c->target_bmp) {
        c->dc->SetTarget(c->target_bmp);
        c->dc->SetDpi(96.0f, 96.0f);
    }
    if (c->dc) c->dc->SetTransform(D2D1::IdentityMatrix());
}

static void recreate_swapchain(WindowCtx *c) {
    if (!c || !c->swapchain || c->in_frame || !c->hwnd) return;
    RECT rc;
    GetClientRect(c->hwnd, &rc);
    int w = std::max(1L, rc.right - rc.left);
    int h = std::max(1L, rc.bottom - rc.top);
    DXGI_SWAP_CHAIN_DESC1 desc{};
    if (c->swapchain->GetDesc1(&desc) == S_OK && desc.Width == (UINT)w && desc.Height == (UINT)h && c->target_bmp) {
        return;
    }
    if (c->dc) c->dc->SetTarget(nullptr);
    if (c->target_bmp) { c->target_bmp->Release(); c->target_bmp = nullptr; }
    if (c->d3d_ctx) { c->d3d_ctx->ClearState(); c->d3d_ctx->Flush(); }
    HRESULT hr = c->swapchain->ResizeBuffers(0, (UINT)w, (UINT)h, DXGI_FORMAT_B8G8R8A8_UNORM, 0);
    if (SUCCEEDED(hr)) {
        c->win_w = (int)std::lround(w / c->dpi_scale);
        c->win_h = (int)std::lround(h / c->dpi_scale);
    }
    update_target_bitmap(c);
}

static D2D1_COLOR_F unpack_rgba(uint32_t rgba) {
    float r = (rgba & 0xFF) / 255.0f;
    float g = ((rgba >> 8) & 0xFF) / 255.0f;
    float b = ((rgba >> 16) & 0xFF) / 255.0f;
    float a = ((rgba >> 24) & 0xFF) / 255.0f;
    return D2D1::ColorF(r, g, b, a);
}

static uint32_t rgba_of(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255) {
    return (uint32_t)r | ((uint32_t)g << 8) | ((uint32_t)b << 16) | ((uint32_t)a << 24);
}

static void push_event_locked(WindowCtx *c, const SuduEvent &ev) {
    if (ev.kind == SEV_RESIZE) {
        for (size_t i = c->events.size(); i > 0; --i) {
            if (c->events[i - 1].kind == SEV_RESIZE) {
                c->events[i - 1] = ev;
                return;
            }
        }
    }
    if (c->events.size() < 4096) c->events.push_back(ev);
}

void push_event(WindowCtx *c, const SuduEvent &ev) {
    if (!c) return;
    std::lock_guard<std::mutex> lk(c->mu);
    push_event_locked(c, ev);
}

// ---------------- SVG Path parser -> ID2D1PathGeometry ----------------
struct SvgParser {
    const char *p;
    SvgParser(const char *s) : p(s) {}
    float cx = 0, cy = 0, sx = 0, sy = 0;

    void skip_ws() { while (*p && (isspace((unsigned char)*p) || *p == ',')) p++; }
    bool is_num_start() {
        skip_ws();
        return (*p >= '0' && *p <= '9') || *p == '.' || *p == '-' || *p == '+';
    }
    float num() {
        skip_ws();
        char *end = nullptr;
        float v = strtof(p, &end);
        if (end == p) return 0;
        p = end;
        return v;
    }
    static void arc_beziers(float x0, float y0, float rx, float ry, float angle_deg, bool large_arc, bool sweep, float x, float y,
                            std::vector<D2D1_BEZIER_SEGMENT> &out) {
        if (rx == 0 || ry == 0) { out.push_back({D2D1::Point2F(x, y), D2D1::Point2F(x, y), D2D1::Point2F(x, y)}); return; }
        double phi = angle_deg * 3.14159265358979323846 / 180.0;
        double cphi = cos(phi), sphi = sin(phi);
        double dx = (x0 - x) / 2.0, dy = (y0 - y) / 2.0;
        double x1p = cphi * dx + sphi * dy;
        double y1p = -sphi * dx + cphi * dy;
        rx = fabs(rx); ry = fabs(ry);
        double lam = (x1p*x1p)/(rx*rx) + (y1p*y1p)/(ry*ry);
        if (lam > 1.0) { double s = sqrt(lam); rx *= s; ry *= s; }
        double num_v = rx*rx*ry*ry - rx*rx*y1p*y1p - ry*ry*x1p*x1p;
        double den_v = rx*rx*y1p*y1p + ry*ry*x1p*x1p;
        double co = sqrt(std::max(0.0, num_v / (den_v == 0 ? 1e-9 : den_v)));
        if (large_arc == sweep) co = -co;
        double cxp = co * (rx * y1p / ry);
        double cyp = co * (-ry * x1p / rx);
        double cx = cphi * cxp - sphi * cyp + (x0 + x) / 2.0;
        double cy = sphi * cxp + cphi * cyp + (y0 + y) / 2.0;
        auto angle = [](double ux, double uy, double vx, double vy) {
            double d = (ux*vx + uy*vy) / (sqrt(ux*ux+uy*uy)*sqrt(vx*vx+vy*vy));
            d = std::max(-1.0, std::min(1.0, d));
            double a = acos(d);
            if (ux*vy - uy*vx < 0) a = -a;
            return a;
        };
        double th1 = angle(1, 0, (x1p - cxp) / rx, (y1p - cyp) / ry);
        double dth = angle((x1p - cxp) / rx, (y1p - cyp) / ry, (-x1p - cxp) / rx, (-y1p - cyp) / ry);
        if (!sweep && dth > 0) dth -= 2 * 3.14159265358979323846;
        else if (sweep && dth < 0) dth += 2 * 3.14159265358979323846;
        int segs = (int)ceil(fabs(dth) / (3.14159265358979323846 / 2.0));
        double step = dth / segs;
        double t = th1;
        for (int i = 0; i < segs; i++) {
            double nt = t + step;
            double alpha = 4.0 / 3.0 * tan(step / 4.0);
            double c0 = cos(t), s0 = sin(t), c1 = cos(nt), s1 = sin(nt);
            double p0x = rx * c0, p0y = ry * s0, p3x = rx * c1, p3y = ry * s1;
            auto xf = [&](double px, double py, float &ox, float &oy) {
                ox = (float)(cphi * px - sphi * py + cx);
                oy = (float)(sphi * px + cphi * py + cy);
            };
            D2D1_POINT_2F a, b, c;
            xf(p0x - alpha * rx * s0, p0y + alpha * ry * c0, a.x, a.y);
            xf(p3x + alpha * rx * s1, p3y - alpha * ry * c1, b.x, b.y);
            xf(p3x, p3y, c.x, c.y);
            out.push_back({a, b, c});
            t = nt;
        }
    }
};

static void parse_path_d(ID2D1GeometrySink *sink, const char *dstr) {
    SvgParser sp{dstr};
    bool open_fig = false;
    char cmd = 0;
    float last_cx2 = 0, last_cy2 = 0;
    while (*sp.p) {
        sp.skip_ws();
        if (!*sp.p) break;
        if (isalpha((unsigned char)*sp.p)) { cmd = *sp.p; sp.p++; }
        bool rel = (cmd >= 'a' && cmd <= 'z');
        char C = (char)toupper((unsigned char)cmd);
        if (C == 'M') {
            float x = sp.num(), y = sp.num();
            if (rel) { x += sp.cx; y += sp.cy; }
            if (open_fig) sink->EndFigure(D2D1_FIGURE_END_OPEN);
            sink->BeginFigure(D2D1::Point2F(x, y), D2D1_FIGURE_BEGIN_HOLLOW);
            open_fig = true;
            sp.cx = sp.sx = x; sp.cy = sp.sy = y;
            cmd = rel ? 'l' : 'L';
        } else if (C == 'L') {
            if (!open_fig) { sink->BeginFigure(D2D1::Point2F(sp.cx, sp.cy), D2D1_FIGURE_BEGIN_HOLLOW); open_fig = true; }
            float x = sp.num(), y = sp.num();
            if (rel) { x += sp.cx; y += sp.cy; }
            sink->AddLine(D2D1::Point2F(x, y));
            sp.cx = x; sp.cy = y;
        } else if (C == 'H') {
            if (!open_fig) { sink->BeginFigure(D2D1::Point2F(sp.cx, sp.cy), D2D1_FIGURE_BEGIN_HOLLOW); open_fig = true; }
            float x = sp.num();
            if (rel) x += sp.cx;
            sink->AddLine(D2D1::Point2F(x, sp.cy));
            sp.cx = x;
        } else if (C == 'V') {
            if (!open_fig) { sink->BeginFigure(D2D1::Point2F(sp.cx, sp.cy), D2D1_FIGURE_BEGIN_HOLLOW); open_fig = true; }
            float y = sp.num();
            if (rel) y += sp.cy;
            sink->AddLine(D2D1::Point2F(sp.cx, y));
            sp.cy = y;
        } else if (C == 'C') {
            if (!open_fig) { sink->BeginFigure(D2D1::Point2F(sp.cx, sp.cy), D2D1_FIGURE_BEGIN_HOLLOW); open_fig = true; }
            float x1 = sp.num(), y1 = sp.num(), x2 = sp.num(), y2 = sp.num(), x = sp.num(), y = sp.num();
            if (rel) { x1 += sp.cx; y1 += sp.cy; x2 += sp.cx; y2 += sp.cy; x += sp.cx; y += sp.cy; }
            D2D1_BEZIER_SEGMENT bz{D2D1::Point2F(x1, y1), D2D1::Point2F(x2, y2), D2D1::Point2F(x, y)};
            sink->AddBezier(&bz);
            last_cx2 = x2; last_cy2 = y2; sp.cx = x; sp.cy = y;
        } else if (C == 'S') {
            if (!open_fig) { sink->BeginFigure(D2D1::Point2F(sp.cx, sp.cy), D2D1_FIGURE_BEGIN_HOLLOW); open_fig = true; }
            float x2 = sp.num(), y2 = sp.num(), x = sp.num(), y = sp.num();
            if (rel) { x2 += sp.cx; y2 += sp.cy; x += sp.cx; y += sp.cy; }
            float x1 = 2 * sp.cx - last_cx2, y1 = 2 * sp.cy - last_cy2;
            D2D1_BEZIER_SEGMENT bz{D2D1::Point2F(x1, y1), D2D1::Point2F(x2, y2), D2D1::Point2F(x, y)};
            sink->AddBezier(&bz);
            last_cx2 = x2; last_cy2 = y2; sp.cx = x; sp.cy = y;
        } else if (C == 'Q') {
            if (!open_fig) { sink->BeginFigure(D2D1::Point2F(sp.cx, sp.cy), D2D1_FIGURE_BEGIN_HOLLOW); open_fig = true; }
            float x1 = sp.num(), y1 = sp.num(), x = sp.num(), y = sp.num();
            if (rel) { x1 += sp.cx; y1 += sp.cy; x += sp.cx; y += sp.cy; }
            D2D1_POINT_2F qpt = D2D1::Point2F(x, y);
            D2D1_POINT_2F qcp = D2D1::Point2F(x1, y1);
            sink->AddLine(D2D1::Point2F(sp.cx + 0.6667f*(x1 - sp.cx), sp.cy + 0.6667f*(y1 - sp.cy)));
            sink->AddLine(qpt);
            (void)qcp;
            sp.cx = x; sp.cy = y;
        } else if (C == 'A') {
            if (!open_fig) { sink->BeginFigure(D2D1::Point2F(sp.cx, sp.cy), D2D1_FIGURE_BEGIN_HOLLOW); open_fig = true; }
            float rx = sp.num(), ry = sp.num(), rot = sp.num();
            bool la = sp.num() != 0, sw = sp.num() != 0;
            float x = sp.num(), y = sp.num();
            if (rel) { x += sp.cx; y += sp.cy; }
            std::vector<D2D1_BEZIER_SEGMENT> bz;
            SvgParser::arc_beziers(sp.cx, sp.cy, rx, ry, rot, la, sw, x, y, bz);
            sink->AddBeziers(bz.data(), (UINT32)bz.size());
            sp.cx = x; sp.cy = y;
        } else if (C == 'Z') {
            sink->EndFigure(D2D1_FIGURE_END_CLOSED);
            sp.cx = sp.sx; sp.cy = sp.sy;
            open_fig = false;
        } else {
            sp.p++;
        }
    }
    if (open_fig) sink->EndFigure(D2D1_FIGURE_END_OPEN);
}

static void add_rect_geo(ID2D1GeometrySink *sink, float x, float y, float w, float h, float rx) {
    if (rx <= 0) {
        sink->BeginFigure(D2D1::Point2F(x, y), D2D1_FIGURE_BEGIN_HOLLOW);
        sink->AddLine(D2D1::Point2F(x + w, y));
        sink->AddLine(D2D1::Point2F(x + w, y + h));
        sink->AddLine(D2D1::Point2F(x, y + h));
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
    } else {
        if (rx > w / 2) rx = w / 2;
        if (rx > h / 2) rx = h / 2;
        float k = 0.5522847f;
        std::vector<D2D1_BEZIER_SEGMENT> bz;
        sink->BeginFigure(D2D1::Point2F(x + rx, y), D2D1_FIGURE_BEGIN_HOLLOW);
        sink->AddLine(D2D1::Point2F(x + w - rx, y));
        bz.push_back({D2D1::Point2F(x+w-rx+rx*k, y), D2D1::Point2F(x+w, y+rx-rx*k), D2D1::Point2F(x+w, y+rx)});
        sink->AddBeziers(bz.data(), 1); bz.clear();
        sink->AddLine(D2D1::Point2F(x + w, y + h - rx));
        bz.push_back({D2D1::Point2F(x+w, y+h-rx+rx*k), D2D1::Point2F(x+w-rx+rx*k, y+h), D2D1::Point2F(x+w-rx, y+h)});
        sink->AddBeziers(bz.data(), 1); bz.clear();
        sink->AddLine(D2D1::Point2F(x + rx, y + h));
        bz.push_back({D2D1::Point2F(x+rx-rx*k, y+h), D2D1::Point2F(x, y+h-rx+rx*k), D2D1::Point2F(x, y+h-rx)});
        sink->AddBeziers(bz.data(), 1); bz.clear();
        sink->AddLine(D2D1::Point2F(x, y + rx));
        bz.push_back({D2D1::Point2F(x, y+rx-rx*k), D2D1::Point2F(x+rx-rx*k, y), D2D1::Point2F(x+rx, y)});
        sink->AddBeziers(bz.data(), 1); bz.clear();
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
    }
}

static ID2D1PathGeometry* get_icon_geometry(WindowCtx *c, uint32_t id);
#define NANOSVG_IMPLEMENTATION
#include "../vendor/nanosvg/nanosvg.h"
#include "icons_data.h"
static ID2D1StrokeStyle* g_icon_stroke_style = nullptr;
extern "C" const wchar_t* get_preferred_family_for_kind(uint32_t);

static ID2D1PathGeometry* get_icon_geometry(WindowCtx *c, uint32_t id) {
    if (id >= (uint32_t)kIconCount) return nullptr;
    auto it = c->icon_geos.find(id);
    if (it != c->icon_geos.end()) return it->second;

    std::string full = "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 24 24\" width=\"24\" height=\"24\" fill=\"none\" stroke=\"#ffffff\" stroke-width=\"1.5\" stroke-linecap=\"round\" stroke-linejoin=\"round\">" + std::string(kIconBodies[id]) + "</svg>";
    std::vector<char> buf(full.begin(), full.end());
    buf.push_back('\0');
    NSVGimage *img = nsvgParse(buf.data(), "px", 96.0f);

    ID2D1PathGeometry *geo = nullptr;
    c->d2d_fac->CreatePathGeometry(&geo);
    if (!geo) { if (img) nsvgDelete(img); return nullptr; }
    ID2D1GeometrySink *sink = nullptr;
    geo->Open(&sink);

    if (img) {
        for (NSVGshape *sh = img->shapes; sh; sh = sh->next) {
            for (NSVGpath *p = sh->paths; p; p = p->next) {
                if (p->npts < 2) continue;
                sink->BeginFigure(D2D1::Point2F(p->pts[0], p->pts[1]), D2D1_FIGURE_BEGIN_HOLLOW);
                std::vector<D2D1_POINT_2F> pts;
                pts.reserve(p->npts);
                for (int k = 1; k < p->npts; k++) {
                    pts.push_back(D2D1::Point2F(p->pts[k*2], p->pts[k*2+1]));
                }
                if (!pts.empty()) sink->AddLines(pts.data(), (UINT32)pts.size());
                sink->EndFigure(p->closed ? D2D1_FIGURE_END_CLOSED : D2D1_FIGURE_END_OPEN);
            }
        }
        nsvgDelete(img);
    }
    sink->Close();
    sink->Release();
    c->icon_geos[id] = geo;
    return geo;
}

static LPCWSTR resize_cursor_for_hit(int hit) {
    switch (hit) {
        case HTLEFT:
        case HTRIGHT: return IDC_SIZEWE;
        case HTTOP:
        case HTBOTTOM: return IDC_SIZENS;
        case HTTOPLEFT:
        case HTBOTTOMRIGHT: return IDC_SIZENWSE;
        case HTTOPRIGHT:
        case HTBOTTOMLEFT: return IDC_SIZENESW;
        default: return nullptr;
    }
}

// ---------------- Window procedure ----------------
static LRESULT CALLBACK SuduWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    WindowCtx *c = (WindowCtx*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    if (!c) return DefWindowProcW(hwnd, msg, wp, lp);

    auto mods_now = []() -> uint32_t {
        uint32_t m = 0;
        if (GetKeyState(VK_CONTROL) & 0x8000) m |= 1;
        if (GetKeyState(VK_SHIFT) & 0x8000) m |= 2;
        if (GetKeyState(VK_MENU) & 0x8000) m |= 4;
        if (GetKeyState(VK_LWIN) & 0x8000 || GetKeyState(VK_RWIN) & 0x8000) m |= 8;
        return m;
    };
    auto to_logical = [&](int px, int py, int &lx, int &ly) {
        lx = (int)std::lround(px / c->dpi_scale);
        ly = (int)std::lround(py / c->dpi_scale);
    };

    switch (msg) {
        case WM_CREATE: return 0;
        case WM_CLOSE: {
            SuduEvent e{}; e.kind = SEV_CLOSE;
            push_event(c, e);
            return 0;
        }
        case WM_DESTROY: {
            PostQuitMessage(0);
            return 0;
        }
        case WM_SIZE: {
            if (wp != SIZE_MINIMIZED) {
                int w = LOWORD(lp), h = HIWORD(lp);
                c->win_w = (int)std::lround(w / c->dpi_scale);
                c->win_h = (int)std::lround(h / c->dpi_scale);
                recreate_swapchain(c);
                SuduEvent e{}; e.kind = SEV_RESIZE; e.x = c->win_w; e.y = c->win_h;
                push_event(c, e);
            } else {
                c->minimized = true;
            }
            if (wp != SIZE_MINIMIZED) c->minimized = false;
            BOOL maxed = IsZoomed(hwnd);
            c->maximized = maxed;
            return 0;
        }
        case WM_MOVE: {
            SuduEvent e{}; e.kind = SEV_MOVE;
            e.x = (int)(short)LOWORD(lp); e.y = (int)(short)HIWORD(lp);
            push_event(c, e);
            return 0;
        }
        case WM_DPICHANGED: {
            c->dpi_scale = (float)HIWORD(wp) / 96.0f;
            RECT *r = (RECT*)lp;
            SetWindowPos(hwnd, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
            recreate_swapchain(c);
            SuduEvent e{}; e.kind = SEV_RESIZE;
            e.x = c->win_w; e.y = c->win_h;
            push_event(c, e);
            return 0;
        }
        case WM_NCCALCSIZE: {
            if (wp == TRUE) return 0;
            return 0;
        }
        case WM_GETMINMAXINFO: {
            MINMAXINFO *mmi = (MINMAXINFO*)lp;
            HMONITOR hMon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
            MONITORINFO mi{sizeof(mi)};
            if (GetMonitorInfoW(hMon, &mi)) {
                mmi->ptMaxPosition.x = mi.rcWork.left - mi.rcMonitor.left;
                mmi->ptMaxPosition.y = mi.rcWork.top - mi.rcMonitor.top;
                mmi->ptMaxSize.x = mi.rcWork.right - mi.rcWork.left;
                mmi->ptMaxSize.y = mi.rcWork.bottom - mi.rcWork.top;
            }
            return 0;
        }
        case WM_NCHITTEST: {
            POINT pt{LOWORD(lp), HIWORD(lp)};
            ScreenToClient(hwnd, &pt);
            RECT rc; GetClientRect(hwnd, &rc);
            int border = 7;
            bool left = pt.x >= 0 && pt.x < border;
            bool right = pt.x < rc.right && pt.x >= rc.right - border;
            bool top = pt.y >= 0 && pt.y < border;
            bool bottom = pt.y < rc.bottom && pt.y >= rc.bottom - border;
            if (!IsZoomed(hwnd)) {
                if (top && left) return HTTOPLEFT;
                if (top && right) return HTTOPRIGHT;
                if (bottom && left) return HTBOTTOMLEFT;
                if (bottom && right) return HTBOTTOMRIGHT;
                if (left) return HTLEFT;
                if (right) return HTRIGHT;
                if (top) return HTTOP;
                if (bottom) return HTBOTTOM;
            }
            // Header drag area (y < 40): exclude sidebar button [0,44] and right controls (last ~470px)
            if (pt.y >= 0 && pt.y < 40) {
                bool left_ui = pt.x < 115;
                bool right_ui = pt.x > rc.right - 470;
                if (!left_ui && !right_ui) return HTCAPTION;
            }
            return HTCLIENT;
        }
        case WM_SETCURSOR: {
            if ((HWND)wp == hwnd && !IsZoomed(hwnd)) {
                int hit = c->custom_resizing ? c->resize_hit : LOWORD(lp);
                if (LPCWSTR cur = resize_cursor_for_hit(hit)) {
                    SetCursor(LoadCursorW(nullptr, cur));
                    return TRUE;
                }
            }
            return DefWindowProcW(hwnd, msg, wp, lp);
        }
        case WM_NCLBUTTONDOWN: {
            if (wp >= HTLEFT && wp <= HTBOTTOMRIGHT && !IsZoomed(hwnd)) {
                c->custom_resizing = true;
                c->resize_hit = (int)wp;
                GetCursorPos(&c->resize_start_pt);
                GetWindowRect(hwnd, &c->resize_start_rc);
                SetCapture(hwnd);
                return 0;
            }
            return DefWindowProcW(hwnd, msg, wp, lp);
        }
        case WM_CAPTURECHANGED: {
            c->custom_resizing = false;
            return 0;
        }
        case WM_NCLBUTTONDBLCLK: {
            if (wp == HTCAPTION) {
                if (IsZoomed(hwnd)) ShowWindow(hwnd, SW_RESTORE);
                else ShowWindow(hwnd, SW_MAXIMIZE);
            }
            return 0;
        }
        case WM_KEYDOWN:
        case WM_SYSKEYDOWN: {
            if (msg == WM_SYSKEYDOWN && (wp == VK_MENU || wp == VK_F4)) {
                // Alt+F4 -> close event; Alt alone goes to menu/system
            }
            uint32_t vk = (uint32_t)wp;
            // Escape or Alt+F4 should not be swallowed by DefWindowProcWM
            SuduEvent e{}; e.kind = SEV_KEY; e.button = vk; e.mods = mods_now();
            push_event(c, e);
            if (msg == WM_SYSKEYDOWN && vk != VK_F4) return 1; // don't beep, let WM_CHAR handle alt-char if needed
            return 0;
        }
        case WM_CHAR: {
            wchar_t wc = (wchar_t)wp;
            if (wc >= 32 || wc == '\t' || wc == '\r' || wc == 8) {
                // For Ctrl+letter, Windows puts control char 1..26 in WM_CHAR; let key handler handle Ctrl shortcuts
                if (GetKeyState(VK_CONTROL) & 0x8000) return 0;
                SuduEvent e{}; e.kind = SEV_CHAR; e.a = (uint32_t)wc;
                push_event(c, e);
            }
            return 0;
        }
        case WM_SYSCHAR: return 0;
        case WM_MOUSEMOVE: {
            if (c->custom_resizing) {
                if (!(GetAsyncKeyState(VK_LBUTTON) & 0x8000)) {
                    c->custom_resizing = false;
                    ReleaseCapture();
                    return 0;
                }
                POINT cur{};
                GetCursorPos(&cur);
                int dx = cur.x - c->resize_start_pt.x;
                int dy = cur.y - c->resize_start_pt.y;
                int l = c->resize_start_rc.left;
                int t = c->resize_start_rc.top;
                int r = c->resize_start_rc.right;
                int b = c->resize_start_rc.bottom;
                const int min_w = 420, min_h = 280;
                int h = c->resize_hit;
                if (h == HTLEFT || h == HTTOPLEFT || h == HTBOTTOMLEFT) l = std::min(r - min_w, l + dx);
                if (h == HTRIGHT || h == HTTOPRIGHT || h == HTBOTTOMRIGHT) r = std::max(l + min_w, r + dx);
                if (h == HTTOP || h == HTTOPLEFT || h == HTTOPRIGHT) t = std::min(b - min_h, t + dy);
                if (h == HTBOTTOM || h == HTBOTTOMLEFT || h == HTBOTTOMRIGHT) b = std::max(t + min_h, b + dy);
                SetWindowPos(hwnd, nullptr, l, t, r - l, b - t, SWP_NOZORDER | SWP_NOACTIVATE);
                return 0;
            }
            SuduEvent e{}; e.kind = SEV_MOUSE_MOVE; e.mods = mods_now();
            int lx, ly; to_logical((int)(short)LOWORD(lp), (int)(short)HIWORD(lp), lx, ly);
            e.x = lx; e.y = ly;
            push_event(c, e);
            return 0;
        }
        case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: {
            SetFocus(hwnd);
            SetCapture(hwnd);
            SuduEvent e{}; e.kind = (msg == WM_LBUTTONDBLCLK) ? SEV_MOUSE_DOUBLE : SEV_MOUSE_DOWN;
            e.button = 0; e.mods = mods_now();
            int lx, ly; to_logical((int)(short)LOWORD(lp), (int)(short)HIWORD(lp), lx, ly);
            e.x = lx; e.y = ly;
            push_event(c, e);
            return 0;
        }
        case WM_LBUTTONUP: {
            if (c->custom_resizing) {
                c->custom_resizing = false;
                ReleaseCapture();
                return 0;
            }
            ReleaseCapture();
            SuduEvent e{}; e.kind = SEV_MOUSE_UP; e.button = 0; e.mods = mods_now();
            int lx, ly; to_logical((int)(short)LOWORD(lp), (int)(short)HIWORD(lp), lx, ly);
            e.x = lx; e.y = ly;
            push_event(c, e);
            return 0;
        }
        case WM_RBUTTONDOWN:
        case WM_MBUTTONDOWN: {
            SetFocus(hwnd);
            if (msg == WM_MBUTTONDOWN) SetCapture(hwnd);
            SuduEvent e{}; e.kind = (msg == WM_RBUTTONDOWN) ? SEV_MOUSE_RBUTTON_DOWN : SEV_MOUSE_DOWN;
            e.button = (msg == WM_RBUTTONDOWN) ? 2 : 1; e.mods = mods_now();
            int lx, ly; to_logical((int)(short)LOWORD(lp), (int)(short)HIWORD(lp), lx, ly);
            e.x = lx; e.y = ly;
            push_event(c, e);
            return 0;
        }
        case WM_MBUTTONUP: {
            ReleaseCapture();
            SuduEvent e{}; e.kind = SEV_MOUSE_UP; e.button = 1; e.mods = mods_now();
            int lx, ly; to_logical((int)(short)LOWORD(lp), (int)(short)HIWORD(lp), lx, ly);
            e.x = lx; e.y = ly;
            push_event(c, e);
            return 0;
        }
        case WM_RBUTTONUP: {
            SuduEvent e{}; e.kind = SEV_MOUSE_RBUTTON_UP; e.button = 2; e.mods = mods_now();
            int lx, ly; to_logical((int)(short)LOWORD(lp), (int)(short)HIWORD(lp), lx, ly);
            e.x = lx; e.y = ly;
            push_event(c, e);
            return 0;
        }
        case WM_XBUTTONUP: {
            uint32_t b = HIWORD(wp) == XBUTTON1 ? 3 : 4;
            SuduEvent e{}; e.kind = SEV_MOUSE_XBUTTON; e.button = b; e.mods = mods_now();
            push_event(c, e);
            return TRUE;
        }
        case WM_MOUSEWHEEL:
        case WM_MOUSEHWHEEL: {
            int d = GET_WHEEL_DELTA_WPARAM(wp);
            SuduEvent e{}; e.kind = SEV_MOUSE_WHEEL; e.button = (msg == WM_MOUSEHWHEEL) ? 1u : 0u; e.mods = mods_now();
            POINT pt{(int)(short)LOWORD(lp), (int)(short)HIWORD(lp)};
            ScreenToClient(hwnd, &pt);
            int lx, ly; to_logical(pt.x, pt.y, lx, ly);
            e.x = lx; e.y = ly;
            e.wheel = (msg == WM_MOUSEHWHEEL) ? -d * 100 / 120 : d * 100 / 120;
            push_event(c, e);
            return 0;
        }
        case WM_SETFOCUS: { SuduEvent e{}; e.kind = SEV_FOCUS; e.a = 1; push_event(c, e); return 0; }
        case WM_KILLFOCUS: {
            SuduEvent e{}; e.kind = SEV_FOCUS; e.a = 0; push_event(c, e);
            ImmReleaseContext(hwnd, ImmGetContext(hwnd));
            return 0;
        }
        case WM_IME_SETCONTEXT: {
            // Show composition window off? Keep default so IME can show candidate list; hide default composition window (we render preedit inline)
            if (wp) {
                lp &= ~ISC_SHOWUICOMPOSITIONWINDOW;
                lp |= ISC_SHOWUIALLCANDIDATEWINDOW;
            }
            return DefWindowProcW(hwnd, msg, wp, lp);
        }
        case WM_IME_STARTCOMPOSITION: {
            SuduEvent e{}; e.kind = SEV_IME_PREEDIT; e.a = 0;
            c->pending_texts.push_back("");
            e.extra = 0; e.mods = 0;
            push_event(c, e);
            DefWindowProcW(hwnd, msg, wp, lp);
            return 0;
        }
        case WM_IME_COMPOSITION: {
            HIMC himc = ImmGetContext(hwnd);
            if (himc) {
                if (lp & GCS_RESULTSTR) {
                    LONG byte_len = ImmGetCompositionStringW(himc, GCS_RESULTSTR, nullptr, 0);
                    if (byte_len > 0) {
                        std::vector<wchar_t> wbuf(byte_len / 2 + 1);
                        ImmGetCompositionStringW(himc, GCS_RESULTSTR, wbuf.data(), byte_len);
                        std::string utf8 = wide_to_utf8(wbuf.data(), (int)(byte_len / 2));
                        SuduEvent e{}; e.kind = SEV_IME_COMMIT;
                        c->pending_texts.push_back(utf8);
                        e.a = (uint32_t)(c->pending_texts.size() - 1);
                        push_event(c, e);
                    }
                } else if (lp & GCS_COMPSTR) {
                    LONG byte_len = ImmGetCompositionStringW(himc, GCS_COMPSTR, nullptr, 0);
                    std::wstring wstr;
                    if (byte_len > 0) {
                        std::vector<wchar_t> wbuf(byte_len / 2 + 1);
                        ImmGetCompositionStringW(himc, GCS_COMPSTR, wbuf.data(), byte_len);
                        wstr.assign(wbuf.data(), (size_t)(byte_len / 2));
                    }
                    LONG cpos = ImmGetCompositionStringW(himc, GCS_CURSORPOS, nullptr, 0);
                    uint32_t u8cur = (uint32_t)wide_to_utf8(wstr.c_str(), (int)cpos).size();
                    std::string utf8 = wide_to_utf8(wstr.c_str(), (int)wstr.size());
                    SuduEvent e{}; e.kind = SEV_IME_PREEDIT;
                    c->pending_texts.push_back(utf8);
                    e.a = (uint32_t)(c->pending_texts.size() - 1);
                    e.extra = (int32_t)u8cur;
                    push_event(c, e);
                }
                ImmReleaseContext(hwnd, himc);
            }
            return 0;
        }
        case WM_IME_ENDCOMPOSITION: {
            SuduEvent e{}; e.kind = SEV_IME_END;
            push_event(c, e);
            return DefWindowProcW(hwnd, msg, wp, lp);
        }
        case WM_DROPFILES: {
            HDROP hd = (HDROP)wp;
            UINT n = DragQueryFileW(hd, 0xFFFFFFFF, nullptr, 0);
            for (UINT i = 0; i < n; i++) {
                wchar_t path[MAX_PATH * 2];
                if (DragQueryFileW(hd, i, path, (UINT)(sizeof(path)/sizeof(wchar_t)))) {
                    std::string u8 = wide_to_utf8(path, (int)wcslen(path));
                    // Push text into pending_texts and reference via a index
                    c->pending_texts.push_back(u8);
                    SuduEvent e{}; e.kind = SEV_DROP_FILE; e.a = (uint32_t)(c->pending_texts.size() - 1);
                    push_event(c, e);
                }
            }
            DragFinish(hd);
            return 0;
        }
        case SUDU_WM_IMAGE_READY: {
            SuduEvent e{}; e.kind = SEV_IMAGE_READY;
            e.a = (uint32_t)wp;
            e.extra = (int32_t)lp; // 1 ok, 0 failed
            push_event(c, e);
            return 0;
        }
        default: break;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void init_gdi_plus_free_font_set(WindowCtx *c);
static void init_font_fallback(WindowCtx *c) {
    // Use system font fallback so Chinese characters fall back to Microsoft YaHei UI when Segoe UI lacks them
    IDWriteFactory2 *f2 = nullptr;
    if (c->dw_fac->QueryInterface(__uuidof(IDWriteFactory2), (void**)&f2) == S_OK) {
        f2->GetSystemFontFallback(&c->font_fallback);
        f2->Release();
    }
}

uint64_t sudu_open_window(double w, double h, double x, double y, uint64_t maximized, uint32_t dark, uint32_t client_lang) {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    if (w < 1120.0) w = 1200.0;
    if (h < 680.0) h = 800.0;
    auto *c = new WindowCtx();
    c->win_w = (int)w; c->win_h = (int)h;
    c->maximized = maximized != 0;

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = SuduWndProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = (HICON)LoadImageW(wc.hInstance, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), 0);
    wc.hIconSm = (HICON)LoadImageW(wc.hInstance, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0);
    wc.lpszClassName = L"SuduBloodWindow";
    RegisterClassExW(&wc);

    DWORD style = WS_POPUP | WS_MINIMIZEBOX | WS_SYSMENU;
    DWORD exstyle = WS_EX_APPWINDOW;
    HINSTANCE hInst = GetModuleHandleW(nullptr);

    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN);
    int ww = (int)w;
    int wh = (int)h;
    int wx = (x > -30000) ? (int)x : (sw - ww) / 2;
    int wy = (y > -30000) ? (int)y : (sh - wh) / 2;

    HWND hwnd = CreateWindowExW(exstyle, L"SuduBloodWindow", L"\u7d20\u8bfb",
                                style, wx, wy, ww, wh, nullptr, nullptr, hInst, nullptr);
    if (!hwnd) { delete c; return 0; }
    c->hwnd = hwnd;
    SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(c));
    DragAcceptFiles(hwnd, TRUE);

    // Set icon from executable resource (ID 1)
    HICON hico = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), 0);
    if (hico) SendMessageW(hwnd, WM_SETICON, ICON_BIG, (LPARAM)hico);
    HICON hico_s = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0);
    if (hico_s) SendMessageW(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)hico_s);

    int cornerPref = DWMWCP_ROUND;
    DwmSetWindowAttribute(hwnd, DWMWA_WINDOW_CORNER_PREFERENCE, &cornerPref, sizeof(cornerPref));
    MARGINS mg{0, 0, 0, 0};
    DwmExtendFrameIntoClientArea(hwnd, &mg);
    BOOL darkAttr = dark != 0;
    DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &darkAttr, sizeof(darkAttr));
    COLORREF borderCol = 0xFFFFFFFE;
    DwmSetWindowAttribute(hwnd, DWMWA_BORDER_COLOR, &borderCol, sizeof(borderCol));

    c->dpi_scale = 1.0f;

    // D3D11 device
    D3D_FEATURE_LEVEL fls[] = { D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1 };
    HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                                   fls, 3, D3D11_SDK_VERSION, &c->d3d, nullptr, &c->d3d_ctx);
    if (hr != S_OK) {
        hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                               fls, 3, D3D11_SDK_VERSION, &c->d3d, nullptr, &c->d3d_ctx);
    }
    if (hr != S_OK) { DestroyWindow(hwnd); delete c; return 0; }

    IDXGIDevice *dxgiDev = nullptr;
    c->d3d->QueryInterface(__uuidof(IDXGIDevice), (void**)&dxgiDev);
    IDXGIAdapter *adapter = nullptr;
    dxgiDev->GetAdapter(&adapter);
    IDXGIFactory2 *fac2 = nullptr;
    adapter->GetParent(__uuidof(IDXGIFactory2), (void**)&fac2);

    DXGI_SWAP_CHAIN_DESC1 scd{};
    RECT crc; GetClientRect(hwnd, &crc);
    scd.Width = (UINT)(crc.right - crc.left);
    scd.Height = (UINT)(crc.bottom - crc.top);
    scd.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    scd.BufferCount = 2;
    scd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
    scd.Scaling = DXGI_SCALING_NONE;
    scd.AlphaMode = DXGI_ALPHA_MODE_IGNORE;
    scd.SampleDesc.Count = 1;
    if (fac2->CreateSwapChainForHwnd(c->d3d, hwnd, &scd, nullptr, nullptr, &c->swapchain) != S_OK) {
        scd.Scaling = DXGI_SCALING_STRETCH;
        fac2->CreateSwapChainForHwnd(c->d3d, hwnd, &scd, nullptr, nullptr, &c->swapchain);
    }

    D2D1_FACTORY_OPTIONS fopts{};
    D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory1), &fopts, (void**)&c->d2d_fac);
    c->d2d_fac->CreateDevice(dxgiDev, &c->d2d_dev);
    c->d2d_dev->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &c->dc);
    c->dc->SetUnitMode(D2D1_UNIT_MODE_DIPS);
    update_target_bitmap(c);

    c->dc->CreateSolidColorBrush(D2D1::ColorF(0, 0, 0, 1), &c->solid);

    DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), (IUnknown**)&c->dw_fac);
    c->dw_fac->QueryInterface(__uuidof(IDWriteFactory3), (void**)&c->dw_fac3);
    init_font_fallback(c);

    CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&c->wic));

    // Preload bundled/system font families into format cache lazily.
    SetWindowPos(hwnd, nullptr, wx, wy, (int)w, (int)h, SWP_NOZORDER | SWP_NOACTIVATE);
    {
        RECT crc2; GetClientRect(hwnd, &crc2);
        c->win_w = crc2.right - crc2.left;
        c->win_h = crc2.bottom - crc2.top;
        recreate_swapchain(c);
    }
    if (maximized) ShowWindow(hwnd, SW_MAXIMIZE);
    else ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    SetFocus(hwnd);

    std::lock_guard<std::mutex> lk(g_ctx_mu);
    g_ctxs.push_back(c);
    {
        SuduEvent e{}; e.kind = SEV_OPENED; e.x = c->win_w; e.y = c->win_h;
        push_event(c, e);
    }
    return reinterpret_cast<uint64_t>(c);
}

uint32_t sudu_poll_event(uint64_t win, SuduEvent *out, uint32_t wait_ms) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c || !out) return 0;

    auto drain_messages = [&]() {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                SuduEvent e{}; e.kind = SEV_CLOSE;
                push_event(c, e);
                continue;
            }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    };

    drain_messages();
    {
        std::lock_guard<std::mutex> lk(c->mu);
        if (!c->events.empty()) {
            *out = c->events.front();
            // Compact IME/drop strings: move strings out of pending_texts referenced by event index?
            // To keep indices valid for events already queued, instead pass strings via out string buffer on read:
            c->events.erase(c->events.begin());
            return 1;
        }
    }

    if (wait_ms == 0) return 0;
    MsgWaitForMultipleObjectsEx(0, nullptr, wait_ms, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
    drain_messages();
    {
        std::lock_guard<std::mutex> lk(c->mu);
        if (!c->events.empty()) {
            *out = c->events.front();
            c->events.erase(c->events.begin());
            return 1;
        }
    }
    return 0;
}

uint32_t sudu_peek_event(uint64_t win, SuduEvent *out) { return sudu_poll_event(win, out, 0); }

// Read text payload for SEV_IME_COMMIT / SEV_IME_PREEDIT / SEV_DROP_FILE
extern "C" uint64_t sudu_event_text_copy(uint64_t win, uint32_t idx, uint8_t *out, size_t cap) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c) return 0;
    std::lock_guard<std::mutex> lk(c->mu);
    if (idx >= c->pending_texts.size()) return 0;
    const std::string &s = c->pending_texts[idx];
    if (out && cap > 0) {
        size_t n = std::min(cap - 1, s.size());
        memcpy(out, s.data(), n);
        out[n] = 0;
    }
    return s.size();
}

extern "C" void sudu_events_clear_strings(uint64_t win) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c) return;
    std::lock_guard<std::mutex> lk(c->mu);
    // Clear strings only when event queue is empty so no live event references them
    if (c->events.empty() && c->pending_texts.size() > 64) c->pending_texts.clear();
}

void sudu_wake(uint64_t win) {
    WindowCtx *c = ctx_from_u64(win);
    if (c && c->hwnd) PostMessageW(c->hwnd, WM_NULL, 0, 0);
}

void sudu_begin_frame(uint64_t win) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c || !c->dc) return;
    recreate_swapchain(c);
    if (!c->target_bmp) update_target_bitmap(c);
    c->dc->BeginDraw();
    c->in_frame = true;
}

void sudu_end_frame(uint64_t win) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c || !c->dc) return;
    if (c->in_frame) {
        HRESULT hr = c->dc->EndDraw();
        c->in_frame = false;
        if (hr == D2DERR_RECREATE_TARGET) {
            update_target_bitmap(c);
        } else if (hr == S_OK && c->swapchain) {
            if (c->capture_pending) {
                extern uint32_t sudu_capture_backbuffer_now(WindowCtx *c, const std::wstring &wp);
                c->capture_result = sudu_capture_backbuffer_now(c, c->capture_path);
                c->capture_pending = false;
            }
            c->swapchain->Present(0, 0);
        }
    }
}

void sudu_clear(uint64_t win, uint32_t rgba) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c || !c->dc) return;
    D2D1_COLOR_F col = unpack_rgba(rgba);
    c->dc->Clear(&col);
}

void sudu_close_window(uint64_t win) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c) return;
    if (c->hwnd) DestroyWindow(c->hwnd);
}

void sudu_set_title(uint64_t win, const uint8_t *s, size_t n) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c || !c->hwnd) return;
    std::wstring w = utf8_to_wide(s, n);
    SetWindowTextW(c->hwnd, w.c_str());
}

void sudu_set_dark_mode(uint64_t win, uint32_t dark) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c || !c->hwnd) return;
    BOOL d = dark != 0;
    DwmSetWindowAttribute(c->hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &d, sizeof(d));
}

uint64_t sudu_is_maximized(uint64_t win) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c || !c->hwnd) return 0;
    return IsZoomed(c->hwnd) ? 1u : 0u;
}

void sudu_minimize(uint64_t win) {
    WindowCtx *c = ctx_from_u64(win);
    if (c && c->hwnd) ShowWindow(c->hwnd, SW_MINIMIZE);
}

void sudu_toggle_maximize(uint64_t win) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c || !c->hwnd) return;
    ShowWindow(c->hwnd, IsZoomed(c->hwnd) ? SW_RESTORE : SW_MAXIMIZE);
}

void sudu_start_drag_move(uint64_t win) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c || !c->hwnd) return;
    ReleaseCapture();
    SendMessageW(c->hwnd, WM_NCLBUTTONDOWN, HTCAPTION, 0);
}

void sudu_start_drag_resize(uint64_t win, uint32_t edge_code) {
    (void)win; (void)edge_code; // Handled natively via WM_NCHITTEST borders
}

void sudu_set_cursor(uint64_t win, uint32_t cursor_kind) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c) return;
    LPCWSTR id = IDC_ARROW;
    switch (cursor_kind) {
        case 1: id = IDC_IBEAM; break;
        case 2: id = IDC_HAND; break;
        case 3: id = IDC_SIZEWE; break;
        case 4: id = IDC_SIZENS; break;
        case 5: id = IDC_SIZENWSE; break;
        case 6: id = IDC_SIZENESW; break;
        default: break;
    }
    SetCursor(LoadCursorW(nullptr, id));
}

float sudu_dpi_scale(uint64_t win) {
    WindowCtx *c = ctx_from_u64(win);
    return c ? c->dpi_scale : 1.0f;
}

uint64_t sudu_query_anim_pref() {
    BOOL enabled = TRUE;
    if (SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &enabled, 0)) {
        return enabled ? 1u : 0u;
    }
    return 1u;
}

uint64_t sudu_system_dark_mode() {
    HKEY hk;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", 0, KEY_READ, &hk) == ERROR_SUCCESS) {
        DWORD val = 1, sz = sizeof(val);
        if (RegQueryValueExW(hk, L"AppsUseLightTheme", nullptr, nullptr, (LPBYTE)&val, &sz) == ERROR_SUCCESS) {
            RegCloseKey(hk);
            return val == 0 ? 1u : 0u;
        }
        RegCloseKey(hk);
    }
    return 0;
}

// ---------------- Primitives ----------------
static void with_brush(WindowCtx *c, uint32_t rgba, auto fn) {
    D2D1_COLOR_F col = unpack_rgba(rgba);
    c->solid->SetColor(&col);
    fn();
}

void sudu_fill_rect(uint64_t win, float x, float y, float w, float h, uint32_t rgba) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c || !c->dc || w <= 0 || h <= 0) return;
    D2D1_COLOR_F col = unpack_rgba(rgba);
    c->solid->SetColor(&col);
    D2D1_RECT_F r = D2D1::RectF(x, y, x + w, y + h);
    c->dc->FillRectangle(&r, c->solid);
}

void sudu_stroke_rect(uint64_t win, float x, float y, float w, float h, uint32_t rgba, float thickness) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c || !c->dc || w <= 0 || h <= 0) return;
    D2D1_COLOR_F col = unpack_rgba(rgba);
    c->solid->SetColor(&col);
    D2D1_RECT_F r = D2D1::RectF(x, y, x + w, y + h);
    c->dc->DrawRectangle(&r, c->solid, thickness, nullptr);
}

void sudu_fill_round_rect(uint64_t win, float x, float y, float w, float h, float r, uint32_t rgba) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c || !c->dc || w <= 0 || h <= 0) return;
    if (r > w / 2) r = w / 2;
    if (r > h / 2) r = h / 2;
    D2D1_COLOR_F col = unpack_rgba(rgba);
    c->solid->SetColor(&col);
    D2D1_ROUNDED_RECT rr = D2D1::RoundedRect(D2D1::RectF(x, y, x + w, y + h), r, r);
    c->dc->FillRoundedRectangle(&rr, c->solid);
}

void sudu_stroke_round_rect(uint64_t win, float x, float y, float w, float h, float r, uint32_t rgba, float thickness) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c || !c->dc || w <= 0 || h <= 0) return;
    if (r > w / 2) r = w / 2;
    if (r > h / 2) r = h / 2;
    D2D1_COLOR_F col = unpack_rgba(rgba);
    c->solid->SetColor(&col);
    D2D1_ROUNDED_RECT rr = D2D1::RoundedRect(D2D1::RectF(x, y, x + w, y + h), r, r);
    c->dc->DrawRoundedRectangle(&rr, c->solid, thickness, nullptr);
}

void sudu_draw_line(uint64_t win, float x1, float y1, float x2, float y2, uint32_t rgba, float thickness) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c || !c->dc) return;
    D2D1_COLOR_F col = unpack_rgba(rgba);
    c->solid->SetColor(&col);
    c->dc->DrawLine(D2D1::Point2F(x1, y1), D2D1::Point2F(x2, y2), c->solid, thickness, nullptr);
}

void sudu_draw_circle(uint64_t win, float cx, float cy, float r, uint32_t rgba) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c || !c->dc || r <= 0) return;
    D2D1_COLOR_F col = unpack_rgba(rgba);
    c->solid->SetColor(&col);
    D2D1_ELLIPSE el = D2D1::Ellipse(D2D1::Point2F(cx, cy), r, r);
    c->dc->FillEllipse(&el, c->solid);
}

void sudu_push_clip(uint64_t win, float x, float y, float w, float h) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c || !c->dc) return;
    D2D1_RECT_F r = D2D1::RectF(x, y, x + w, y + h);
    c->dc->PushAxisAlignedClip(&r, D2D1_ANTIALIAS_MODE_ALIASED);
}

void sudu_pop_clip(uint64_t win) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c || !c->dc) return;
    c->dc->PopAxisAlignedClip();
}

// ---------------- Fonts & Text ----------------
void ensure_format(WindowCtx *c, float size_pt, uint32_t font_kind, uint32_t weight) {
    uint64_t key = (uint64_t)std::lround(size_pt * 10.0f) + (uint64_t)font_kind * 10000000ull + (uint64_t)weight * 100000000000ull;
    if (c->format_cache.count(key)) return;
    const wchar_t *family = get_preferred_family_for_kind(font_kind); if (!family) family = L"Segoe UI";
    IDWriteTextFormat *tf = nullptr;
    HRESULT hr = c->dw_fac->CreateTextFormat(family, nullptr, (DWRITE_FONT_WEIGHT)weight, DWRITE_FONT_STYLE_NORMAL,
                                             DWRITE_FONT_STRETCH_NORMAL, size_pt, L"en-us", &tf);
    if (hr != S_OK || !tf) {
        c->dw_fac->CreateTextFormat(L"Arial", nullptr, (DWRITE_FONT_WEIGHT)weight, DWRITE_FONT_STYLE_NORMAL,
                                    DWRITE_FONT_STRETCH_NORMAL, size_pt, L"en-us", &tf);
    }
    if (tf) {
        tf->SetWordWrapping(DWRITE_WORD_WRAPPING_CHARACTER); // WordWrapping Word causes CJK break issues? DWRITE_WORD_WRAPPING_WHOLE_WORD handles CJK per-script too; CHARACTER breaks English words. Use WHOLE_WORD.
        tf->SetWordWrapping(DWRITE_WORD_WRAPPING_WHOLE_WORD);
        tf->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
        tf->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
        // Enable font fallback for CJK/emoji
        if (c->font_fallback) {
            IDWriteTextFormat1 *tf1 = nullptr;
            if (tf->QueryInterface(__uuidof(IDWriteTextFormat1), (void**)&tf1) == S_OK) {
                tf1->SetFontFallback(c->font_fallback);
                tf1->Release();
            }
        }
        c->format_cache[key] = tf;
    }
}

uint32_t sudu_draw_text(uint64_t win, const uint8_t *s, size_t n, float x, float y, float max_w, float size_pt, uint32_t rgba, uint32_t font_kind, uint32_t weight, uint32_t align, uint32_t vertical_center) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c || !c->dc || n == 0) return 0;
    ensure_format(c, size_pt, font_kind, weight);
    uint64_t key = (uint64_t)std::lround(size_pt * 10.0f) + (uint64_t)font_kind * 10000000ull + (uint64_t)weight * 100000000000ull;
    auto it = c->format_cache.find(key);
    if (it == c->format_cache.end()) return 0;
    IDWriteTextFormat *fmt = it->second;

    std::wstring w = utf8_to_wide(s, n);
    float box_h = vertical_center ? ((size_pt * 1.45f > 28.0f) ? size_pt * 1.45f : 28.0f) : 10000.0f;
    IDWriteTextLayout *lay = nullptr;
    if (c->dw_fac->CreateTextLayout(w.c_str(), (UINT32)w.size(), fmt, max_w > 0 ? max_w : 100000.0f, box_h, &lay) != S_OK) return 0;
    if (align == 1) lay->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    else if (align == 2) lay->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);

    DWRITE_TEXT_METRICS m{};
    lay->GetMetrics(&m);
    float ty = y;
    if (vertical_center) {
        // Center the single line box inside the target height (caller passes y for a 28px header slot or given row)
        DWRITE_LINE_METRICS lm{};
        UINT32 got = 0;
        float lh_actual = m.height > 1.0f ? m.height : size_pt * 1.3f;
        if (lay->GetLineMetrics(&lm, 1, &got) == S_OK && got > 0 && lm.height > 1.0f) lh_actual = lm.height;
        float target_box = std::max(size_pt * 1.85f, 26.0f);
        ty = y + (target_box - lh_actual) * 0.5f;
    }
    D2D1_COLOR_F col = unpack_rgba(rgba);
    c->solid->SetColor(&col);
    D2D1_POINT_2F pt = D2D1::Point2F(x, ty);
    c->dc->DrawTextLayout(pt, lay, c->solid, D2D1_DRAW_TEXT_OPTIONS_CLIP);
    lay->Release();
    return (uint32_t)std::lround(m.height);
}

uint32_t sudu_draw_text_baseline(uint64_t win, const uint8_t *s, size_t n, float x, float baseline_y, float max_w, float size_pt, uint32_t rgba, uint32_t font_kind, uint32_t weight, uint32_t align) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c || !c->dc || n == 0) return 0;
    ensure_format(c, size_pt, font_kind, weight);
    uint64_t key = (uint64_t)std::lround(size_pt * 10.0f) + (uint64_t)font_kind * 10000000ull + (uint64_t)weight * 100000000000ull;
    auto it = c->format_cache.find(key);
    if (it == c->format_cache.end()) return 0;
    std::wstring w = utf8_to_wide(s, n);
    IDWriteTextLayout *lay = nullptr;
    if (c->dw_fac->CreateTextLayout(w.c_str(), (UINT32)w.size(), it->second, max_w > 0 ? max_w : 100000.0f, 10000.0f, &lay) != S_OK) return 0;
    if (align == 1) lay->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    else if (align == 2) lay->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
    DWRITE_LINE_METRICS lm{};
    UINT32 got = 0;
    float bl_off = size_pt * 0.8f;
    if (lay->GetLineMetrics(&lm, 1, &got) == S_OK && got > 0 && lm.baseline > 0.0f) bl_off = lm.baseline;
    DWRITE_TEXT_METRICS m{};
    lay->GetMetrics(&m);
    D2D1_COLOR_F col = unpack_rgba(rgba);
    c->solid->SetColor(&col);
    c->dc->DrawTextLayout(D2D1::Point2F(x, baseline_y - bl_off), lay, c->solid, D2D1_DRAW_TEXT_OPTIONS_CLIP);
    lay->Release();
    return (uint32_t)std::lround(m.height);
}

uint32_t sudu_measure_text(uint64_t win, const uint8_t *s, size_t n, float max_w, float size_pt, uint32_t font_kind, uint32_t weight, float *out_h) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c || n == 0) return 0;
    ensure_format(c, size_pt, font_kind, weight);
    uint64_t key = (uint64_t)std::lround(size_pt * 10.0f) + (uint64_t)font_kind * 10000000ull + (uint64_t)weight * 100000000000ull;
    auto it = c->format_cache.find(key);
    if (it == c->format_cache.end()) return 0;
    std::wstring w = utf8_to_wide(s, n);
    IDWriteTextLayout *lay = nullptr;
    c->dw_fac->CreateTextLayout(w.c_str(), (UINT32)w.size(), it->second, max_w > 0 ? max_w : 100000.0f, 10000.0f, &lay);
    DWRITE_TEXT_METRICS m{};
    if (lay) { lay->GetMetrics(&m); lay->Release(); }
    if (out_h) *out_h = m.height;
    return (uint32_t)std::lround(m.widthIncludingTrailingWhitespace > 0 ? m.widthIncludingTrailingWhitespace : m.width);
}

void sudu_draw_icon(uint64_t win, uint32_t icon_id, float x, float y, float size, uint32_t rgba, float alpha) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c || !c->dc) return;
    ID2D1PathGeometry *geo = get_icon_geometry(c, icon_id);
    if (!geo) return;
    if (!g_icon_stroke_style) {
        D2D1_STROKE_STYLE_PROPERTIES ssp = D2D1::StrokeStyleProperties(
            D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND,
            D2D1_LINE_JOIN_ROUND, 10.0f, D2D1_DASH_STYLE_SOLID, 0.0f);
        c->d2d_fac->CreateStrokeStyle(ssp, nullptr, 0, &g_icon_stroke_style);
    }
    float sc = size / 24.0f;
    D2D1_MATRIX_3X2_F m = D2D1::Matrix3x2F(sc, 0, 0, sc, x, y);
    c->dc->SetTransform(&m);
    uint32_t r = rgba & 0xFF, g = (rgba >> 8) & 0xFF, b = (rgba >> 16) & 0xFF;
    uint32_t a = (uint8_t)std::lround(std::max(0.0f, std::min(255.0f, ((rgba >> 24) & 0xFF) * alpha)));
    c->solid->SetColor(D2D1::ColorF(r / 255.0f, g / 255.0f, b / 255.0f, a / 255.0f));
    float thickness_px = (size >= 20.0f) ? 1.65f : 1.45f;
    c->dc->DrawGeometry(geo, c->solid, thickness_px / std::max(sc, 0.1f), g_icon_stroke_style);
    c->dc->SetTransform(D2D1::IdentityMatrix());
}

// ---------------- Rich Text Layout ----------------
struct RichStyleSpan { uint32_t start, end, flags, color; };

static void setup_text_format(WindowCtx *c, float size_pt, uint32_t font_kind, float line_spacing_px) {
    // handled via layout->SetLineSpacing
    (void)c; (void)size_pt; (void)font_kind; (void)line_spacing_px;
}

uint64_t sudu_rich_create(
    const uint8_t *text, size_t text_len,
    const SuduTextSpan *spans, size_t span_count,
    float max_w, float size_pt, float line_height,
    uint32_t default_color, uint32_t font_kind, uint64_t mono_font_id,
    uint32_t lang_id
) {
    ensure_init_static_resources();
    IDWriteFactory *dwf = g_shared_dw;
    IDWriteFontFallback *ff = g_shared_ff;

    // Convert UTF-8 -> UTF-16 with mapping tables
    std::vector<uint16_t> u16;
    u16.reserve(text_len + 1);
    std::vector<uint32_t> u8_to_u16(text_len + 1, 0);
    std::vector<uint32_t> u16_to_u8;

    size_t i = 0;
    while (i < text_len) {
        uint8_t b0 = text[i];
        size_t step = 1;
        uint32_t cp = b0;
        if ((b0 & 0xE0) == 0xC0 && i + 1 < text_len) { cp = ((b0 & 0x1F) << 6) | (text[i+1] & 0x3F); step = 2; }
        else if ((b0 & 0xF0) == 0xE0 && i + 2 < text_len) { cp = ((b0 & 0x0F) << 12) | ((text[i+1] & 0x3F) << 6) | (text[i+2] & 0x3F); step = 3; }
        else if ((b0 & 0xF8) == 0xF0 && i + 3 < text_len) { cp = ((b0 & 0x07) << 18) | ((text[i+1] & 0x3F) << 12) | ((text[i+2] & 0x3F) << 6) | (text[i+3] & 0x3F); step = 4; }
        if (i > 0 && (b0 & 0xC0) == 0x80) { i++; continue; } // defensive skip stray continuation bytes
        for (size_t k = 0; k < step && i + k <= text_len; k++) u8_to_u16[i + k] = (uint32_t)u16.size();
        u16_to_u8.push_back((uint32_t)i);
        if (cp < 0x10000) {
            u16.push_back((uint16_t)cp);
        } else {
            cp -= 0x10000;
            uint16_t hi = (uint16_t)(0xD800 + (cp >> 10));
            uint16_t lo = (uint16_t)(0xDC00 + (cp & 0x3FF));
            u16.push_back(hi);
            u16_to_u8.push_back((uint32_t)i);
            u16.push_back(lo);
        }
        i += step;
    }
    u8_to_u16[text_len] = (uint32_t)u16.size();
    u16_to_u8.push_back((uint32_t)text_len);

    const wchar_t *pref = get_preferred_family_for_kind(font_kind); const wchar_t *fam = pref ? pref : ((font_kind == 1 || font_kind == 4) ? L"Consolas" : L"Segoe UI");
    IDWriteTextFormat *fmt = nullptr;
    dwf->CreateTextFormat(fam, nullptr, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, size_pt, lang_id == 0 ? L"zh-cn" : L"en-us", &fmt);
    if (!fmt) dwf->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, size_pt, L"en-us", &fmt);
    if (!fmt) return 0;
    fmt->SetWordWrapping(DWRITE_WORD_WRAPPING_EMERGENCY_BREAK);
    if (ff) {
        IDWriteTextFormat1 *tf1 = nullptr;
        if (fmt->QueryInterface(__uuidof(IDWriteTextFormat1), (void**)&tf1) == S_OK) {
            tf1->SetFontFallback(ff);
            tf1->Release();
        }
    }

    IDWriteTextLayout *lay = nullptr;
    dwf->CreateTextLayout(reinterpret_cast<const wchar_t*>(u16.data()), (UINT32)u16.size(), fmt, max_w > 0 ? max_w : 100000.0f, 1000000.0f, &lay);
    fmt->Release();
    if (!lay) return 0;

    lay->SetLineSpacing(DWRITE_LINE_SPACING_METHOD_UNIFORM, line_height > 1.0f ? line_height : size_pt * 1.8f, (line_height > 1.0f ? line_height : size_pt * 1.8f) * 0.78f);

    auto *rl = new RichLayout();
    rl->layout = lay;
    rl->u8_to_u16 = std::move(u8_to_u16);
    rl->u16_to_u8 = std::move(u16_to_u8);
    rl->default_color = default_color;
    rl->size_pt = size_pt;
    rl->line_h = line_height;
    rl->max_w = max_w;

    // Drawing effects brush map stored in RichLayout via a side vector? Add to RichLayout struct in internal.h!
    for (size_t si = 0; si < span_count; si++) {
        uint32_t s = spans[si].start, e = spans[si].end;
        if (s >= text_len || e > text_len || e <= s) continue;
        uint32_t ws = rl->u8_to_u16[s];
        uint32_t we = (e <= text_len) ? rl->u8_to_u16[e] : (uint32_t)u16.size();
        if (we <= ws) continue;
        DWRITE_TEXT_RANGE tr{ws, we - ws};
        uint32_t f = spans[si].flags;
        if (f & 1) lay->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD, tr);
        if (f & 2) lay->SetFontStyle(DWRITE_FONT_STYLE_ITALIC, tr);
        if (f & 4) {
            lay->SetFontFamilyName(L"Consolas", tr);
            lay->SetFontSize(size_pt * 0.9f, tr);
        }
        if (f & 8) lay->SetStrikethrough(TRUE, tr);
        if ((f & 16) || (f & 32)) lay->SetUnderline(TRUE, tr);
        // Role codes in `color` parameter:
        // 0=default, 1=accent/link, 2=code fg, 3=muted/secondary, 4=string green, 5=number/keyword
        rl->role_spans.push_back({ws, we, spans[si].color});
    }

    // Pass: force emoji-capable font + normal weight for emoji codepoints so CJK/Consolas fonts never turn them into tofu
    for (size_t p = 0; p < u16.size(); p++) {
        uint32_t cp = u16[p];
        if (cp >= 0xD800 && cp <= 0xDBFF && p + 1 < u16.size() && (u16[p+1] & 0xFC00) == 0xDC00) {
            cp = 0x10000 + ((cp - 0xD800) << 10) + (u16[p+1] - 0xDC00);
        }
        bool is_emoji = (cp >= 0x1F000 && cp <= 0x1FAFF) || (cp >= 0x2600 && cp <= 0x27BF) || cp == 0x2705 || cp == 0x2714 || cp == 0x2728 || cp == 0x2B50 || cp == 0x2B55;
        if (is_emoji) {
            uint32_t end_p = (u16[p] >= 0xD800 && u16[p] <= 0xDBFF && p + 1 < u16.size()) ? p + 2 : p + 1;
            DWRITE_TEXT_RANGE er{(UINT32)p, (UINT32)(end_p - p)};
            lay->SetFontFamilyName(L"Segoe UI Emoji", er);
            lay->SetFontWeight(DWRITE_FONT_WEIGHT_NORMAL, er);
            lay->SetFontStyle(DWRITE_FONT_STYLE_NORMAL, er);
            p = end_p - 1;
        }
    }

    return reinterpret_cast<uint64_t>(rl);
}

void sudu_rich_release(uint64_t h) {
    if (!h) return;
    auto *rl = reinterpret_cast<RichLayout*>(h);
    if (rl->layout) rl->layout->Release();
    for (auto *b : rl->extra_brushes) if (b) b->Release();
    delete rl;
}

float sudu_rich_height(uint64_t h) {
    if (!h) return 0;
    auto *rl = reinterpret_cast<RichLayout*>(h);
    DWRITE_TEXT_METRICS m{};
    rl->layout->GetMetrics(&m);
    return m.height > 0 ? m.height : rl->line_h;
}

float sudu_rich_width(uint64_t h) {
    if (!h) return 0;
    auto *rl = reinterpret_cast<RichLayout*>(h);
    DWRITE_TEXT_METRICS m{};
    rl->layout->GetMetrics(&m);
    return m.width;
}

float sudu_rich_first_baseline(uint64_t h) {
    if (!h) return 0;
    auto *rl = reinterpret_cast<RichLayout*>(h);
    DWRITE_LINE_METRICS lm{};
    UINT32 got = 0;
    if (rl->layout->GetLineMetrics(&lm, 1, &got) == S_OK && got > 0 && lm.baseline > 0.0f) return lm.baseline;
    return rl->line_h * 0.78f;
}

uint64_t sudu_rich_u16_to_u8(uint64_t h, uint32_t u16pos) {
    if (!h) return 0;
    auto *rl = reinterpret_cast<RichLayout*>(h);
    if (u16pos >= rl->u16_to_u8.size()) return rl->u16_to_u8.back();
    return rl->u16_to_u8[u16pos];
}

uint32_t sudu_rich_u8_to_u16(uint64_t h, uint64_t u8pos) {
    if (!h) return 0;
    auto *rl = reinterpret_cast<RichLayout*>(h);
    if (u8pos >= rl->u8_to_u16.size()) return (uint32_t)rl->u16_to_u8.size() - 1;
    return rl->u8_to_u16[(size_t)u8pos];
}

// Note: returns u8 byte offset in UTF-32 string index (for Wine/dev string offset map; most callers use u16 direct).
uint64_t sudu_rich_hit_test(uint64_t h, float x, float y, float *out_rect4, uint64_t *out_trailing) {
    if (!h || !out_rect4 || !out_trailing) return 0;
    auto *rl = reinterpret_cast<RichLayout*>(h);
    BOOL trailing = FALSE, inside = FALSE;
    DWRITE_HIT_TEST_METRICS hm{};
    rl->layout->HitTestPoint(x, y, &trailing, &inside, &hm);
    *out_trailing = trailing ? 1u : 0u;
    out_rect4[0] = hm.left; out_rect4[1] = hm.top;
    out_rect4[2] = hm.width; out_rect4[3] = hm.height;
    // hm.textPosition is UTF-16 index
    return sudu_rich_u16_to_u8(h, hm.textPosition);
}

uint64_t sudu_rich_caret_rect(uint64_t h, uint64_t u8pos, uint32_t trailing, float *out_rect4) {
    if (!h || !out_rect4) return 0;
    auto *rl = reinterpret_cast<RichLayout*>(h);
    uint32_t u16pos = (u8pos < rl->u8_to_u16.size()) ? rl->u8_to_u16[(size_t)u8pos] : (uint32_t)rl->u8_to_u16.size() - 1;
    if (trailing && u16pos > 0) u16pos = u16pos - 1; // DWrite uses isTrailingHit for position; for trailing after char pass next u16 pos
    FLOAT x = 0, y = 0;
    DWRITE_HIT_TEST_METRICS hm{};
    rl->layout->HitTestTextPosition(u16pos, FALSE, &x, &y, &hm);
    out_rect4[0] = x; out_rect4[1] = y; out_rect4[2] = hm.width > 0 ? 1.5f : 1.5f; out_rect4[3] = hm.height > 0 ? hm.height : rl->line_h;
    return u16pos;
}

uint32_t sudu_rich_range_rects(uint64_t h, uint64_t start_u8, uint64_t end_u8, SuduRectF *out_rects, uint32_t max_rects) {
    if (!h || !out_rects || max_rects == 0) return 0;
    auto *rl = reinterpret_cast<RichLayout*>(h);
    uint32_t s16 = (start_u8 < rl->u8_to_u16.size()) ? rl->u8_to_u16[(size_t)start_u8] : 0;
    uint32_t e16 = (end_u8 < rl->u8_to_u16.size()) ? rl->u8_to_u16[(size_t)end_u8] : (uint32_t)rl->u16_to_u8.size() - 1;
    if (e16 <= s16) return 0;
    UINT32 count = 0;
    rl->layout->HitTestTextRange(s16, e16 - s16, 0.0f, 0.0f, nullptr, 0, &count);
    if (count == 0) return 0;
    uint32_t n = count > max_rects ? max_rects : count;
    std::vector<DWRITE_HIT_TEST_METRICS> hms(n);
    rl->layout->HitTestTextRange(s16, e16 - s16, 0.0f, 0.0f, hms.data(), n, &count);
    for (uint32_t i = 0; i < n; i++) {
        out_rects[i].x = hms[i].left;
        out_rects[i].y = hms[i].top;
        out_rects[i].w = hms[i].width;
        out_rects[i].h = hms[i].height;
    }
    return n;
}

uint32_t sudu_rich_line_count(uint64_t h) {
    if (!h) return 0;
    auto *rl = reinterpret_cast<RichLayout*>(h);
    UINT32 max_lines = 0;
    DWRITE_TEXT_METRICS m{};
    rl->layout->GetMetrics(&m);
    max_lines = std::max(1u, (UINT32)std::ceil(m.height / (rl->line_h > 1 ? rl->line_h : 1)) + 8u);
    std::vector<DWRITE_LINE_METRICS> lm(max_lines + 8);
    UINT32 count = 0;
    if (rl->layout->GetLineMetrics(lm.data(), (UINT32)lm.size(), &count) != S_OK) return 0;
    return count;
}

uint64_t sudu_rich_line_info(uint64_t h, uint32_t line_idx, float *out_rect4, uint64_t *out_start_end_u8) {
    if (!h || !out_rect4 || !out_start_end_u8) return 0;
    auto *rl = reinterpret_cast<RichLayout*>(h);
    UINT32 total_u16 = (UINT32)rl->u16_to_u8.size() - 1;
    float cur_y = -1e9f;
    uint32_t cur_line = 0, line_begin_u16 = 0, line_end_u16 = 0;
    float min_x = 1e9f, max_x = 0;
    for (uint32_t p = 0; p <= total_u16; p++) {
        FLOAT x = 0, y = 0;
        DWRITE_HIT_TEST_METRICS hm{};
        rl->layout->HitTestTextPosition(p, FALSE, &x, &y, &hm);
        if (p == 0) { cur_y = y; line_begin_u16 = 0; }
        if (std::fabs(y - cur_y) > 2.0f) {
            if (cur_line == line_idx) {
                out_rect4[0] = min_x; out_rect4[1] = cur_y;
                out_rect4[2] = max_x - min_x; out_rect4[3] = rl->line_h;
                out_start_end_u8[0] = sudu_rich_u16_to_u8(h, line_begin_u16);
                out_start_end_u8[1] = sudu_rich_u16_to_u8(h, line_end_u16);
                return 1;
            }
            cur_line++; cur_y = y; line_begin_u16 = p; min_x = x;
        }
        if (x > max_x || x < min_x) max_x = std::max(max_x, x + 4.0f);
        line_end_u16 = p;
    }
    if (cur_line == line_idx) {
        out_rect4[0] = min_x < 1e8f ? min_x : 0; out_rect4[1] = cur_y;
        out_rect4[2] = max_x - out_rect4[0]; out_rect4[3] = rl->line_h;
        out_start_end_u8[0] = sudu_rich_u16_to_u8(h, line_begin_u16);
        out_start_end_u8[1] = sudu_rich_u16_to_u8(h, line_end_u16);
        return 1;
    }
    return 0;
}

// Custom DirectWrite text renderer that colors spans and paints inline-code backgrounds
struct SpanPaintInfo { uint32_t flags; uint32_t color; };

class SuduRenderer : public IDWriteTextRenderer {
public:
    ULONG ref = 1;
    WindowCtx *c;
    RichLayout *rl;
    float ox, oy, alpha;
    std::vector<SuduTextSpan> spans;
    std::vector<uint32_t> brush_cache; // packed rgba -> index in brushes
    std::vector<ID2D1SolidColorBrush*> brushes;
    int glyph_calls = 0;
    int total_glyphs = 0;

    SuduRenderer(WindowCtx *cw, RichLayout *l, float x, float y, float a) : c(cw), rl(l), ox(x), oy(y), alpha(a) {}
    virtual ~SuduRenderer() { for (auto *b : brushes) if (b) b->Release(); }

    ID2D1SolidColorBrush* get_brush(uint32_t rgba) {
        for (size_t i = 0; i < brush_cache.size(); i++) if (brush_cache[i] == rgba) return brushes[i];
        D2D1_COLOR_F col = unpack_rgba(rgba);
        col.a *= alpha;
        ID2D1SolidColorBrush *b = nullptr;
        c->dc->CreateSolidColorBrush(col, &b);
        brush_cache.push_back(rgba);
        brushes.push_back(b);
        return b;
    }

    const SuduTextSpan* span_at(uint32_t utf16_idx) const {
        // spans are pre-sorted by UTF-8 start; binary search approximate via linear scan (few spans per line)
        uint32_t u8 = (utf16_idx < rl->u16_to_u8.size()) ? rl->u16_to_u8[utf16_idx] : 0xFFFFFFFFu;
        for (size_t i = 0; i < spans.size(); i++) {
            if (u8 >= spans[i].start && u8 < spans[i].end) return &spans[i];
        }
        return nullptr;
    }

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppv) override {
        if (riid == IID_IUnknown || riid == __uuidof(IDWriteTextRenderer) || riid == __uuidof(IDWritePixelSnapping)) {
            *ppv = this; AddRef(); return S_OK;
        }
        *ppv = nullptr; return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++ref; }
    ULONG STDMETHODCALLTYPE Release() override { ULONG r = --ref; if (!r) delete this; return r; }

    HRESULT STDMETHODCALLTYPE GetCurrentTransform(void *clientDrawingContext, DWRITE_MATRIX *transform) override {
        *transform = DWRITE_MATRIX{1, 0, 0, 1, 0, 0};
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetPixelsPerDip(void *clientDrawingContext, float *pixelsPerDip) override {
        *pixelsPerDip = 1.0f;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE IsPixelSnappingDisabled(void *clientDrawingContext, BOOL *isPixelSnappingDisabled) override {
        *isPixelSnappingDisabled = TRUE;
        return S_OK;
    }
    uint32_t role_color(uint32_t text_pos_u16, IUnknown *eff) const {
        if (eff) {
            struct EffBase { ULONG ref; uint32_t rgba; };
            return ((EffBase*)eff)->rgba;
        }
        uint32_t role = 0;
        for (size_t i = 0; i < rl->role_spans.size(); i++) {
            if (text_pos_u16 >= rl->role_spans[i].ws && text_pos_u16 < rl->role_spans[i].we) { role = rl->role_spans[i].role; break; }
        }
        switch (role) {
            case 1: return rl->link_color;
            case 2: return rl->code_fg;
            case 3: return rl->muted_color;
            case 4: return rl->str_color;
            case 5: return rl->num_color;
            default: return rl->default_color;
        }
    }

    HRESULT STDMETHODCALLTYPE DrawGlyphRun(void *clientDrawingContext, FLOAT baselineX, FLOAT baselineY, DWRITE_MEASURING_MODE measuringMode, const DWRITE_GLYPH_RUN *glyphRun,
                                           const DWRITE_GLYPH_RUN_DESCRIPTION *glyphRunDescription, IUnknown *clientDrawingEffect) override {
        glyph_calls++;
        if (glyphRun) total_glyphs += (int)glyphRun->glyphCount;
        uint32_t tp = glyphRunDescription ? glyphRunDescription->textPosition : 0u;
        uint32_t color = role_color(tp, clientDrawingEffect);
        ID2D1SolidColorBrush *b = get_brush(color);
        if (glyphRun && glyphRun->glyphCount > 0) {
            c->dc->DrawGlyphRun(D2D1::Point2F(baselineX, baselineY), glyphRun, b, DWRITE_MEASURING_MODE_NATURAL);
        }
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE DrawUnderline(void *clientDrawingContext, FLOAT baselineX, FLOAT baselineY, const DWRITE_UNDERLINE *underline, IUnknown *clientDrawingEffect) override {
        uint32_t color = role_color(0u, clientDrawingEffect);
        ID2D1SolidColorBrush *b = get_brush(color);
        D2D1_POINT_2F p0 = D2D1::Point2F(baselineX, baselineY + underline->offset);
        D2D1_POINT_2F p1 = D2D1::Point2F(baselineX + underline->width, p0.y);
        c->dc->DrawLine(p0, p1, b, underline->thickness, nullptr);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE DrawStrikethrough(void *clientDrawingContext, FLOAT baselineX, FLOAT baselineY, const DWRITE_STRIKETHROUGH *strikethrough, IUnknown *clientDrawingEffect) override {
        uint32_t color = role_color(0u, clientDrawingEffect);
        ID2D1SolidColorBrush *b = get_brush(color);
        D2D1_POINT_2F p0 = D2D1::Point2F(baselineX, baselineY + strikethrough->offset);
        D2D1_POINT_2F p1 = D2D1::Point2F(baselineX + strikethrough->width, p0.y);
        c->dc->DrawLine(p0, p1, b, strikethrough->thickness, nullptr);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE DrawInlineObject(void *clientDrawingContext, FLOAT originX, FLOAT originY, IDWriteInlineObject *inlineObject, BOOL isSideways, BOOL isRightToLeft, IUnknown *clientDrawingEffect) override {
        return S_OK;
    }
};

extern "C" void sudu_rich_set_link_color(uint64_t h, uint32_t rgba) {
    if (!h) return;
    reinterpret_cast<RichLayout*>(h)->link_color = rgba;
}

void sudu_draw_rich(uint64_t win, uint64_t layout, float x, float y, float alpha) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c || !c->dc || !layout) return;
    auto *rl = reinterpret_cast<RichLayout*>(layout);
    SuduRenderer *ren = new SuduRenderer(c, rl, x, y, alpha);
    rl->layout->Draw(nullptr, ren, x, y);
    ren->Release();
}

extern "C" void sudu_rich_set_palette(uint64_t h, uint32_t def_c, uint32_t link_c, uint32_t code_fg, uint32_t muted_c, uint32_t str_c, uint32_t num_c) {
    if (!h) return;
    auto *rl = reinterpret_cast<RichLayout*>(h);
    rl->default_color = def_c;
    rl->link_color = link_c;
    rl->code_fg = code_fg;
    rl->muted_color = muted_c;
    rl->str_color = str_c;
    rl->num_color = num_c;
}

void sudu_draw_rich_bg_range(uint64_t win, uint64_t layout, float x, float y, uint64_t s0, uint64_t s1, uint32_t rgba, float radius) {
    if (!win || !layout) return;
    auto *rl = reinterpret_cast<RichLayout*>(layout);
    uint32_t s16 = (s0 < rl->u8_to_u16.size()) ? rl->u8_to_u16[(size_t)s0] : (uint32_t)rl->u8_to_u16.size() - 1u;
    uint32_t e16 = (s1 < rl->u8_to_u16.size()) ? rl->u8_to_u16[(size_t)s1] : (uint32_t)rl->u16_to_u8.size() - 1u;
    if (s16 >= e16) return;
    // HitTestTextRange returns rectangles relative to the layout origin (0,0): `left` is the
    // in-line start of the range and `top`/`height` is the full line box (top = line top, i.e.
    // baseline - ascent under the uniform line spacing set in sudu_rich_create). sudu_draw_rich
    // draws the glyphs at the same (x, y) origin, so adding the origin here keeps the highlight
    // exactly behind the glyphs. Query first, then allocate for the real line count (no 64 cap).
    UINT32 count = 0;
    rl->layout->HitTestTextRange(s16, e16 - s16, 0.0f, 0.0f, nullptr, 0, &count);
    if (count == 0) return;
    std::vector<DWRITE_HIT_TEST_METRICS> hms(count);
    UINT32 got = 0;
    if (FAILED(rl->layout->HitTestTextRange(s16, e16 - s16, 0.0f, 0.0f, hms.data(), count, &got))) return;
    uint32_t n = got < count ? got : count;
    for (uint32_t i = 0; i < n; i++) {
        const DWRITE_HIT_TEST_METRICS &m = hms[i];
        if (m.width > 0.0f && m.height > 0.0f) {
            sudu_fill_round_rect(win, x + m.left, y + m.top, m.width, m.height, radius, rgba);
        }
    }
}

void sudu_draw_rich_code_pills(uint64_t win, uint64_t layout, float x, float y, uint32_t rgba, float radius) {
    if (!win || !layout) return;
    auto *rl = reinterpret_cast<RichLayout*>(layout);
    float target_h = std::max(rl->size_pt * 1.24f, 16.0f);
    float bl_off = rl->line_h * 0.78f;
    for (size_t si = 0; si < rl->role_spans.size(); si++) {
        const auto &sp = rl->role_spans[si];
        if (sp.role != 2u || sp.we <= sp.ws) continue;
        UINT32 count = 0;
        rl->layout->HitTestTextRange(sp.ws, sp.we - sp.ws, 0.0f, 0.0f, nullptr, 0, &count);
        if (count == 0) continue;
        std::vector<DWRITE_HIT_TEST_METRICS> hms(count);
        UINT32 got = 0;
        if (FAILED(rl->layout->HitTestTextRange(sp.ws, sp.we - sp.ws, 0.0f, 0.0f, hms.data(), count, &got))) continue;
        uint32_t n = got < count ? got : count;
        for (uint32_t i = 0; i < n; i++) {
            const DWRITE_HIT_TEST_METRICS &m = hms[i];
            if (m.width <= 0.0f || m.height <= 0.0f) continue;
            float ph = std::min(target_h, std::max(m.height - 2.0f, 14.0f));
            float py = m.top + bl_off - rl->size_pt * 0.28f - ph * 0.5f;
            if (m.height >= ph + 2.0f) {
                py = std::max(m.top + 1.0f, std::min(py, m.top + m.height - ph - 1.0f));
            }
            sudu_fill_round_rect(win, x + m.left - 2.0f, y + py, m.width + 4.0f, ph, radius, rgba);
        }
    }
}

uint32_t sudu_rich_underline_color_range(uint64_t h, uint64_t s0, uint64_t s1, uint32_t rgba) {
    // Draw links/inline code background colors using per-color range drawing called from Blood; this helper not needed for layout colors
    (void)h; (void)s0; (void)s1; (void)rgba;
    return 1;
}

extern "C" uint64_t sudu_rich_hit_test_blood(uint64_t h, float x, float y, float *out4) {
    uint64_t trailing = 0;
    uint64_t off = sudu_rich_hit_test(h, x, y, out4, &trailing);
    // Pack trailing into extra field by writing to out4? Return offset and let Blood check trailing via separate call:
    // Instead, return offset and store trailing in out4? out4 is [x,y,w,h] of line. Caller needs trailing flag; add field to out via extra array of 5 floats.
    return off;
}

extern "C" uint64_t sudu_rich_hit_test5(uint64_t h, float x, float y, float *out5) {
    uint64_t trailing = 0;
    uint64_t off = sudu_rich_hit_test(h, x, y, out5, &trailing);
    out5[4] = (float)trailing;
    return off;
}

extern "C" void sudu_rich_set_default_color(uint64_t h, uint32_t rgba) {
    if (!h) return;
    reinterpret_cast<RichLayout*>(h)->default_color = rgba;
}

extern "C" void sudu_rich_set_colors_full(uint64_t h, uint32_t default_c, uint32_t link_c, uint32_t code_c) {
    if (!h) return;
    auto *rl = reinterpret_cast<RichLayout*>(h);
    rl->default_color = default_c;
    rl->link_color = link_c;
    rl->code_bg = code_c;
}

extern "C" float sudu_client_width(uint64_t win) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c || !c->hwnd) return 0;
    RECT r; GetClientRect(c->hwnd, &r);
    c->win_w = r.right - r.left;
    return (float)c->win_w;
}
extern "C" float sudu_client_height(uint64_t win) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c || !c->hwnd) return 0;
    RECT r; GetClientRect(c->hwnd, &r);
    c->win_h = r.bottom - r.top;
    return (float)c->win_h;
}

extern "C" void sudu_debug_log(const uint8_t *s, size_t n) {
    if (!s || !n) return;
    HANDLE h = CreateFileA("C:\\Users\\Administrator\\AppData\\Local\\Temp\\opencode\\mouse_trace.log", FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h != INVALID_HANDLE_VALUE) {
        DWORD wr = 0; WriteFile(h, s, (DWORD)n, &wr, nullptr); CloseHandle(h);
    }
}

extern "C" uint64_t sudu_left_button_down(uint64_t win) {
    (void)win;
    return (GetAsyncKeyState(VK_LBUTTON) & 0x8000) ? (uint64_t)1 : (uint64_t)0;
}

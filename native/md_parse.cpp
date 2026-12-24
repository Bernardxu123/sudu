// Markdown parser wrapper over MIT-licensed MD4C producing flat arrays for Blood.
#define MD4C_USE_UTF8
#include "md4c.h"
#include "sudu_native.h"
#include <windows.h>
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace {

static std::string lower_ascii(const std::string &s) {
    std::string r = s;
    for (size_t i = 0; i < r.size(); i++) if (r[i] >= 'A' && r[i] <= 'Z') r[i] = (char)(r[i] - 'A' + 'a');
    return r;
}

static std::string html_unescape(const std::string &in) {
    std::string out;
    out.reserve(in.size());
    for (size_t i = 0; i < in.size();) {
        if (in[i] == '&') {
            size_t semi = in.find(';', i + 1);
            if (semi != std::string::npos && semi - i <= 12) {
                std::string ent = in.substr(i + 1, semi - i - 1);
                std::string low = lower_ascii(ent);
                unsigned int cp = 0; bool ok = true;
                if (low == "amp") cp = '&';
                else if (low == "lt") cp = '<';
                else if (low == "gt") cp = '>';
                else if (low == "quot") cp = '"';
                else if (low == "apos") cp = '\'';
                else if (low == "nbsp") cp = 0xA0;
                else if (!ent.empty() && ent[0] == '#') {
                    bool hex = (ent.size() > 1 && (ent[1] == 'x' || ent[1] == 'X'));
                    const char *st = ent.c_str() + (hex ? 2 : 1);
                    char *endp = nullptr;
                    unsigned long v = strtoul(st, &endp, hex ? 16 : 10);
                    if (endp && *endp == 0 && v > 0 && v < 0x110000) cp = (unsigned int)v;
                    else ok = false;
                } else ok = false;
                if (ok && cp) {
                    char b[4];
                    if (cp < 0x80) { b[0] = (char)cp; out.append(b, 1); }
                    else if (cp < 0x800) { b[0] = (char)(0xC0 | (cp >> 6)); b[1] = (char)(0x80 | (cp & 63)); out.append(b, 2); }
                    else if (cp < 0x10000) { b[0] = (char)(0xE0 | (cp >> 12)); b[1] = (char)(0x80 | ((cp >> 6) & 63)); b[2] = (char)(0x80 | (cp & 63)); out.append(b, 3); }
                    else { b[0] = (char)(0xF0 | (cp >> 18)); b[1] = (char)(0x80 | ((cp >> 12) & 63)); b[2] = (char)(0x80 | ((cp >> 6) & 63)); b[3] = (char)(0x80 | (cp & 63)); out.append(b, 4); }
                    i = semi + 1;
                    continue;
                }
            }
        }
        out.push_back(in[i++]);
    }
    return out;
}

static std::string tag_attr(const std::string &tag, const char *name) {
    std::string low = lower_ascii(tag);
    std::string nm = lower_ascii(name);
    size_t p = 0;
    while ((p = low.find(nm, p)) != std::string::npos) {
        bool prev_ok = (p == 0 || !(isalnum((unsigned char)low[p - 1]) || low[p - 1] == '-' || low[p - 1] == '_'));
        size_t q = p + nm.size();
        bool next_ok = (q < low.size() && !(isalnum((unsigned char)low[q]) || low[q] == '-' || low[q] == '_'));
        if (prev_ok && next_ok) {
            size_t eq = low.find('=', q);
            if (eq == std::string::npos) { p = q; continue; }
            size_t st = eq + 1;
            while (st < tag.size() && tag[st] == ' ') st++;
            if (st >= tag.size()) return "";
            char c = tag[st];
            if (c == '"' || c == '\'') {
                size_t e = tag.find(c, st + 1);
                return (e == std::string::npos) ? "" : html_unescape(tag.substr(st + 1, e - st - 1));
            }
            size_t e = st;
            while (e < tag.size() && !isspace((unsigned char)tag[e]) && tag[e] != '>') e++;
            return html_unescape(tag.substr(st, e - st));
        }
        p = q;
    }
    return "";
}

static uint32_t tag_align(const std::string &tag) {
    std::string low = lower_ascii(tag);
    size_t p = low.find("align=");
    if (p == std::string::npos) p = low.find("align =");
    if (p != std::string::npos) {
        size_t eq = low.find('=', p);
        size_t st = eq + 1;
        while (st < low.size() && low[st] == ' ') st++;
        if (st < low.size() && (low[st] == '"' || low[st] == '\'')) st++;
        if (low.compare(st, 6, "center") == 0) return 2;
        if (low.compare(st, 5, "right") == 0) return 3;
        if (low.compare(st, 4, "left") == 0) return 1;
    }
    size_t ta = low.find("text-align");
    if (ta != std::string::npos) {
        size_t c = low.find(':', ta);
        if (c != std::string::npos) {
            std::string sub = low.substr(c + 1, 20);
            if (sub.find("center") != std::string::npos) return 2;
            if (sub.find("right") != std::string::npos) return 3;
            if (sub.find("left") != std::string::npos) return 1;
        }
    }
    return 0;
}

struct CellDraft {
    uint32_t row = 0, col = 0, cs = 1, rs = 1, hdr = 0, align = 0;
    std::string plain;
    struct DS { uint32_t s, e, f; std::string dest; };
    std::vector<DS> spans;
};

static void inline_html_to_plain(const std::string &h, CellDraft &c) {
    uint32_t flags = 0;
    std::vector<std::string> link_stack;
    std::vector<std::string> span_dests;
    size_t i = 0;
    auto emit = [&](const std::string &t) {
        if (t.empty()) return;
        uint32_t st = (uint32_t)c.plain.size();
        c.plain += t;
        uint32_t en = (uint32_t)c.plain.size();
        if (flags || !link_stack.empty()) {
            uint32_t f = flags | (link_stack.empty() ? 0u : 16u);
            std::string d = link_stack.empty() ? "" : link_stack.back();
            if (!c.spans.empty() && c.spans.back().e == st && c.spans.back().f == f && c.spans.back().dest == d) {
                c.spans.back().e = en;
            } else {
                c.spans.push_back({st, en, f, d});
            }
        }
        (void)span_dests;
    };
    while (i < h.size()) {
        if (h[i] == '<') {
            size_t gt = h.find('>', i);
            if (gt == std::string::npos) break;
            std::string tag = h.substr(i, gt - i + 1);
            std::string low = lower_ascii(tag);
            bool closing = low.size() > 2 && low[1] == '/';
            if (low.rfind("<br", 0) == 0) c.plain.push_back('\n');
            else if (low.rfind("<img", 0) == 0) {
                std::string alt = tag_attr(tag, "alt");
                emit(alt.empty() ? std::string("\xe5\x9b\xbe\xe7\x89\x87") : std::string("\xe5\x9b\xbe\xe7\x89\x87") + alt);
            } else if (low.rfind("<strong", 0) == 0 || (low.rfind("<b", 0) == 0 && (low.size() <= 4 || low[2] == ' ' || low[2] == '>'))) {
                flags = closing ? (flags & ~1u) : (flags | 1u);
            } else if (low.rfind("<em", 0) == 0 || (low.rfind("<i", 0) == 0 && (low.size() <= 4 || low[2] == ' ' || low[2] == '>'))) {
                flags = closing ? (flags & ~2u) : (flags | 2u);
            } else if (low.rfind("<code", 0) == 0) {
                flags = closing ? (flags & ~4u) : (flags | 4u);
            } else if (low.rfind("<del", 0) == 0 || low.rfind("<s>", 0) == 0 || low.rfind("<s ", 0) == 0 || low.rfind("</s", 0) == 0 || low.rfind("<strike", 0) == 0) {
                flags = closing ? (flags & ~8u) : (flags | 8u);
            } else if (low.rfind("<a ", 0) == 0 || low.rfind("<a>", 0) == 0) {
                link_stack.push_back(tag_attr(tag, "href"));
            } else if (low.rfind("</a", 0) == 0) {
                if (!link_stack.empty()) link_stack.pop_back();
            }
            i = gt + 1;
        } else {
            size_t lt = h.find('<', i);
            if (lt == std::string::npos) lt = h.size();
            std::string txt = html_unescape(h.substr(i, lt - i));
            std::string cleaned;
            for (char ch : txt) {
                if (ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r') {
                    if (!cleaned.empty() && cleaned.back() == ' ') continue;
                    if (c.plain.empty() && cleaned.empty()) continue;
                    cleaned.push_back(' ');
                } else cleaned.push_back(ch);
            }
            emit(cleaned);
            i = lt;
        }
    }
    while (!c.plain.empty() && (c.plain.back() == ' ' || c.plain.back() == '\n')) c.plain.pop_back();
}

static bool extract_html_table(const std::string &html, std::vector<CellDraft> &out_cells, uint32_t &out_rows, uint32_t &out_cols) {
    std::string low = lower_ascii(html);
    size_t tp = low.find("<table");
    if (tp == std::string::npos) return false;
    size_t tbl_end = low.rfind("</table>");
    if (tbl_end == std::string::npos || tbl_end < tp) tbl_end = html.size();
    else tbl_end += 8;

    std::vector<CellDraft> found;
    std::vector<std::vector<bool>> occ;

    auto is_occ = [&](uint32_t r, uint32_t c) -> bool {
        if (r >= occ.size()) return false;
        if (c >= occ[r].size()) return false;
        return occ[r][c];
    };
    auto mark = [&](uint32_t r, uint32_t c, uint32_t cs, uint32_t rs) {
        for (uint32_t dr = 0; dr < rs && dr < 256; dr++) {
            while (r + dr >= occ.size()) occ.push_back({});
            if (c + cs > occ[r + dr].size()) occ[r + dr].resize(c + cs, false);
            for (uint32_t dc = 0; dc < cs; dc++) occ[r + dr][c + dc] = true;
        }
    };

    uint32_t cur_row = 0;
    size_t pos = tp;
    int depth_tbl = 0;
    while (pos < tbl_end) {
        size_t lt = html.find('<', pos);
        if (lt == std::string::npos || lt >= tbl_end) break;
        size_t gt = html.find('>', lt);
        if (gt == std::string::npos) break;
        std::string tag = html.substr(lt, gt - lt + 1);
        std::string ltag = lower_ascii(tag);
        if (ltag.rfind("<table", 0) == 0) { depth_tbl++; pos = gt + 1; continue; }
        if (ltag.rfind("</table", 0) == 0) { depth_tbl--; if (depth_tbl < 0) break; pos = gt + 1; continue; }
        if (ltag.rfind("<tr", 0) == 0 && (ltag.size() == 4 || ltag[3] == ' ' || ltag[3] == '>')) {
            cur_row++;
            pos = gt + 1;
            continue;
        }
        if (cur_row > 0 && (ltag.rfind("<td", 0) == 0 || ltag.rfind("<th", 0) == 0)) {
            bool hdr = (ltag.rfind("<th", 0) == 0);
            const char *close_open = hdr ? "</th" : "</td";
            size_t close_p = low.find(close_open, gt);
            size_t cell_end = close_p != std::string::npos ? close_p : gt + 1;
            size_t after_cell = close_p != std::string::npos ? (low.find('>', close_p) + 1) : (gt + 1);
            if (close_p != std::string::npos && after_cell == 0) after_cell = gt + 1;
            std::string content = html.substr(gt + 1, cell_end - (gt + 1));
            uint32_t cs = atoi(tag_attr(tag, "colspan").c_str());
            uint32_t rs = atoi(tag_attr(tag, "rowspan").c_str());
            if (cs < 1 || cs > 64) cs = 1;
            if (rs < 1 || rs > 256) rs = 1;
            uint32_t r = cur_row - 1;
            uint32_t c = 0;
            while (is_occ(r, c)) c++;
            mark(r, c, cs, rs);
            CellDraft cd;
            cd.row = r; cd.col = c; cd.cs = cs; cd.rs = rs; cd.hdr = hdr ? 1u : 0u; cd.align = tag_align(tag);
            inline_html_to_plain(content, cd);
            found.push_back(cd);
            pos = after_cell;
            continue;
        }
        pos = gt + 1;
    }
    if (found.empty()) return false;
    uint32_t maxr = 0, maxc = 0;
    for (auto &f : found) { maxr = std::max(maxr, f.row + f.rs); maxc = std::max(maxc, f.col + f.cs); }
    out_rows = maxr; out_cols = maxc;
    std::sort(found.begin(), found.end(), [](const CellDraft &a, const CellDraft &b) {
        return (a.row != b.row) ? (a.row < b.row) : (a.col < b.col);
    });
    // Fill uncovered holes (like HTML table spec & sudu table.rs)
    std::vector<uint8_t> has((size_t)(maxr * maxc), 0);
    for (auto &f : found) {
        for (uint32_t r = f.row; r < f.row + f.rs && r < maxr; r++)
            for (uint32_t c = f.col; c < f.col + f.cs && c < maxc; c++)
                has[r * maxc + c] = 1;
    }
    std::vector<CellDraft> full;
    size_t idx = 0;
    for (uint32_t r = 0; r < maxr; r++) {
        for (uint32_t c = 0; c < maxc; c++) {
            // Find draft starting at (r,c) if any, else check if covered by a span
            bool covered = false;
            for (auto &f : found) {
                if (r >= f.row && r < f.row + f.rs && c >= f.col && c < f.col + f.cs) { covered = true; break; }
            }
            if (covered) {
                if (idx < found.size() && found[idx].row == r && found[idx].col == c) { full.push_back(found[idx]); idx++; }
            }
        }
    }
    out_cells = full;
    (void)has;
    return !out_cells.empty();
}

struct LeafBuilder {
    bool active = false;
    uint32_t kind = 1; // 1 P, 2 H, 3 Quote, 4 Code, 6 LI
    uint32_t level = 0;
    uint32_t flags = 0;
    uint32_t number = 1;
    uint32_t bullet = '-';
    int heading_level = 1;
    std::string lang;
    std::string plain;
    struct Span { uint32_t s, e, f; std::string dest; };
    std::vector<Span> spans;
    uint64_t min_off = UINT64_MAX, max_off = 0;
    int bold = 0, italic = 0, code = 0, strike = 0;
    std::vector<std::string> links;
    bool inside_img = false;
    uint32_t img_count = 0;
    std::string first_img_src;
    std::string first_img_alt;
    bool saw_non_img_content = false;
    uint64_t block_open_src_s = UINT64_MAX, block_open_src_e = 0;

    uint32_t cur_f() const {
        uint32_t f = 0;
        if (bold) f |= 1;
        if (italic) f |= 2;
        if (code) f |= 4;
        if (strike) f |= 8;
        return f;
    }

    void append(const std::string &t, uint64_t off, bool in_link = false, const std::string &link = "") {
        if (t.empty()) return;
        uint32_t st = (uint32_t)plain.size();
        plain += t;
        uint32_t en = (uint32_t)plain.size();
        if (inside_img) {
            if (first_img_alt.size() < 4096) first_img_alt += t;
        } else if (!in_link) {
            // Not in an <a> tag and not in an image alt: break any active link span? handled by caller passing dest
        }
        uint32_t f = cur_f();
        if (in_link) f |= 16;
        if (f) {
            if (!spans.empty() && spans.back().e == st && spans.back().f == f && spans.back().dest == link) {
                spans.back().e = en;
            } else {
                spans.push_back({st, en, f, link});
            }
        }
        if (off != UINT64_MAX) {
            min_off = std::min(min_off, off);
            max_off = std::max(max_off, off);
            if (block_open_src_s == UINT64_MAX) block_open_src_s = off;
            block_open_src_e = std::max(block_open_src_e, off);
        }
    }
};

struct GfmTableBuilder {
    bool active = false;
    std::vector<CellDraft> cells;
    uint32_t rows = 0, cols = 0, cur_r = 0, cur_c = 0;
    bool in_cell = false, hdr = false;
    uint32_t align = 0;
    CellDraft cbuf;
    uint64_t min_off = UINT64_MAX, max_off = 0;
    int bold = 0, italic = 0, code = 0, strike = 0;
    std::vector<std::string> links;

    uint32_t cur_f() const {
        uint32_t f = 0;
        if (bold) f |= 1; if (italic) f |= 2; if (code) f |= 4; if (strike) f |= 8;
        if (!links.empty()) f |= 16;
        return f;
    }
};

struct ParsedDoc {
    std::vector<SuduParseBlock> blocks;
    std::vector<SuduParseSpan> spans;
    std::vector<SuduTableCell> cells;
    std::vector<uint8_t> text_pool;
    std::vector<uint8_t> link_pool;
    uint64_t fm_start = 0, fm_end = 0;
    uint64_t words = 0, lines = 0;

    uint32_t add_link(const std::string &s) {
        if (s.empty()) return 0xFFFFFFFFu;
        uint32_t off = (uint32_t)link_pool.size();
        link_pool.insert(link_pool.end(), s.begin(), s.end());
        link_pool.push_back(0);
        return off;
    }

    void add_block_text(const LeafBuilder &L, uint64_t raw_s, uint64_t raw_e, bool override_kind_img = false) {
        if (override_kind_img) {
            SuduParseBlock b{};
            b.kind = 7;
            std::string alt = L.first_img_alt;
            b.text_start = (uint32_t)text_pool.size();
            b.text_len = (uint32_t)alt.size();
            text_pool.insert(text_pool.end(), alt.begin(), alt.end());
            b.flags = add_link(L.first_img_src);
            b.marker_pos = (uint32_t)alt.size();
            b.src_start = (uint32_t)std::min<uint64_t>(raw_s, 0xFFFFFFFFull);
            b.src_end = (uint32_t)std::min<uint64_t>(raw_e, 0xFFFFFFFFull);
            blocks.push_back(b);
            return;
        }
        std::string plain = L.plain;
        if (L.kind != 4) {
            while (!plain.empty() && (plain.back() == ' ' || plain.back() == '\r' || plain.back() == '\n')) plain.pop_back();
            size_t p0 = 0;
            while (p0 < plain.size() && (plain[p0] == ' ' || plain[p0] == '\t')) p0++;
            if (p0 > 0 && p0 < plain.size()) plain = plain.substr(p0);
        }
        bool non_ws = false;
        for (char c : plain) if (c != ' ' && c != '\t' && c != '\n' && c != '\r') { non_ws = true; break; }
        if (!non_ws && L.kind != 4) return;

        SuduParseBlock b{};
        b.kind = L.kind;
        b.level = L.kind == 2 ? (uint32_t)L.heading_level : L.level;
        b.flags = L.flags;
        b.number = L.number;
        b.reserved1 = L.bullet;
        b.text_start = (uint32_t)text_pool.size();
        b.text_len = (uint32_t)plain.size();
        text_pool.insert(text_pool.end(), plain.begin(), plain.end());
        b.span_start = (uint32_t)spans.size();
        for (auto &s : L.spans) {
            if (s.s >= plain.size()) continue;
            SuduParseSpan ps{};
            ps.start = s.s;
            ps.end = std::min<uint32_t>(s.e, (uint32_t)plain.size());
            ps.flags = s.f;
            ps.dest_off = s.dest.empty() ? 0xFFFFFFFFu : add_link(s.dest);
            ps.dest_len = (uint32_t)s.dest.size();
            spans.push_back(ps);
        }
        b.span_count = (uint32_t)spans.size() - b.span_start;
        if (L.kind == 4) b.flags = add_link(L.lang);
        b.src_start = (uint32_t)std::min<uint64_t>(raw_s, 0xFFFFFFFFull);
        b.src_end = (uint32_t)std::min<uint64_t>(raw_e, 0xFFFFFFFFull);
        blocks.push_back(b);
    }

    void add_table_block(const std::vector<CellDraft> &raw_cells, uint32_t rows, uint32_t cols, bool is_html, uint64_t raw_s, uint64_t raw_e) {
        if (raw_cells.empty() || cols == 0) return;
        // For GFM: pad missing cells in rows, drop nothing (max cols computed from header & rows)
        std::vector<CellDraft> grid;
        uint32_t max_c = cols;
        for (auto &c : raw_cells) max_c = std::max(max_c, c.col + c.cs);
        if (!is_html) {
            for (uint32_t r = 0; r < rows; r++) {
                for (uint32_t c = 0; c < max_c; c++) {
                    bool found = false;
                    for (auto &rc : raw_cells) {
                        if (rc.row == r && rc.col == c) { grid.push_back(rc); found = true; break; }
                    }
                    if (!found) {
                        CellDraft e; e.row = r; e.col = c; e.cs = 1; e.rs = 1;
                        e.hdr = (r == 0) ? 1 : 0;
                        grid.push_back(e);
                    }
                }
            }
            cols = max_c;
        } else {
            grid = raw_cells;
        }

        SuduParseBlock b{};
        b.kind = 8;
        b.table_rows = rows;
        b.number = cols;
        b.flags = is_html ? 1u : 0u;
        b.extra_start = (uint32_t)cells.size();
        std::string joined;
        uint32_t span_acc_start = (uint32_t)spans.size();
        for (size_t ci = 0; ci < grid.size(); ci++) {
            if (ci) joined.push_back('\n');
            const CellDraft &c = grid[ci];
            SuduTableCell tc{};
            tc.row = c.row; tc.col = c.col; tc.colspan = c.cs; tc.rowspan = c.rs;
            tc.header = c.hdr; tc.align = c.align;
            uint32_t base_in_joined = (uint32_t)joined.size();
            joined += c.plain;
            tc.text_start = (uint32_t)text_pool.size() + base_in_joined; // patched after text_pool insert below
            tc.text_len = (uint32_t)c.plain.size();
            tc.span_start = (uint32_t)spans.size();
            for (auto &s : c.spans) {
                if (s.s >= c.plain.size()) continue;
                SuduParseSpan ps{};
                ps.start = s.s + base_in_joined;
                ps.end = base_in_joined + std::min<uint32_t>(s.e, (uint32_t)c.plain.size());
                ps.flags = s.f;
                ps.dest_off = s.dest.empty() ? 0xFFFFFFFFu : add_link(s.dest);
                ps.dest_len = (uint32_t)s.dest.size();
                spans.push_back(ps);
            }
            tc.span_count = (uint32_t)spans.size() - tc.span_start;
            cells.push_back(tc);
        }
        uint32_t text_base = (uint32_t)text_pool.size();
        b.text_start = text_base;
        b.text_len = (uint32_t)joined.size();
        text_pool.insert(text_pool.end(), joined.begin(), joined.end());

        b.span_start = span_acc_start;
        b.span_count = (uint32_t)spans.size() - span_acc_start;
        b.extra_count = (uint32_t)grid.size();
        b.src_start = (uint32_t)std::min<uint64_t>(raw_s, 0xFFFFFFFFull);
        b.src_end = (uint32_t)std::min<uint64_t>(raw_e, 0xFFFFFFFFull);
        blocks.push_back(b);
    }
};

struct CallbackState {
    ParsedDoc doc;
    const char *src;
    uint64_t len;
    LeafBuilder leaf;
    GfmTableBuilder tb;
    struct LFrame { bool ordered; uint32_t next_num; char mark; uint64_t src_start_hint; };
    std::vector<LFrame> lstack;
    int quote_depth = 0;
    uint64_t q_min = UINT64_MAX, q_max = 0;

    // HTML block accumulation for <table> and standalone <img>
    bool html_block_active = false;
    std::string html_raw;
    uint64_t html_min = UINT64_MAX, html_max = 0;

    uint64_t ptr_off(const char *p, size_t n) {
        if (!p) return UINT64_MAX;
        ptrdiff_t d = p - src;
        if (d < 0 || (uint64_t)d + n > len) return UINT64_MAX;
        return (uint64_t)d;
    }

    uint64_t line_start_of(uint64_t off) const {
        if (off == UINT64_MAX) return UINT64_MAX;
        uint64_t s = off;
        while (s > 0 && src[s - 1] != '\n' && src[s - 1] != '\r' && off - s < 256) s--;
        return s;
    }

    void flush_leaf() {
        if (!leaf.active) return;
        uint64_t raw_s = leaf.min_off, raw_e = leaf.max_off;
        if (raw_s != UINT64_MAX) {
            raw_s = line_start_of(raw_s);
            // Extend raw_e to end of line (excluding newline)
            uint64_t e = std::min<uint64_t>(raw_e, len);
            while (e < len && src[e] != '\n' && src[e] != '\r') e++;
            raw_e = e;
            if (quote_depth > 0 && leaf.kind == 3) {
                // Quote blocks: original trims outer '>' prefix in block_span; we emit each inner line as quote.
                // Keep raw_s..raw_e covering line, and if multiple quote lines merged, include all quote lines up to boundary.
            }
        } else {
            raw_s = 0; raw_e = 0;
        }
        if (leaf.kind == 6 && !leaf.plain.empty()) {
            // check image-only paragraph inside list
            doc.add_block_text(leaf, raw_s, raw_e, false);
        } else if (leaf.img_count > 0 && !leaf.saw_non_img_content && leaf.kind != 4) {
            // Standalone image (allow up to 1 image per block for layout simplicity)
            doc.add_block_text(leaf, raw_s, raw_e, true);
        } else {
            doc.add_block_text(leaf, raw_s, raw_e, false);
        }
        leaf = LeafBuilder{};
    }

    void ensure_leaf(uint32_t kind) {
        if (!leaf.active) {
            leaf.active = true;
            leaf.kind = (quote_depth > 0 && kind == 1) ? 3 : kind;
            if (leaf.kind == 3) leaf.level = (uint32_t)quote_depth;
        }
    }

    static int enter_block_cb(MD_BLOCKTYPE t, void *d, void *u) {
        auto *b = (CallbackState*)u;
        switch (t) {
            case MD_BLOCK_QUOTE:
                b->flush_leaf();
                b->quote_depth++;
                if (b->quote_depth == 1) { b->q_min = UINT64_MAX; b->q_max = 0; }
                break;
            case MD_BLOCK_UL: {
                b->flush_leaf();
                MD_BLOCK_UL_DETAIL *ul = (MD_BLOCK_UL_DETAIL*)d;
                b->lstack.push_back({false, 1u, ul ? ul->mark : '-', 0});
                break;
            }
            case MD_BLOCK_OL: {
                b->flush_leaf();
                MD_BLOCK_OL_DETAIL *ol = (MD_BLOCK_OL_DETAIL*)d;
                b->lstack.push_back({true, ol ? ol->start : 1u, '.', 0});
                break;
            }
            case MD_BLOCK_LI: {
                b->flush_leaf();
                MD_BLOCK_LI_DETAIL *li = (MD_BLOCK_LI_DETAIL*)d;
                b->leaf = LeafBuilder{};
                b->leaf.active = true;
                b->leaf.kind = 6;
                if (b->quote_depth > 0) b->leaf.kind = 6; // list item wins
                b->leaf.level = b->lstack.empty() ? 0u : (uint32_t)(b->lstack.size() - 1);
                b->leaf.bullet = b->lstack.empty() ? '-' : b->lstack.back().mark;
                if (!b->lstack.empty() && b->lstack.back().ordered) {
                    b->leaf.flags |= 1;
                    b->leaf.number = b->lstack.back().next_num++;
                } else {
                    b->leaf.number = 0;
                }
                if (li && li->is_task) {
                    b->leaf.flags |= 2;
                    uint64_t tmo = li->task_mark_offset;
                    if (tmo < b->len) {
                        bool chk = (b->src[tmo] == 'x' || b->src[tmo] == 'X');
                        if (chk) b->leaf.flags |= 4;
                        // Find '[' at tmo-1 and scan back to line start marker
                        uint64_t lstart = tmo;
                        while (lstart > 0 && b->src[lstart - 1] != '\n' && tmo - lstart < 20) lstart--;
                        // compute exact li byte position from the marker byte on this line
                        uint64_t p2 = lstart;
                        while (p2 < lstart + 16 && p2 < b->len && b->src[p2] != '[') p2++;
                        // scan left from '[' to '-', '*', '+', or digit
                        if (p2 > lstart) {
                            uint64_t k = p2;
                            while (k > lstart && b->src[k - 1] == ' ') k--;
                            if (k > lstart) {
                                char c = b->src[k - 1];
                                if (c == '-' || c == '*' || c == '+') {
                                    b->leaf.bullet = (unsigned char)c;
                                    b->leaf.min_off = std::min<uint64_t>(b->leaf.min_off, k - 1);
                                }
                            }
                        }
                    }
                }
                break;
            }
            case MD_BLOCK_H: {
                b->flush_leaf();
                MD_BLOCK_H_DETAIL *hd = (MD_BLOCK_H_DETAIL*)d;
                b->leaf = LeafBuilder{};
                b->leaf.active = true;
                b->leaf.kind = 2;
                b->leaf.heading_level = hd ? (int)hd->level : 1;
                break;
            }
            case MD_BLOCK_HR: {
                b->flush_leaf();
                SuduParseBlock blk{};
                blk.kind = 5;
                blk.src_start = 0; blk.src_end = 0;
                b->doc.blocks.push_back(blk);
                break;
            }
            case MD_BLOCK_CODE: {
                b->flush_leaf();
                MD_BLOCK_CODE_DETAIL *cd = (MD_BLOCK_CODE_DETAIL*)d;
                b->leaf = LeafBuilder{};
                b->leaf.active = true;
                b->leaf.kind = 4;
                if (cd) {
                    if (cd->lang.text && cd->lang.size > 0) b->leaf.lang.assign(cd->lang.text, cd->lang.size);
                    else if (cd->info.text && cd->info.size > 0) {
                        std::string info(cd->info.text, cd->info.size);
                        size_t sp = info.find_first_of(" \t");
                        b->leaf.lang = (sp == std::string::npos) ? info : info.substr(0, sp);
                    }
                }
                break;
            }
            case MD_BLOCK_HTML:
                b->flush_leaf();
                b->html_block_active = true;
                b->html_raw.clear();
                b->html_min = UINT64_MAX;
                b->html_max = 0;
                break;
            case MD_BLOCK_P:
                if (!b->leaf.active) b->ensure_leaf(1);
                else if (b->leaf.kind == 6 && !b->leaf.plain.empty()) {
                    // Second paragraph inside a list item
                    b->flush_leaf();
                    b->leaf.active = true;
                    b->leaf.kind = 6;
                    b->leaf.level = b->lstack.empty() ? 0u : (uint32_t)(b->lstack.size() - 1);
                    b->leaf.bullet = 0; // bullet=0 means continuation paragraph (rendered as paragraph, serialized merged)
                }
                break;
            case MD_BLOCK_TABLE:
                b->flush_leaf();
                b->tb = GfmTableBuilder{};
                b->tb.active = true;
                break;
            case MD_BLOCK_THEAD: case MD_BLOCK_TBODY: break;
            case MD_BLOCK_TR: b->tb.cur_c = 0; break;
            case MD_BLOCK_TH: case MD_BLOCK_TD: {
                MD_BLOCK_TD_DETAIL *td = (MD_BLOCK_TD_DETAIL*)d;
                b->tb.in_cell = true;
                b->tb.cbuf = CellDraft{};
                b->tb.cbuf.row = b->tb.cur_r;
                b->tb.cbuf.col = b->tb.cur_c;
                b->tb.cbuf.hdr = (t == MD_BLOCK_TH) ? 1u : 0u;
                b->tb.cbuf.align = td ? (uint32_t)td->align : 0u;
                break;
            }
            default: break;
        }
        return 0;
    }

    static int leave_block_cb(MD_BLOCKTYPE t, void *d, void *u) {
        auto *b = (CallbackState*)u;
        switch (t) {
            case MD_BLOCK_QUOTE: b->flush_leaf(); if (b->quote_depth > 0) b->quote_depth--; break;
            case MD_BLOCK_UL: case MD_BLOCK_OL: b->flush_leaf(); if (!b->lstack.empty()) b->lstack.pop_back(); break;
            case MD_BLOCK_LI: b->flush_leaf(); break;
            case MD_BLOCK_H: case MD_BLOCK_P: case MD_BLOCK_CODE: b->flush_leaf(); break;
            case MD_BLOCK_HTML: {
                if (b->html_block_active) {
                    std::string low = lower_ascii(b->html_raw);
                    std::vector<CellDraft> hc;
                    uint32_t hr = 0, hcols = 0;
                    if (low.find("<table") != std::string::npos && extract_html_table(b->html_raw, hc, hr, hcols)) {
                        b->doc.add_table_block(hc, hr, hcols, true, b->html_min, b->html_max);
                    } else if (low.find("<img") != std::string::npos) {
                        size_t ip = low.find("<img");
                        size_t igt = low.find('>', ip);
                        std::string tag = (igt == std::string::npos) ? b->html_raw.substr(ip) : b->html_raw.substr(ip, igt - ip + 1);
                        std::string src_url = tag_attr(tag, "src");
                        std::string alt = tag_attr(tag, "alt");
                        if (!src_url.empty()) {
                            LeafBuilder L;
                            L.first_img_src = src_url;
                            L.first_img_alt = alt;
                            b->doc.add_block_text(L, b->html_min, b->html_max, true);
                        }
                    }
                }
                b->html_block_active = false;
                b->html_raw.clear();
                break;
            }
            case MD_BLOCK_TH: case MD_BLOCK_TD: {
                while (!b->tb.cbuf.plain.empty() && (b->tb.cbuf.plain.back() == ' ' || b->tb.cbuf.plain.back() == '\n')) b->tb.cbuf.plain.pop_back();
                b->tb.cells.push_back(b->tb.cbuf);
                b->tb.cur_c++;
                b->tb.in_cell = false;
                break;
            }
            case MD_BLOCK_TR: b->tb.cur_r++; b->tb.cur_c = 0; break;
            case MD_BLOCK_TABLE: {
                uint32_t maxr = b->tb.cur_r, maxc = 0;
                for (auto &c : b->tb.cells) maxc = std::max(maxc, c.col + 1);
                uint64_t raw_s = b->tb.min_off, raw_e = b->tb.max_off;
                if (raw_s != UINT64_MAX) raw_s = b->line_start_of(raw_s);
                else { raw_s = 0; raw_e = 0; }
                if (raw_e != UINT64_MAX && raw_e <= b->len) {
                    uint64_t e = raw_e;
                    while (e < b->len && b->src[e] != '\n' && b->src[e] != '\r') e++;
                    raw_e = e;
                }
                b->doc.add_table_block(b->tb.cells, maxr, maxc, false, raw_s, raw_e);
                b->tb = GfmTableBuilder{};
                break;
            }
            default: break;
        }
        return 0;
    }

    static int enter_span_cb(MD_SPANTYPE t, void *d, void *u) {
        auto *b = (CallbackState*)u;
        if (b->tb.active && b->tb.in_cell) {
            if (t == MD_SPAN_STRONG) b->tb.bold++;
            else if (t == MD_SPAN_EM) b->tb.italic++;
            else if (t == MD_SPAN_CODE) b->tb.code++;
            else if (t == MD_SPAN_DEL) b->tb.strike++;
            else if (t == MD_SPAN_A && d) {
                MD_SPAN_A_DETAIL *ad = (MD_SPAN_A_DETAIL*)d;
                b->tb.links.push_back(std::string(ad->href.text, ad->href.size));
            }
            return 0;
        }
        b->ensure_leaf(1);
        switch (t) {
            case MD_SPAN_STRONG: b->leaf.bold++; break;
            case MD_SPAN_EM: b->leaf.italic++; break;
            case MD_SPAN_CODE: b->leaf.code++; break;
            case MD_SPAN_DEL: b->leaf.strike++; break;
            case MD_SPAN_A:
                if (d) {
                    MD_SPAN_A_DETAIL *ad = (MD_SPAN_A_DETAIL*)d;
                    b->leaf.links.push_back(std::string(ad->href.text, ad->href.size));
                } else b->leaf.links.push_back("");
                break;
            case MD_SPAN_IMG:
                if (d) {
                    MD_SPAN_IMG_DETAIL *id = (MD_SPAN_IMG_DETAIL*)d;
                    b->leaf.img_count++;
                    if (b->leaf.img_count == 1) b->leaf.first_img_src.assign(id->src.text, id->src.size);
                    b->leaf.inside_img = true;
                    b->leaf.links.push_back(b->leaf.first_img_src);
                }
                break;
            default: break;
        }
        return 0;
    }

    static int leave_span_cb(MD_SPANTYPE t, void *d, void *u) {
        auto *b = (CallbackState*)u;
        if (b->tb.active && b->tb.in_cell) {
            if (t == MD_SPAN_STRONG && b->tb.bold > 0) b->tb.bold--;
            else if (t == MD_SPAN_EM && b->tb.italic > 0) b->tb.italic--;
            else if (t == MD_SPAN_CODE && b->tb.code > 0) b->tb.code--;
            else if (t == MD_SPAN_DEL && b->tb.strike > 0) b->tb.strike--;
            else if (t == MD_SPAN_A && !b->tb.links.empty()) b->tb.links.pop_back();
            return 0;
        }
        switch (t) {
            case MD_SPAN_STRONG: if (b->leaf.bold > 0) b->leaf.bold--; break;
            case MD_SPAN_EM: if (b->leaf.italic > 0) b->leaf.italic--; break;
            case MD_SPAN_CODE: if (b->leaf.code > 0) b->leaf.code--; break;
            case MD_SPAN_DEL: if (b->leaf.strike > 0) b->leaf.strike--; break;
            case MD_SPAN_A: if (!b->leaf.links.empty()) b->leaf.links.pop_back(); break;
            case MD_SPAN_IMG:
                if (!b->leaf.links.empty()) b->leaf.links.pop_back();
                b->leaf.inside_img = false;
                break;
            default: break;
        }
        return 0;
    }

    static int text_cb(MD_TEXTTYPE type, const MD_CHAR *s, MD_SIZE n, void *u) {
        auto *b = (CallbackState*)u;
        uint64_t off = b->ptr_off(s, n);
        if (b->html_block_active) {
            if (type == MD_TEXT_HTML) {
                b->html_raw.append(s, n);
                if (off != UINT64_MAX) {
                    b->html_min = std::min(b->html_min, off);
                    b->html_max = std::max(b->html_max, off + n);
                }
            } else if (off != UINT64_MAX) {
                // fallback
            } else {
                b->html_raw.append(s, n);
            }
            return 0;
        }
        if (b->tb.active && b->tb.in_cell) {
            if (off != UINT64_MAX) {
                b->tb.min_off = std::min(b->tb.min_off, off);
                b->tb.max_off = std::max(b->tb.max_off, off + n);
            }
            std::string chunk;
            if (type == MD_TEXT_BR || type == MD_TEXT_SOFTBR) chunk = "\n";
            else if (type == MD_TEXT_ENTITY) chunk = html_unescape(std::string(s, n));
            else chunk.assign(s, n);
            if (chunk.empty()) return 0;
            uint32_t st = (uint32_t)b->tb.cbuf.plain.size();
            b->tb.cbuf.plain += chunk;
            uint32_t en = (uint32_t)b->tb.cbuf.plain.size();
            uint32_t f = b->tb.cur_f();
            std::string dest = b->tb.links.empty() ? "" : b->tb.links.back();
            if (f) {
                if (!b->tb.cbuf.spans.empty() && b->tb.cbuf.spans.back().e == st && b->tb.cbuf.spans.back().f == f && b->tb.cbuf.spans.back().dest == dest) {
                    b->tb.cbuf.spans.back().e = en;
                } else b->tb.cbuf.spans.push_back({st, en, f, dest});
            }
            return 0;
        }
        if (type == MD_TEXT_HTML) {
            std::string low = lower_ascii(std::string(s, n));
            if (low.rfind("<br", 0) == 0) { b->ensure_leaf(1); b->leaf.append("\n", off, false, ""); }
            else if (off != UINT64_MAX) {
                // Inline HTML tag ignored (matches sudu): still account for offset span
            }
            return 0;
        }
        b->ensure_leaf(1);
        std::string chunk;
        if (type == MD_TEXT_BR || type == MD_TEXT_SOFTBR) chunk = "\n";
        else if (type == MD_TEXT_ENTITY) chunk = html_unescape(std::string(s, n));
        else chunk.assign(s, n);
        bool in_link = !b->leaf.links.empty() && !b->leaf.inside_img;
        std::string dest = in_link ? b->leaf.links.back() : "";
        if (!b->leaf.inside_img) b->leaf.saw_non_img_content = true;
        b->leaf.append(chunk, off, in_link, dest);
        return 0;
    }
};

static uint64_t count_words_utf8(const uint8_t *s, size_t n) {
    uint64_t words = 0;
    bool in_word = false;
    for (size_t i = 0; i < n;) {
        uint32_t cp = s[i];
        size_t step = 1;
        if (cp >= 0xF0 && cp + 3 < n + 0 && i + 3 < n) { cp = ((s[i]&7)<<18)|((s[i+1]&63)<<12)|((s[i+2]&63)<<6)|(s[i+3]&63); step = 4; }
        else if (cp >= 0xE0 && i + 2 < n) { cp = ((s[i]&15)<<12)|((s[i+1]&63)<<6)|(s[i+2]&63); step = 3; }
        else if (cp >= 0xC0 && i + 1 < n) { cp = ((s[i]&31)<<6)|(s[i+1]&63); step = 2; }
        bool cjk = (cp >= 0x3040 && cp <= 0x9FFF) || (cp >= 0xAC00 && cp <= 0xD7A3) || (cp >= 0xF900 && cp <= 0xFAFF) || (cp >= 0x20000 && cp <= 0x2FA1F);
        bool alnum = (cp < 128 && ((cp >= 'a' && cp <= 'z') || (cp >= 'A' && cp <= 'Z') || (cp >= '0' && cp <= '9'))) || (cp >= 0x80 && !cjk && cp >= 0x80 && !(cp >= 0x2000 && cp <= 0x206F));
        if (cjk) { words++; in_word = false; }
        else if (alnum) { if (!in_word) { words++; in_word = true; } }
        else in_word = false;
        i += step;
    }
    return words;
}

struct HandleData {
    SuduParseOut info;
    std::vector<uint8_t> raw_blocks;
    std::vector<uint8_t> raw_spans;
    std::vector<uint8_t> raw_cells;
    std::vector<uint8_t> text_pool;
    std::vector<uint8_t> link_pool;
};

} // namespace

extern "C" uint64_t sudu_md_parse(const uint8_t *src_u8, size_t len, uint64_t parse_html_tables) {
    (void)parse_html_tables;
    std::string src(reinterpret_cast<const char*>(src_u8), len);
    // Strip UTF-8 BOM for parsing (matches original sudu)
    uint64_t bom_skip = 0;
    if (len >= 3 && src_u8[0] == 0xEF && src_u8[1] == 0xBB && src_u8[2] == 0xBF) bom_skip = 3;
    const char *body = src.data() + bom_skip;
    size_t body_len = len - (size_t)bom_skip;

    // Extract YAML frontmatter at very start (---\n...\n---)
    uint64_t fm_s = 0, fm_e = 0;
    size_t parse_start = 0;
    if (body_len >= 4 && memcmp(body, "---", 3) == 0 && (body[3] == '\n' || body[3] == '\r')) {
        size_t line_end = 3;
        while (line_end < body_len && body[line_end] != '\n') line_end++;
        size_t pos = line_end + 1;
        while (pos < body_len) {
            size_t ls = pos;
            while (pos < body_len && body[pos] != '\n') pos++;
            size_t le = pos;
            if (le > ls && body[le - 1] == '\r') le--;
            size_t tlen = le - ls;
            while (tlen > 0 && body[ls + tlen - 1] == ' ') tlen--;
            if (tlen == 3 && memcmp(body + ls, "---", 3) == 0) {
                fm_s = bom_skip;
                fm_e = bom_skip + (pos < body_len ? pos + 1 : pos);
                parse_start = (pos < body_len ? pos + 1 : pos);
                break;
            }
            pos++;
            if (pos > body_len) break;
        }
    }

    CallbackState cb;
    cb.src = body + parse_start;
    cb.len = (uint64_t)(body_len - parse_start);
    // Adjust base pointer for offsets: we want offsets relative to the ORIGINAL src_u8 (including BOM).
    // Easier: pass src_u8 pointer and parse from body, then compute offsets relative to body+bom_skip.
    // MD4C uses s - src via ptr_off; temporarily make src pointer point to original start so s - src includes bom_skip.
    cb.src = body + parse_start;
    cb.len = (uint64_t)(body_len - parse_start);

    MD_PARSER parser{};
    parser.abi_version = 0;
    parser.flags = MD_FLAG_TABLES | MD_FLAG_STRIKETHROUGH | MD_FLAG_TASKLISTS |
                   MD_FLAG_PERMISSIVEURLAUTOLINKS | MD_FLAG_PERMISSIVEWWWAUTOLINKS;
    parser.enter_block = CallbackState::enter_block_cb;
    parser.leave_block = CallbackState::leave_block_cb;
    parser.enter_span = CallbackState::enter_span_cb;
    parser.leave_span = CallbackState::leave_span_cb;
    parser.text = CallbackState::text_cb;

    md_parse(body + parse_start, (MD_SIZE)(body_len - parse_start), &parser, &cb);
    cb.flush_leaf();

    // Shift src_start/src_end to absolute offsets in original source (accounting for BOM + frontmatter skip)
    for (size_t bi = 0; bi < cb.doc.blocks.size(); bi++) {
        SuduParseBlock &bb = cb.doc.blocks[bi];
        if (bb.kind != 5 || bb.src_end > 0) {
            bb.src_start = (uint32_t)std::min<uint64_t>((uint64_t)bb.src_start + parse_start + bom_skip, (uint64_t)len);
            bb.src_end = (uint32_t)std::min<uint64_t>((uint64_t)bb.src_end + parse_start + bom_skip, (uint64_t)len);
        }
    }
    ParsedDoc &d = cb.doc;
    // Compute lines from original text
    uint64_t lines = 1;
    for (size_t i = 0; i < body_len; i++) if (body[i] == '\n') lines++;
    uint64_t words = 0;
    for (size_t bi = 0; bi < d.blocks.size(); bi++) {
        const SuduParseBlock &b = d.blocks[bi];
        words += count_words_utf8(d.text_pool.data() + b.text_start, b.text_len);
    }

    auto *hd = new HandleData();
    hd->info.block_count = d.blocks.size();
    hd->info.span_count = d.spans.size();
    hd->info.cell_count = d.cells.size();
    hd->info.text_bytes = d.text_pool.size();
    hd->info.link_bytes = d.link_pool.size();
    hd->info.words = words;
    hd->info.lines = lines;
    hd->info.fm_start = fm_s;
    hd->info.fm_end = fm_e;
    hd->raw_blocks.resize(d.blocks.size() * sizeof(SuduParseBlock));
    if (!d.blocks.empty()) memcpy(hd->raw_blocks.data(), d.blocks.data(), hd->raw_blocks.size());
    hd->raw_spans.resize(d.spans.size() * sizeof(SuduParseSpan));
    if (!d.spans.empty()) memcpy(hd->raw_spans.data(), d.spans.data(), hd->raw_spans.size());
    hd->raw_cells.resize(d.cells.size() * sizeof(SuduTableCell));
    if (!d.cells.empty()) memcpy(hd->raw_cells.data(), d.cells.data(), hd->raw_cells.size());
    hd->text_pool = std::move(d.text_pool);
    hd->link_pool = std::move(d.link_pool);
    return reinterpret_cast<uint64_t>(hd);
}

uint32_t sudu_md_get_info(uint64_t h, SuduParseOut *out_info) {
    if (!h || !out_info) return 0;
    *out_info = reinterpret_cast<HandleData*>(h)->info;
    return 1;
}

uint64_t sudu_md_copy(uint64_t h, uint64_t field, uint8_t *out, size_t cap) {
    if (!h) return 0;
    auto *hd = reinterpret_cast<HandleData*>(h);
    const std::vector<uint8_t> *v = nullptr;
    switch (field) {
        case 0: v = &hd->raw_blocks; break;
        case 1: v = &hd->raw_spans; break;
        case 2: v = &hd->raw_cells; break;
        case 3: v = &hd->text_pool; break;
        case 4: v = &hd->link_pool; break;
        default: return 0;
    }
    size_t n = v->size();
    if (n > cap) n = cap;
    if (out && n > 0) memcpy(out, v->data(), n);
    return (uint64_t)v->size();
}

void sudu_md_free(uint64_t h) {
    if (h) delete reinterpret_cast<HandleData*>(h);
}

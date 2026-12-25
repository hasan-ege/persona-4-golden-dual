// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Persona 4 Golden's own font and menu art, read from the player's romfs (asset-free package):
//   data_e.cpk -> init.bin      -> system/font/font0.fnt          the lettering ("module:p4g_font")
//   data_e.cpk -> init_free.bin -> init/camp.arc -> c_main01x2.spr  the menu sheet
// Picture keys:
//   module:p4g:fill                      white, tinted by the manifest
//   module:p4g:bg/<home|page|battle>     1240x1080 page background in the game's menu style
//   module:p4g:map/<cols>x<rows>/<cells>  dungeon floor, 3 hex digits a cell (sides open, doors, mark)
//   module:p4g:mark/<n>                 sprite n of the game's own dungeon map sheet
//   module:p4g:row/<w>x<h>/<l|c|r>/<n.n.n>  sheet sprites side by side in a w x h picture
#include "p3p_art.h"
#include "p5r_font.h"
#include <map>

namespace p4g_art {
using p3p_art::Image;
/// Where a part of the floor, `cols` x `rows` cells, lies in the 560x792 map picture.
struct MapFit {
    static constexpr int W = 560, H = 792;
    int cell, x, y;
    MapFit(int cols, int rows) : cell(std::min({84, W / cols, H / rows})), x((W - cell * cols) / 2), y((H - cell * rows) / 2) {}
};

inline int GlyphIndex(uint32_t cp) { return cp >= 0x20 && cp <= 0x7E ? int(cp - 0x20) : -1; }

inline bool ReadMember(const EdenDsmodHostApi& host, const char* archive, const char* member, std::vector<uint8_t>& out) {
    p5r_assets::Cpk cpk;
    p5r_assets::Cpk::Entry entry;
    std::vector<uint8_t> bytes;
    std::vector<p5r_assets::PakEntry> members;
    if (!host.read_romfs || !cpk.Open(p5r_assets::HostReader(host), "data_e.cpk") || !cpk.Find(archive, entry) ||
        entry.extract > (size_t(128) << 20) || !cpk.ReadEntry(entry, bytes) || !p5r_assets::ParsePak(bytes, members))
        return false;
    const auto found = p5r_assets::PakFind(members, member);
    out.assign(found.begin(), found.end());
    return !out.empty();
}
inline bool BuildFont(const EdenDsmodHostApi& host, p5r_font::Atlas& out) {
    std::vector<uint8_t> bytes;
    if (!ReadMember(host, "init.bin", "system/font/font0.fnt", bytes) ||
        !p5r_font::DecodeAtlas(bytes.data(), bytes.size(), out, GlyphIndex))
        return false;
    // This font's empty pixels are ramp step 1 (16), not 0: drop them or every cell shows as a box.
    for (size_t i = 3; i < out.rgba.size(); i += 4) if (out.rgba[i] <= 17) out.rgba[i] = 0;
    return true;
}

/// Source-over blend of one straight-alpha pixel.
inline void Blend(uint8_t* o, const uint8_t* rgb, float a) {
    const float back = o[3] / 255.0f, sum = a + back * (1 - a);
    if (sum <= 0) return;
    for (int c = 0; c < 3; ++c) o[c] = uint8_t((rgb[c] * a + o[c] * back * (1 - a)) / sum + 0.5f);
    o[3] = uint8_t(sum * 255 + 0.5f);
}
inline void Paste(Image& to, const Image& from, int x0, int y0) {
    for (int y = std::max(0, -y0); y < int(from.h) && y + y0 < int(to.h); ++y)
        for (int x = std::max(0, -x0); x < int(from.w) && x + x0 < int(to.w); ++x) {
            const uint8_t* p = &from.rgba[(size_t(y) * from.w + size_t(x)) * 4];
            Blend(&to.rgba[(size_t(y + y0) * to.w + size_t(x + x0)) * 4], p, p[3] / 255.0f);
        }
}
/// Cuts the transparent margin off.
inline void Trim(Image& img) {
    uint32_t x0 = img.w, y0 = img.h, x1 = 0, y1 = 0;
    for (uint32_t y = 0; y < img.h; ++y)
        for (uint32_t x = 0; x < img.w; ++x)
            if (img.rgba[(size_t(y) * img.w + x) * 4 + 3]) {
                x0 = std::min(x0, x); x1 = std::max(x1, x + 1); y0 = std::min(y0, y); y1 = std::max(y1, y + 1);
            }
    if (x1 <= x0) return;
    Image out{x1 - x0, y1 - y0, {}};
    out.rgba.resize(size_t(out.w) * out.h * 4);
    for (uint32_t y = 0; y < out.h; ++y)
        std::memcpy(&out.rgba[size_t(y) * out.w * 4], &img.rgba[(size_t(y + y0) * img.w + x0) * 4], size_t(out.w) * 4);
    img = std::move(out);
}

class Library {
public:
    bool Load(const EdenDsmodHostApi& host, std::string_view key, Image& out) {
        if (!key.starts_with("module:p4g:")) return false;
        key.remove_prefix(11);
        if (key == "fill") {
            out = {8, 8, std::vector<uint8_t>(8 * 8 * 4, 0xff)};
            return true;
        }
        std::scoped_lock guard{lock_};
        if (!tried_) {
            tried_ = true;
            std::vector<uint8_t> camp;
            std::vector<p5r_assets::PakEntry> members;
            if (ReadMember(host, "init_free.bin", "init/camp.arc", camp) && p5r_assets::ParsePak(camp, members)) {
                const auto sheet = p5r_assets::PakFind(members, "c_main01x2.spr");
                sheet_.assign(sheet.begin(), sheet.end());
            }
        }
        if (key.starts_with("map/")) return Map(key.substr(4), host, out);
        if (uint32_t n{}; key.starts_with("mark/") && p3p_art::Number(key.substr(5), 10, 99, n)) return Mark(host, n, out);
        if (key == "bg/home" || key == "bg/page" || key == "bg/battle") {
            Background(key.substr(3), out);
            return true;
        }
        return key.starts_with("row/") && Row(key.substr(4), out);
    }

private:
    bool Mark(const EdenDsmodHostApi& host, uint32_t n, Image& out) {
        if (marks_.empty()) ReadMember(host, "init_free.bin", "smap/i_mini_map01x2.spr", marks_);
        if (marks_.empty() || !p3p_art::SpriteImage(marks_, n, out, 2)) return false;
        return true;
    }
    bool Map(std::string_view cells, const EdenDsmodHostApi& host, Image& out) {
        const auto by = cells.find('x'), slash = cells.find('/');
        uint32_t cols{}, rows{};
        if (by == cells.npos || slash == cells.npos || by > slash || !p3p_art::Number(cells.substr(0, by), 10, 16, cols) ||
            !p3p_art::Number(cells.substr(by + 1, slash - by - 1), 10, 24, rows) || !cols || !rows) return false;
        cells.remove_prefix(slash + 1);
        if (cells.size() != size_t(cols * rows * 3)) return false;
        const int MapCols = int(cols), MapRows = int(rows);
        const MapFit fit(MapCols, MapRows);
        const int S = fit.cell, L = std::max(2, S / 18), D = S / 7, E = S / 5; // wall, door depth, door inset
        const auto digit = [&](int c, int r, int k) {
            const char d = cells[size_t((r * MapCols + c) * 3 + k)];
            return d >= 'a' ? d - 'a' + 10 : d - '0';
        };
        static constexpr uint8_t floor[3]{74, 74, 74}, wall[3]{200, 200, 200}, door[3]{255, 255, 255};
        out = {MapFit::W, MapFit::H, {}};
        out.rgba.resize(size_t(out.w) * out.h * 4);
        const auto fill = [&](int x0, int y0, int w, int h, const uint8_t* rgb) {
            for (int y = y0; y < y0 + h; ++y) for (int x = x0; x < x0 + w; ++x) Blend(&out.rgba[(size_t(y) * out.w + size_t(x)) * 4], rgb, 1);
        };
        for (int r = 0; r < MapRows; ++r)
            for (int c = 0; c < MapCols; ++c) {
                const int open = digit(c, r, 0), doors = digit(c, r, 1), x = fit.x + c * S, y = fit.y + r * S;
                if (!open) continue;
                fill(x, y, S, S, floor);
                if (!(open & 1)) fill(x, y, S, L, wall);
                if (!(open & 2)) fill(x, y, L, S, wall);
                if (!(open & 4)) fill(x, y + S - L, S, L, wall);
                if (!(open & 8)) fill(x + S - L, y, L, S, wall);
                if (doors & 1) fill(x + E, y, S - 2 * E, D, door);
                if (doors & 2) fill(x, y + E, D, S - 2 * E, door);
                if (doors & 4) fill(x + E, y + S - D, S - 2 * E, D, door);
                if (doors & 8) fill(x + S - D, y + E, D, S - 2 * E, door);
            }
        for (int r = 0; r < MapRows; ++r) // marks last: they are larger than a cell
            for (int c = 0; c < MapCols; ++c)
                if (Image sign; digit(c, r, 2) && Mark(host, digit(c, r, 2) == 2 ? 4 : 7, sign)) {
                    p3p_art::Resize(sign, uint32_t(std::clamp(S, 36, 60)));
                    Paste(out, sign, fit.x + c * S + (S - int(sign.w)) / 2, fit.y + r * S + (S - int(sign.h)) / 2);
                }
        return true;
    }
    const Image* Sprite(uint32_t n) {
        auto [it, fresh] = sprites_.try_emplace(n);
        if (fresh && p3p_art::SpriteImage(sheet_, n, it->second, 2)) {
            Trim(it->second);
            // Plain masks are stored black; the game colours them, so make them white to tint.
            auto& px = it->second.rgba;
            bool black = true;
            for (size_t i = 0; i < px.size(); i += 4) black &= !px[i + 3] || (px[i] | px[i + 1] | px[i + 2]) < 16;
            if (black) for (size_t i = 0; i < px.size(); ++i) if (i % 4 != 3) px[i] = 255;
        }
        return it->second.w ? &it->second : nullptr;
    }
    bool Row(std::string_view spec, Image& out) {
        const auto x = spec.find('x'), slash = spec.find('/');
        uint32_t w{}, h{};
        if (x == spec.npos || slash == spec.npos || x > slash || slash + 3 > spec.size() || spec[slash + 2] != '/' ||
            !p3p_art::Number(spec.substr(0, x), 10, 1240, w) || !p3p_art::Number(spec.substr(x + 1, slash - x - 1), 10, 1080, h) || !w || !h)
            return false;
        const char align = spec[slash + 1];
        spec.remove_prefix(slash + 3);
        std::vector<const Image*> parts;
        uint32_t top = 0, total = 0;
        while (!spec.empty()) {
            const auto dot = std::min(spec.find('.'), spec.size());
            uint32_t n{};
            const Image* s = p3p_art::Number(spec.substr(0, dot), 10, 9999, n) ? Sprite(n) : nullptr;
            if (!s || parts.size() > 15) return false;
            parts.push_back(s); top = std::max(top, s->h); total += s->w;
            spec.remove_prefix(std::min(dot + 1, spec.size()));
        }
        if (parts.empty()) return false;
        // One scale for the whole row, so digits keep their relative sizes; bottoms aligned.
        const float gap = float(h) * 0.07f * float(parts.size() - 1);
        const float scale = std::min(float(h) / float(top), std::max(1.0f, float(w) - gap) / float(total));
        out = {w, h, std::vector<uint8_t>(size_t(w) * h * 4)};
        const float width = float(total) * scale + gap;
        float at = align == 'r' ? float(w) - width : align == 'c' ? (float(w) - width) / 2 : 0.0f;
        const float base = (float(h) + float(top) * scale) / 2;
        for (const Image* s : parts) {
            Image part = *s;
            p3p_art::Resize(part, std::max<uint32_t>(1, uint32_t(float(s->h) * scale + 0.5f)));
            Paste(out, part, int(at + 0.5f), int(base - float(part.h) + 0.5f));
            at += float(s->w) * scale + float(h) * 0.07f;
        }
        return true;
    }
    void Background(std::string_view kind, Image& out) {
        constexpr int W = 1240, H = 1080;
        static constexpr uint8_t yellow[3]{255, 216, 0}, band[3]{255, 228, 70}, light[3]{255, 238, 130}, ink[3]{26, 26, 26}, white[3]{255, 255, 255};
        out = {W, H, std::vector<uint8_t>(size_t(W) * H * 4)};
        const auto paint = [&](auto&& distance, const uint8_t* rgb) { // distance: signed px inside the shape
            for (int y = 0; y < H; ++y)
                for (int x = 0; x < W; ++x)
                    if (const float a = std::clamp(distance(float(x) + 0.5f, float(y) + 0.5f) + 0.5f, 0.0f, 1.0f); a > 0)
                        Blend(&out.rgba[(size_t(y) * W + size_t(x)) * 4], rgb, a);
        };
        const auto pill = [&](float x0, float y0, float x1, float y1) {
            const float r = (y1 - y0) / 2;
            paint([=](float x, float y) { return r - std::hypot(x - std::clamp(x, x0 + r, x1 - r), y - (y0 + r)); }, ink);
        };
        const auto slab = [&](float top, float bottom) { // black, leaning up to the right, white upper edge
            paint([=](float x, float y) { const float s = x * 30 / W; return std::min(y - (top - 15 - s), top - s - y); }, white);
            paint([=](float x, float y) { const float s = x * 30 / W; return std::min(y - (top - s), bottom - s - y); }, ink);
        };
        paint([](float, float) { return 1.0f; }, yellow);
        struct Stripe { float x, w; const uint8_t* c; };
        for (const auto& s : {Stripe{-250, 170, band}, {60, 60, light}, {760, 230, band}, {1090, 50, light}})
            paint([&](float x, float y) { const float left = s.x + 700 * (1 - y / H); return std::min(x - left, left + s.w - x) * 0.84f; }, s.c);
        if (kind == "home") {
            if (const Image* s = Sprite(255)) { // the date dial's arc
                Image arc = *s;
                p3p_art::Resize(arc, 560);
                Paste(out, arc, W - int(std::min<uint32_t>(arc.w, 620)), -190);
            }
            pill(-100, 70, 870, 250);
            slab(440, 700);
            pill(560, 740, 1400, 860);
        } else if (kind == "page") {
            slab(150, 960);
        } else {
            slab(215, 575);
            slab(655, 1120);
        }
        if (kind != "battle") pill(-100, 965, 1340, 1065);
    }
    std::mutex lock_;
    bool tried_{};
    std::vector<uint8_t> sheet_, marks_;
    std::map<uint32_t, Image> sprites_;
};
} // namespace p4g_art

// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Persona 4 Golden's own font and menu art, read from the player's romfs (asset-free package):
//   data_e.cpk -> init.bin      -> system/font/font0.fnt          the lettering ("module:p4g_font")
//   data_e.cpk -> init_free.bin -> init/camp.arc -> c_main01x2.spr  the menu sheet
// Picture keys:
//   module:p4g:fill                      white, tinted by the manifest
//   module:p4g:bg/<menu|title|film>  1240x1080 page background; menu is the pause menu's
//   module:p4g:lines/<n>, eq/<0,1>       what moves on it: the coloured lines, n quarters of a pixel to the right, and an equaliser's top and other blocks
//   module:p4g:stripe/<base|wave|shade>  the pause menu's wide stripe where it leaves the top screen: what stands still, the
//                                        wave that runs up in it, and the dark that comes and goes over the wave
//   module:p4g:persona/<id>/<w>x<h>      a Persona's picture (data.cpk -> card/persona)
//   module:p4g:rush/<slot>of<n>/<id><S|W>  one member's panel of the All-Out Attack (data.cpk -> battle/cutin), summer or winter clothes
//   module:p4g:fg/<home|page|battle|orders|load|idle>  the dark areas over that background
//   module:p4g:bg/calendar, sky/<a>.<b>.<lit>, month/<n>  the change of day: its sheet, one day's weather
//   module:p4g:run/<n>, tv/<n>           loading screen: the running Teddie, the television with noise
//   module:p4g:map/<cols>x<rows>/<cells>  dungeon floor, 3 hex digits a cell (sides open, doors, mark)
//   module:p4g:mark/<n>                 sprite n of the game's own dungeon map sheet
//   module:p4g:card/<w>x<h>              raised panel to tint, 12 px larger on every side; pill/<w>x<h> flat, with round ends
//   module:p4g:sweep/<i|o><n>           the stripes of the pause menu n frames into coming in, or into going out
//   module:p4g:static/<band|grain>       a skipped scene's static (init_free.bin -> init/camp.arc -> event_skip.spr)
//   module:p4g:face/<who_expression_clothes>  a portrait the game has open, copied out of its memory (Keep)
//   module:p4g:next                      the message window's ring, "press to go on"
//   module:p4g:tunnel/<n>               frame n of the tunnel into a dungeon with its coloured edges, 9 the light before them (white, to tint)
//   module:p4g:disc                      to tint: a disc, radius 600
//   module:p4g:iris                      to tint: the lower edge of a round hole, radius 1200, centre 732 px above the picture
//   module:p4g:row/<w>x<h>/<l|c|r|e>/<n.n.n>  sheet sprites side by side in a w x h picture; from 1000
//                                        on they are the title screen's (data_e.cpk -> title/title.bin)
#include <bit>
#include <array>
#include <ranges>
#include "p3p_art.h"
#include "p5r_font.h"
#include <map>

namespace p4g_art {
using p3p_art::Image;
/// Where a part of the floor, `cols` x `rows` cells, lies in the 560x792 map picture.
struct MapFit {
    static constexpr int W = 560, H = 770;
    int cell, x, y;
    MapFit(int cols, int rows) : cell(std::min({84, W / cols, H / rows})), x((W - cell * cols) / 2), y((H - cell * rows) / 2) {}
};

/// Px here for one of the top screen's, 1280 wide, on the Thor.
constexpr float Zoom = 1.713f;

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
/// Redraws the font with letters `cap` pixels high, the size conversations use here: the host only ever picks the nearest
/// pixel, so any other size comes out ragged. The game's own measures go in with it: a letter moves on by half its
/// width in the 64 pixel cell, rounded down, and a space by 14 of those units. Empty pixels are ramp step 1 of 15, not 0,
/// and the last step is 240: stretched to the full range, or every cell shows as a box and white comes out grey.
inline void Fit(p5r_font::Atlas& font, uint32_t cap) {
    const float scale = float(cap) / float(font.line_height);
    p5r_font::Atlas out;
    const uint32_t rows = uint32_t(font.glyphs.size() + p5r_font::AtlasColumns - 1) / p5r_font::AtlasColumns, cell = font.width / p5r_font::AtlasColumns;
    const uint32_t size = uint32_t(std::ceil(float(cell) * scale)) + 1;
    out.width = size * p5r_font::AtlasColumns; out.height = size * rows; out.line_height = cap;
    out.rgba.assign(size_t(out.width) * out.height * 4, 255);
    for (size_t i = 3; i < out.rgba.size(); i += 4) out.rgba[i] = 0;
    for (size_t i = 0; i < font.glyphs.size(); ++i) {
        const p5r_font::Glyph& from = font.glyphs[i];
        p5r_font::Glyph to = from;
        to.advance = uint16_t(std::lround(float(i == 0 ? 28 : from.w / 2 * 2) * scale));
        to.x = uint16_t(i % p5r_font::AtlasColumns * size); to.y = uint16_t(i / p5r_font::AtlasColumns * size);
        to.w = from.w ? uint16_t(std::ceil(float(from.w) * scale)) : uint16_t(0); to.h = from.w ? uint16_t(size) : uint16_t(0);
        to.bearing_y = int16_t(std::lround(float(from.bearing_y) * scale));
        const float down = float(from.bearing_y) - float(to.bearing_y) / scale; // the baseline stays on a whole pixel
        const auto ink = [&](int x, int y) {
            if (x < 0 || y < 0 || x >= int(from.w) || y >= int(from.h)) return 0.0f;
            return std::max(0.0f, (float(font.rgba[(size_t(from.y + y) * font.width + from.x + size_t(x)) * 4 + 3]) - 16) / 224);
        };
        for (uint32_t y = 0; y < to.h; ++y)
            for (uint32_t x = 0; x < to.w; ++x) { // the average of what the pixel covers
                const float x0 = float(x) / scale, x1 = float(x + 1) / scale, y0 = float(y) / scale + down, y1 = float(y + 1) / scale + down;
                float sum = 0;
                for (int v = int(std::floor(y0)); float(v) < y1; ++v)
                    for (int u = int(x0); float(u) < x1; ++u)
                        sum += ink(u, v) * (std::min(x1, float(u + 1)) - std::max(x0, float(u))) * (std::min(y1, float(v + 1)) - std::max(y0, float(v)));
                out.rgba[(size_t(to.y + y) * out.width + to.x + x) * 4 + 3] = uint8_t(std::lround(255 * std::min(1.0f, sum * scale * scale)));
            }
        out.glyphs.push_back(to);
    }
    font = std::move(out);
}
inline bool BuildFont(const EdenDsmodHostApi& host, p5r_font::Atlas& out) {
    std::vector<uint8_t> bytes;
    if (!ReadMember(host, "init.bin", "system/font/font0.fnt", bytes) ||
        !p5r_font::DecodeAtlas(bytes.data(), bytes.size(), out, GlyphIndex))
        return false;
    Fit(out, 35);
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

/// How far down a portrait's picture goes, of 1024: the game hides its cut-off edge behind the message window.
inline int Feet(const Image& img) {
    uint32_t y = img.h;
    while (y && std::ranges::none_of(std::views::iota(0u, img.w), [&](uint32_t x) { return img.rgba[(size_t(y - 1) * img.w + x) * 4 + 3] > 128; })) --y;
    return img.h ? int(y * 1024 / img.h) : 0;
}

/// The yellow of the game's menus, turning orange in the upper right corner.
inline std::array<uint8_t, 3> Yellow(float x, float y) {
    const float t = std::clamp(1.18f - std::hypot(1240 - x, y - 90) / 620, 0.0f, 1.0f);
    return {255, uint8_t(244.5f - 66 * t), uint8_t(36.5f - 29 * t)};
}
/// The moves of the game's stripes, from its own table (linex2.dat: 43 of 0x650 bytes from 0x65C on, 24 stripes of 0x40 and then the move's settings).
struct Moves {
    std::vector<uint8_t> table;
    static constexpr int ArrowWide = 1017;
    static float Across(float x) { return (x * 4 / 3 - 285) * Zoom + 12; } // from one of the 960 of the top screen to this one, straight below
    /// Where the page's edge stands `at` into a move, on this screen, and which way it goes with which of the four arrows; no arrow: 0.
    struct Front { int arrow{}, way{}; float x{}; };
    Front Ahead(int move, float at) const {
        if (!Known(move)) return {};
        const int arrow = Word(move, 0x60E), ground = Word(move, 0x60A);
        return arrow >= 1 && arrow <= 4 && (ground == 2 || ground == 3) ? Front{arrow, ground == 2 ? -1 : 1, Across(Edge(move, at, ground))} : Front{};
    }
    /// A page of the pause menu coming or going, `half` frames into it: clear where the game's page already has the screen, the bare menu elsewhere, the stripes over both.
    bool Way(uint32_t set, uint32_t half, Image& out) const {
        const int move = int(set);
        if (!Known(move)) return false;
        const float now = float(half) / 2, part = std::min(1.0f, now / Read<float>(Place(move) + 0x604)), grown = part * (2 - part);
        const int ground = Word(move, 0x60A), arrow = Word(move, 0x60E);
        const bool flat = Word(move, 0x608) != 0;
        std::vector<std::pair<int, Stroke>> strokes;
        for (int i = 0; i < 24; ++i) if (const Stroke s = At(move, i, now); s.width > 0 && s.moves && s.alpha > 0) strokes.emplace_back(i, s);
        const float edge = ground == 10 ? Edge(move, now, ground) * 2 : Across(Edge(move, now, ground));
        // Left, top, right and bottom of the page, and how much of it there is.
        float box[4]{0, 0, 1240, 1080}, there = 1;
        const auto middle = [&](float wide, float high) { box[0] = 620 - 620 * wide; box[2] = 620 + 620 * wide; box[1] = 540 - 540 * high; box[3] = 540 + 540 * high; };
        if (ground == 2 || ground == 8) box[0] = edge;
        else if (ground == 3 || ground == 7) box[2] = edge;
        else if (ground == 10) box[1] = edge;
        else if (ground == 14) there = std::max(0.0f, 2 * part - 1); // the top screen is still covered before, by a fade of its own
        else if (ground == 16 || ground == 17) { const float g = ground == 16 ? grown : 1 - grown; middle(g, g); }
        else if (ground == 12 || ground == 13) { there = ground == 12 ? grown : 1 - grown; middle(1, there); }
        const int W = strokes.empty() ? 310 : 620, H = 270, step = 1240 / W; // 64 MiB of pictures is all the runtime keeps
        out = {uint32_t(W), uint32_t(H), std::vector<uint8_t>(size_t(W) * size_t(H) * 4)};
        for (int y = 0; y < H; ++y) {
            const float row = (float(y) + 0.5f) * 4, tip = arrow ? Tip * Zoom * 4 / 3 * (1 - std::abs(row / 540 - 1)) : 0;
            const float left = box[0] - (ground == 2 ? tip : 0), right = box[2] + (ground == 3 ? tip : 0), tall = std::clamp(std::min(row - box[1], box[3] - row) / 4 + 0.5f, 0.0f, 1.0f);
            for (int x = 0; x < W; ++x) {
                const float at = (float(x) + 0.5f) * float(step), wide = std::clamp(std::min(left <= 0 ? 1.0f : (at - left) / float(step) + 0.5f, right >= 1240 ? 1.0f : (right - at) / float(step) + 0.5f), 0.0f, 1.0f);
                uint8_t* o = &out.rgba[(size_t(y) * size_t(W) + size_t(x)) * 4];
                std::ranges::copy(Yellow(at, row), o);
                o[3] = uint8_t(std::lround(255 * (1 - there * wide * tall)));
            }
        }
        const int along = flat ? W : H, across = flat ? H : W;
        const float scale = flat ? 0.5f : Zoom * 4 / 3 / 2;
        for (const auto& [i, s] : strokes) {
            const size_t p = Place(move) + size_t(i) * 0x40;
            const uint8_t *dark = &table[0x10 + size_t(Read<uint16_t>(p + 0x1C)) % 370 * 4], *bright = &table[0x10 + size_t(Read<uint16_t>(p + 0x1E)) % 370 * 4];
            const float start = flat ? s.y * 2 / 4 : Across(s.x) / 2, first = Read<float>(p + 0x38), last = Read<float>(p + 0x3C);
            for (int a = 0; a < along; ++a) {
                const float v = (float(a) + 0.5f) / float(along), round = std::sqrt(1 - (2 * v - 1) * (2 * v - 1)), light = std::pow(round, 1.15f);
                const float off = v < first ? 1 - std::sqrt(v / first) : last > 0 && v > last ? 1 - std::sqrt((1 - v) / (1 - last)) : 0;
                const float x0 = start + s.bend * scale * off * off, x1 = x0 + s.width * scale;
                uint8_t rgb[3];
                for (int c = 0; c < 3; ++c) rgb[c] = uint8_t(std::lround(float(dark[c]) * (1 - light) + float(bright[c]) * light));
                for (int x = std::max(0, int(std::floor(x0))); x < std::min(across, int(std::ceil(x1))); ++x)
                    Blend(&out.rgba[(flat ? size_t(x) * size_t(W) + size_t(a) : size_t(a) * size_t(W) + size_t(x)) * 4], rgb, s.alpha * std::clamp(std::min(float(x) + 1 - x0, x1 - float(x)), 0.0f, 1.0f));
            }
        }
        return true;
    }
    /// One of the four coloured bands of the arrow ahead of a page (0x119100), a third as large; `way` 0 to the left, 1 to the right.
    bool Arrow(uint32_t kind, uint32_t band, uint32_t way, Image& out) const {
        if (!Known(1) || kind < 1 || kind > 4 || band < 1 || band > 4 || way > 1) return false;
        const size_t p = 0x115DC + size_t(kind) * 0x2C;
        const auto length = [&](size_t k) { return Read<float>(p + 8 + k * 8); };
        float from = 30 + length(0);
        for (uint32_t k = 1; k < band; ++k) from += length(k);
        const uint8_t* rgb = &table[0x5E8 + size_t(Read<uint32_t>(p + 4 + band * 8) % 25) * 4];
        constexpr int W = ArrowWide / 3, H = 360;
        constexpr float Px = Zoom * 4 / 9;
        out = {W, H, std::vector<uint8_t>(size_t(W) * H * 4)};
        for (int y = 0; y < H; ++y) {
            const float a = (from + Tip * (1 - std::abs((float(y) + 0.5f) / (H / 2) - 1))) * Px, b = a + length(band) * Px;
            for (int x = 0; x < W; ++x)
                if (const float c = std::clamp(std::min(float(x) + 1 - a, b - float(x)), 0.0f, 1.0f); c > 0) Blend(&out.rgba[(size_t(y) * W + size_t(way ? x : W - 1 - x)) * 4], rgb, c);
        }
        return true;
    }
private:
    struct Stroke { float x, y, width, alpha, bend; bool moves; };
    static constexpr float Tip = 175; // of the arrow, at the slope the top screen has it
    bool Known(int move) const {
        return move > 0 && move < 43 && table.size() >= 0x117C8;
    }
    template <class T> T Read(size_t at) const { T v; std::memcpy(&v, &table[at], sizeof v); return v; }
    static size_t Place(int move) { return 0x65C + size_t(move) * 0x650; }
    int Word(int move, size_t at) const { return Read<int16_t>(Place(move) + at); }
    /// One stripe `at` into a move, by the game's formulas (0x113EE0).
    Stroke At(int move, int i, float at) const {
        const size_t p = Place(move) + size_t(i) * 0x40;
        const auto f = [&](size_t o) { return Read<float>(p + o); };
        const float span = Read<float>(Place(move) + 0x604), from = span * f(0x24), to = span * f(0x28);
        const float u = to > from ? std::clamp((at - from) / (to - from), 0.0f, 1.0f) : float(at >= to);
        const auto ease = [](float v) { return v * (2 - v); };
        const float way = u < 0.8f ? ease(u / 0.8f) : 1, half = u < 0.5f ? ease(2 * u) : ease(2 * u - 1);
        const float bent = u < 0.5f ? half : u < 0.8f ? 1 - 1.2f * ease((u - 0.5f) / 0.3f) : 0.2f * ease((u - 0.8f) / 0.2f) - 0.2f;
        const auto mix = [](float a, float b, float t) { return a + (b - a) * t; };
        const float dx = f(8) - f(0), dy = f(12) - f(4), turn = dx != 0 ? dx : dy;
        return {mix(f(0), f(8), way), mix(f(4), f(12), way), u < 0.5f ? mix(f(0x10), f(0x14), half) : mix(f(0x14), f(0x18), half), mix(table[p + 0x20], table[p + 0x21], way) / 255,
                f(0x30) * bent * (turn > 0 ? -1.0f : 1.0f), u > 0 && turn != 0};
    }
    /// The page's edge: the foremost stripe, or for those that go right the last one's far side.
    float Edge(int move, float at, int ground) const {
        const bool low = ground == 2 || ground == 8 || ground == 10;
        float edge = low ? 960 : 0;
        for (int i = 0; i < 24; ++i)
            if (const Stroke s = At(move, i, at); s.width > 0 && table[Place(move) + size_t(i) * 0x40 + 0x21])
                edge = ground == 10 ? std::min(edge, s.y) : low ? std::min(edge, s.x) : std::max(edge, s.x + s.width);
        return std::clamp(edge, 0.0f, 960.0f);
    }
};

class Library {
public:
    /// Remembers a portrait for the page to ask for; the game drops its own copy after the conversation.
    bool Has(const std::string& id) { std::scoped_lock guard{faces_lock_}; return std::ranges::any_of(faces_, [&](const auto& f) { return f.first == id; }); }
    void Keep(std::string id, Image face) {
        std::scoped_lock guard{faces_lock_};
        if (faces_.size() >= 12) faces_.erase(faces_.begin()); // six portraits of 4 MB and their closed eyes
        faces_.emplace_back(std::move(id), std::move(face));
    }
    bool Load(const EdenDsmodHostApi& host, std::string_view key, Image& out) {
        if (!key.starts_with("module:p4g:")) return false;
        key.remove_prefix(11);
        if (key == "fill") {
            out = {8, 8, std::vector<uint8_t>(8 * 8 * 4, 0xff)};
            return true;
        }
        if (key.starts_with("face/")) {
            std::scoped_lock guard{faces_lock_};
            for (const auto& [id, face] : faces_) if (id == key.substr(5)) { out = face; return true; }
            return false;
        }
        std::scoped_lock guard{lock_};
        host_ = &host;
        if (!tried_) {
            tried_ = true;
            std::vector<uint8_t> camp;
            std::vector<p5r_assets::PakEntry> members;
            if (ReadMember(host, "init_free.bin", "init/camp.arc", camp) && p5r_assets::ParsePak(camp, members)) {
                const auto sheet = p5r_assets::PakFind(members, "c_main01x2.spr");
                sheet_.assign(sheet.begin(), sheet.end());
            }
        }
        if (key.starts_with("card/")) return Card(key.substr(5), false, out);
        if (key.starts_with("pill/")) return Card(key.substr(5), true, out);
        if (key.starts_with("map/")) return Map(key.substr(4), host, out);
        if (uint32_t n{}; key.starts_with("mark/") && p3p_art::Number(key.substr(5), 10, 99, n)) return Mark(host, n, out);
        if (uint32_t n{}; key.starts_with("run/") && p3p_art::Number(key.substr(4), 10, 11, n)) return Runner(host, n, out);
        if (uint32_t n{}; key.starts_with("tv/") && p3p_art::Number(key.substr(3), 10, 3, n)) return Television(host, n, out);
        if (title_.empty() && key.starts_with("row/") && key.substr(key.rfind('/') + 1).starts_with("10"))
            ReadMember(host, "title/title.bin", "p4g_menu01spr.spr", title_);
        if (listings_.empty() && key.starts_with("row/") && key.substr(key.rfind('/') + 1).starts_with("20")) listings_ = Nested(host, Tv, "tv_listings01spr.spr");
        if (key == "bg/menu") { Menu(out); return true; }
        if (key == "bg/calendar") { CalendarSheet(out); return true; }
        if (uint32_t n{}; key.starts_with("month/") && p3p_art::Number(key.substr(6), 10, 12, n) && n) return Month(n, out);
        if (key.starts_with("sky/")) return Sky(key.substr(4), out);
        if (key == "static/band" || key == "static/grain") return Tape(host, key == "static/band" ? 2 : 3, out);
        if (uint32_t n{}; key.starts_with("next/") && p3p_art::Number(key.substr(5), 10, 8, n)) { Next(n, out); return true; }
        if (uint32_t n{}; key.starts_with("say/") && p3p_art::Number(key.substr(4), 10, 17, n)) { Window(n, out); return true; }
        if (key == "iris") { Iris(out); return true; }
        if (key == "dash") { Dash(out); return true; }
        if (key == "cut") { Cut(out); return true; }
        if (uint32_t n{}; key.starts_with("ring/") && p3p_art::Number(key.substr(5), 10, 5, n)) return Ring(host, n, out);
        if (key == "disc") { Disc(out); return true; }
        if (key == "town/arc") { Arc(out); return true; }
        if (uint32_t n{}; key.starts_with("lines/") && p3p_art::Number(key.substr(6), 10, 3, n)) { Lines(float(n) / 4, out); return true; }
        if (key == "eq/0" || key == "eq/1") return Equaliser(key == "eq/0", out);
        if (uint32_t n{}; (key.starts_with("sweep/i") || key.starts_with("sweep/o")) && p3p_art::Number(key.substr(7), 10, 20, n)) return Sweep(key[6] == 'o', n, out);
        if ((key.starts_with("way/") || key.starts_with("arrow/")) && moves_.table.empty()) moves_.table = Nested(host, "init/line.arc", "linex2.dat");
        if (key.starts_with("way/")) {
            const auto slash = key.find('/', 4);
            uint32_t move{}, half{};
            return slash != key.npos && p3p_art::Number(key.substr(4, slash - 4), 10, 42, move) && p3p_art::Number(key.substr(slash + 1), 10, 60, half) && moves_.Way(move, half, out);
        }
        if (uint32_t n{}; key.starts_with("arrow/") && p3p_art::Number(key.substr(6), 10, 599, n)) return moves_.Arrow(n / 100, n / 10 % 10, n % 10, out);
        if (uint32_t n{}; (key.starts_with("fan/0/") || key.starts_with("fan/1/")) && p3p_art::Number(key.substr(6), 10, 11, n)) return Fan(n, key[4] == '1', out);
        if (key.starts_with("stripe/")) return Stripe(key.substr(7), out);
        if (key.starts_with("persona/")) return Persona(host, key.substr(8), out);
        if (key.starts_with("rush/")) return Rush(host, key.substr(5), out);
        if (key == "bg/armory" || key == "bg/pharmacy" || key == "bg/books" || key == "bg/market" || key == "bg/trade" || key == "bg/costume" || key == "bg/velvet") { Shopfront(key.substr(3), out); return true; }
        if (key == "bg/title" || key == "fg/load" || key == "bg/film" || key == "fg/idle") {
            Scenery(key.substr(3), out);
            return true;
        }
        if (key == "fg/home" || key == "fg/page" || key == "fg/battle" || key == "fg/orders") {
            Background(key.substr(3), out);
            return true;
        }
        return key.starts_with("row/") && Row(key.substr(4), out);
    }

private:
    std::mutex faces_lock_;
    std::vector<std::pair<std::string, Image>> faces_;
    static constexpr const char* Tv = "user_community/userCommunity.arc"; // the TV Listings screen
    /// A file out of an archive inside init_free.bin.
    static std::vector<uint8_t> Nested(const EdenDsmodHostApi& host, const char* archive, const std::string& name) {
        std::vector<uint8_t> arc;
        std::vector<p5r_assets::PakEntry> members;
        if (!ReadMember(host, "init_free.bin", archive, arc) || !p5r_assets::ParsePak(arc, members)) return {};
        const auto found = p5r_assets::PakFind(members, name);
        return {found.begin(), found.end()};
    }
    const Image* Texture(const EdenDsmodHostApi& host, const char* archive, const std::string& name) {
        auto [it, fresh] = textures_.try_emplace(name);
        if (fresh)
            if (const auto tmx = Nested(host, archive, name); !tmx.empty()) p3p_art::DecodeTmx(tmx, 0, it->second);
        return it->second.w ? &it->second : nullptr;
    }
    const Image* LoadingArt(const EdenDsmodHostApi& host, const std::string& name) { return Texture(host, "init/loading.arc", name); }
    /// Cuts w x h pixels out of a picture.
    static Image Crop(const Image& from, uint32_t x, uint32_t y, uint32_t w, uint32_t h) {
        Image out{w, h, std::vector<uint8_t>(size_t(w) * h * 4)};
        for (uint32_t r = 0; r < h; ++r) std::memcpy(&out.rgba[size_t(r) * w * 4], &from.rgba[(size_t(y + r) * from.w + x) * 4], size_t(w) * 4);
        return out;
    }
    /// The pause menu's yellow, turning orange in the upper right corner.
    static void Menu(Image& out) {
        constexpr int W = 1240, H = 1080;
        out = {W, H, std::vector<uint8_t>(size_t(W) * H * 4, 0xff)};
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x) std::ranges::copy(Yellow(float(x), float(y)), &out.rgba[(size_t(y) * W + size_t(x)) * 4]);
    }
    /// The black sheet and yellow column of the game's change of day.
    static void CalendarSheet(Image& out) {
        constexpr int W = 1240, H = 1080;
        out = {W, H, std::vector<uint8_t>(size_t(W) * H * 4, 0xff)};
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x) {
                uint8_t* o = &out.rgba[(size_t(y) * W + size_t(x)) * 4];
                if (x >= 40 && x < 320) { o[1] = uint8_t(252 - 54 * y / H); o[2] = 0; continue; }
                o[0] = o[1] = o[2] = uint8_t(34 * std::clamp(1.2f - std::hypot(float(x) - 300, float(y)) / 620, 0.0f, 1.0f));
            }
    }
    static bool Tape(const EdenDsmodHostApi& host, size_t texture, Image& out) {
        std::vector<size_t> textures;
        std::vector<p3p_art::Sprite> sprites;
        const auto sheet = Nested(host, "init/camp.arc", "event_skip.spr");
        return p3p_art::ParseSpr(sheet, textures, sprites) && texture < textures.size() && p3p_art::DecodeTmx(sheet, textures[texture], out);
    }
    /// The ring of a message that waits for a button, by the game's frame: 0 to 5 it turns in, 5 it rests, 6 to 8 it turns away.
    static void Next(uint32_t n, Image& out) {
        static constexpr int Turn[9]{-131, -87, -52, -28, -12, 0, 94, 181, 256}, Shown[9]{20, 39, 56, 71, 84, 100, 74, 50, 29};
        constexpr int Size = 62;
        const float angle = float(Turn[n]) * 3.14159265f / 180, cos = std::cos(angle), sin = std::sin(angle);
        out = {Size, Size, std::vector<uint8_t>(Size * Size * 4)};
        for (int y = 0; y < Size; ++y)
            for (int x = 0; x < Size; ++x) {
                const float px = float(x) + 0.5f - Size / 2, py = float(y) + 0.5f - Size / 2, r = std::hypot(px, py);
                const float dx = px * cos + py * sin, dy = py * cos - px * sin;
                const float gap = dy > 0 ? 9.8f - std::abs(dx) : -9.0f; // the ring is open at the bottom
                const float in = std::max(14.6f - r, std::min(2.45f - std::abs(r - 26.8f), -gap));
                uint8_t* o = &out.rgba[size_t(y * Size + x) * 4];
                o[0] = 255; o[1] = 162; o[2] = 0; o[3] = uint8_t(2.55f * float(Shown[n]) * std::clamp(in + 0.5f, 0.0f, 1.0f));
            }
    }
    /// The message window as the game's own frames have it: 0 to 9 its three sheets rise and turn into place, 9 it stands,
    /// 11 to 17 they fade one after the other. Measured in the top screen's 1280x720 (rows from 400 on), drawn 1.22 times
    /// as high here so that the lettering stays readable. The moving frames, on for a sixtieth of a second each, are half
    /// the size: all of them have to stay in the host's 64 MB of pictures along with the portraits. What lies outside is clear: the portrait stands behind it.
    static void Window(uint32_t n, Image& out) {
        constexpr int W = 1240, Base = 324, H = Base + 12; // Base: where the top screen would end
        constexpr float Wide = W / 1280.0f, High = 1.22f;
        struct Rgb { float r, g, b; };
        struct Edge { float x0, y0, x1, y1; float at(float x) const { return y0 + (y1 - y0) * (x - x0) / (x1 - x0); } };
        static constexpr float Tops[10][6]{ // the upper edges of yellow at x = 110 and 1200, orange at 70 and 1200, brown at 60 and 1220
            {279, 280, 309, 290, 359, 293}, {226, 233, 253, 251, 313, 261}, {180, 196, 203, 218, 273, 233}, {137, 169, 162, 192, 237, 209}, {99, 151, 126, 169, 207, 187},
            {67, 145, 99, 155, 183, 171}, {61, 146, 81, 146, 165, 157}, {61, 146, 77, 144, 151, 148}, {61, 146, 77, 144, 143, 143}, {61, 146, 77, 144, 141, 141}};
        static constexpr float Fades[8][3]{{1, 1, 1}, {0.36f, 1, 1}, {0.13f, 1, 1}, {0.05f, 0.37f, 1}, {0.02f, 0.14f, 1}, {0, 0.05f, 0.5f}, {0, 0.02f, 0.17f}, {0, 0, 0.05f}};
        const float* top = Tops[std::min(n, 9u)];
        const float* fade = Fades[n > 10 ? n - 10 : 0];
        const float turned = std::min(float(n) / 6, 1.0f);
        const auto lerp = [&](float a, float b) { return a + (b - a) * turned; };
        const int step = n == 9 ? 1 : 2;
        out = {uint32_t(W / step), uint32_t(H / step), std::vector<uint8_t>(size_t(W / step) * (H / step) * 4)};
        const auto sheet = [&](const Edge& edge, float left, float right, float low_left, float low_right, float bottom, float round, float alpha, auto&& paint) {
            std::array<std::array<float, 2>, 4> p{{{left, edge.at(left)}, {right, edge.at(right)}, {low_right, bottom}, {low_left, bottom}}}; // clockwise
            if (alpha <= 0) return;
            for (auto& [x, y] : p) { x *= Wide; y = float(Base) - (320 - y) * High; }
            for (int y = 0; y < H / step; ++y)
                for (int x = 0; x < W / step; ++x) {
                    const float px = (float(x) + 0.5f) * step, py = (float(y) + 0.5f) * step;
                    float a = 1e9f, b = 1e9f; // how far inside the two nearest edges
                    for (size_t i = 0; i < 4; ++i) {
                        const auto s = p[i], e = p[(i + 1) % 4];
                        const float dx = e[0] - s[0], dy = e[1] - s[1], d = (dx * (py - s[1]) - dy * (px - s[0])) / std::hypot(dx, dy);
                        if (d < a) { b = a; a = d; } else b = std::min(b, d);
                    }
                    if (b < round && a > -step) a = round - std::hypot(round - a, round - b);
                    a /= step;
                    if (a <= -0.5f) continue;
                    const Rgb c = paint(px / Wide, 320 - (float(Base) - py) / High);
                    const uint8_t rgb[3]{uint8_t(c.r + 0.5f), uint8_t(c.g + 0.5f), uint8_t(c.b + 0.5f)};
                    Blend(&out.rgba[(size_t(y) * out.w + size_t(x)) * 4], rgb, std::min(1.0f, a + 0.5f) * alpha);
                }
        };
        sheet({110, top[0], 1200, top[1]}, lerp(93, 99), lerp(1264, 1268), 93, lerp(1264, 1255), 322, 4, fade[0], [](float, float) { return Rgb{255, 245, 37}; });
        sheet({70, top[2], 1200, top[3]}, lerp(47, 51), lerp(1256, 1263), 47, lerp(1256, 1251), 317, 4, fade[1],
              [](float x, float) { return Rgb{255, 182.6f - 0.0768f * x, std::max(0.0f, 24 - 0.028f * x)}; });
        sheet({60, top[4], 1220, top[5]}, 30, 1248, 30, 1248, 313 + std::max(0.0f, top[5] - 141) , 6, fade[2], [&](float x, float y) {
            const float t = std::min(1.0f, std::hypot((x - 640) / 610, (y - 86 - (top[4] + top[5]) / 2) / 566));
            return Rgb{149 - 59 * t, 127 - 51 * t, 82 - 36 * t};
        });
    }
public:
    /// 1152x816, four pixels to a unit of the game's 544 lines, the shape's own centre in the middle.
    using Corner = std::array<float, 2>;
    static Image Sheet() { return {1152, 816, std::vector<uint8_t>(size_t(1152) * 816 * 4)}; }
    static void Triangle(Image& out, Corner a, Corner b, Corner c, const uint8_t (&rgb)[3]) {
        const auto side = [](Corner p, Corner q, float x, float y) { return (q[0] - p[0]) * (y - p[1]) - (q[1] - p[1]) * (x - p[0]); };
        if (side(a, b, c[0], c[1]) < 0) std::swap(b, c);
        const int x0 = std::max(0, int(std::min({a[0], b[0], c[0]}))), x1 = std::min(int(out.w) - 1, int(std::max({a[0], b[0], c[0]})));
        const int y0 = std::max(0, int(std::min({a[1], b[1], c[1]}))), y1 = std::min(int(out.h) - 1, int(std::max({a[1], b[1], c[1]})));
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                const float px = float(x) + 0.5f, py = float(y) + 0.5f;
                if (side(a, b, px, py) < 0 || side(b, c, px, py) < 0 || side(c, a, px, py) < 0) continue;
                auto* to = &out.rgba[(size_t(y) * out.w + size_t(x)) * 4];
                std::copy_n(rgb, 3, to); to[3] = 255;
            }
    }
    /// The lower part of one of the six outlines around the title's logo, white: 5 px to a line of the game's 544, the logo's middle 910 px from the
    /// left and 175 px above the picture. Shapes of coloured corners and triangles, title.plg.
    static bool Ring(const EdenDsmodHostApi& host, uint32_t n, Image& out) {
        std::vector<uint8_t> plg;
        if (!ReadMember(host, "title/title.bin", "title.plg", plg) || plg.size() < 0x1C) return false;
        const auto u = [&](size_t at) -> uint32_t { return at + 2 <= plg.size() ? plg[at] | plg[at + 1] << 8 : 0; };
        const auto u4 = [&](size_t at) { return u(at) | u(at + 2) << 16; };
        if (n >= u(0x14)) return false;
        size_t points = u4(0xC), corners = u4(0x10);
        const size_t shape = u4(8) + n * 0x30;
        for (size_t at = u4(8); at < shape; at += 0x30) { points += size_t(u(at + 8)) * 16; corners += size_t(u(at + 10)) * 2; }
        constexpr uint32_t W = 1820, H = 580; constexpr float Px = 10; // drawn at twice the size for smooth edges
        Image big{W * 2, H * 2, std::vector<uint8_t>(size_t(W) * H * 16)};
        const auto at = [&](uint32_t i) -> Corner { return {W + Px * std::bit_cast<float>(u4(points + i * 16 + 4)), Px * std::bit_cast<float>(u4(points + i * 16 + 8)) - 350}; };
        for (uint32_t i = 0; i + 2 < u(shape + 10); i += 3) Triangle(big, at(u(corners + i * 2)), at(u(corners + i * 2 + 2)), at(u(corners + i * 2 + 4)), {255, 255, 255});
        out = {W, H, std::vector<uint8_t>(size_t(W) * H * 4, 255)};
        for (size_t y = 0; y < H; ++y)
            for (size_t x = 0; x < W; ++x) {
                const uint8_t* a = &big.rgba[(y * 2 * W * 2 + x * 2) * 4 + 3];
                out.rgba[(y * W + x) * 4 + 3] = uint8_t((a[0] + a[4] + a[W * 8] + a[W * 8 + 4]) / 4);
            }
        return true;
    }
    static Image TunnelFrame(const std::vector<int16_t>& points, const std::vector<uint16_t>& corners) {
        static constexpr struct { float angle; uint8_t rgb[3]; } Layers[]{{4, {0x48, 0xBF, 0x76}}, {2, {0xBF, 0x83, 0x48}}, {-2, {0x48, 0x48, 0xBF}}, {0, {41, 41, 41}}}; // the game's order
        Image out = Sheet();
        for (const auto& layer : Layers) {
            const float turn = layer.angle * 0.01745329f, cos = std::cos(turn), sin = std::sin(turn);
            const auto at = [&](uint16_t i) -> Corner {
                const float x = (points[i * 2u] * 200 / 4096.0f - 104) * 3.2f, y = (points[i * 2u + 1] * 200 / 4096.0f - 90) * 4;
                return {576 + x * cos - y * sin, 408 + x * sin + y * cos};
            };
            for (size_t i = 0; i + 2 < corners.size(); i += 3) Triangle(out, at(corners[i]), at(corners[i + 1]), at(corners[i + 2]), layer.rgb);
        }
        return out;
    }
    static Image TunnelLight(const std::array<float, 86>& p) {
        Image out = Sheet();
        const auto at = [&](size_t i) -> Corner { return {576 + (p[i * 2] - 292) * 2.4f, 408 + (p[i * 2 + 1] - 200) * 2.4286f}; };
        for (size_t i = 1; i + 1 < 43; ++i) Triangle(out, at(0), at(i), at(i + 1), {255, 255, 255});
        return out;
    }
private:
    /// The round edge of the game's town map, black inside.
    static void Arc(Image& out) {
        out = {432, 1080, std::vector<uint8_t>(size_t(432) * 1080 * 4)};
        struct Ring { float to; uint8_t rgb[3]; };
        static constexpr Ring rings[]{{616, {45, 45, 45}}, {628, {255, 255, 255}}, {645, {255, 16, 0}}, {680, {255, 255, 33}}};
        for (int y = 0; y < 1080; ++y)
            for (int x = 0; x < 432; ++x) {
                const float d = std::hypot(float(x) + 250.5f, float(y) - 539.5f);
                uint8_t* o = &out.rgba[(size_t(y) * 432 + size_t(x)) * 4];
                size_t k = 0;
                while (k < 3 && d > rings[k].to) ++k;
                const float past = std::clamp(d - rings[k].to + 1, 0.0f, 1.0f); // how far the next one reaches into this pixel
                for (int i = 0; i < 3; ++i) o[i] = uint8_t(k == 3 ? rings[3].rgb[i] : std::lround(rings[k].rgb[i] + past * float(rings[k + 1].rgb[i] - rings[k].rgb[i])));
                o[3] = k == 3 ? uint8_t(std::lround(255 * (1 - past))) : 255;
            }
    }
    static void Disc(Image& out) {
        constexpr int R = 600;
        out = {2 * R, 2 * R, std::vector<uint8_t>(size_t(4) * R * R * 4, 255)};
        for (int y = 0; y < 2 * R; ++y)
            for (int x = 0; x < 2 * R; ++x)
                out.rgba[(size_t(y) * 2 * R + x) * 4 + 3] = uint8_t(std::lround(255 * std::clamp(R - std::hypot(x + 0.5 - R, y + 0.5 - R), 0.0, 1.0)));
    }
    /// Lines rushing out of the middle of the top screen, 784 px above this one, below the bulging lower edge of the game's window.
    /// shortcut: grey, whatever the dungeon's colours are; read the top picture back if they should match.
    static void Dash(Image& out) {
        constexpr int W = 1400, H = 1220, Above = 764;
        out.w = W; out.h = H; out.rgba.resize(size_t(W) * H * 4);
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x) {
                const float dx = float(x) + 0.5f - W / 2, dy = float(y) + 0.5f + Above, angle = std::atan2(dx, dy), far = std::hypot(dx, dy) / 400;
                float light = 0;
                for (int i = 1; i <= 7; ++i) light += std::sin(angle * float(i * i * 5 + 4) + float(i * i) * 2.4f + far * std::sin(float(i) * 1.7f)) / float(i + 1);
                const auto grey = uint8_t(std::lround(std::clamp(46 + 34 * light, 8.0f, 130.0f)));
                const float edge = 784 - 56 * (dx / 1089) * (dx / 1089); // the game's outline, 14 of 273 by 197 units
                auto* to = &out.rgba[(size_t(y) * W + size_t(x)) * 4];
                to[0] = to[1] = to[2] = grey; to[3] = uint8_t(std::lround(255 * std::clamp((dy - edge) / 3, 0.0f, 1.0f)));
            }
    }
    /// The upper left of a diagonal, at half size: the results' black edge.
    static void Cut(Image& out) {
        constexpr int W = 1160, H = 540;
        out.w = W; out.h = H; out.rgba.assign(size_t(W) * H * 4, 255);
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x) out.rgba[(size_t(y) * W + size_t(x)) * 4 + 3] = uint8_t(std::clamp(W - x - y, 0, 2) * 127.5f);
    }
    static void Iris(Image& out) {
        constexpr int W = 1900, H = 468, Above = 732;
        out.w = W; out.h = H; out.rgba.assign(size_t(W) * H * 4, 255);
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
                out.rgba[(size_t(y) * W + x) * 4 + 3] = uint8_t(std::lround(255 * std::clamp(std::hypot(x + 0.5 - W / 2, y + 0.5 + Above) - (Above + H) + 1.5, 0.0, 1.0)));
    }
    /// The month as the calendar writes it: large, black, turned to the right, cut off by the column.
    bool Month(uint32_t month, Image& out) {
        const std::string digits = std::to_string(month);
        constexpr int W = 280, H = 330;
        out = {W, H, std::vector<uint8_t>(size_t(W) * H * 4)};
        const float cos = std::cos(0.38f), sin = std::sin(0.38f), high = digits.size() > 1 ? 190 : 250, wide = high * (digits.size() > 1 ? 0.62f : 0.95f);
        static constexpr uint8_t ink[3]{};
        for (size_t i = 0; i < digits.size(); ++i) {
            const Image* s = Sprite(uint32_t(2 + digits[i] - '0'));
            if (!s) return false;
            const float cx = W / 2.0f + (float(i) - float(digits.size() - 1) / 2) * wide * 0.95f;
            for (int y = 0; y < H; ++y)
                for (int x = 0; x < W; ++x) {
                    float sum = 0;
                    for (int k = 0; k < 9; ++k) { // 3 x 3 samples a pixel, each interpolated
                        const float dx = float(x) + float(k % 3) / 3 - cx, dy = float(y) + float(k / 3) / 3 - H / 2.0f;
                        const float u = ((dx * cos + dy * sin) / wide + 0.5f) * float(s->w) - 0.5f, v = ((dy * cos - dx * sin) / high + 0.5f) * float(s->h) - 0.5f;
                        const int ux = int(std::floor(u)), vy = int(std::floor(v));
                        const auto a = [&](int px, int py) { return px < 0 || py < 0 || px >= int(s->w) || py >= int(s->h) ? 0.0f : float(s->rgba[(size_t(py) * s->w + size_t(px)) * 4 + 3]); };
                        const float fx = u - float(ux), fy = v - float(vy);
                        sum += (a(ux, vy) * (1 - fx) + a(ux + 1, vy) * fx) * (1 - fy) + (a(ux, vy + 1) * (1 - fx) + a(ux + 1, vy + 1) * fx) * fy;
                    }
                    if (sum > 0) Blend(&out.rgba[size_t(y * W + x) * 4], ink, std::clamp((sum / 9 / 255 - 0.5f) * 3 + 0.5f, 0.0f, 1.0f));
                }
        }
        return true;
    }
    /// A day's weather as the calendar shows it: "<morning>.<rest>.<1 if in colour>", numbers of menu sprites; two that differ share the tile.
    bool Sky(std::string_view spec, Image& out) {
        const auto a = spec.find('.'), b = spec.rfind('.');
        uint32_t half[2]{}, lit{};
        if (a == spec.npos || a == b || !p3p_art::Number(spec.substr(0, a), 10, 999, half[0]) || !p3p_art::Number(spec.substr(a + 1, b - a - 1), 10, 999, half[1]) ||
            !p3p_art::Number(spec.substr(b + 1), 10, 1, lit)) return false;
        constexpr int S = 200;
        out = {S, S, std::vector<uint8_t>(size_t(S) * S * 4)};
        const auto each = [&](auto&& paint) { for (int y = 0; y < S; ++y) for (int x = 0; x < S; ++x) paint(float(x) + 0.5f, float(y) + 0.5f, &out.rgba[size_t(y * S + x) * 4]); };
        const auto cover = [](float x, float y) { // rounded tile
            const float qx = std::max(std::abs(x - S / 2.0f) - S / 2.0f + 16, 0.0f), qy = std::max(std::abs(y - S / 2.0f) - S / 2.0f + 16, 0.0f);
            return std::clamp(16.5f - std::hypot(qx, qy), 0.0f, 1.0f);
        };
        static constexpr uint8_t tile[3]{40, 40, 40};
        each([&](float x, float y, uint8_t* o) { Blend(o, tile, cover(x, y)); });
        const bool split = half[0] != half[1];
        for (int k = 0; k < (split ? 2 : 1); ++k) {
            const Image* s = Sprite(half[k]);
            if (!s) return false;
            Image icon = *s;
            p3p_art::Resize(icon, uint32_t(float(icon.h) * (split ? 118.0f : 150.0f) / float(std::max(icon.w, icon.h))));
            const int cx = split ? k ? 134 : 66 : 100, x0 = cx - int(icon.w) / 2, y0 = cx - int(icon.h) / 2;
            uint8_t rgb[3]{140, 140, 140};
            if (lit) { // the game colours them: rain blue, sun orange
                const uint32_t c = half[k] == 262 || half[k] == 263 ? 0x3C82F0 : half[k] == 260 ? 0xFF9620 : half[k] == 258 ? 0xFFF424 : 0xB4B4B4;
                for (int i = 0; i < 3; ++i) rgb[i] = uint8_t(c >> (16 - 8 * i));
            }
            each([&](float x, float y, uint8_t* o) {
                const int sx = int(x) - x0, sy = int(y) - y0;
                if (sx < 0 || sy < 0 || sx >= int(icon.w) || sy >= int(icon.h)) return;
                const float side = split ? std::clamp((k ? x + y - S : S - x - y) * 0.7f, 0.0f, 1.0f) : 1.0f;
                Blend(o, rgb, float(icon.rgba[(size_t(sy) * icon.w + size_t(sx)) * 4 + 3]) / 255 * side * cover(x, y));
            });
        }
        if (split) each([&](float x, float y, uint8_t* o) { if (std::abs(x + y - S) < 9) o[3] = 0; }); // the diagonal shows what is behind
        return true;
    }
    /// The coloured lines that run beside the pause menu: {left edge at 1280 wide, colour from, to}.
    static void Lines(float shift, Image& out) {
        struct Line { float x; uint32_t from, to; };
        static constexpr Line lines[]{{53, 0xFF9C22, 0xFF9C22}, {60, 0, 0}, {69, 0xFF9238, 0xFFB311}, {99, 0xFFC10E, 0xFFC10E}, {107, 0xBEB8AE, 0xC4BEB3},
            {115, 0xFFF424, 0xFFF424}, {120, 0xC8CACA, 0xF7FBFB}, {144, 0xB6968C, 0xB6968C}, {165, 0x5B30FF, 0x5B30FF}, {173, 0xF4F7F7, 0xF4F7F7}, {179, 0xF9A200, 0xF9A200},
            {187, 0xDEF269, 0xDEF269}, {192, 0xFFF424, 0xFFF424}, {200, 0x9468F0, 0x7A3AA8}, {219, 0xFF6A10, 0xFF9620}, {235, 0xFFF424, 0xFFF424}, {245, 0xE8E8E8, 0xB4B4B4},
            {261, 0x252525, 0x252525}, {269, 0x707070, 0x8C8C8C}, {278, 0, 0}};
        constexpr int W = 257, H = 8; // the same in every row
        out = {W, H, std::vector<uint8_t>(size_t(W) * H * 4)};
        const float scale = 256.0f / (278 - 53);
        std::array<std::array<float, 4>, W> column{}; // colour and how much of the pixel is covered: solid where line meets line
        for (size_t i = 0; i + 1 < std::size(lines); ++i)
            for (int x = 0; x < W; ++x) {
                const float left = (lines[i].x - 53) * scale + shift, right = (lines[i + 1].x - 53) * scale + shift;
                const float cover = std::min({1.0f, float(x) + 1 - left, right - float(x)}), t = std::clamp((float(x) - left) / (right - left), 0.0f, 1.0f);
                if (cover <= 0 || !lines[i].from) continue;
                for (int c = 0; c < 3; ++c) column[size_t(x)][size_t(c)] += cover * (float(lines[i].from >> (16 - 8 * c) & 255) * (1 - t) + float(lines[i].to >> (16 - 8 * c) & 255) * t);
                column[size_t(x)][3] += cover;
            }
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
                if (const auto& c = column[size_t(x)]; c[3] > 0) {
                    for (int k = 0; k < 3; ++k) out.rgba[size_t(y * W + x) * 4 + size_t(k)] = uint8_t(std::clamp(c[size_t(k)] / c[3], 0.0f, 255.0f));
                    out.rgba[size_t(y * W + x) * 4 + 3] = uint8_t(std::lround(255 * std::min(1.0f, c[3])));
                }
    }
    /// A block of the pause menu's equaliser, the game's own; the top one of a column is bright.
    bool Equaliser(bool top, Image& out) {
        constexpr int W = 100, H = 33;
        const Image* block = Sprite(420);
        if (!block) return false;
        out = {W, H, std::vector<uint8_t>(size_t(W) * H * 4, 255)};
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
                out.rgba[(size_t(y) * W + size_t(x)) * 4 + 3] = uint8_t(std::lround(float(block->rgba[(size_t(y) * block->h / H * block->w + size_t(x) * block->w / W) * 4 + 3]) * (top ? 0.34f : 0.13f)));
        return true;
    }
public:
    /// The band beside the pause menu's entries. Its wave repeats every 360 px of the top screen.
    static bool Stripe(std::string_view part, Image& out) {
        struct Band { float x; uint32_t dark, bright; };
        static constexpr Band bands[]{{285, 0xFFF424, 0xFFF424}, {291, 0x9E0000, 0xFC1B00}, {307, 0xC7C7C7, 0xFFFFFF}, {317, 0x958E0D, 0x958E0D}, {325, 0x85A300, 0xD3FD00},
            {339, 0x678015, 0x678015}, {347, 0xECC800, 0xFFFFA1}, {363, 0xFFF424, 0xFFF424}, {368, 0xFFFFA1, 0xFFFFA1}, {373, 0xFFBC0A, 0xFFBC0A}, {467, 0xFFB316, 0xFFB316},
            {475, 0xFFF424, 0xFFF424}, {480, 0xFFB316, 0xFFB316}, {528, 0xFF7207, 0xFF7207}, {536, 0xE0F700, 0xE0F700}, {549, 0x00AD44, 0x00AD44}, {557, 0xECC800, 0xFFFFA1},
            {576, 0xFF7207, 0xFF7207}, {584, 0xFFFFFF, 0xFFFFFF}, {592, 0xFFF424, 0xFFF424}, {600, 0xFFFFFF, 0xFFFFFF}, {605, 0x00AEE8, 0x6DFFFF}, {624, 0x939C00, 0xC8F600},
            {643, 0x007607, 0x007607}, {651, 0xFFFFFF, 0xFFFFFF}, {659, 0, 0}};
        const bool base = part == "base", wave = part == "wave";
        if (!base && !wave && part != "shade") return false;
        const int from = base ? 0 : 151, W = base ? 642 : 266, H = wave ? 1080 + 617 : 1080; // the wave lies between 373 and 528
        out = {uint32_t(W), uint32_t(H), std::vector<uint8_t>(size_t(W) * size_t(H) * 4)};
        const auto put = [&](int x, int y, uint32_t c, float a) {
            const uint8_t rgb[3]{uint8_t(c >> 16), uint8_t(c >> 8), uint8_t(c)};
            if (a > 0) Blend(&out.rgba[(size_t(y) * size_t(W) + size_t(x)) * 4], rgb, std::min(a, 1.0f));
        };
        for (int y = 0; y < H; ++y) {
            const float row = (float(y) + 0.5f) / Zoom; // rows on from the top screen's lower edge, where it is at its darkest
            const float light = std::pow(std::abs(std::sin(row / 720 * 3.14159265f)), 1.15f), turn = std::sin(row / 360 * 6.2831853f);
            for (int x = 0; x < W; ++x) {
                const float at = float(from + x);
                const auto cover = [&](float left, float right) { return std::min({1.0f, at + 1 - (left - 285) * Zoom, (right - 285) * Zoom - at}); };
                if (wave) { put(x, y, 0xFFF424, cover(388 + 11.5f * turn, 467)); put(x, y, 0xFFFF3E, cover(480, 494 - 9.5f * turn)); }
                else if (!base) { put(x, y, 0xFFA700, cover(373, 467) * (1 - light)); put(x, y, 0xF14400, cover(480, 528) * (1 - light)); }
                else for (size_t i = 0; i + 1 < std::size(bands); ++i)
                    if (const float a = cover(bands[i].x, bands[i + 1].x); a > 0) {
                        uint32_t c = 0;
                        for (int shift : {16, 8, 0}) c |= uint32_t(std::lround(float(bands[i].dark >> shift & 255) * (1 - light) + float(bands[i].bright >> shift & 255) * light)) << shift;
                        put(x, y, c, a);
                    }
            }
        }
        return true;
    }
    /// The stripes on their way, half as wide and a quarter as high (the runtime keeps 64 MiB of pictures): `out` as they leave, `half` in frames of the game (half a unit of its clock each).
    /// Places, widths and times are the ones the game moves its own by; the bend goes on where the top screen's lower edge has it.
    static bool Sweep(bool leave, uint32_t half, Image& out) {
        struct Line { float x, far, width, wide, in, off; uint32_t dark, bright; }; // at rest and out of sight, 960 px across the top screen
        static constexpr Line lines[]{
            {360, 969, 36, 60, 0.25f, 1.925f, 0xF14400, 0xFFB316}, {218, -61, 12, 17, 3, 0, 0x9E0000, 0xFC1B00}, {230, -49, 8, 14, 2.5f, 0.35f, 0xC7C7C7, 0xFFFFFF},
            {238, -42, 6, 24, 2, 0.7f, 0x958E0D, 0x958E0D}, {244, -36, 10, 26, 1.5f, 1.05f, 0x85A300, 0xD3FD00}, {254, -25, 6, 20, 1, 1.4f, 0x678015, 0x678015},
            {260, -19, 12, 21, 0.5f, 1.75f, 0xECC800, 0xFFFFA1}, {276, -4, 4, 14, 0, 2.1f, 0xFFFFA1, 0xFFFFA1}, {350, 960, 6, 16, 0, 2.1f, 0xFFB316, 0xFFB316},
            {396, 1005, 6, 18, 0.5f, 1.75f, 0xFF7207, 0xFF7207}, {402, 1011, 10, 26, 0.75f, 1.575f, 0xE0F700, 0xE0F700}, {412, 1021, 6, 20, 1, 1.4f, 0x00AD44, 0x00AD44},
            {418, 1027, 14, 20, 1.25f, 1.225f, 0xECC800, 0xFFFFA1}, {432, 1041, 6, 12, 1.5f, 1.05f, 0xFF7207, 0xFF7207}, {438, 1047, 6, 10, 1.75f, 0.875f, 0xFFFFFF, 0xFFFFFF},
            {450, 1057, 4, 10, 2, 0.7f, 0xFFFFFF, 0xFFFFFF}, {454, 1060, 14, 24, 2.25f, 0.525f, 0x00AEE8, 0x6DFFFF}, {468, 1075, 14, 32, 2.5f, 0.35f, 0x939C00, 0xC8F600},
            {482, 1090, 6, 12, 2.75f, 0.175f, 0x007607, 0x007607}, {488, 1095, 6, 16, 3, 0, 0xFFFFFF, 0xFFFFFF}};
        static constexpr float bends[]{0, 0.19f, 0.36f, 0.51f, 0.64f, 0.75f, 0.84f, 0.91f, 0.96f, 0.99f, 1, 0.593f, 0.307f, 0.09f, -0.054f, -0.155f, -0.195f, -0.117f, -0.044f, -0.011f, 0};
        constexpr int W = 620, H = 270;
        constexpr float Px = Zoom * 4 / 3 / 2; // of this picture to one of those 960
        out = {W, H, std::vector<uint8_t>(size_t(W) * H * 4)};
        const float now = float(half) / 2, span = leave ? 4.725f : 5.75f;
        // The panel between them opens from its middle.
        const float open = std::clamp(leave ? 1 - now / 3 : now / 6, 0.0f, 1.0f), middle = 6 + (420.0f - 285) * Zoom / 2, reach = 47 * Zoom / 2 * open;
        for (const Line& l : lines) {
            const float t = now - (leave ? l.off : l.in), way = std::clamp(t / (span * 0.8f), 0.0f, 1.0f), phase = std::clamp(t / span, 0.0f, 1.0f);
            const float gone = leave ? 1 - (1 - way) * (1 - way) : (1 - way) * (1 - way), fast = phase < 0.5f ? 1 - (1 - 2 * phase) * (1 - 2 * phase) : (2 - 2 * phase) * (2 - 2 * phase);
            const float left = 6 + (l.x + (l.far - l.x) * gone) * Px - 285 * Zoom / 2, width = (l.width + (l.wide - l.width) * fast) * Px;
            const float slot = phase * float(std::size(bends) - 1); const size_t s = std::min(size_t(slot), std::size(bends) - 2);
            const float bend = 60 * Px * (bends[s] + (bends[s + 1] - bends[s]) * (slot - float(s))) * (l.far < l.x ? -1.0f : 1.0f);
            for (int y = 0; y < H; ++y) {
                const float v = (float(y) + 0.5f) / H * 2 - 1, x0 = left + bend * (1 - std::sqrt(1 - v * v)), light = std::pow(std::sqrt(1 - v * v), 1.15f);
                uint8_t rgb[3];
                for (int c = 0; c < 3; ++c) rgb[c] = uint8_t(std::lround(float(l.dark >> (16 - 8 * c) & 255) * (1 - light) + float(l.bright >> (16 - 8 * c) & 255) * light));
                for (int x = std::max(0, int(std::floor(x0))); x < std::min(W, int(std::ceil(x0 + width))); ++x)
                    Blend(&out.rgba[(size_t(y) * W + size_t(x)) * 4], rgb, std::min({1.0f, float(x) + 1 - x0, x0 + width - float(x)}));
            }
            if (&l == lines) { // over the broad one, under the others
                static constexpr uint8_t amber[3]{0xFF, 0xBC, 0x0A};
                for (int y = 0; open > 0 && y < H; ++y)
                    for (int x = std::max(0, int(middle - reach)); x < std::min(W, int(middle + reach)); ++x) Blend(&out.rgba[(size_t(y) * W + size_t(x)) * 4], amber, open * 0.9f);
            }
        }
        return true;
    }
    Moves::Front Ahead(int move, float at) {
        std::scoped_lock guard{lock_};
        if (moves_.table.empty() && host_) moves_.table = Nested(*host_, "init/line.arc", "linex2.dat");
        return moves_.Ahead(move, at);
    }
private:
    /// A file of data.cpk.
    std::vector<uint8_t> Loose(const EdenDsmodHostApi& host, const std::string& path) {
        p5r_assets::Cpk::Entry entry;
        std::vector<uint8_t> out;
        if (!data_.IsOpen() && !data_.Open(p5r_assets::HostReader(host), "data.cpk")) return {};
        if (!data_.Find(path, entry) || entry.extract > (size_t(32) << 20) || !data_.ReadEntry(entry, out)) return {};
        return out;
    }
    bool Persona(const EdenDsmodHostApi& host, std::string_view spec, Image& out) {
        const auto slash = spec.find('/'), by = spec.find('x');
        uint32_t id{}, w{}, h{};
        if (slash == spec.npos || by == spec.npos || by < slash || !p3p_art::Number(spec.substr(0, slash), 10, 0xFFF, id) ||
            !p3p_art::Number(spec.substr(slash + 1, by - slash - 1), 10, 1024, w) || !p3p_art::Number(spec.substr(by + 1), 10, 1024, h) || !w || !h) return false;
        char name[40];
        std::snprintf(name, sizeof name, "card/persona/i_prc%03x.tmx", id);
        const auto tmx = Loose(host, name);
        Image picture;
        if (tmx.empty() || !p3p_art::DecodeTmx(tmx, 0, picture)) return false;
        Trim(picture);
        p3p_art::Resize(picture, std::max(1u, uint32_t(float(picture.h) * std::min(float(w) / float(picture.w), float(h) / float(picture.h)))));
        out = {w, h, std::vector<uint8_t>(size_t(w) * h * 4)};
        Paste(out, picture, (int(w) - int(picture.w)) / 2, (int(h) - int(picture.h)) / 2);
        return true;
    }
    /// One member's strip of the All-Out Attack, leaning to the right, between lines in the member's two colours.
    bool Rush(const EdenDsmodHostApi& host, std::string_view spec, Image& out) {
        uint32_t slot{}, n{}, id{};
        if (spec.size() != 7 || spec.substr(1, 2) != "of" || spec[4] != '/' || !p3p_art::Number(spec.substr(0, 1), 10, 3, slot) || !p3p_art::Number(spec.substr(3, 1), 10, 4, n) ||
            !p3p_art::Number(spec.substr(5, 1), 10, 8, id) || n < 2 || slot >= n || !id) return false;
        const std::string name = "battle/cutin/boko/koma2/2KOMA_" + std::string(id == 1 ? "A_" : "B_") + std::to_string(id) + "_";
        auto file = Loose(host, name + spec[6] + ".EPL");
        if (file.empty()) return false;
        Image who;
        std::vector<std::array<uint8_t, 3>> colours;
        static constexpr std::string_view magic = "TIM2";
        for (auto at = file.begin(); (at = std::search(at, file.end(), magic.begin(), magic.end())) != file.end(); ++at) {
            Image t;
            if (!DecodeTim2(std::span<const uint8_t>(file).subspan(size_t(at - file.begin())), t)) continue;
            if (t.w >= 256 && !who.w) who = std::move(t);
            else if (const uint8_t* c = &t.rgba[(size_t(t.h / 2) * t.w + t.w / 2) * 4]; !who.w && t.w <= 32 && std::max({c[0], c[1], c[2]}) > 40) colours.push_back({c[0], c[1], c[2]});
        }
        if (!who.w) return false;
        while (colours.size() < 2) colours.push_back({255, 244, 36});
        constexpr int H = 1080, Lean = 120;
        const int wide = 1240 / int(n), W = wide + Lean;
        out = {uint32_t(W), H, std::vector<uint8_t>(size_t(W) * H * 4)};
        const float size = n == 2 ? 940 : n == 3 ? 820 : 760, left = (float(W) - size) / 2, top = float(H) - size;
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x) {
                const float edge = Lean * (1 - (float(y) + 0.5f) / H), l = float(x) + 0.5f - edge, r = float(wide) - l, in = std::min(slot ? l : 1e6f, slot + 1 < n ? r : 1e6f);
                if (in < -0.5f) continue;
                uint8_t* o = &out.rgba[(size_t(y) * size_t(W) + size_t(x)) * 4];
                const auto& c = colours[in < 9 ? 1 : 0];
                static constexpr uint8_t ink[3]{12, 12, 12};
                Blend(o, ink, 1);
                // light in the member's colour behind them, from the top
                Blend(o, colours[0].data(), 0.55f * std::clamp(1 - float(y) / 620, 0.0f, 1.0f));
                const float u = (float(x) + 0.5f - left) / size * float(who.w) - 0.5f, v = (float(y) + 0.5f - top) / size * float(who.h) - 0.5f;
                if (u >= 0 && v >= 0 && u < float(who.w - 1) && v < float(who.h - 1)) {
                    const size_t ux = size_t(u), vy = size_t(v);
                    const float fx = u - float(ux), fy = v - float(vy);
                    float sum[4]{};
                    for (const auto& [dx, dy, k] : {std::tuple{0, 0, (1 - fx) * (1 - fy)}, {1, 0, fx * (1 - fy)}, {0, 1, (1 - fx) * fy}, {1, 1, fx * fy}}) {
                        const uint8_t* p = &who.rgba[((vy + size_t(dy)) * who.w + ux + size_t(dx)) * 4];
                        for (int i = 0; i < 3; ++i) sum[i] += k * float(p[i]) * float(p[3]);
                        sum[3] += k * float(p[3]);
                    }
                    if (sum[3] > 0) {
                        const uint8_t rgb[3]{uint8_t(sum[0] / sum[3]), uint8_t(sum[1] / sum[3]), uint8_t(sum[2] / sum[3])};
                        Blend(o, rgb, sum[3] / 255);
                    }
                }
                if (in < 22) Blend(o, c.data(), std::min(1.0f, 22 - in));
                o[3] = uint8_t(std::lround(255 * std::clamp(in + 0.5f, 0.0f, 1.0f)));
            }
        return true;
    }
    /// The PlayStation 2's TIM2, 8 bits a pixel. Some have black where nothing is: that goes clear from the edges in.
    static bool DecodeTim2(std::span<const uint8_t> d, Image& out) {
        const auto get = [&](size_t at, int bytes) { uint32_t v = 0; for (int i = 0; i < bytes; ++i) v |= uint32_t(d[at + size_t(i)]) << (8 * i); return v; };
        if (d.size() < 64) return false;
        const size_t palette = get(20, 4), pixels = get(24, 4), header = get(28, 2);
        const uint32_t w = get(36, 2), h = get(38, 2);
        if (d[35] != 5 || !w || !h || w > 1024 || h > 1024 || pixels < size_t(w) * h || palette < 1024 || 16 + header + pixels + 1024 > d.size()) return false;
        const uint8_t *px = &d[16 + header], *pal = px + pixels;
        out = {w, h, std::vector<uint8_t>(size_t(w) * h * 4)};
        for (size_t i = 0; i < size_t(w) * h; ++i) {
            size_t c = px[i];
            if (!(d[34] & 0x80)) if (const size_t block = c & 0x18; block == 8 || block == 16) c ^= 0x18; // the console's own order
            for (size_t k = 0; k < 3; ++k) out.rgba[i * 4 + k] = pal[c * 4 + k];
            out.rgba[i * 4 + 3] = uint8_t(std::min(255, pal[c * 4 + 3] * 2));
        }
        if (w < 256) return true;
        std::vector<size_t> todo;
        const auto visit = [&](size_t i) { uint8_t* o = &out.rgba[i * 4]; if (o[3] == 255 && !(o[0] | o[1] | o[2])) { o[3] = 0; todo.push_back(i); } };
        for (size_t x = 0; x < w; ++x) visit(x);
        for (size_t y = 0; y < h / 2; ++y) { visit(y * w); visit(y * w + w - 1); }
        while (!todo.empty()) {
            const size_t i = todo.back(), x = i % w, y = i / w;
            todo.pop_back();
            if (x) visit(i - 1);
            if (x + 1 < w) visit(i + 1);
            if (y) visit(i - w);
            if (y + 1 < h) visit(i + w);
        }
        return true;
    }
    bool Runner(const EdenDsmodHostApi& host, uint32_t n, Image& out) {
        const Image* sheet = LoadingArt(host, "kuma_run01.tmx"); // 8 x 4 pictures of 128
        if (!sheet || sheet->w < 1024 || sheet->h < 512) return false;
        out = Crop(*sheet, n % 8 * 128, n / 8 * 128, 128, 128);
        for (size_t i = 0; i < out.rgba.size(); ++i) out.rgba[i] = i % 4 == 3 ? uint8_t(std::min(255, out.rgba[i] * 2)) : 26; // solid, in the menu's ink
        p3p_art::Resize(out, 300);
        return true;
    }
    bool Television(const EdenDsmodHostApi& host, uint32_t n, Image& out) {
        const Image *tv = LoadingArt(host, "mini_tv.tmx"), *noise = LoadingArt(host, "tvEffectA.tmx");
        if (!tv || !noise || noise->w < 128 || noise->h < 128) return false;
        out = *tv;
        p3p_art::Resize(out, 640);
        if (out.w != out.h) return false;
        // The set is drawn as an outline: noise fills what it encloses around the middle.
        const int S = int(out.w);
        for (int y = 0; y < S * 3 / 10; ++y) // a loose dial lies in the corner of the picture
            for (int x = S * 85 / 100; x < S; ++x) out.rgba[(size_t(y) * S + size_t(x)) * 4 + 3] = 0;
        std::vector<uint8_t> seen(size_t(S) * S);
        std::vector<int> todo{S * 55 / 100 * S + S * 42 / 100};
        seen[size_t(todo[0])] = 1;
        while (!todo.empty()) {
            const int at = todo.back(), x = at % S, y = at / S;
            todo.pop_back();
            uint8_t* o = &out.rgba[size_t(at) * 4];
            const float a = o[3] / 255.0f;
            const uint8_t* p = &noise->rgba[((size_t(y / 5) + n * 37) % 128 * noise->w + (size_t(x / 5) + n * 53) % 128) * 4];
            const float grey = float(p[0] + p[1] + p[2]) / 3 * (y / 4 % 2 ? 0.7f : 1.0f);
            for (int c = 0; c < 3; ++c) o[c] = uint8_t(o[c] * a + grey * (1 - a));
            o[3] = 255;
            if (a > 0.6f) continue;
            for (const auto [dx, dy] : {std::pair{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) {
                const int nx = x + dx, ny = y + dy, to = ny * S + nx;
                if (nx < 0 || ny < 0 || nx >= S || ny >= S || seen[size_t(to)]) continue;
                seen[size_t(to)] = 1; todo.push_back(to);
            }
        }
        return true;
    }
    /// A raised w x h panel to tint, with 12 px around it for its shadow; a pill is flat and round at both ends.
    static bool Card(std::string_view size, bool pill, Image& out) {
        constexpr int E = 12;
        const auto by = size.find('x');
        uint32_t w{}, h{};
        if (by == size.npos || !p3p_art::Number(size.substr(0, by), 10, 1240, w) || !p3p_art::Number(size.substr(by + 1), 10, 1080, h) || !w || !h) return false;
        out = {w + 2 * E, h + 2 * E, {}};
        out.rgba.resize(size_t(out.w) * out.h * 4);
        const auto inside = [&](float x, float y) { // signed px inside the rounded panel
            const float r = std::min(pill ? 1e9f : 9.0f, float(h) / 2), qx = std::abs(x - float(w) / 2) - float(w) / 2 + r, qy = std::abs(y - float(h) / 2) - float(h) / 2 + r;
            return r - std::hypot(std::max(qx, 0.0f), std::max(qy, 0.0f)) - std::min(std::max(qx, qy), 0.0f);
        };
        for (uint32_t py = 0; py < out.h; ++py)
            for (uint32_t px = 0; px < out.w; ++px) {
                const float x = float(px) + 0.5f - E, y = float(py) + 0.5f - E, d = inside(x, y);
                uint8_t* o = &out.rgba[(size_t(py) * out.w + px) * 4];
                static constexpr uint8_t black[3]{};
                if (!pill) Blend(o, black, std::clamp(inside(x - 2, y - 6) / 9 + 0.45f, 0.0f, 1.0f) * 0.5f);
                float v = pill ? 255 : 252 - 52 * std::max(0.0f, y) / float(h);       // light from above
                if (y < 3.5f) v = 255;                                   // lit rim
                if (!pill && y > float(h) - 5) v = 135;                           // the edge that faces down
                const uint8_t c[3]{uint8_t(v), uint8_t(v), uint8_t(v)};
                Blend(o, c, std::clamp(d + 0.5f, 0.0f, 1.0f));
            }
        return true;
    }
    bool Mark(const EdenDsmodHostApi& host, uint32_t n, Image& out) {
        if (marks_.empty()) ReadMember(host, "init_free.bin", "smap/i_mini_map01x2.spr", marks_);
        if (marks_.empty() || !p3p_art::SpriteImage(marks_, n, out, 2)) return false;
        return true;
    }
    /// The dungeon floor out of the game's own room pictures: `cells` is "<cols>x<rows>/" and five letters a piece
    /// (column, row, kind, part, turn; see Floor::Piece).
    bool Map(std::string_view cells, const EdenDsmodHostApi& host, Image& out) {
        const auto by = cells.find('x'), slash = cells.find('/');
        uint32_t cols{}, rows{};
        if (by == cells.npos || slash == cells.npos || by > slash || !p3p_art::Number(cells.substr(0, by), 10, 16, cols) ||
            !p3p_art::Number(cells.substr(by + 1, slash - by - 1), 10, 24, rows) || !cols || !rows) return false;
        cells.remove_prefix(slash + 1);
        if (cells.size() % 5) return false;
        if (rooms_.empty()) {
            std::vector<uint8_t> pack;
            std::vector<p5r_assets::PakEntry> members;
            if (!ReadMember(host, "init_free.bin", "field/fld_smap.bin", pack) || !p5r_assets::ParsePak(pack, members)) return false;
            for (const char* name : {"01", "02_01", "02_02", "03", "04", "05", "06", "07", "08", "09_01", "09_02", "11_01", "11_02", "13_02"})
                p3p_art::DecodeTmx(p5r_assets::PakFind(members, "smap" + std::string(name) + ".tmx"), 0, rooms_[name]);
        }
        const MapFit fit{int(cols), int(rows)};
        out = {MapFit::W, MapFit::H, {}};
        out.rgba.resize(size_t(out.w) * out.h * 4);
        for (; !cells.empty(); cells.remove_prefix(5)) {
            int v[5];
            for (size_t i = 0; i < 5; ++i) v[i] = cells[i] >= 'a' ? cells[i] - 'a' + 10 : cells[i] - '0';
            Room(v[2], v[3], v[4], fit.x + v[0] * fit.cell, fit.y + v[1] * fit.cell, fit.cell, out);
        }
        return true;
    }
    /// One piece, `cell` pixels to the 36 of its picture. Which picture and where the piece is in it: 0x2BBB80, 0x2BE4B0.
    void Room(int kind, int part, int turn, int left, int top, int cell, Image& out) {
        struct Cut { const char* file; int x, y, w, h; };
        static constexpr const char* whole[]{"01", "", "03", "04", "05", "06", "07", "08"};
        if (kind < 1 || kind > 14 || (!part && (kind == 2 || kind > 8))) return;
        const bool door = kind > 8 && kind != 11 && kind != 12 && part != 2; // a cell with a door to the room
        const Cut cut = !part ? Cut{whole[kind - 1], 2, 2, kind > 6 ? 2 : 1, kind > 6 ? 2 : 1}
            : kind == 2 ? part == 1 ? Cut{"02_01", 2, 2, 1, 2} : Cut{"02_02", 38, 38, 1, 1}
            : door ? Cut{"09_01", 2, 2, 1, 1} : part == 1 ? Cut{"11_01", 2, 2, 1, 3}
            : kind < 11 ? Cut{"09_02", 38, 2, 2, 2} : kind < 13 ? Cut{"11_02", 38, 2, 2, 2} : Cut{"13_02", 38, 38, 2, 2};
        const auto it = rooms_.find(cut.file);
        if (it == rooms_.end() || int(it->second.w) < cut.x + cut.w * 36 || int(it->second.h) < cut.y + cut.h * 36) return;
        const Image& from = it->second;
        const int wide = (turn % 2 ? cut.h : cut.w) * cell, tall = (turn % 2 ? cut.w : cut.h) * cell, pw = cut.w * 36, ph = cut.h * 36;
        for (int y = std::max(0, -top); y < tall && top + y < int(out.h); ++y)
            for (int x = std::max(0, -left); x < wide && left + x < int(out.w); ++x) {
                const float a = (float(x) + 0.5f) / float(wide), b = (float(y) + 0.5f) / float(tall);
                float u = turn == 0 ? a : turn == 1 ? 1 - b : turn == 2 ? 1 - a : b, v = turn == 0 ? b : turn == 1 ? a : turn == 2 ? 1 - b : 1 - a;
                if (part == 3) { const float was = u; u = v; v = 1 - was; }
                const float px = std::clamp(u * float(pw) - 0.5f, 0.0f, float(pw - 1)), py = std::clamp(v * float(ph) - 0.5f, 0.0f, float(ph - 1));
                const int x0 = int(px), y0 = int(py), x1 = std::min(x0 + 1, pw - 1), y1 = std::min(y0 + 1, ph - 1);
                const float fx = px - float(x0), fy = py - float(y0);
                struct { int x, y; float share; } const near[]{{x0, y0, (1 - fx) * (1 - fy)}, {x1, y0, fx * (1 - fy)}, {x0, y1, (1 - fx) * fy}, {x1, y1, fx * fy}};
                float sum[4]{};
                for (const auto& n : near) {
                    const uint8_t* p = &from.rgba[(size_t(cut.y + n.y) * from.w + size_t(cut.x + n.x)) * 4];
                    const float alpha = float(p[3]) * n.share;
                    for (int i = 0; i < 3; ++i) sum[i] += float(p[i]) * alpha;
                    sum[3] += alpha;
                }
                uint8_t* to = &out.rgba[(size_t(top + y) * out.w + size_t(left + x)) * 4];
                for (int i = 0; i < 3; ++i) to[i] = sum[3] > 0 ? uint8_t(std::lround(sum[i] / sum[3])) : uint8_t{};
                to[3] = uint8_t(std::lround(sum[3]));
            }
    }
    /// A shop's sheet of sprites, 3000 and on: weapons, medicine, books, produce, trades, clothes, the Velvet Room; 9500 and on the map of the town. The last is the Velvet Room's cards.
    std::vector<uint8_t>& Counter(size_t shop) {
        static constexpr const char* files[][2]{{"facility/weapon.arc", "shop_daidarax2.spr"}, {"facility/item.arc", "46shopx2.spr"}, {"facility/book.arc", "book_store.spr"}, {"facility/market.arc", "vegetable.spr"}, {"facility/trade.arc", "snack_469.spr"}, {"facility/costume.arc", "croco_fur.spr"}, {"facility/cmbroot.arc", "velvet_01x2.spr"}, {"field/lmap_spr/l_map_01.arc", "l_mapx2.spr"}, {"facility/cmbroot.arc", "velvet_arrowx2.spr"}};
        auto& sheet = counters_[shop];
        if (sheet.empty() && host_ && !ReadMember(*host_, files[shop][0], files[shop][1], sheet)) { // the map's words come with the language
            const auto arc = Loose(*host_, files[shop][0]);
            std::vector<p5r_assets::PakEntry> members;
            if (p5r_assets::ParsePak(arc, members)) { const auto found = p5r_assets::PakFind(members, files[shop][1]); sheet.assign(found.begin(), found.end()); }
        }
        return sheet;
    }
    /// A card of the Velvet Room's fan: its back, the sign and the name, where the game puts them.
    bool Fan(uint32_t n, bool lit, Image& out) {
        const auto& sheet = Counter(8);
        if (!p3p_art::SpriteImage(sheet, lit ? 74 : 73, out, 2)) return false;
        const uint8_t ink[3]{uint8_t(lit ? 210 : 60), uint8_t(lit ? 255 : 100), uint8_t(lit ? 30 : 255)};
        for (const auto [id, left, top] : {std::array<uint32_t, 3>{22 + n, 20, 12}, {55 + n, 16, 232}}) {
            Image part;
            if (!p3p_art::SpriteImage(sheet, id, part, 2)) continue;
            for (uint32_t y = 0; y < part.h && top + y < out.h; ++y)
                for (uint32_t x = 0; x < part.w && left + x < out.w; ++x) {
                    const uint32_t a = part.rgba[(size_t(y) * part.w + x) * 4 + 3];
                    uint8_t* to = &out.rgba[(size_t(top + y) * out.w + left + x) * 4];
                    for (int i = 0; i < 3; ++i) to[i] = uint8_t((to[i] * (255 - a) + ink[i] * a) / 255);
                }
        }
        return true;
    }
    const Image* Sprite(uint32_t n) {
        auto [it, fresh] = sprites_.try_emplace(n);
        if (fresh && p3p_art::SpriteImage(n >= 9500 ? Counter(7) : n < 1000 ? sheet_ : n < 2000 ? title_ : n < 3000 ? listings_ : Counter(n / 1000 - 3), n % (n < 9500 ? 1000 : 9500), it->second, 2)) {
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
        const bool entry = align == 'e' || align == 'n'; // n: a place's name on the map of the town; an entry of the pause menu: they share one scale, whether a letter hangs below the line or not
        if (entry) top = align == 'n' ? 46 : top > 100 ? 148 : 92;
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
            Paste(out, part, int(at + 0.5f), entry ? 0 : int(base - float(part.h) + 0.5f));
            at += float(s->w) * scale + float(h) * 0.07f;
        }
        return true;
    }
    /// The ground of a shop's page, in the colours of its own screen.
    static void Shopfront(std::string_view kind, Image& out) {
        constexpr int W = 1240, H = 1080;
        struct Look { float top[3], low[3]; };
        const Look look = kind == "armory" ? Look{{70, 24, 8}, {16, 6, 4}} : kind == "pharmacy" ? Look{{255, 242, 90}, {255, 206, 20}} : kind == "velvet" ? Look{{6, 8, 44}, {0, 0, 10}} : kind == "market" ? Look{{236, 255, 0}, {255, 160, 0}} : kind == "trade" ? Look{{74, 20, 130}, {24, 4, 44}} : kind == "costume" ? Look{{255, 176, 228}, {196, 60, 150}} : Look{{255, 232, 120}, {214, 178, 92}};
        out = {W, H, std::vector<uint8_t>(size_t(W) * H * 4, 255)};
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
                for (size_t c = 0; c < 3; ++c) out.rgba[(size_t(y) * W + size_t(x)) * 4 + c] = uint8_t(look.top[c] + (look.low[c] - look.top[c]) * float(y) / H);
    }
    /// Backdrops of the pages outside of play, after the game's title screen and message window.
    static void Scenery(std::string_view kind, Image& out) {
        constexpr int W = 1240, H = 1080;
        struct Rgb { float r, g, b; };
        out = {W, H, std::vector<uint8_t>(size_t(W) * H * 4)};
        const auto each = [&](auto&& colour) { // colour(x, y, rgb) edits the pixel in place
            for (int y = 0; y < H; ++y)
                for (int x = 0; x < W; ++x) {
                    uint8_t* o = &out.rgba[(size_t(y) * W + size_t(x)) * 4];
                    Rgb c{float(o[0]), float(o[1]), float(o[2])};
                    colour(float(x) + 0.5f, float(y) + 0.5f, c);
                    o[0] = uint8_t(c.r + 0.5f); o[1] = uint8_t(c.g + 0.5f); o[2] = uint8_t(c.b + 0.5f); o[3] = 255;
                }
        };
        const auto mix = [](Rgb a, Rgb b, float t) { t = std::clamp(t, 0.0f, 1.0f); return Rgb{a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t}; };
        constexpr Rgb ink{26, 26, 26};
        const auto over = [&](auto&& alpha, const uint8_t* rgb) { // on a transparent picture
            for (int y = 0; y < H; ++y)
                for (int x = 0; x < W; ++x)
                    if (const float a = std::clamp(alpha(float(x) + 0.5f, float(y) + 0.5f), 0.0f, 1.0f); a > 0) Blend(&out.rgba[(size_t(y) * W + size_t(x)) * 4], rgb, a);
        };
        static constexpr uint8_t shadow[3]{90, 50, 0}, edge[3]{255, 255, 255};
        const auto pool = [](float cy) { // on the ground under the television
            return [cy](float x, float y) { return 0.5f * std::clamp(1.25f - std::hypot((x - 620) / 300, (y - cy) / 42), 0.0f, 1.0f); };
        };
        if (kind == "title") {
            each([&](float x, float y, Rgb& c) { c = mix({5, 0, 62}, {60, 0, 222}, std::hypot(x - W / 2, (y - 430) * 1.05f) / 830); });
        } else if (kind == "idle") {
            over(pool(790), shadow);
        } else if (kind == "load") {
            over(pool(582), shadow);
            const auto depth = [](float x, float y) { return y - (900 - x * 30 / W); }; // the ground, leaning up to the right
            over([&](float x, float y) { return std::clamp((depth(x, y) + 60) / 60, 0.0f, 1.0f) * 0.3f; }, shadow);
            over([&](float x, float y) { return depth(x, y) + 15.5f; }, edge);
            for (int y = 860; y < H; ++y)
                for (int x = 0; x < W; ++x)
                    if (const float d = depth(float(x) + 0.5f, float(y) + 0.5f); d > -0.5f) {
                        const Rgb c = mix({74, 74, 80}, ink, d / 110);
                        const uint8_t rgb[3]{uint8_t(c.r), uint8_t(c.g), uint8_t(c.b)};
                        Blend(&out.rgba[(size_t(y) * W + size_t(x)) * 4], rgb, std::min(1.0f, d + 0.5f));
                    }
        } else if (kind == "film") {
            each([&](float x, float y, Rgb& c) { c = mix({62, 62, 78}, {5, 5, 8}, std::hypot(x - W / 2, y - 430) / 680); });
            static constexpr uint8_t glow[3]{120, 120, 150};
            over(pool(742), glow);
        }
    }
    void Background(std::string_view kind, Image& out) {
        constexpr int W = 1240, H = 1080;
        static constexpr uint8_t ink[3]{26, 26, 26}, white[3]{255, 255, 255}, black[3]{};
        out = {W, H, std::vector<uint8_t>(size_t(W) * H * 4)};
        const auto shade = [&](auto&& distance, float soft, float most, const uint8_t* rgb) { // distance: signed px inside the shape
            for (int y = 0; y < H; ++y)
                for (int x = 0; x < W; ++x)
                    if (const float a = std::clamp(distance(float(x) + 0.5f, float(y) + 0.5f) / soft + 0.5f, 0.0f, 1.0f) * most; a > 0)
                        Blend(&out.rgba[(size_t(y) * W + size_t(x)) * 4], rgb, a);
        };
        const auto paint = [&](auto&& distance, const uint8_t* rgb) { shade(distance, 1, 1, rgb); };
        // A black shape that stands off the page: a soft shadow below, light falling on its upper part, a lit rim.
        const auto raised = [&](auto&& distance, float top, float bottom) {
            shade([&](float x, float y) { return distance(x - 7, y - 13) - 4; }, 26, 0.42f, black);
            paint(distance, ink);
            static constexpr uint8_t lit[3]{104, 104, 112};
            for (int y = 0; y < H; ++y)
                for (int x = 0; x < W; ++x)
                    if (const float d = distance(float(x) + 0.5f, float(y) + 0.5f); d > 0) {
                        const float fall = std::clamp((bottom - float(y)) / (bottom - top), 0.0f, 1.0f);
                        const float sheen = std::fmod(float(x) + float(y) * 0.65f + 300, 520.0f) < 210 ? 0.07f : 0.0f;
                        const float rim = d < 3 && distance(float(x) + 0.5f, float(y) - 4.5f) < 0 ? 0.5f : 0.0f;
                        Blend(&out.rgba[(size_t(y) * W + size_t(x)) * 4], lit, std::min(1.0f, 0.42f * fall * fall + sheen + rim));
                    }
        };
        const auto pill = [&](float x0, float y0, float x1, float y1) {
            const float r = (y1 - y0) / 2;
            raised([=](float x, float y) { return r - std::hypot(x - std::clamp(x, x0 + r, x1 - r), y - (y0 + r)); }, y0, y1);
        };
        const auto slab = [&](float top, float bottom) { // black, leaning up to the right, white upper edge
            shade([=](float x, float y) { const float s = x * 30 / W; return std::min(y - (top - s), bottom + 12 - s - y); }, 30, 0.45f, black);
            paint([=](float x, float y) { const float s = x * 30 / W; return std::min(y - (top - 15 - s), top - s - y); }, white);
            raised([=](float x, float y) { const float s = x * 30 / W; return std::min(y - (top - s), bottom - s - y); }, top, bottom);
        };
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
            kind == "battle" ? slab(215, 575) : slab(655, 1120);
        }
        if (kind == "home" || kind == "page") pill(-100, 965, 1340, 1065);
    }
    std::mutex lock_;
    bool tried_{};
    p5r_assets::Cpk data_;
    std::map<std::string, Image, std::less<>> rooms_;
    std::vector<uint8_t> sheet_, marks_, title_, listings_;
    Moves moves_;
    std::array<std::vector<uint8_t>, 9> counters_;
    const EdenDsmodHostApi* host_{}; // of the picture being made
    std::map<std::string, Image> textures_;
    std::map<uint32_t, Image> sprites_;
};
} // namespace p4g_art

// SPDX-License-Identifier: GPL-3.0-or-later
// Persona 4 Golden companion (update v0.2.0). It reads the game; what it shows itself, the
// load plan's hooks stop drawing on the top screen (Hide). Affinities stay "?" until the player has discovered them in the game.
#include "p4g_reader.h"
#include "p4g_art.h"
#include "core/mods/dsmod_module_extensions.h"

namespace {
using namespace p4g;
constexpr char Build[] = "66B2B6D53549A6364A43F69E282E3882F4D7028E000000000000000000000000";
constexpr u64 Title = UINT64_C(0x010062B01525C000);
enum Page { Wait, Home, Forecast, Personas, Fight, Choose, Map }; // the manifest's page order
constexpr int ForecastDays = 14;
enum Hidden : u32 { HideDate = 1, HidePlace = 2, HideMap = 4, HideCommands = 8, HideChoice = 16 }; // bits tested by the load plan's hooks

// Sprites of the game's menu sheet (c_main01x2.spr).
int WeatherIcon(int w) { static constexpr int icon[8]{260, 262, 261, 264, 261, 263, 263, 258}; return icon[w]; }
const char* WeatherName(int w) {
    static constexpr const char* name[8]{"Sunny", "Rain", "Cloudy", "Snow", "Fog", "Storm", "Storm", "Thunder"};
    return name[w];
}
int SkillIcon(int element) {
    static constexpr int icon[8]{67, 68, 69, 70, 71, 72, 73, 74};
    return element >= 0 && element < 8 ? icon[element] : element == 255 ? 78 : 75; // passive, else support
}
// shortcut: weekday public holidays read "Afternoon" where the game says "Daytime"; use the
// game's holiday table if that bothers anyone.
int SlotSprite(int slot, bool sunday) {
    static constexpr int sprite[7]{209, 208, 211, 210, 213, 212, 212};
    return slot == 3 && sunday ? 214 : sprite[slot];
}
std::string Digits(std::string_view text, int zero, int comma) {
    std::string out;
    for (char c : text) out += (out.empty() ? "" : ".") + std::to_string(c == '/' ? 237 : c == ',' ? comma : zero + (c - '0'));
    return out;
}
std::string Two(int n) { return {char('0' + n / 10 % 10), char('0' + n % 10)}; }

struct Module {
    EdenDsmodHostApi host;
    const EdenDsmodHostApi font_host; // the create-time copy the font is read through
    p4g_art::Library art;
    Reader reader;
    struct Output { std::string key, text; int64_t value{}; bool is_text{}; };
    std::vector<Output> last; // outputs last until the next publish, so they are repeated every sample
    unsigned ticks{}, failures{};
    EdenDsmodHostExtensions ext{};
    int page{Home}, picked{-1}; // picked: Persona row, -1 = the one in use
    int view{Wait};             // the page the last Build() filled
    std::vector<Enemy> foes;    // battle rows as last built: a tap means the row the player saw
    int usable{}, stock{};
    Menu menu;
    bool unread{}; // a choice is open that could not be read: the top screen must show it
    Choice choice;
    Drive drive;
    Button once{Button::None}; // Back and Rush
    explicit Module(const EdenDsmodHostApi& h) : host(h), font_host(h), reader(h) {}

    bool Action(std::string_view action, int64_t arg) {
        ticks = 0;
        const auto walk = [&](Mode mode, int count) {
            if (menu.mode != mode || arg < 0 || arg >= count) return false;
            drive.Start(mode, int(arg));
            return true;
        };
        if (action == "choice") return walk(Mode::Choice, menu.count);
        if (action == "command") return walk(Mode::Ring, menu.count);
        if (action == "attack") return walk(Mode::Skills, menu.count);
        if (action == "switch") return walk(Mode::Personas, menu.count);
        if (action == "target") return walk(Mode::Target, menu.count);
        if ((action == "back" || action == "rush") && view == Fight && menu.mode != Mode::None && !drive.Active()) {
            once = action == "back" ? Button::B : Button::X;
            return true;
        }
        if (action == "page" && arg >= Home && arg <= Personas) { page = int(arg); picked = -1; return true; }
        if (action == "persona" && arg >= 0 && arg < 12) { picked = int(arg); return true; }
        return false;
    }
    /// Mailbox: +0 frames left to hide for, +4 what to hide. The game counts the frames down, so
    /// its own HUD returns by itself once this screen stops.
    void Hide(u32 what) {
        if (!ext.store_u32 || !ext.mailbox_address) return;
        const bool shown = !host.get_i64 || host.get_i64(host.userdata, "__aux_present", 0);
        ext.store_u32(ext.userdata, 4, what);
        ext.store_u32(ext.userdata, 0, shown && what ? 30 : 0);
    }
    void Sample() {
        const Mode before = menu.mode;
        ReadMenus();
        if (menu.mode != before) ticks = 0;
        const Button press = once != Button::None ? once : drive.Step(menu.mode, menu.cursor);
        once = Button::None;
        if (ticks++ % (view == Map ? 3 : 6) == 0) {
            try { last = Build(); failures = 0; }
            catch (const std::exception&) {
                // A read torn by a scene change keeps the old values for half a second.
                if (++failures > 5) { last.clear(); view = Wait; }
            }
        }
        // Only what this screen shows right now is taken off the top one.
        const bool mirrored = menu.mode == Mode::Ring || menu.mode == Mode::Skills || menu.mode == Mode::Personas || menu.mode == Mode::Target;
        Hide((view == Home ? HideDate | HidePlace : view == Map ? HideDate | HidePlace | HideMap : view == Fight && mirrored ? HideCommands : 0) |
             (view != Wait && !unread ? HideChoice : 0)); // armed beforehand, or the box would flash while it opens
        const auto live = [&](const std::string& key, int64_t v) { host.publish_i64(host.userdata, key.c_str(), v); };
        live("ui.page", menu.mode == Mode::Choice ? int(Choose) : view);
        for (const auto& [key, button] : {std::pair{"drv.a", Button::A}, {"drv.b", Button::B}, {"drv.x", Button::X}, {"drv.up", Button::Up},
                                          {"drv.down", Button::Down}, {"drv.right", Button::Right}}) live(key, press == button);
        live("drv.pending", press != Button::None);
        for (const auto& [name, mode] : {std::pair{"opt", Mode::Choice}, {"cmd", Mode::Ring}, {"atk", Mode::Skills}, {"sw", Mode::Personas}, {"en", Mode::Target}})
            if (menu.mode == mode && menu.cursor >= 0) live(std::string(name) + "." + std::to_string(menu.cursor) + ".sel", 1);
        for (const auto& o : last)
            if (o.is_text) host.publish_text(host.userdata, o.key.c_str(), o.text.c_str());
            else host.publish_i64(host.userdata, o.key.c_str(), o.value);
    }
    /// What the game waits for right now, every sample: the drive reacts to it.
    void ReadMenus() {
        menu = {};
        choice = {};
        unread = true;
        if (view == Wait) return;
        try {
            choice = reader.ReadChoice();
            unread = false;
            if (!choice.options.empty()) menu = {Mode::Choice, choice.cursor, int(choice.options.size())};
            else if (view == Fight) menu = reader.ReadMenu(foes);
            // A list that is not the one shown here stays the game's own.
            if ((menu.mode == Mode::Skills && menu.count != usable) || (menu.mode == Mode::Personas && menu.count != stock)) menu = {Mode::Other};
        } catch (const std::exception&) {}
    }
    std::vector<Output> Build() {
        std::vector<Output> out;
        const auto I = [&](std::string key, int64_t v) { out.push_back({std::move(key), {}, v, false}); };
        const auto T = [&](std::string key, std::string v) { out.push_back({std::move(key), std::move(v), 0, true}); };
        const auto row = [](const char* box, const std::string& sprites) { return "module:p4g:row/" + std::string(box) + "/" + sprites; };
        const auto skills = [&](const std::string& prefix, const std::vector<Skill>& list, int max_hp) {
            for (size_t i = 0; i < list.size(); ++i) {
                const auto& s = list[i]; const auto p = prefix + std::to_string(i);
                I(p + ".on", 1); T(p + ".name", s.name); T(p + ".icon", row("56x56/c", std::to_string(SkillIcon(s.element))));
                T(p + ".cost", s.Cost(max_hp));
            }
        };
        const Snapshot s = reader.Read();
        const Battle b = reader.ReadBattle(s);
        for (size_t i = 0; i < choice.options.size(); ++i) { I("opt." + std::to_string(i) + ".on", 1); T("opt." + std::to_string(i) + ".text", choice.options[i]); }
        I("opt.count", int64_t(choice.options.size()));
        foes = b.enemies;
        if (b.active) {
            view = Fight;
            for (size_t i = 0; i < std::min<size_t>(b.order.size(), 6); ++i) {
                const auto p = "turn." + std::to_string(i);
                I(p + ".on", 1); T(p + ".name", b.order[i].name); I(p + ".ally", b.order[i].ally); I(p + ".enemy", !b.order[i].ally);
            }
            for (size_t i = 0; i < std::min<size_t>(b.enemies.size(), 5); ++i) {
                const auto p = "en." + std::to_string(i);
                I(p + ".on", 1); T(p + ".name", b.enemies[i].name);
                for (size_t k = 0; k < Shown.size(); ++k) {
                    const auto& a = b.enemies[i].affinity[k];
                    T(p + ".a." + std::to_string(k), a); I(p + ".wk." + std::to_string(k), a == "Wk");
                }
            }
            if (b.actor) T("act.title", b.actor == 1 ? b.now ? "Your turn" : "Your next turn" : b.actor_name + (b.now ? "'s turn" : " is next"));
            std::vector<Skill> usable;
            for (const auto& k : b.skills) if (k.id < 472) usable.push_back(k); // passives are not commands
            this->usable = int(usable.size()); stock = int(s.stock.size());
            const Mode m = menu.mode;
            I("mode.back", m != Mode::None && m != Mode::Ring); I("mode.rush", m == Mode::Ring); I("mode.other", m == Mode::Other);
            I("mode.target", m == Mode::Target);
            for (int i = 0; m == Mode::Ring && i < 8; ++i) I("cmd." + std::to_string(i) + ".on", 1);
            for (size_t i = 0; m == Mode::Personas && i < s.stock.size(); ++i) {
                const auto p = "sw." + std::to_string(i);
                I(p + ".on", 1); I(p + ".used", int(i) == s.selected);
                T(p + ".name", reader.PersonaName(s.stock[i].id)); T(p + ".lv", "Lv " + std::to_string(s.stock[i].level));
            }
            if (m == Mode::Ring || m == Mode::Personas || m == Mode::Other) return out;
            skills("atk.", usable, reader.MaxHp(b.actor));
            for (size_t i = 0; i < usable.size(); ++i) {
                const auto p = "atk." + std::to_string(i); const int advice = Advice(usable[i], b.enemies);
                I(p + ".best", advice > 0); I(p + ".bad", advice < 0);
                I(p + ".poor", usable[i].type == 2 && usable[i].cost > b.sp);
            }
            return out;
        }
        const Floor f = page == Home ? reader.ReadFloor() : Floor{};
        view = f.on ? int(Map) : page;
        if (f.on) {
            // The picture shows the explored part, so it grows with it; never closer than 6 x 8 cells.
            const int pc = std::clamp(int(std::lround(f.player.x)), 0, Floor::Cols - 1), pr = std::clamp(int(std::lround(f.player.y)), 0, Floor::Rows - 1);
            int c0 = pc, c1 = pc, r0 = pr, r1 = pr;
            for (int r = 0; r < Floor::Rows; ++r)
                for (int c = 0; c < Floor::Cols; ++c)
                    if (f.cells[size_t(r)][size_t(c)].open) { c0 = std::min(c0, c); c1 = std::max(c1, c); r0 = std::min(r0, r); r1 = std::max(r1, r); }
            const auto widen = [](int& lo, int& hi, int least, int size) {
                while (hi - lo + 1 < least) { if (lo > 0) --lo; if (hi - lo + 1 < least && hi + 1 < size) ++hi; }
            };
            widen(c0, c1, 6, Floor::Cols); widen(r0, r1, 8, Floor::Rows);
            const p4g_art::MapFit fit(c1 - c0 + 1, r1 - r0 + 1);
            const auto X = [&](float v) { return int64_t(std::lround(float(fit.x) + (v - float(c0) + 0.5f) * float(fit.cell))); };
            const auto Y = [&](float v) { return int64_t(std::lround(float(fit.y) + (v - float(r0) + 0.5f) * float(fit.cell))); };
            std::string cells = std::to_string(c1 - c0 + 1) + "x" + std::to_string(r1 - r0 + 1) + "/";
            for (int r = r0; r <= r1; ++r)
                for (int c = c0; c <= c1; ++c) {
                    const auto& k = f.cells[size_t(r)][size_t(c)];
                    for (int v : {int(k.open), int(k.doors), int(k.mark)}) cells += "0123456789abcdef"[v];
                }
            T("map", "module:p4g:map/" + cells);
            I("me.x", X(f.player.x)); I("me.y", Y(f.player.y)); I("me.turn", std::lround(f.heading * 57.29578f));
            for (size_t i = 0; i < f.enemies.size(); ++i) {
                const auto p = "foe." + std::to_string(i);
                I(p + ".on", 1); I(p + ".x", X(f.enemies[i].x)); I(p + ".y", Y(f.enemies[i].y));
            }
        }
        const auto [month, day, weekday] = ToDate(s.day);
        const auto number = [](uint32_t n) { auto t = std::to_string(n); for (int i = int(t.size()) - 3; i > 0; i -= 3) t.insert(size_t(i), ","); return t; };
        const int now = reader.Weather(s.day, s.slot);
        T("date", row("580x110/l", Digits(Two(month) + "/" + Two(day), 227, 24)));
        T("wday", row("150x64/l", std::to_string(240 + weekday)));
        T("slot", row("420x120/l", std::to_string(SlotSprite(s.slot, weekday == 0))));
        T("weather", row("150x150/c", std::to_string(WeatherIcon(now)))); T("weather.name", WeatherName(now));
        T("lv", row("150x76/l", Digits(std::to_string(s.level), 14, 24)));
        T("hp", row("290x76/l", Digits(std::to_string(s.hp), 14, 24)));
        T("sp", row("280x76/l", Digits(std::to_string(s.sp), 14, 24)));
        T("place", s.place); I("place.on", !s.place.empty());
        T("money", row("500x70/r", Digits(number(s.money), 14, 24)));
        if (page == Forecast) {
            int n = 0;
            for (; n < ForecastDays && s.day + 1 + n <= 365; ++n) {
                const int d = s.day + 1 + n; const Date date = ToDate(d); const auto p = "day." + std::to_string(n);
                I(p + ".on", 1); T(p + ".date", row("190x44/l", Digits(Two(date.month) + "/" + Two(date.day), 227, 24)));
                T(p + ".wday", row("100x40/l", std::to_string(240 + date.weekday)));
                I(p + ".sunday", date.weekday == 0);
                for (const auto& [part, slot] : {std::pair{".am", 1}, {".pm", 4}}) {
                    const int w = reader.Weather(d, slot);
                    T(p + part, row("84x84/c", std::to_string(WeatherIcon(w)))); T(p + part + std::string(".name"), WeatherName(w));
                }
            }
            I("day.count", n);
        }
        if (page == Personas) {
            const int shown = picked >= 0 && size_t(picked) < s.stock.size() ? picked : s.selected;
            I("per.count", int64_t(s.stock.size()));
            for (size_t i = 0; i < s.stock.size(); ++i) {
                const auto p = "per." + std::to_string(i);
                I(p + ".on", 1); I(p + ".picked", int(i) == shown); I(p + ".used", int(i) == s.selected);
                T(p + ".name", reader.PersonaName(s.stock[i].id)); T(p + ".lv", "Lv " + std::to_string(s.stock[i].level));
            }
            if (!s.stock.empty()) skills("sk.", reader.Skills(s.stock[size_t(shown)].skills), reader.MaxHp(1));
        }
        return out;
    }
};
EdenDsmodBool Supports(const char* s) { return s && std::strcmp(s, Build) == 0 ? EDEN_DSMOD_TRUE : EDEN_DSMOD_FALSE; }
void* Create(const EdenDsmodHostApi* h, const char*) {
    if (!h || h->title_id != Title || !h->read_memory || !h->is_mapped || !h->publish_i64 || !h->publish_text) return nullptr;
    constexpr u8 expected[32]{0x66, 0xb2, 0xb6, 0xd5, 0x35, 0x49, 0xa6, 0x36, 0x4a, 0x43, 0xf6, 0x9e, 0x28, 0x2e, 0x38, 0x82, 0xf4, 0xd7, 0x02, 0x8e};
    if (std::memcmp(h->build_id, expected, 32)) return nullptr;
    try { return new Module(*h); } catch (...) { return nullptr; }
}
void Destroy(void* p) { delete static_cast<Module*>(p); }
void Sample(void* p, const EdenDsmodHostApi* h) {
    if (!p || !h) return;
    try { auto* m = static_cast<Module*>(p); m->host = *h; m->reader.host = *h; m->Sample(); } catch (...) {}
}
void Tick(void*, const EdenDsmodHostApi*) {}
void Configure(void* p, const EdenDsmodHostExtensions* ext) {
    if (p && ext && ext->version == EDEN_DSMOD_EXT_VERSION && ext->struct_size >= sizeof(*ext) && ext->abi_hash == EDEN_DSMOD_EXT_HASH)
        static_cast<Module*>(p)->ext = *ext;
}
EdenDsmodBool OnAction(void* p, const char* action, int64_t arg) {
    return p && action && static_cast<Module*>(p)->Action(action, arg) ? EDEN_DSMOD_TRUE : EDEN_DSMOD_FALSE;
}
EdenDsmodBool LoadImage(void* p, const EdenDsmodHostApi* h, const char* key, void* receiver, EdenDsmodImageSink sink) {
    try {
        if (!p || !h || !key || !sink || !h->read_romfs) return EDEN_DSMOD_FALSE;
        if (std::string_view{key} == "module:p4g_font") {
            p5r_font::Atlas atlas;
            if (!p4g_art::BuildFont(*h, atlas)) return EDEN_DSMOD_FALSE;
            sink(receiver, atlas.width, atlas.height, atlas.rgba.data(), atlas.rgba.size());
            return EDEN_DSMOD_TRUE;
        }
        p4g_art::Image image;
        if (!static_cast<Module*>(p)->art.Load(*h, key, image)) return EDEN_DSMOD_FALSE;
        sink(receiver, image.w, image.h, image.rgba.data(), image.rgba.size());
        return EDEN_DSMOD_TRUE;
    } catch (...) { return EDEN_DSMOD_FALSE; }
}
// The package's `font` file (magic "P4GFONT") stands for the metrics of the game's own font.
EdenDsmodBool DecodeFont(void* p, const uint8_t* bytes, size_t size, void* receiver, EdenDsmodFontSink sink) {
    try {
        p5r_font::Atlas atlas;
        if (!p || !sink || !bytes || size < 7 || std::memcmp(bytes, "P4GFONT", 7) || !p4g_art::BuildFont(static_cast<Module*>(p)->font_host, atlas))
            return EDEN_DSMOD_FALSE;
        std::vector<EdenDsmodFontGlyph> glyphs;
        for (const auto& g : atlas.glyphs) glyphs.push_back({g.x, g.y, g.w, g.h, g.bearing_x, g.bearing_y, g.advance});
        sink(receiver, atlas.line_height, p5r_font::FirstCodepoint, glyphs.data(), uint32_t(glyphs.size()));
        return EDEN_DSMOD_TRUE;
    } catch (...) { return EDEN_DSMOD_FALSE; }
}
const EdenDsmodModuleApi Api{EDEN_DSMOD_MODULE_ABI_VERSION, sizeof(EdenDsmodModuleApi), 0, EDEN_DSMOD_MODULE_ABI_HASH, Title,
    "Persona 4 Golden live companion", EDEN_DSMOD_CAP_NO_TICK_WHEN_HIDDEN | EDEN_DSMOD_CAP_EXTENSIONS | EDEN_DSMOD_CAP_ROMFS_READ,
    &Supports, &Create, &Destroy, &Sample, &Tick};
const EdenDsmodModuleExtensions Extensions{EDEN_DSMOD_EXT_VERSION, sizeof(EdenDsmodModuleExtensions), EDEN_DSMOD_EXT_HASH, &Configure, &OnAction, &LoadImage};
const EdenDsmodFontExtensions FontExtensions{EDEN_DSMOD_FONT_EXT_VERSION, sizeof(EdenDsmodFontExtensions), EDEN_DSMOD_FONT_EXT_HASH, &DecodeFont};
} // namespace
extern "C" __attribute__((visibility("default"))) const EdenDsmodModuleApi* eden_dsmod_get_module(uint32_t version, uint64_t hash) { return version == EDEN_DSMOD_MODULE_ABI_VERSION && hash == EDEN_DSMOD_MODULE_ABI_HASH ? &Api : nullptr; }
extern "C" __attribute__((visibility("default"))) const EdenDsmodModuleExtensions* eden_dsmod_get_extensions(uint32_t version, uint64_t hash) { return version == EDEN_DSMOD_EXT_VERSION && hash == EDEN_DSMOD_EXT_HASH ? &Extensions : nullptr; }
extern "C" __attribute__((visibility("default"))) const EdenDsmodFontExtensions* eden_dsmod_get_font_extensions(uint32_t version, uint64_t hash) { return version == EDEN_DSMOD_FONT_EXT_VERSION && hash == EDEN_DSMOD_FONT_EXT_HASH ? &FontExtensions : nullptr; }

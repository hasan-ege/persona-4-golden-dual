// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Read-only Persona 4 Golden reader (update v0.2.0, build 66B2B6D5...). Every address was traced
// from that executable and checked live against the game's screen.
#include "core/mods/dsmod_module_abi.h"
#include "p3p_talk.h"
#include "p4g_drive.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace p4g {
using u8 = uint8_t; using u16 = uint16_t; using u32 = uint32_t; using u64 = uint64_t;
using Bytes = std::vector<u8>;
template<class T> T At(const Bytes& b, size_t at) {
    if (at > b.size() || sizeof(T) > b.size() - at) throw std::runtime_error("truncated record");
    T v; std::memcpy(&v, b.data() + at, sizeof(v)); return v;
}
struct Date { int month{}, day{}, weekday{}; }; // weekday 0 = Sunday
/// Day counter 0 = Friday 1 April 2011; the story runs into 2012, a leap year.
inline Date ToDate(int counter) {
    static constexpr int length[12]{30, 31, 30, 31, 31, 30, 31, 30, 31, 31, 29, 31};
    int m = 0, d = counter;
    while (m < 11 && d >= length[m]) d -= length[m++];
    return {(m + 3) % 12 + 1, d + 1, (counter + 5) % 7};
}
// Elements as SKILL.TBL section 0 stores them; also the affinity table's columns.
enum Element { Phys, Fire, Ice, Elec, Wind, Almighty, Light, Dark };
constexpr std::array<int, 7> Shown{Phys, Fire, Ice, Elec, Wind, Light, Dark}; // the ones the game tracks
/// Affinity flags: Resist 0x1000, Null 0x100, Repel 0x200, Absorb 0x400, Weak 0x800.
inline const char* AffinityLabel(u16 raw) {
    return raw & 0x400 ? "Abs" : raw & 0x200 ? "Rpl" : raw & 0x100 ? "Nul" : raw & 0x1000 ? "Str" : raw & 0x800 ? "Wk" : "-";
}
struct Skill {
    int id{}, element{}, cost{}, type{}; // type 1: % of max HP, 2: SP
    std::string Cost(int max_hp) const {
        if (type == 2 && cost) return std::to_string(cost) + " SP";
        if (type != 1) return {};
        return max_hp ? std::to_string((max_hp * cost + 99) / 100) + " HP" : std::to_string(cost) + "% HP";
    }
    std::string name;
    bool Attack() const { return element >= Phys && element <= Dark; }
};
struct Persona { int id{}, level{}; std::array<int, 8> skills{}; };
struct Enemy { int id{}; std::string name; std::array<std::string, 7> affinity; u64 action{}; }; // "?" = not discovered yet
struct Turn { std::string name; bool ally{}; };
struct Battle {
    bool active{};
    std::vector<Turn> order; // [0] acts now
    std::vector<Enemy> enemies;
    int actor{};             // party member whose attacks to list
    std::string actor_name;
    bool now{};              // it is that member's turn
    int sp{};
    std::vector<Skill> skills;
};
/// What the game is waiting for in battle: the command ring, one of its lists or a target.
struct Menu { Mode mode{Mode::None}; int cursor{-1}, count{}; };
struct Choice { std::vector<std::string> options; int cursor{-1}; };
/// The dungeon floor as far as the player has walked it. Cells are 1200 world units.
struct Floor {
    static constexpr int Cols = 16, Rows = 24;
    struct Cell { u8 open{}, doors{}, mark{}; }; // sides 1 up, 2 left, 4 down, 8 right; mark 1 chest, 2 stairs
    struct Spot { float x{}, y{}; };
    bool on{};
    std::array<std::array<Cell, Cols>, Rows> cells{};
    Spot player;
    float heading{}; // clockwise from up, radians
    std::vector<Spot> enemies;
};
struct Snapshot {
    std::string place; // empty where the game shows none
    int day{}, slot{}, level{}, hp{}, sp{}, selected{};
    u32 money{};
    std::vector<Persona> stock;
};
/// What the discovered affinities say about a skill: >0 enemies weak to it, -1 when it is known to
/// do nothing to every enemy, else 0.
inline int Advice(const Skill& s, const std::vector<Enemy>& enemies) {
    const auto col = std::find(Shown.begin(), Shown.end(), s.element);
    if (!s.Attack() || col == Shown.end() || enemies.empty()) return 0;
    int weak = 0; size_t useless = 0;
    for (const auto& e : enemies) {
        const auto& a = e.affinity[size_t(col - Shown.begin())];
        weak += a == "Wk"; useless += a == "Nul" || a == "Rpl" || a == "Abs";
    }
    return weak ? weak : useless == enemies.size() ? -1 : 0;
}

class Reader {
public:
    explicit Reader(const EdenDsmodHostApi& h) : host(h) {}
    EdenDsmodHostApi host;

    Snapshot Read() {
        Snapshot s;
        ReadNames();
        s.money = Get<u32>(Main(0x4A1BA38));
        s.day = Get<u16>(Main(0x4A1D314)); s.slot = Get<u16>(Main(0x4A1D316));
        const auto hero = Memory(Main(Members), 12);
        s.level = At<u16>(hero, 6); s.hp = At<u16>(hero, 8); s.sp = At<u16>(hero, 10);
        if (s.level < 1 || s.level > 99 || s.day > 365 || s.slot > 6 || (s.day == 9 && !s.money))
            throw std::runtime_error("no save loaded");
        const auto stock = Memory(Main(Stock), 4 + 12 * 0x30);
        const int selected = At<u16>(stock, 0);
        for (int i = 0; i < 12; ++i) {
            const size_t at = 4 + size_t(i) * 0x30;
            if (!(stock[at] & 1)) continue;
            if (i == selected) s.selected = int(s.stock.size());
            s.stock.push_back(ParsePersona(stock, at));
        }
        s.place = Place();
        return s;
    }
    /// 0 sunny, 1 rain, 2 cloudy, 3 snow, 4 fog, 5/6 storm, 7 thunder (0xCA530).
    int Weather(int day, int slot) const {
        const auto fixed = Memory(Pointer(Main(0x9B8950)), 3); // a story override for one day and slot
        if (At<int16_t>(fixed, 0) == day && fixed[2] == slot) {
            const u64 flags = Pointer(Main(0x4A89FF0));
            static constexpr int value[6]{0, 1, 2, 3, 4, 7};
            for (int i = 0; i < 6; ++i) {
                const u32 flag = 0x1203 + u32(i);
                if (Get<u32>(flags + flag / 32 * 4) >> (flag % 32) & 1) return value[i];
            }
        }
        const int w = Get<u16>(Pointer(Main(0x8808D8)) + u64(day) * 6 + (slot >= 2 && slot <= 5 ? 4 : 2));
        if (w > 7) throw std::runtime_error("invalid weather");
        return w;
    }
    std::string PersonaName(int id) const { return Text(0x880728, 0x15, id, 256, "Persona"); }
    std::vector<Skill> Skills(const std::array<int, 8>& ids) const {
        const u64 kinds = Table(0x8806D0), records = Table(0x8805A0);
        std::vector<Skill> out;
        for (int id : ids) {
            if (id <= 0 || id >= 624) continue;
            Skill s{id, Get<u8>(kinds + u64(id) * 2), 0, 0, Text(0x880700, 0x17, id, 624, "Skill")};
            if (id < 472) { // only active skills have a record
                const auto r = Memory(records + u64(id) * 0x2C, 0x2C);
                s.type = r[5]; s.cost = At<u16>(r, 8);
            }
            out.push_back(std::move(s));
        }
        return out;
    }
    Battle ReadBattle(const Snapshot& hero) const {
        Battle b;
        const u64 work = Get<u64>(Pointer(Main(0x880528)));
        if (!work) return b;
        b.active = true;
        // The unit list: every action holds its unit, and the unit its status record.
        std::set<u64> seen;
        const u64 affinity = Table(0x8806E0), known = Pointer(Main(0x885630));
        for (u64 a = Get<u64>(work + 0x1C0); a; a = Get<u64>(a + 0x520)) {
            if (!seen.insert(a).second || seen.size() > 32) throw std::runtime_error("unit list changed");
            const Unit u = ReadUnit(a);
            if (!u.enemy || !u.hp) continue;
            Enemy e; e.id = u.id; e.name = Name(u); e.action = a;
            const auto row = Memory(affinity + u64(u.id) * 0x20, 0x20);
            const u8 bits = Get<u8>(known + u64(u.id)); // one bit per element, set once discovered (0x54610)
            for (size_t k = 0; k < Shown.size(); ++k)
                e.affinity[k] = bits >> Shown[k] & 1 ? AffinityLabel(At<u16>(row, size_t(Shown[k]) * 2)) : "?";
            b.enemies.push_back(std::move(e));
        }
        // Extra turns (+0x3F8) come before the round order (+0x398); each holds 12 actions.
        std::vector<Unit> order;
        for (const u64 list : {u64(0x3F8), u64(0x398)}) {
            const auto raw = Memory(work + list, 12 * 8);
            for (size_t i = 0; i < 12; ++i)
                if (const u64 a = At<u64>(raw, i * 8)) order.push_back(ReadUnit(a));
                else break;
        }
        for (const auto& u : order) b.order.push_back({Name(u), !u.enemy});
        const auto ally = std::find_if(order.begin(), order.end(), [](const Unit& u) { return !u.enemy; });
        if (ally != order.end()) {
            b.actor = ally->id; b.actor_name = Name(*ally); b.sp = ally->sp; b.now = ally == order.begin();
            if (ally->id == 1) {
                if (!hero.stock.empty()) b.skills = Skills(hero.stock[size_t(hero.selected)].skills);
            } else {
                b.skills = Skills(ParsePersona(Memory(Main(Members) + u64(ally->id - 1) * 0x84 + 0x54, 0x30), 0).skills);
            }
        }
        return b;
    }

    /// `enemies` in the order ReadBattle lists them: the game's target cursor walks them the same way.
    Menu ReadMenu(const std::vector<Enemy>& enemies) const {
        Menu m;
        const u64 work = Get<u64>(Pointer(Main(0x880528))), panel = work ? Task("battle_panel") : 0;
        if (!panel) return m;
        const auto p = Memory(panel, 0xBC8);
        const u16 state = At<u16>(p, 0xC8);
        if (state == 2) {
            m.mode = Mode::Target; m.count = int(enemies.size());
            const u64 target = Get<u64>(work + 0x150);
            for (size_t i = 0; i < enemies.size(); ++i) if (enemies[i].action == target) m.cursor = int(i);
            if (m.cursor < 0) m = {Mode::Other}; // aiming at an ally: that choice stays on the top screen
        } else if (state == 1) {
            const u64 at = At<u64>(p, 0x130) - panel; // the list that has the cursor
            m.mode = at == 0x140 ? Mode::Ring : at == 0x300 ? Mode::Skills : at == 0xA00 ? Mode::Personas : Mode::Other;
            if (m.mode != Mode::Other) { m.cursor = At<u16>(p, size_t(at) + 4); m.count = At<u16>(p, size_t(at) + 8); }
        }
        return m;
    }
    /// Maximum HP of a party member as the game's own HP panel has it, 0 if it is not up.
    int MaxHp(int id) const {
        const u64 panel = Task("cmpPartyPanelDraw");
        if (!panel) return 0;
        const auto rows = Memory(panel, 4 * 0x48);
        for (size_t at = 0; at < rows.size(); at += 0x48) if (At<u16>(rows, at + 0x30) && At<u16>(rows, at + 0x3A) == id) return At<u16>(rows, at + 0x34);
        return 0;
    }
    /// The open choice list of a conversation, no options if there is none.
    Choice ReadChoice() const {
        const auto table = Memory(Main(0x4A82F38), 64 * 0x40);
        for (size_t i = 0; i < 64; ++i) {
            const u64 at = At<u64>(table, i * 0x40);
            if (!at) continue;
            const auto w = Memory(at, 0x90);
            if (!At<u32>(w, 0) || At<int16_t>(w, 0x7C) != 2) continue;
            const u64 script = At<u64>(w, 8);
            const u32 entry = At<u32>(w, 0x68);
            if (entry >= Get<u32>(script + 0x18)) continue;
            const u64 at_list = Get<u64>(script + 0x30 + u64(entry) * 16 + 8);
            const auto list = Memory(at_list, 0x20 + size_t(std::min<int>(Get<u16>(at_list + 26), 32)) * 8);
            const u32 hidden = At<u32>(w, 0x78);
            const int total = At<u16>(list, 26);
            Choice c;
            for (int k = 0; k < total && k < 32; ++k) {
                if (hidden >> k & 1) continue;
                const auto raw = Memory(At<u64>(list, 0x20 + size_t(k) * 8), 128);
                std::string text;
                if (!p3p_talk::Decode(raw, names, text) || text.empty()) text = "Choice " + std::to_string(c.options.size() + 1);
                std::replace(text.begin(), text.end(), '\n', ' ');
                c.options.push_back(std::move(text));
            }
            if (int(c.options.size()) != At<u16>(w, 0x82)) throw std::runtime_error("choice list changed");
            c.cursor = At<int16_t>(w, 0x7E);
            return c;
        }
        return {};
    }
    Floor ReadFloor() const {
        Floor f;
        const u64 seen = Get<u64>(Main(0x4A70C70)), me = Get<u64>(Pointer(Main(0x880AA8)) + 0x58);
        if (!seen || !me || !Get<u32>(Main(0x4A70C6C)) || !Task("YazySMapDraw")) return f;
        const auto grid = Memory(Main(0x9FF068), 0xE0 + Floor::Rows * 0x100), walked = Memory(seen, Floor::Rows * 2);
        const auto known = [&](int c, int r) { return c >= 0 && c < Floor::Cols && r >= 0 && r < Floor::Rows && At<u16>(walked, size_t(r) * 2) >> c & 1; };
        for (int r = 0; r < Floor::Rows; ++r)
            for (int c = 0; c < Floor::Cols; ++c)
                if (const size_t at = 0xE6 + size_t(r) * 0x100 + size_t(c) * 0x10; known(c, r) && at < grid.size())
                    f.cells[size_t(r)][size_t(c)] = {u8(grid[at] & 15), u8(grid[at] >> 4), 0};
        const auto cell = [](Floor::Spot s) { return std::pair{int(std::lround(s.x)), int(std::lround(s.y))}; };
        const auto mark = [&](Floor::Spot s, u8 what) {
            if (const auto [c, r] = cell(s); known(c, r)) f.cells[size_t(r)][size_t(c)].mark = what;
        };
        const auto place = Memory(me + 0x330, 0x40); // the model's matrix
        f.player = {At<float>(place, 0x30) / Unit1200, At<float>(place, 0x38) / Unit1200};
        f.heading = std::atan2(At<float>(place, 0x20), -At<float>(place, 0x28));
        const auto objects = Memory(Pointer(Main(0x880AC8)), 16 * 0x190);
        for (size_t i = 0; i < 16; ++i)
            if (const size_t at = i * 0x190; At<u32>(objects, at) == 1 && At<u32>(objects, at + 8) != 1) // +8: opened
                mark({At<float>(objects, at + 0x170) / Unit1200, At<float>(objects, at + 0x178) / Unit1200}, 1);
        for (const u64 work : Tasks("Y_NpcSymbolDraw")) {
            const auto s = Memory(work, 0x1C);
            if (!s[0x1A]) mark({At<float>(s, 0xC) / Unit1200, At<float>(s, 0x14) / Unit1200}, 2);
        }
        const float sight = Flag(0x1012) ? 5 : 2; // as far as the game's own map shows them
        const u64 list = Pointer(Main(0x880B18));
        for (size_t i = 0; i < 15; ++i) {
            const auto e = Memory(list + i * 0x7C0 + 0x48, 0x20);
            const u64 model = At<u64>(e, 0x10);
            if (!At<u64>(e, 0) || !At<u64>(e, 0x18) || !model) continue;
            const auto at = Memory(model + 0x360, 12);
            const Floor::Spot s{At<float>(at, 0) / Unit1200, At<float>(at, 8) / Unit1200};
            if (const auto [c, r] = cell(s); known(c, r) && std::hypot(s.x - f.player.x, s.y - f.player.y) < sight) f.enemies.push_back(s);
        }
        f.on = true;
        return f;
    }

private:
    static constexpr float Unit1200 = 1200;
    bool Flag(u32 n) const { return Get<u32>(Pointer(Main(0x4A89FF0)) + n / 32 * 4) >> (n % 32) & 1; }
    /// The player's names, as the save stores them: two bytes a letter.
    void ReadNames() {
        const auto word = [&](u64 at) {
            const auto raw = Memory(Main(at), 16);
            std::string s;
            for (size_t i = 0; i + 1 < raw.size() && raw[i] == 0x80 && raw[i + 1] >= 0x80 && raw[i + 1] <= 0xDE; i += 2) s += char(raw[i + 1] - 0x60);
            return s;
        };
        names.first = word(0x9B8A38); names.surname = word(0x9B8A4A); names.full = names.first + " " + names.surname;
    }
    p3p_talk::Names names;
    /// Work pointer of the first running task with this name, 0 if there is none.
    u64 Task(std::string_view name) const { const auto all = Tasks(name, 1); return all.empty() ? 0 : all[0]; }
    std::vector<u64> Tasks(std::string_view name, size_t most = 16) const {
        std::vector<u64> found;
        const auto heads = Memory(Main(0x1D201AE0), 3 * 8);
        for (size_t h = 0; h < 3; ++h) {
            int left = 512; // a list changed mid-walk must not loop forever
            for (u64 t = At<u64>(heads, h * 8); t && left; --left) {
                const auto task = Memory(t, 0x58);
                if (!std::strncmp(reinterpret_cast<const char*>(task.data()), name.data(), 24)) {
                    found.push_back(At<u64>(task, 0x48));
                    if (found.size() == most) return found;
                }
                t = At<u64>(task, 0x50);
            }
        }
        return found;
    }
    std::string Place() const {
        const u64 work = Task("field 2d panel");
        if (!work) return {};
        const auto panel = Memory(work, 0x28);
        const u32 current = At<u32>(panel, 0xC);
        if (current > 1) return {};
        // A new name waits in the other slot until the panel has slid in, which it never does while hidden.
        u64 text = At<u64>(panel, 0x18 + 8 * size_t(!current));
        if (!text) text = At<u64>(panel, 0x18 + 8 * size_t(current));
        if (!text) return {};
        const auto raw = Memory(text, 48);
        const auto end = std::find(raw.begin(), raw.end(), u8{});
        if (end == raw.end() || std::any_of(raw.begin(), end, [](u8 c) { return c < 32 || c > 126; })) return {};
        return {raw.begin(), end};
    }
    static constexpr u64 Members = 0x4A1C6AC, Stock = 0x4A1C468;
    struct Unit { bool enemy{}; int id{}, hp{}, sp{}; };
    u64 Main(u64 offset) const { return host.main_base + offset; }
    Bytes Memory(u64 at, size_t n) const {
        if (!at || at + n < at || !host.is_mapped(host.userdata, at, n)) throw std::runtime_error("memory unavailable");
        Bytes b(n);
        if (!host.read_memory(host.userdata, at, b.data(), n)) throw std::runtime_error("memory read failed");
        return b;
    }
    template<class T> T Get(u64 at) const { return At<T>(Memory(at, sizeof(T)), 0); }
    u64 Pointer(u64 at) const {
        const u64 p = Get<u64>(at);
        if (!p || p % 2) throw std::runtime_error("pointer unavailable");
        return p;
    }
    u64 Table(u64 got) const { return Pointer(Pointer(Main(got))); }
    static Persona ParsePersona(const Bytes& b, size_t at) {
        Persona p{At<u16>(b, at + 2), At<u8>(b, at + 4), {}};
        for (size_t k = 0; k < 8; ++k) p.skills[k] = At<u16>(b, at + 12 + k * 2);
        return p;
    }
    Unit ReadUnit(u64 action) const {
        const u64 unit = Pointer(action + 0x38);
        const auto stats = Memory(Pointer(unit + 0xCF0), 12);
        Unit u{Get<u8>(unit + 0xA2) != 0, At<u16>(stats, 2), At<u16>(stats, 8), At<u16>(stats, 10)};
        if (u.enemy ? u.id >= 368 : u.id < 1 || u.id > 8) throw std::runtime_error("invalid unit");
        return u;
    }
    std::string Name(const Unit& u) const {
        static constexpr const char* party[9]{"", "You", "Yosuke", "Chie", "Yukiko", "Rise", "Kanji", "Naoto", "Teddie"};
        return u.enemy ? Text(0x880558, 0x15, u.id, 368, "Enemy") : party[u.id];
    }
    // shortcut: the English tables' row widths; another game language falls back to "Skill 12",
    // read its widths from the name getters when a player needs it.
    std::string Text(u64 got, size_t width, int id, int count, const char* kind) const {
        std::string fallback = std::string(kind) + " " + std::to_string(id);
        if (id < 0 || id >= count) return fallback;
        const auto raw = Memory(Table(got) + u64(id) * width, width);
        const auto end = std::find(raw.begin(), raw.end(), u8{});
        if (end == raw.begin() || end == raw.end() || std::any_of(raw.begin(), end, [](u8 c) { return c < 32 || c > 126; }))
            return fallback;
        return {raw.begin(), end};
    }
};
} // namespace p4g

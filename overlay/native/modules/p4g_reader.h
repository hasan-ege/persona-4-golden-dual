// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Read-only Persona 4 Golden reader (update v0.2.0, build 66B2B6D5...). Every address was traced
// from that executable and checked live against the game's screen.
#include "core/mods/dsmod_module_abi.h"
#include "p3p_talk.h"
#include "p4g_drive.h"
#include <optional>
#include <functional>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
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
struct MonthGrid { int first{}, days{}, column{}; }; // counter of the month's 1st, its length, the column (0 = Sunday) of the 1st
inline MonthGrid MonthOf(int counter) {
    MonthGrid g{counter - ToDate(counter).day + 1};
    g.column = ToDate(g.first).weekday;
    while (g.days < 31 && ToDate(g.first + g.days).month == ToDate(counter).month) ++g.days;
    return g;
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
    int Hp(int max_hp) const { return type == 1 ? std::max((max_hp * cost / 100 + add) >> half, 1) : 0; } // as 0x781D0 reckons, rounding down
    int Sp() const { return type == 2 && cost + add ? std::max((cost + add) * (triple ? 3 : 1) >> half, 1) : 0; }
    std::string Cost(int max_hp) const {
        if (const int sp = Sp()) return std::to_string(sp) + " SP";
        return type == 1 ? std::to_string(Hp(max_hp)) + " HP" : std::string{};
    }
    std::string name;
    int add{}; bool half{}, triple{}; // half: Arms Master or Spell Master, triple: a piece of equipment that does so
    bool free{}, last{};              // free: can always be used, last: may cost the last HP but one
    bool Attack() const { return element >= Phys && element <= Dark; }
    /// Whether whoever has this much left cannot use it, see 0x78430.
    bool Beyond(int hp, int max_hp, int sp) const { return !free && (type == 2 ? Sp() > sp : type == 1 && (last ? Hp(max_hp) > hp : Hp(max_hp) >= hp)); }
};
/// What an effect of a weapon or armour adds to stat k: St, Ma, En, Ag, Lu (0x7C860).
inline int StatEffect(int effect, size_t k) {
    static constexpr int first[5]{0x01, 0x0B, 0x06, 0x10, 0x15}, ten[5]{0x56, 0x58, 0x57, 0x59, 0x5A}, all = 0x3F, all_ten = 0x8B;
    if (effect == ten[k] || effect == all_ten) return 10;
    for (const int from : {first[k], all}) if (effect >= from && effect < from + 5) return effect - from + 1;
    return 0;
}
inline constexpr const char* People[9]{"", "You", "Yosuke", "Chie", "Yukiko", "Rise", "Kanji", "Naoto", "Teddie"};
struct Persona { int id{}, level{}; std::array<int, 8> skills{}; std::array<int, 5> stats{}; bool operator==(const Persona&) const = default; }; // St, Ma, En, Ag, Lu
/// What a battle has done to someone for now: the status record's flags at +0xC and +0x14, and its stages, four bits each, from +0x1C on.
struct Condition {
    int attack{}, defense{}, agility{}; // above 0 raised, below lowered
    bool down{}, mirror{}, veil{};      // mirror: Tetrakarn throws physical attacks back, veil: Makarakarn the others
    bool power{}, mind{}, shield{}, tetraja{}, guard{}; // shield: Shield of Justice; guard: until its next turn
    std::array<bool, 4> wall{}, broken{}; // Fire, Ice, Elec, Wind: a wall resists for a while, a break takes the resistance away
};
inline Condition ConditionOf(const Bytes& status) {
    const auto stage = [&](size_t half) { const int v = At<u8>(status, 0x1C + half / 2) >> (half % 2 * 4) & 15; return v > 7 ? v - 15 : v; };
    const auto either = [&](size_t a, size_t b) { return stage(a) ? stage(a) : stage(b); };
    const u32 flags = At<u32>(status, 0x14);
    const auto on = [&](int bit) { return (flags >> bit & 1) != 0; };
    const auto half = [&](size_t at, bool high) { return (At<u8>(status, at) >> (high ? 4 : 0) & 15) != 0; };
    Condition c{either(0, 1), stage(3), either(2, 4), (At<u32>(status, 0xC) >> 20 & 1) != 0, on(17), on(18), on(19), on(20), on(16), on(24), (At<u16>(status, 0) >> 9 & 1) != 0};
    c.wall = {half(0x22, false), half(0x22, true), half(0x23, false), half(0x23, true)};
    c.broken = {half(0x20, false), half(0x20, true), half(0x21, true), half(0x21, false)}; // stored Fire, Ice, Wind, Elec
    return c;
}
/// What an affinity comes to under a condition; `element` 0 to 7, `label` as AffinityLabel() gives it or "?".
inline std::string Affinity(std::string label, int element, const Condition& c) {
    if (element == Phys ? c.mirror : c.veil) return "Rpl";
    if (c.guard && label == "Wk") label = "-"; // guarding covers a weakness
    if (element < Fire || element > Wind) return label;
    const size_t i = size_t(element - Fire);
    if (c.broken[i] && label != "Wk" && label != "?") label = "-";
    return c.wall[i] && (label == "Wk" || label == "-") ? "Str" : label;
}
/// What protects someone or makes the next blow stronger, for a line under the name.
inline std::string Protection(const Condition& c) {
    std::string out;
    const auto add = [&](bool is, const char* what) { if (is) out += (out.empty() ? "" : ", ") + std::string(what); };
    add(c.guard, "Guarding"); add(c.shield, "Shield of Justice"); add(c.mirror, "Tetrakarn"); add(c.veil, "Makarakarn"); add(c.tetraja, "Tetraja");
    static constexpr const char* walls[4]{"Red Wall (Fire)", "White Wall (Ice)", "Blue Wall (Elec)", "Green Wall (Wind)"};
    for (size_t i = 0; i < 4; ++i) add(c.wall[i], walls[i]);
    add(c.power, "Power Charge"); add(c.mind, "Mind Charge");
    return out;
}
struct Enemy { int id{}; std::string name; std::array<std::string, 7> affinity; u64 action{}; Condition state{}; float side{}; }; // affinity "?": not discovered yet; side: how far right of the others the party sees it
/// The stages as a line for a label with colour tags: raised ones orange, lowered ones blue.
inline std::string Stages(const Condition& c) {
    std::string out;
    for (const auto& [name, v] : {std::pair{"At", c.attack}, {"Df", c.defense}, {"Hit", c.agility}})
        if (v) out += std::string(out.empty() ? "" : " ") + (v > 0 ? "{c:#FFFFA83C}" : "{c:#FF6EC8FF}") + name + (v > 0 ? "+" : "-") + "{/c}";
    return out;
}
struct Turn { std::string name; bool ally{}; u64 key{}; };
/// What comes after `order`, up to `n` turns: whoever has acted goes to the end of the round, which starts at `round` behind the extra turns.
/// shortcut: as if nobody's speed changed; the game sorts the round anew when it does, and the list follows then.
inline std::vector<Turn> Ahead(std::vector<Turn> order, size_t round, size_t n) {
    const size_t all = order.size();
    for (size_t i = round; round < all && order.size() < n; i = i + 1 < all ? i + 1 : round) order.push_back(Turn(order[i]));
    if (order.size() > n) order.resize(n);
    return order;
}
/// Whether a command is aimed at the whole side at once, as 0xC448 has it: `reach` is byte 0xC of the skill's record. Command 4 only looks at someone.
inline bool Whole(int command, int reach) { return command != 4 && (reach == 1 || reach == 2); }
/// The strip of turns on its way from one order to the next: how many places each still has to go.
struct Strip {
    static constexpr size_t Shown = 7;
    std::vector<Turn> now; Turn gone;                 // `gone` slides out on the left
    std::array<float, Shown> away{}; float left{};    // left: 1 where it stood, 0 out
    void Next(std::vector<Turn> next) {
        if (next.size() == now.size() && std::ranges::equal(next, now, {}, &Turn::key, &Turn::key)) return;
        std::array<float, Shown> from{}; std::array<bool, Shown> used{};
        if (!now.empty()) for (size_t i = 0; i < next.size(); ++i) {
            size_t j = i;
            while (j < now.size() && (used[j] || now[j].key != next[i].key)) ++j;
            if (j == now.size()) { j = i; while (j-- > 0) if (!used[j] && now[j].key == next[i].key) break; }
            if (j < now.size()) { used[j] = true; from[i] = float(j) + away[j] - float(i); }
            else from[i] = float(Shown - i);          // new: from beyond the right edge
        }
        left = !now.empty() && !next.empty() && !used[0] ? 1.0f : 0.0f;
        if (left > 0) gone = now[0];
        now = std::move(next); away = from;
    }
    void Step() { for (auto& a : away) a = std::abs(a) < 0.01f ? 0 : a * 0.8f; left = left < 0.01f ? 0 : left * 0.8f; }
};
struct Ally { int id{}; std::string name; int hp{}, most{}, sp{}, orders{}; u64 action{}; bool down{}; };
struct Item { int id{}, count{}; std::string name; };
/// A quest you have been given: its row in the game's list, which also has those you have not, and what its name goes by.
struct Quest { int row{}, id{}; bool fresh{}, done{}; bool operator==(const Quest&) const = default; };
/// What the cursor of one of the pause menu's pages points at.
struct Inside {
    enum What { None, Skill, Item, Gear, Sheet, Link, Quests, System } what{};
    int id{}, count{};              // Skill and Item: which, and how many there are of it
    int member{}, category{-1};     // Gear: whose, and which kind, -1 while that is open; `id` the one to change to
    Persona who; int hp{}, sp{};    // Sheet: whose HP and SP it fights with
    int arcana{}, rank{}; bool up{}; // Link, `up`: it has just reached that rank
    std::vector<Quest> quests; int row{}, rows{}; u64 at{}; // Quests and System: the game's cursor and how long its list is
    std::vector<int> entries; bool deep{}, strange{}; // System: what its rows are; `deep` while one is open; `strange` if they are not the known ones and stay the game's
    bool operator==(const Inside&) const = default;
};
/// How somebody stands with `exp` more points: the level they reach, what is left to the one after it and how far they are on the way, in thousandths.
struct Growth { int level{}, left{}, way{}; };
template <class Needs> Growth Grow(int level, int64_t exp, Needs needs) {
    while (level < 99 && exp >= needs(level + 1)) ++level;
    if (level >= 99) return {99, 0, 1000};
    const int64_t from = needs(level), to = needs(level + 1);
    return {level, int(to - exp), to > from ? int(std::clamp<int64_t>((exp - from) * 1000 / (to - from), 0, 1000)) : 0};
}
/// A member or a Persona on the page about the battle's result.
struct Spoil { std::string name; int persona{}, level{}, hp{}, most{}, sp{}, most_sp{}, gain{}; Growth now; };
struct Spoils { std::vector<Spoil> party, stock; bool added{}; };
struct Battle {
    bool active{};
    bool over{};             // won or escaped: the fighters are gone and the game shows its result
    std::vector<Turn> order; // [0] acts now
    std::vector<Enemy> enemies;
    std::vector<Ally> allies;
    int actor{};             // party member whose attacks to list
    std::string actor_name;
    bool now{};              // it is that member's turn
    int sp{}, hp{};
    bool mute{};             // it cannot use any skill
    bool lost{};             // the player's own character has fallen, which ends the game
    std::vector<Skill> skills;
};
/// What the game is waiting for in battle: the command ring, one of its lists or a target.
struct Menu { Mode mode{Mode::None}; int cursor{-1}, count{}; uint64_t at{}, top{}; int seen{}; std::vector<int> targets; bool all{}; std::vector<int> entries; bool ready{true}; uint32_t shut{}; }; // where the cursor and the first visible row are kept
/// What the game asks before it takes a command (0x48620), about who acts and the battle.
struct Offer { int encounter{}, party{}, skills{}, items{}; bool leader{}, mayChange{}, sealed{}, mayEscape{}, tutorial{}; };
/// The commands it refuses then, a bit for each row of its ring: Analysis, Tactics, Guard, Attack, Skill, Persona, Item, Escape.
inline uint32_t Shut(const Offer& t) {
    const bool alone = t.encounter == 0x215; // one battle takes nothing but a skill
    const bool open[8]{!alone && !t.tutorial, !alone && t.leader && t.party > 1 && !t.tutorial, !alone, !alone, t.skills && !t.sealed,
                       !alone && t.mayChange && !t.sealed && !t.tutorial, !alone && !t.tutorial && t.items, !alone && t.mayEscape};
    uint32_t shut = 0;
    for (int i = 0; i < 8; ++i) shut |= uint32_t(!open[i]) << i;
    return shut;
}
/// A line of a menu in the Velvet Room; closed ones are greyed out.
struct Line { std::string name; bool open{}; int card{-1}; }; // card: the picture of a fan of cards, which has no text
/// The full Persona that has to forget one of its skills for a new one.
struct Learning { bool open{}, choosing{}; Persona who; int fresh{}, cursor{-1}; uint64_t at{}; }; // cursor: 8 is the new one
/// One line of a shop's list. left: how many can still be bought, or when selling how many there are; 0 is greyed out.
constexpr int AllMaterials = 0x500; // "Sell all materials", in the place of an item
struct Ware { int id{}; u32 price{}; int left{}; bool fresh{}; std::array<std::array<int, 2>, 2> needs{}; }; // needs: what the trader takes for it, item and number
/// What all the game's shops have in common: they run on one task, next to one of their own that draws them.
struct Shop {
    enum Kind { Armory, Pharmacy, Books, Market, Trader, Tailor };
    enum Step { Nothing, Menu, Who, List, Count, Confirm };
    int kind{-1}; Step step{Nothing}; bool selling{};
    std::vector<int> entries; // of its menu: 0 weapons, 1 armour, 2 accessories, 3 to 7 the wares of the other shops, 8 sell, 9 and 12 talk, 10 leave
    std::vector<int> members; // whom the armory sells to
    int category{}, who{}, tab{}, amount{}, cursor{};
    std::vector<Ware> wares;
    bool News() const { return step == Menu && entries.empty(); } // the bookstore announces its new books before its menu
};
/// The Persona a list points at: in the Velvet Room the outcome of a fusion, one to fuse, or a page of the compendium (none: it shows a menu or the sheet
/// itself); after a battle the one on the card at the cursor.
struct Study { bool open{}, words{true}, known{}, card{}; Persona who; };
/// A line of the game's text with what it inserts written out: 0x44 a word or number of the script's, 0x45 the item the script means, 0x84 a certain item
/// (0x2C9DE0, 0x2C9F90, 0x2CAD80). `word` and `item` give the text for a number. Three marks its font has and this screen's has not become plain ones.
template <class W, class I> std::vector<u8> Filled(std::span<const u8> raw, W&& word, I&& item) {
    std::vector<u8> out;
    for (size_t j = 0; j < raw.size() && raw[j];) {
        const u8 c = raw[j];
        if (c < 0x80) { out.push_back(c); ++j; continue; }
        const size_t n = c < 0xF0 ? 2 : 2 + size_t(std::max(0, (c & 15) - 1)) * 2;
        if (j + n > raw.size()) break;
        const auto number = [&](size_t at) { return u32(u8(raw[j + at] - 1)) | (raw[j + at + 1] == 0xFF ? 0 : u32(u8(raw[j + at + 1] - 1)) << 8); };
        const u8 f = raw[j + 1];
        std::string text;
        if (c < 0xF0) text = c != 0x82 ? "" : f == 0xC3 ? "*" : f == 0xC2 ? "O" : f == 0x8A ? "-" : "";
        else if (f == 0x44 && n >= 4) text = word(number(2));
        else if (f == 0x45 && n >= 8) text = item(number(6), true);
        else if (f == 0x84 && n >= 8) text = item(number(6), false);
        if (text.empty()) out.insert(out.end(), raw.begin() + long(j), raw.begin() + long(j + n)); // left as it is: Decode knows it or gives up
        else out.insert(out.end(), text.begin(), text.end());
        j += n;
    }
    out.push_back(0);
    return out;
}
/// The step a shop is in, from the state its task counts; -1 for the ones in between.
inline int ShopStep(int state) {
    switch (state) {
    case 6: case 7: return Shop::Menu;
    case 8: case 9: return Shop::Who;
    case 10: case 11: case 18: case 19: return Shop::List;
    case 12: case 20: return Shop::Count;
    case 13: case 21: case 22: return Shop::Confirm;
    default: return -1;
    }
}
/// One line of the list of saved games.
struct Slot { bool used{}; int month{}, day{}, weekday{}, level{}, hours{}, minutes{}, difficulty{}; std::string time, name, place; };
/// The game's double-byte letters as plain ones: names are typed in them.
inline std::string Plain(std::string_view s) {
    std::string out;
    for (size_t i = 0; i < s.size(); ++i) {
        const u8 c = u8(s[i]), d = i + 1 < s.size() ? u8(s[i + 1]) : 0;
        if (c < 0x80) out += char(c);
        else {
            ++i;
            if (c == 0x82 && d >= 0x4F && d <= 0x58) out += char('0' + d - 0x4F);
            else if (c == 0x82 && d >= 0x60 && d <= 0x79) out += char('A' + d - 0x60);
            else if (c == 0x82 && d >= 0x81 && d <= 0x9A) out += char('a' + d - 0x81);
            else out += c == 0x81 && d == 0x40 ? ' ' : '?';
        }
    }
    return out;
}
/// What a piece of equipment does, and who can use it (bit = member + 4).
struct Gear { u32 kind{}; std::array<int, 4> values{}; int effect{}; u32 wearers{}; }; // At, Hit, Df, Ev
/// A change with its sign and the colour of its direction, for a label that reads colours.
inline std::string Change(int from, int to) {
    if (from == to) return "{c:#FF8C8C8C}same{/c}";
    return (to > from ? "{c:#FF5ADC78}+" : "{c:#FFFF6E50}") + std::to_string(to - from) + "{/c}";
}
struct Choice { std::vector<std::string> options; int cursor{-1}; uint64_t at{}; };
/// The page of a conversation the game shows now; key 0 = no message window is open.
struct Talk { u64 key{}; std::string speaker, text; bool window{}; u64 at{}; bool open{}, done{}; }; // window: the usual brown one, not a help box or a film's subtitle; at: that window; open: it is done unfolding and writes; done: past its last page, about to close
/// The largest text size from `most` down to `least` at which every line fits, so that they all share one.
/// `advance`: the letters' widths from ' ' on, at size 1.
inline int TextSize(const std::string& lines, const std::array<float, 96>& advance, float room, int most, int least) {
    float widest = 0, at = 0;
    for (const unsigned char c : lines) {
        at = c == '\n' ? 0 : at + (c >= 32 && c < 128 ? advance[c - 32] : 4.0f);
        widest = std::max(widest, at);
    }
    while (most > least && widest * float(most) > room) --most;
    return most;
}
/// `line` in the colour `rgb` at the given opacity, for a label that has that colour by itself.
inline std::string Appearing(const std::string& line, int alpha, const char* rgb = "FFFFFF") {
    if (alpha >= 255 || line.empty()) return line;
    char tag[20];
    std::snprintf(tag, sizeof tag, "{c:#%02X%s}", unsigned(std::max(alpha, 0)), rgb);
    return tag + line + "{/c}";
}
/// How opaque lettering is in its n-th frame: all of it evenly, in the three frames the game takes.
inline int FadeIn(int n) { return std::clamp(n * 85, 0, 255); }
/// The portrait beside the message window: who, which expression, what clothes; `level` 0 to 15 while it fades,
/// `slide`: how many pixels right of its place it still is on its way in.
/// `lids`: the closed eyes, a picture of their own that belongs `lids_y` pixels down the portrait; `shut`: the game shows them right now.
struct Face { std::string id; int level{}; u32 w{}, h{}; u64 pixels{}; bool shut{}; u32 lids_w{}, lids_h{}; u64 lids{}; int lids_y{}, slide{}; };
/// What the game is doing outside of play. `title` is the title screen's state, -1 without it.
/// The tunnel of tilted frames the game falls through on the way into a dungeon: 0 dark, 1 falling, 2 the white after it; -1 none.
struct Tunnel {
    int state{-1}; float at{}, turn{}, grow{};
    struct Part { bool on{}; float size{}, angle{}; }; // `size` in the game's own scale, degrees clockwise
    static constexpr int Frames = 18;
    /// The light that opens before the frames come, `at` 0 to 40. shortcut: grows up to 1.8 times the game's, whose shape only has to fill the top screen.
    Part Light() const {
        const float x = std::clamp(at / 40, 0.0f, 1.0f), y = 1 - x, e = 0.03f * x * y * y + 0.3f * x * x * y + x * x * x;
        return {state == 1 && at <= 40, 3 * e * (1 + 0.8f * e), 53.5f * e - 45};
    }
    /// Frame i in the order the game paints them, only while it reaches the lower screen.
    Part Frame(int i) const {
        static constexpr float Size[Frames]{1.4286f, 0.75f, 0.55f, 0.315f, 0.1386f, 0.0983f, 0.0639f, 0.0415f, 0.0249f, 0.0249f, 0.0149f, 0.0063f, 0.0038f, 0.0024f, 0.0015f, 0.001f, 0.0006f, 0.0003f};
        const float size = Size[i] * grow;
        return {state == 1 && turn <= 140 && size > 1.2f && size < 7.4f, size, turn - 116 + (i == 0 ? -40.0f : i == 1 ? -55.0f : i < 9 ? -40.0f : 0.0f)};
    }
    /// 0 black, then 24 steps from grey to white; white again once it is over, for as long as the page stays.
    int Ground() const { return state == 2 || state < 0 ? 24 : state != 1 || at <= 40 ? 0 : 1 + int(23 * std::clamp((at - 40) / 93, 0.0f, 1.0f)); }
};
/// The All-Out Attack's cut-in: every member's plane of colour runs through both screens, up and down in turn; `in` and `out` in steps of 1/60 s.
struct Charge {
    int count{}, in{}, out{};
    static constexpr int Comes = 10, Rests = 20, Over = 12; // measured from the end of the question: they come 7 to 14 steps after it
    void Next(int panels) {
        if (!panels && (!count || out > Over)) { *this = {}; return; }
        count = std::max(count, panels); ++in;
        if (out || panels < count) ++out; // shortcut: the game frees the panels some 7 steps after they start to leave; find its own counter if that shows
    }
    bool On() const { return count > 1 && in > Comes && out <= Over; }
    /// How far member i's plane is from its place, in heights of this screen, down is positive.
    float Away(int i) const {
        const float left = 1 - std::clamp(float(in - Comes) / (Rests - Comes), 0.0f, 1.0f), gone = float(out) / Over;
        return (i % 2 ? -1.0f : 1.0f) * (out ? -gone * gone : left * left);
    }
};
/// A flat shape of triangles, in the game's 1/4096 units.
struct Mesh { std::vector<int16_t> points; std::vector<u16> corners; };
/// How far to the right each spot is for somebody at `eye` who faces the middle of them. Floor coordinates x, z.
inline std::vector<float> LeftToRight(std::pair<float, float> eye, const std::vector<std::pair<float, float>>& spots) {
    float x{}, z{};
    for (const auto& s : spots) { x += s.first / float(spots.size()); z += s.second / float(spots.size()); }
    std::vector<float> out;
    for (const auto& s : spots) out.push_back((eye.second - z) * s.first + (x - eye.first) * s.second);
    return out;
}
/// The size of outline i of six around the title's logo while `turn` takes the screen from yellow (0) to blue (1): the game's own, which stops at 5.
/// On this screen, further down, they run on past it.
inline float Outline(int i, float turn) { return 1 + 4 * std::max(0.0f, (turn - 0.1f * float(i) - 0.2f) / 0.4f); }
/// The white the opening film ends in, while the title comes out of it: whole until the title's 7th state, then gone in two stages, the first of 15 steps. The count stops
/// where a button cuts it short, so nothing of it is left from the 9th state on.
inline float Whiteness(int title, int stage, float step) { return title < 7 ? 1 : title > 8 || stage > 2 ? 0 : std::clamp(1 - (float(std::max(stage, 1) - 1) * 15 + step) / 56, 0.0f, 1.0f); }
/// The game's way into a battle: the picture blurs outward from its middle, then the battle opens in a bulging window that grows out of there.
struct Dash {
    int state{}; float at{}; int blur{}; // 2 blurring, 1 opening, 3 done; `at` 0 to 30, half a step a frame; the blur's strength 0 to 32
    float open{};                         // the window's steps, which go on down here after the 30th
    bool veiled{};                        // the blur has been at its strongest: this screen is all black and may change its page
    static constexpr float Past = 45;     // the window has left this screen
    void Next(const Dash& now) {
        const float was = open; const bool full = veiled && state == 2;
        *this = now;
        if (state == 2) veiled = full || blur >= 32;
        else if (state == 1) { open = at; veiled = true; }
        else if (was > 0 && was < Past) { open = std::max(was, 30.0f) + 0.5f; veiled = true; }
    }
    bool On() const { return state == 2 || (veiled && open < Past); }
    /// How dark it is, 0 to 8.
    int Veil() const { return veiled ? 8 : std::clamp(blur / 4, 0, 8); }
    /// Where the window's lower edge is, in thousandths of 784 px from the top screen's middle, 927 px above this screen: 560 of the game's 544 lines from the
    /// middle at the 30th step. Before that the black picture rests a little higher, with the edge out of sight.
    int Size() const { return std::max(1100, int(std::lround(open / 30 * 560 * 2.33f / 784 * 1000))); }
};
/// The battle's results: two yellow circles run over the top screen (`in`, half a step a frame), a black edge at 45 degrees cuts them off (`out`).
struct Spill {
    float in{}, out{}, edge{}; // `edge`: x + y of the black edge in the game's 960 by 544, which runs on down here
    static constexpr float Covered = 11, Begins = 888, Ends = 1885; // where the edge comes into this screen and leaves it
    void Next(float inward, float outward) {
        in = inward; out = outward;
        edge = out > 0 ? 141.4f * (out + 0.5f) : edge > 0 && edge < Ends ? edge + 70.7f : 0;
    }
    /// The circles' radius: they come with the third step. Up there they stop with the screen full, here they go on.
    float Radius() const { return in < 3 ? 0 : 148 + 113 * (in - 3); }
    bool Flooding() const { return in >= 3 && in < Covered; }
    /// What is left of the yellow over the page that came under it, 0 to 32.
    int Glow() const { return in < Covered ? 0 : std::clamp(int(32 - (in - Covered - 2) * 6), 0, 32); }
};
struct Scene {
    static constexpr int PressAny = 9, TitleMenu = 29;
    int title{-1}, cursor{}; uint64_t at{};
    float flash{};               // how white the title still is after the opening film
    float turn{}; int hue{};     // the title's way from yellow to blue, and which colour its first outline has
    bool field{}, calendar{}, movie{}, saves{}, naming{}, event{}, loading{}, black{};
    Tunnel tunnel;
    int panel{};                 // the list of saved games: 0 not up, 1 to 4 opening, 5 to 9 up, 10 closing
    int noise{};                 // how strong the static of a skipped scene is, 0 to 10
    std::array<float, 4> bands{}; // its rolling bands, in the game's 544 lines
};
/// The list of saved games opens with a yellow disc on black: its radius on this screen `n` samples after the start.
/// Measured on the top screen, 1.65 n^2 at 640 px across. Its middle stays up there, 770 px above this screen: it comes in with the 12th
/// and has covered everything, 2089 px away, by the 20th.
inline int DiscAt(int n) { return n <= 0 ? 0 : int(std::lround(5.767 * n * n)); }
/// How dark that list is `n` samples after it starts to close; measured too.
inline float ShutAt(int n) { const float left = std::clamp(1 - float(n) / 30, 0.0f, 1.0f); return 1 - left * std::sin(left * 1.5707963f); }
/// How far the game has blacked out the top screen, and in which of its three shapes.
struct Fade {
    enum Shape { Flat = 1, Wipe = 2, Iris = 3 };
    int shape{Flat}; float amount{}; // 1 = all covered
    bool opening{}, white{};
};
/// `state`: 0 none, 1 to 2 closing, 3 closed, 4 to 5 opening. The wipe is ten frames shorter than the rest.
inline Fade FadeAt(uint32_t state, uint32_t shape, uint32_t frames, float at) {
    Fade f{shape == Fade::Wipe || shape == Fade::Iris ? int(shape) : int(Fade::Flat), 0, state > 3};
    if (state < 1 || state > 5) return f;
    if (state == 3) { f.amount = 1; return f; }
    const float cut = f.shape == Fade::Wipe ? 10.0f : 0.0f, length = float(frames) - cut;
    f.amount = length < 1 || !std::isfinite(at) ? 1.0f : std::clamp((at - (state == 2 ? 0.0f : cut)) / length, 0.0f, 1.0f);
    return f;
}
/// How white the top screen is `n` frames after a battle is lost: it glares slowly, then goes all white.
inline float WhiteOut(int n) { return n <= 57 ? 0.0f : n < 147 ? float(n - 57) / 180 : std::min(1.0f, 0.5f + float(n - 147) / 48); }
/// The dungeon floor as far as the player has walked it. Cells are 1200 world units.
struct Floor {
    static constexpr int Cols = 16, Rows = 24;
    /// A room as the game's map draws it: up to three pieces, each with a picture for its kind and part (0: a room of
    /// one piece). `w` x `h` cells before `turn` quarters to the left; col, row is the corner once turned.
    struct Piece {
        int col{}, row{}, kind{}, part{}, turn{};
        int W() const { return kind == 7 || kind == 8 || (kind > 8 && part == 2) ? 2 : 1; }
        int H() const { return part == 1 && kind == 2 ? 2 : part == 1 && (kind == 11 || kind == 12) ? 3 : W(); }
        int Wide() const { return turn % 2 ? H() : W(); }
        int Tall() const { return turn % 2 ? W() : H(); }
    };
    struct Spot { float x{}, y{}; };
    bool on{};
    std::vector<Piece> pieces;
    Spot player;
    float heading{}; // clockwise from up, radians
    std::vector<Spot> enemies, chests, people, stairs;
    /// One byte of a cell in the game's grid: 0 in use, 1 a room's first cell (low half) or its stairs (high half), 4 the room's kind, 5 its turn.
    static u8 Byte(const Bytes& grid, int c, int r, size_t field) {
        const size_t i = 0xDC + size_t(r) * 0x100 + size_t(c) * 0x10 + field;
        return c >= 0 && c < Cols && r >= 0 && r < Rows && i < grid.size() ? grid[i] : u8{};
    }
    /// Every piece of the floor. Where the parts of a room lie, by its turn, is the game's own table (0x63A79C on).
    static std::vector<Piece> Pieces(const Bytes& grid) {
        static constexpr u8 at[][4][2]{{{0, 0}, {0, 1}, {1, 0}, {0, 0}}, {{1, 1}, {1, 0}, {0, 0}, {0, 1}},                             // 2
                                       {{0, 0}, {0, 2}, {2, 2}, {2, 0}}, {{1, 0}, {0, 0}, {0, 1}, {1, 1}},                             // 9, 10
                                       {{0, 0}, {0, 2}, {2, 0}, {0, 0}}, {{1, 0}, {0, 0}, {0, 1}, {1, 1}},                             // 11, 12
                                       {{0, 2}, {2, 2}, {2, 0}, {0, 0}}, {{1, 1}, {1, 0}, {0, 0}, {0, 1}}, {{2, 0}, {0, 0}, {0, 2}, {2, 2}}}; // 13, 14
        std::vector<Piece> out;
        for (int r = 0; r < Rows; ++r)
            for (int c = 0; c < Cols; ++c) {
                const int kind = Byte(grid, c, r, 4), turn = Byte(grid, c, r, 5) & 3;
                if (!Byte(grid, c, r, 0) || (Byte(grid, c, r, 1) & 15) != 1 || !kind || kind > 14) continue;
                if (kind != 2 && kind < 9) { out.push_back({c, r, kind, 0, turn}); continue; }
                const int first = kind == 2 ? 0 : kind < 11 ? 2 : kind < 13 ? 4 : 6;
                for (int part = 0; part < (kind > 12 ? 3 : 2); ++part) out.push_back({c + at[first + part][turn][0], r + at[first + part][turn][1], kind, part + 1, turn});
            }
        return out;
    }
    /// The stairs are no object of their own: one room of the floor has them, in the middle of its square of
    /// 2 x 2 cells. This is the first of the four; column -1 on a floor without.
    static std::pair<int, int> Stairs(const Bytes& grid) {
        if (grid.size() > 0xCF)
            for (int i = 0; i < 4; ++i)
                if (const int c = grid[0xCE] + i % 2, r = grid[0xCF] + i / 2; Byte(grid, c, r, 1) >> 4 == 2) return {c, r};
        return {-1, -1};
    }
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
    /// What a Persona makes of each element, in the order of Shown.
    std::array<std::string, 7> PersonaAffinity(int id) const {
        const auto row = Memory(Table(0x880750) + u64(id) * 0x20, 0x20);
        std::array<std::string, 7> out;
        for (size_t k = 0; k < Shown.size(); ++k) out[k] = AffinityLabel(At<u16>(row, size_t(Shown[k]) * 2));
        return out;
    }
    std::string PersonaName(int id) const { return Text(0x880728, 0x15, id, 256, "Persona"); }
    /// `member`: who would use them, for what their equipment does to the cost.
    std::vector<Skill> Skills(const std::array<int, 8>& ids, int member) const {
        const int passive = At<u16>(GearRecord(Worn(member, 2)), 0x24);
        const auto knows = [&](int id) { return passive == id || std::ranges::find(ids, id) != ids.end(); };
        const bool arms = knows(0x22B), spells = knows(0x22A), triple = ReadGear(Worn(member, 0)).effect == 0x8C || ReadGear(Worn(member, 1)).effect == 0x8C;
        const u64 kinds = Table(0x8806D0), records = Table(0x8805A0);
        std::vector<Skill> out;
        for (int id : ids) {
            if (id <= 0 || id >= 624) continue;
            Skill s{id, Get<u8>(kinds + u64(id) * 2), 0, 0, Text(0x880700, 0x17, id, 624, "Skill")};
            if (id < 472) { // only active skills have a record
                const auto r = Memory(records + u64(id) * 0x2C, 0x2C);
                s.type = r[6]; s.cost = At<u16>(r, 8); s.add = At<u16>(r, 10); // shortcut: 0x10 in r[0], a % of the SP, is left out; no one in the party has such a skill
                s.half = s.type == 1 ? arms : spells; s.triple = triple; s.last = r[0] & 1; s.free = r[1] & 2;
            }
            out.push_back(std::move(s));
        }
        return out;
    }
    /// What the fight asks right now, to be answered with A or B: 1 All-Out Attack, 3 follow-up, 5 run; 0: nothing.
    int Asked() const {
        const u64 work = Get<u64>(Pointer(Main(0x880528)));
        return work ? Question(Memory(work + 0x10D0, 0x20)) : 0;
    }
    /// Its kind stays after the answer; the picture that asks (+8 a friend, +0x18 the navigator) does not.
    static int Question(const std::vector<u8>& w) { const int kind = At<u16>(w, 0); return At<u64>(w, kind == 5 ? 0x18 : 8) && (kind == 1 || kind == 3 || kind == 5) ? kind : 0; }
    /// How many fight in the All-Out Attack that is on, 0: none. The panels of its cut-in stay loaded while it lasts.
    int Rush() const {
        const u64 work = Get<u64>(Pointer(Main(0x880528)));
        if (!work) return 0;
        // The panels (+0x1090, one each) are loaded while the question (+0x10D8) is up, and freed when the cut-in ends.
        const auto w = Memory(work + 0x1090, 0x50);
        if (At<u64>(w, 0x48)) return 0;
        int n = 0;
        while (n < 4 && At<u64>(w, size_t(n) * 8)) ++n;
        return n;
    }
    Battle ReadBattle(const Snapshot& hero) const {
        Battle b;
        const u64 work = Get<u64>(Pointer(Main(0x880528)));
        if (!work) { Crew(); return b; }
        b.active = true;
        if (!Get<u64>(work + 0x1C0) && Task("battle_result")) { b.over = true; return b; }
        // The unit list: every action holds its unit, and the unit its status record.
        std::set<u64> seen;
        const auto floor = [&](u64 action) { const u64 unit = Pointer(action + 0x38); return std::pair{Get<float>(unit + 4), Get<float>(unit + 12)}; };
        const u64 affinity = Table(0x8806E0), known = Pointer(Main(0x885630));
        for (u64 a = Get<u64>(work + 0x1C0); a; a = Get<u64>(a + 0x520)) {
            if (!seen.insert(a).second || seen.size() > 32) throw std::runtime_error("unit list changed");
            const Unit u = ReadUnit(a);
            if (!u.enemy && u.id == 1) b.lost = !u.hp;
            if (!u.enemy) b.allies.push_back({u.id, Name(u), u.hp, 0, u.sp, u.orders, a, ConditionOf(Memory(Pointer(Pointer(a + 0x38) + 0xCF0), 0x26)).down});
            if (!u.enemy || !u.hp) continue;
            Enemy e; e.id = u.id; e.name = Name(u); e.action = a;
            const auto row = Memory(affinity + u64(u.id) * 0x20, 0x20);
            const u8 bits = Get<u8>(known + u64(u.id)); // one bit per element, set once discovered (0x54610)
            for (size_t k = 0; k < Shown.size(); ++k)
                e.affinity[k] = bits >> Shown[k] & 1 ? AffinityLabel(At<u16>(row, size_t(Shown[k]) * 2)) : "?";
            e.state = ConditionOf(Memory(Pointer(Pointer(a + 0x38) + 0xCF0), 0x26));
            for (size_t k = 0; k < Shown.size(); ++k) e.affinity[k] = Affinity(e.affinity[k], Shown[k], e.state);
            b.enemies.push_back(std::move(e));
        }
        // The unit list has the newest first; the HP panel has the party's order, but is not there in every fight.
        const auto party = Crew();
        const auto place = [&](int id) { size_t i = 0; while (i < party.size() && party[i].id != id) ++i; return i; };
        std::ranges::reverse(b.allies);
        std::stable_sort(b.allies.begin(), b.allies.end(), [&](const Ally& x, const Ally& y) { return place(x.id) < place(y.id); });
        for (auto& a : b.allies) if (place(a.id) < party.size()) a.most = party[place(a.id)].most;
        // Extra turns (+0x3F8) come before the round order (+0x398); each holds 12 actions.
        std::vector<Unit> order; std::vector<u64> acts; size_t round{}; u64 lead{};
        for (const u64 list : {u64(0x3F8), u64(0x398)}) {
            const auto raw = Memory(work + list, 12 * 8);
            round = order.size();
            for (size_t i = 0; i < 12; ++i)
                if (const u64 a = At<u64>(raw, i * 8)) { order.push_back(ReadUnit(a)); acts.push_back(a); if (!lead && !order.back().enemy) lead = a; }
                else break;
        }
        // The game looks over the shoulder of whoever is next: the party stands around the enemies, not on one side.
        if (lead && !b.enemies.empty()) {
            std::vector<std::pair<float, float>> at;
            for (const auto& e : b.enemies) at.push_back(floor(e.action));
            const auto sides = LeftToRight(floor(lead), at);
            for (size_t i = 0; i < sides.size(); ++i) b.enemies[i].side = sides[i];
        }
        for (size_t i = 0; i < order.size(); ++i) b.order.push_back({Name(order[i]), !order[i].enemy, acts[i]});
        b.order = Ahead(std::move(b.order), round, Strip::Shown);
        const auto ally = std::find_if(order.begin(), order.end(), [](const Unit& u) { return !u.enemy; });
        if (ally != order.end()) {
            b.actor = ally->id; b.actor_name = Name(*ally); b.sp = ally->sp; b.hp = ally->hp; b.mute = ally->mute; b.now = ally == order.begin();
            if (ally->id == 1) {
                if (!hero.stock.empty()) b.skills = Skills(hero.stock[size_t(hero.selected)].skills, 1);
            } else {
                b.skills = Skills(ParsePersona(Memory(Main(Members) + u64(ally->id - 1) * 0x84 + 0x54, 0x30), 0).skills, ally->id);
            }
        }
        return b;
    }

    /// What the battle brings everyone, as 0x9ECD0 works it out. From step 6 on the game has `added` it, so only HP and SP are of use.
    std::optional<Spoils> ReadSpoils() const {
        const u64 work = Task("battle_result");
        if (!work) return {};
        const auto w = Memory(work, 0x740);
        const auto grown = [&](Spoil s, u64 exp, int gain, auto needs) { s.gain = gain; s.now = Grow(s.level, int64_t(exp) + gain, needs); return s; };
        Spoils all;
        std::vector<int> paid{1};
        for (size_t k = 0; k < 4; ++k) if (const int id = At<u16>(w, 0x70E + k * 2); id > 1 && id <= 8) paid.push_back(id);
        const auto stock = Memory(Main(Stock), 4 + 12 * 0x30);
        for (const auto& [id, hp, most, sp, most_sp] : Crew(paid)) {
            const auto m = Memory(Main(Members) + u64(id - 1) * 0x84, 0x84);
            Spoil s{Name(Unit{false, id}), 0, 0, hp, most, sp, most_sp};
            if (id == 1) {
                s.persona = At<u16>(stock, 4 + std::min<size_t>(At<u16>(stock, 0), 11) * 0x30 + 2); s.level = At<u16>(m, 6);
                all.party.push_back(grown(s, At<u32>(m, 0x40), At<int>(w, 0x78), [&](int level) { return Get<int>(Pointer(Main(0x880988)) + u64(level - 1) * 4); }));
            } else {
                int gain = 0;
                for (size_t k = 0; k < 4; ++k) if (At<u16>(w, 0x70E + k * 2) == id) gain = At<int>(w, 0x718 + k * 4);
                s.persona = At<u16>(m, 0x56); s.level = m[0x58];
                all.party.push_back(grown(s, At<u32>(m, 0x5C), gain, Needs(s.persona)));
            }
        }
        for (size_t i = 0; i < 12; ++i) {
            const size_t at = 4 + i * 0x30;
            if (!(stock[at] & 1)) continue;
            Spoil s{PersonaName(At<u16>(stock, at + 2)), At<u16>(stock, at + 2), stock[at + 4]};
            all.stock.push_back(grown(s, At<u32>(stock, at + 8), At<int>(w, 0x7C + i * 4), Needs(s.persona)));
        }
        const u32 step = Get<u32>(work + 4); // last: with 5, all of the above is from before
        all.added = step < 1 || step > 5;
        return all;
    }

    /// `enemies` in the order ReadBattle lists them: the game's target cursor walks them the same way.
    Menu ReadMenu(const std::vector<Enemy>& enemies, const std::vector<Ally>& allies) const {
        Menu m;
        const u64 work = Get<u64>(Pointer(Main(0x880528))), panel = work ? Task("battle_panel") : 0;
        if (!panel) return m;
        const auto p = Memory(panel, 0xBC8);
        const u16 state = At<u16>(p, 0xC8);
        if (state == 2) {
            // Who acts holds everyone that can be aimed at (+0x100, count +0x168) and the one aimed at (+0x16A).
            u64 actor = Get<u64>(work + 0x3F8);
            if (!actor) actor = Pointer(work + 0x398);
            m.at = actor + 0x16A;
            const u16 skill = Get<u16>(actor + 0xAE);
            const bool all = Whole(Get<u16>(actor + 0xAC), skill < 472 ? Get<u8>(Table(0x8805A0) + u64(skill) * 0x2C + 0xC) : 0);
            const auto can = Memory(actor + 0x100, 12 * 8);
            const size_t n = std::min<size_t>(Get<u16>(actor + 0x168), 12);
            // Not the fight's own target (+0x150) or its flag for a whole side (+0x15A): those are the camera's, which stands still in some fights.
            const size_t index = Get<u16>(actor + 0x16A);
            const u64 target = index < n ? At<u64>(can, index * 8) : 0;
            const auto aim = [&](Mode mode, const auto& units) {
                for (size_t i = 0; i < units.size(); ++i)
                    if (target && units[i].action == target) {
                        m.mode = mode; m.cursor = int(i); m.count = int(units.size()); m.all = all;
                        for (const auto& u : units) {
                            int at = -1;
                            for (size_t k = 0; k < n; ++k) if (At<u64>(can, k * 8) == u.action) at = int(k);
                            m.targets.push_back(at);
                        }
                    }
            };
            aim(Mode::Target, enemies); aim(Mode::Ally, allies);
            if (m.cursor < 0) m = {Mode::Other};
        } else if (state == 1) {
            const u64 at = At<u64>(p, 0x130) - panel; // the list that has the cursor
            m.mode = at == 0x140 ? Mode::Ring : at == 0x300 ? Mode::Skills : at == 0x4C0 ? Mode::Items : at == 0x680 ? Mode::Tactics : at == 0x840 ? Mode::Orders : at == 0xA00 ? Mode::Personas : Mode::Other;
            if (m.mode != Mode::Other) { m.cursor = At<u16>(p, size_t(at) + 4); m.count = At<u16>(p, size_t(at) + 8); m.at = panel + at + 4; m.top = panel + at + 2; m.seen = At<u16>(p, size_t(at) + 6); }
            if (m.mode == Mode::Ring) {
                const u64 actor = Pointer(panel + 0xD80), unit = Pointer(actor + 0x38);
                Offer t{Get<u16>(Pointer(work + 0x1230) + 0x10), 0, Get<u16>(panel + 0xDF2), Get<u16>(panel + 0x15F4), Get<u16>(unit + 0xA4) == 1,
                       (Get<u8>(actor + 0x1D) & 4) != 0, (Get<u32>(Pointer(unit + 0xCF0) + 0xC) & 8) != 0, false, Flag(0x1438)};
                for (const auto& a : allies) t.party += (Get<u32>(a.action + 0x20) & 9) == 9;
                t.mayEscape = (Get<u32>(Table(0x880538) + u64(t.encounter) * 24) & 0x21) == 1 && !(Get<u16>(work + 0xF1C) & 1);
                m.shut = Shut(t);
            }
        }
        return m;
    }
    /// The pause menu's stripes: 1 while they come in or stand, 2 while they leave, and how far the move is (to 10 and to 7).
    struct Stripes {
        int move{}; float at{}, span{};
        bool chosen{}; // on the way to one of the menu's pages, or in it
        int gap{}; // which band the arrow ahead of a page goes without
        /// The moves that bring in and take away the pages Skill, Item, Equip, Persona, Status, S.Link, Quest and System.
        static constexpr int In[8]{8, 11, 3, 38, 21, 25, 31, 29}, Out[8]{10, 13, 7, 39, 23, 27, 32, 30};
        int Entry() const { const auto i = std::ranges::find(In, move) - In; return i < 8 ? int(i) : -1; }
        int Exit() const { const auto i = std::ranges::find(Out, move) - Out; return i < 8 ? int(i) : -1; }
        /// Whether this screen has the menu's own page, with its stripes or bare between two moves; `before` if it had it already.
        bool First(bool before) const { return move == 1 ? before || Coming() : move == 2 ? !Gone() : Exit() >= 0 && at >= span; }
        /// Its page has been picked and its stripes are gone: this screen changes pages behind the bare menu.
        bool Between() const { return move == 2 && chosen && Gone(); }
        /// The picture over the page that a page of the menu brings with it, see Way in p4g_art.h; empty while there is none.
        std::string Over() const { return (Entry() >= 0 || Exit() >= 0) && at < span ? Over(move, int(std::lround(at * 2))) : std::string{}; }
        static std::string Over(int move, int half) { return "module:p4g:way/" + std::to_string(move) + "/" + std::to_string(half); }
        bool Coming() const { return move == 1 && at >= 1.5f; } // nothing of them is on this screen before, and nothing once Gone
        bool Gone() const { return move == 2 && at >= 3.9f; }
        bool Still() const { return move == 1 && at >= 9; }
        bool Listed() const { return move == 1 && at >= 7; } // all but at rest: the entries may stand on them
        /// The picture of them on their way, see p4g_art.h; empty while there is none.
        std::string Picture() const {
            if (!(Coming() && !Still()) && !(move == 2 && at >= 0 && !Gone())) return {};
            return "module:p4g:sweep/" + std::string(move == 1 ? "i" : "o") + std::to_string(std::lround(at * 2));
        }
    };
    Stripes ReadStripes() const {
        const u64 menu = Task("cmpMain");
        if (!menu) return {};
        const auto w = Memory(menu, 0x114);
        const u32 state = At<u32>(w, 0); // 2: its first page, whose step 3 leaves; for good if the flag is set
        return {int(Get<u32>(Main(0x9FAB34))), Get<float>(Main(0x9FAB38)), Get<float>(Main(0x9FAB40)), state == 3 || state == 5 || (state == 2 && At<u32>(w, 4) == 3 && !At<u32>(w, 0x110)), int(Get<u16>(Main(0x9FA50A)))};
    }
    /// The pause menu while its first page is up: which of the eight entries (0 Skill to 7 System) it lists, in `entries`.
    Menu ReadCamp() const {
        const u64 at = Task("cmpMain");
        if (!at) return {};
        const auto w = Memory(at, 0x5C);
        const u32 count = At<u32>(w, 0x58), cursor = At<u32>(w, 0x2C);
        if (At<u32>(w, 0) != 2 || !count || count > 8 || cursor >= count) return {}; // 2: that page, others: Skill, Item, ...
        Menu m{Mode::Camp, int(cursor), int(count), at + 0x2C};
        for (size_t i = 0; i < count; ++i) m.entries.push_back(std::min<int>(At<u32>(w, 0x38 + i * 4), 7));
        m.ready = At<u32>(w, 4) == 2; // 3: closing
        return m;
    }
    /// The map of the town, as a menu: the places that can be gone to, in the order of the game's list (0x1DBCB0).
    Menu ReadTown() const { const u64 at = Task("L map"); return at ? Town(Memory(at, 0x50), at) : Menu{}; }
    static Menu Town(const std::vector<u8>& w, u64 at) {
        const u32 count = At<u32>(w, 0x28), cursor = At<u32>(w, 0x14);
        if (!At<u32>(w, 0xC) || !count || count > 8 || cursor >= count) return {};
        Menu m{Mode::Town, int(cursor), int(count), at + 0x14};
        for (size_t i = 0; i < count; ++i) m.entries.push_back(int(At<u32>(w, 0x2C + i * 4)));
        m.ready = At<u32>(w, 0) == 7; // before: coming in; after: a place was chosen
        return m;
    }
    /// The page of the pause menu that is open (0x1B0000 and on keep all of theirs in one record).
    Inside ReadInside() const {
        const u64 at = Task("cmpMain");
        if (!at) { // "Rank up!!" over a scene; the table of all links tells the Arcana
            const u64 up = Task("cmmRankUpSequence"), links = up ? Get<u64>(Main(0x9FAC00)) : 0;
            const u32 link = up ? Get<u32>(up + 0x1C) : 0, step = up ? Get<u32>(up + 4) : 0;
            if (step < 7 || step > 9 || (step == 7 && Get<float>(up + 8) < 3.5f)) return {}; // from under the white to the last word on it
            if (!links || link >= Get<u32>(links + 4)) return {};
            Inside in;
            in.arcana = Get<u8>(links + u64(link) * 100 + 0x10); in.rank = int(Get<u32>(up + 0x20)); in.up = true;
            if (in.arcana > 0 && in.arcana < 23 && in.rank > 0 && in.rank < 11) in.what = Inside::Link;
            return in.what ? in : Inside{};
        }
        const auto w = Memory(at, 0x10);
        const u32 step = At<u32>(w, 4);
        if (At<u32>(w, 0) != 5) return {};
        const auto n = [&](u64 field) { return int(Get<u16>(at + field)); };
        Inside in;
        const auto sheet = [&](int member) { // the Persona somebody of the party fights with
            in.member = member;
            if (member == 1) { if (const int row = Get<u16>(Main(Stock)); row < 12) in.who = ParsePersona(Memory(Main(Stock) + 4 + u64(row) * 0x30, 0x30), 0); }
            else if (member > 1 && member < 9) in.who = ParsePersona(Memory(Main(Members) + u64(member - 1) * 0x84 + 0x54, 0x30), 0);
        };
        switch (At<u16>(w, 0xA)) {
        case 0: // first whose skill, then which
            if (step >= 2 && step < 6) { if (const int row = n(0x3994); row < 8) sheet(n(0x39A4 + u64(row) * 2)); break; }
            if (step >= 6) if (const int row = n(0x3996) + n(0x3998); row < 128) in.id = n(0x39B2 + u64(row) * 12);
            if (in.id > 0 && in.id < 472) in.what = Inside::Skill;
            break;
        case 1:
            if (const int row = n(0x2A4) + n(0x2A6); row < 512) { in.id = n(0x2BE + u64(row) * 4); in.count = n(0x2C0 + u64(row) * 4); }
            if (in.count && in.id) in.what = Inside::Item;
            break;
        case 2:
            if (const int row = n(0x4418); row < 8) in.member = n(0x4428 + u64(row) * 2);
            if (in.member < 1 || in.member > 8) break;
            in.what = Inside::Gear;
            if (step >= 7) in.category = std::min(n(0x441A), 3);
            if (step >= 10) if (const int row = n(0x441E) + n(0x441C); row < n(0x4C3E) && row < 512) in.id = n(0x443E + u64(row) * 4);
            break;
        case 3:
            if (const int row = n(0x5D06); row < 12) in.who = ParsePersona(Memory(Main(Stock) + 4 + u64(row) * 0x30, 0x30), 0);
            in.member = 1;
            break;
        case 4:
            if (const int row = n(0x84FA); row < 8) sheet(n(0x84E4 + u64(row) * 2));
            break;
        case 5:
            if (const int row = n(0x5020) + n(0x5022); row < 32) { in.arcana = n(0x5038 + u64(row) * 12); in.rank = n(0x503C + u64(row) * 12); }
            if (in.arcana && in.rank) in.what = Inside::Link;
            break;
        case 6:
            if (const u64 table = Table(0x880948); step >= 2) { // 3: it slides in, 2: out
                in.rows = std::min(int(Get<u32>(table + 4)), 128); in.at = at + 0x99C0; in.row = n(0x99C0) + n(0x99C2);
                in.quests = Given(Memory(table, 0x10 + size_t(in.rows) * 16), Memory(Pointer(Main(0x4A89FF0)), 0x200));
                in.what = Inside::Quests;
            }
            break;
        case 7:
            if (step >= 2) System(Memory(at + 0x95F0, 0x50), at + 0x95F0, step, in);
            break;
        }
        if (in.who.id > 0 && in.who.id < 256 && in.who.level > 0) {
            const auto hero = Memory(Main(Members) + u64(in.member - 1) * 0x84, 12);
            in.what = Inside::Sheet; in.hp = At<u16>(hero, 8); in.sp = At<u16>(hero, 10);
        }
        return in;
    }
    /// 0x2AB3F0: step 2 waits for the row; the row is a single byte. A task keeps 23 letters of its name.
    Learning ReadLearning() const {
        const u64 task = Task("shdPersonaSkillSelectSe");
        if (!task) return {};
        Learning l;
        const u64 sheet = Get<u64>(Get<u64>(task + 0x18) + 0x48);
        l.who = ParsePersona(Memory(Get<u64>(sheet), 0x30), 0);
        l.fresh = Get<u16>(sheet + (Get<u32>(sheet + 0x704) & 0x80000 ? 0x6A0 : 0x106));
        l.at = sheet + 0x9C; l.cursor = Get<u8>(l.at);
        l.choosing = Get<u32>(task + 0xC) == 2 && l.cursor < 9;
        l.open = l.who.id > 0 && l.who.id < 256 && l.fresh > 0 && l.fresh < 624;
        return l;
    }
    /// The System page's block: the row the cursor is on, what the rows are and how many. In step 4 it waits for a choice, later one is open.
    static void System(const Bytes& w, u64 at, u32 step, Inside& in) {
        in.rows = At<u16>(w, 0x4E); in.row = At<u16>(w, 0x2C);
        for (int i = 0; i < std::min(in.rows, 7); ++i) in.entries.push_back(At<u16>(w, 0x3C + size_t(i) * 2));
        in.strange = in.rows < 1 || in.rows > 6 || in.row >= in.rows || std::ranges::any_of(in.entries, [](int e) { return e > 5; });
        if (in.strange) return;
        in.what = Inside::System; in.at = step == 4 ? at + 0x2C : 0; in.deep = step > 4;
    }
    /// `table`: how many, then from 0x10 on 16 bytes each: the flags for new, given and finished, and its number.
    static std::vector<Quest> Given(const Bytes& table, const Bytes& flags) {
        std::vector<Quest> all;
        const auto up = [&](size_t at) { const u32 flag = At<u32>(table, at); return flag / 8 < flags.size() && flags[flag / 8] >> flag % 8 & 1; };
        for (size_t at = 0x10; at + 16 <= table.size(); at += 16)
            if (const bool done = up(at + 8); done || up(at + 4)) all.push_back({int(at / 16) - 1, At<int16_t>(table, at + 12), up(at), done});
        std::ranges::stable_partition(all, [](const Quest& q) { return !q.done; });
        return all;
    }
    /// Their names, in the order given: a file of fixed-width texts in the pause menu's archive.
    std::vector<std::string> QuestNames(std::span<const Quest> quests) const {
        std::vector<std::string> names;
        const u64 pack = Pointer(Main(0x9B8A28));
        u64 at = pack + 4;
        const u32 language = Get<u32>(Pointer(Main(0x880540)));
        const size_t width = !language || (language >= 5 && language < 9) ? 128 : 64;
        for (u32 i = 0, files = Get<u32>(pack); i < files && i < 64; ++i) {
            const auto head = Memory(at, 0x24); const u32 size = At<u32>(head, 0x20);
            if (!std::memcmp(head.data(), "cmpQuestItem.ctd", 17)) {
                for (const Quest& q : quests) {
                    std::string name;
                    if (q.id > 0 && 0x10 + size_t(q.id) * width <= size) for (const u8 c : Memory(at + 0x24 + 0x10 + u64(q.id - 1) * width, width)) { if (!c) break; name += char(c); }
                    names.push_back(name.empty() ? "Quest" : name);
                }
                break;
            }
            at += 0x24 + size;
        }
        return names;
    }
    int Arcana(int persona) const { return persona < 1 || persona > 255 ? 0 : Get<u8>(Table(0x880730) + u64(persona) * 14 + 2); }
    /// Puts the cursor of the menu just read on entry `goal`; the list scrolls along.
    bool Move(const Menu& m, int goal) const {
        if (!host.write_memory || !m.at || goal < 0 || goal >= m.count) return false;
        const auto put = [&](u64 at, auto v) { return host.write_memory(host.userdata, at, &v, sizeof(v)) != 0; };
        if (m.mode == Mode::ShopList) { // it keeps the row in the window, twice
            const int top = int(Get<u32>(m.top)), to = std::clamp(top, std::max(0, goal - m.seen + 1), goal);
            return put(m.top, u32(to)) && put(m.at, u16(goal - to)) && put(m.at - 0x6C, u16(goal - to));
        }
        if (m.mode == Mode::Quests) { // the cursor is the row in the window of six
            const int top = int(Get<u16>(m.top)), to = std::clamp(top, std::max(0, goal - 5), goal);
            return put(m.top, u16(to)) && put(m.at, u16(goal - to));
        }
        if (m.mode == Mode::Learn) return put(m.at, u8(goal));
        if (!m.targets.empty()) return m.targets[size_t(goal)] >= 0 && put(m.at, u16(m.targets[size_t(goal)]));
        if (m.top && m.seen > 0) {
            const int top = Get<u16>(m.top), to = std::clamp(top, std::max(0, goal - m.seen + 1), goal);
            if (to != top && !put(m.top, u16(to))) return false;
        }
        return put(m.at, u16(goal));
    }
    /// The list of saved games: where its cursor is, and as a menu while one of them is being chosen.
    Menu ReadSlots(int& cursor) const {
        const u64 at = Task("mc_panel");
        const int state = at ? Get<u16>(at + 0x3532) : 0; // 5: choosing; then the game's own questions
        if (state < 5) return {};
        cursor = Get<u16>(at + 0x3536);
        if (state != 5) return {};
        return {Mode::Slots, Get<u16>(at + 0x3536), 16, at + 0x3536};
    }
    std::vector<Slot> Slots() const {
        const u64 at = Task("mc_panel");
        if (!at) return {};
        const auto b = Memory(at + 0x3540, 16 * 0xA4);
        std::vector<Slot> all;
        for (size_t i = 0; i < b.size(); i += 0xA4) {
            const auto n = [&](size_t k) { return int(At<u32>(b, i + k)); };
            const auto s = [&](size_t k, size_t most) { std::string t; while (t.size() < most && b[i + k + t.size()]) t += char(b[i + k + t.size()]); return Plain(t); };
            all.push_back({At<u16>(b, i + 2) != 0, n(4), n(8), n(12), n(16), n(20), n(24), n(32), s(0x24, 0x18), s(0x3C, 0x24), s(0x64, 0x40)});
        }
        return all;
    }
    /// A Persona as it is when it joins: its own level and stats, and the skills it starts with.
    Persona Newborn(int id) const {
        if (id < 1 || id > 255) return {};
        const auto base = Memory(Table(0x880730) + u64(id) * 14, 14), learns = Memory(Table(0x880748) + u64(id) * 0x46, 0x46);
        Persona p{id, base[3]};
        for (size_t k = 0; k < 5; ++k) p.stats[k] = base[4 + k];
        for (size_t at = 6, k = 0; at + 4 <= learns.size() && k < 8; at += 4) // levels to go, a flag, the skill
            if (const int skill = At<u16>(learns, at + 2); skill && !learns[at]) p.skills[k++] = skill;
        return p;
    }
    Study ReadStudy() const {
        Study s;
        u64 fuse = 0, book = 0;
        EachTask([&](std::string_view task, u64 work) {
            if (task == "battle_shuffle_panel") s.card = true, book = work;
            else if (task == "fcl_cmbroot") s.open = true;
            else if (task == "fcl_combine") fuse = work;
            else if (task == "fcl_elv_girl") book = work;
            else if (task == "fcl_user_cmm") s.words = false; // its lists are not shown here
            return true;
        });
        if (s.card) {
            const u64 deck = Get<u64>(book);
            const u32 at = Get<u32>(book + 0xB0);
            s.card = Get<u32>(book + 0x17C) & 0x1000 && at < 32 && deck && !Get<u32>(deck + u64(at) * 0x370 + 4); // its text is up, and the card is of the Persona kind
            if (s.card) s.who = Newborn(int(Get<u32>(deck + u64(at) * 0x370 + 0xB4)));
            s.card = s.known = s.who.id > 0;
            return s;
        }
        if (!s.open) return s;
        const auto take = [&](u64 at) { s.who = ParsePersona(Memory(at, 0x30), 0); s.known = true; };
        if (fuse) {
            const u32 up = Get<u32>(fuse + 0xE8); // the parts on screen: bits 5 and 6 the full sheet, 13 the search, 1 the choice of ingredients
            if (up & 0x60) return s;
            // The row on screen, and how far the list is scrolled.
            if (up & 0x2000) { if (const int at = Get<u16>(fuse + 0x33AAE) + Get<u16>(fuse + 0x33AB0); at < Get<u16>(fuse + 0x33AAC)) take(fuse + 0x245C + u64(at) * 0x278); }
            else if (const int at = Get<u16>(fuse + 0x744); up & 2 && at < 12) {
                take(fuse + 0x354 + u64(at) * 0x50); // with the last ingredient the outcome, before that nothing
                if (!s.who.id) take(Main(Stock) + 4 + u64(at) * 0x30);
            }
        } else if (book) {
            const u32 up = Get<u32>(book + 0xF0);
            if (const int at = Get<u16>(book + 0x3ADC) + Get<u16>(book + 0x3ADE); up & 2 && !(up & 0x18) && at < 256) { const u64 row = book + 0x2D8 + u64(at) * 0x38; take(row); s.known = !Get<u16>(row + 0x34); }
        }
        if (s.who.id < 1 || s.who.id > 255) s.who = {};
        return s;
    }
    /// The cards on the table from the fusion task's block `b`, with `pictures` for their kinds; `how` is the fan of ways to fuse.
    static std::vector<Line> Fan(const Bytes& b, bool how, const Bytes& pictures, u64 fuse, Menu& menu) {
        const size_t list = how ? 0x1D0 : 0xF8, step = how ? 4 : 24, at = how ? 0x1F0 : 0x188;
        const int count = At<u16>(b, at);
        if (count < 1 || count > 8) return {};
        std::vector<Line> all;
        for (int i = 0; i < count; ++i) {
            const u16 kind = At<u16>(b, list + size_t(i) * step);
            if (kind > (how ? 7 : 5)) return {};
            all.push_back({"", true, int(At<u16>(pictures, kind * 2u))});
            if (all.back().card > 11) return {};
        }
        menu = {Mode::Velvet, At<u16>(b, at + 2), count, fuse + at + 2};
        menu.ready = !(At<u16>(b, how ? 0x21C : 0x1B8) & 3);
        return all;
    }
    /// The Velvet Room's lists of words: its own, the compendium's and the skill cards'. All keep 24 bytes for a line, the name last.
    std::vector<Line> ReadVelvet(Menu& menu) const {
        u64 root = 0, book = 0, cards = 0, names = 0, cursor = 0, fuse = 0;
        EachTask([&](std::string_view task, u64 work) {
            if (task == "fcl_cmbroot") root = work;
            else if (task == "fcl_elv_girl") book = work;
            else if (task == "fcl_skl_card") cards = work;
            else if (task == "fcl_combine") fuse = work;
            return true;
        });
        int count = 0;
        if (!root) return {};
        if (const u32 shown = fuse ? Get<u32>(fuse + 0xE8) : 0; !book && !cards && (shown & 0x401)) { // a fan of cards: how to fuse, or before it what to do at all
            const bool how = shown & 1;
            return Fan(Memory(fuse, 0x220), how, Memory(Main(how ? 0x62A6E0 : 0x633614), 16), fuse, menu);
        }
        if (book) { if ((Get<u32>(book + 0xF0) & 3) == 1) names = book + 0x110, count = Get<u16>(book + 0x192), cursor = book + 0x162; }
        else if (cards) { if (Get<u16>(cards + 0x80) == 5) names = cards + 0x98, count = Get<u16>(cards + 0x11A), cursor = cards + 0xEA; }
        else if (Get<u32>(root + 0xF0) & 1) names = root + 0x1F0, count = Get<u16>(root + 0x288), cursor = root + 0x292;
        if (!names || count < 1 || count > 6) return {};
        std::vector<Line> all;
        for (int i = 0; i < count; ++i) {
            const u64 at = names + u64(i) * 24;
            std::string name;
            for (const u8 c : Memory(Get<u64>(at), 40)) { if (!c) break; name += char(c); }
            all.push_back({name, i == 0 || Get<u32>(at - 0xC) != 0}); // before the first line stand other things
        }
        menu = {Mode::Velvet, Get<u16>(cursor), count, cursor};
        menu.ready = book || cards || !(Get<u16>(root + 0x290) & 3); // it slides in or out
        return all;
    }
    /// The shop that is open, and in `menu` what it waits for; kind -1 if there is none.
    Shop ReadShop(Menu& menu) const {
        u64 at = 0;
        Shop s;
        EachTask([&](std::string_view task, u64 work) {
            if (task == "fcl_shop_base") at = work;
            else for (const auto& [name, kind] : {std::pair{"fcl_shop_weapon", Shop::Armory}, {"fcl_shop_item", Shop::Pharmacy}, {"fcl_book_store", Shop::Books}, {"fcl_market", Shop::Market}, {"fcl_trade", Shop::Trader}, {"fcl_costume", Shop::Tailor}}) if (task == name) s.kind = kind;
            return !at || s.kind < 0;
        });
        if (!at || s.kind < 0) return {};
        const auto b = Memory(at, 0x670);
        const int state = At<u16>(b, 4), step = ShopStep(state);
        if (step < 0) return s;
        s.step = Shop::Step(step);
        s.selling = state >= 18;
        const auto ids = [&](size_t record, int count) { std::vector<int> v; for (size_t i = 0; i < size_t(std::min(count, 10)); ++i) v.push_back(At<u16>(b, record + i * 2)); return v; };
        s.entries = ids(0x340, At<u16>(b, 0x35A));
        s.members = ids(0x4C8, At<u16>(b, 0x4DC));
        s.category = At<u16>(b, 0x4DE); s.who = At<u16>(b, 0x4E0); s.tab = At<u16>(b, 0x662);
        if (step == Shop::Menu) { menu = {Mode::ShopMenu, At<u16>(b, 0x35C), int(s.entries.size()), at + 0x35C}; return s; }
        if (step == Shop::Who) { menu = {Mode::ShopWho, s.who, int(s.members.size()), at + 0x4E0}; return s; }
        const u32 count = At<u32>(b, 0x68), top = At<u32>(b, 0x34);
        s.cursor = int(top + At<u16>(b, 0x32)); // +0x9E says the same, but not in a list of one
        const int before = At<u16>(b, 6);
        s.amount = step == Shop::Count || ShopStep(before) == Shop::Count ? At<u16>(b, s.selling ? 0x664 : 0x4E2) : 1; // some goods are taken without asking how many
        if (count > 256) throw std::runtime_error("invalid shop list");
        if (count) {
            const auto rows = Memory(At<u64>(b, 0x60), count * 0x14);
            for (size_t i = 0; i < rows.size(); i += 0x14) {
                s.wares.push_back({At<u16>(rows, i + 4), At<u32>(rows, i), At<u16>(rows, i + 4) == AllMaterials ? 1 : At<u16>(rows, i + 6), (At<u16>(rows, i + 8) & 1) != 0, {}});
                for (size_t k = 0; s.kind == Shop::Trader && k < 2; ++k) s.wares.back().needs[k] = {At<u16>(rows, i + 12 + k * 4), At<u16>(rows, i + 14 + k * 4)};
            }
        }
        if (step == Shop::List) menu = {Mode::ShopList, s.cursor, int(count), at + 0x9E, at + 0x34, std::max<int>(1, At<u16>(b, 0x9A))};
        else if (step == Shop::Count) menu = {Mode::ShopCount, s.amount, 1000, at + (s.selling ? 0x664 : 0x4E2)};
        return s;
    }
    std::string ItemName(int id) const {
        const auto raw = Memory(Main(0x9E32A0 + u64(id) * 24), 24);
        std::string s;
        for (const u8 c : raw) { if (c < 32 || c > 126) break; s += char(c); }
        return s.empty() ? "Item " + std::to_string(id) : s;
    }
    int Owned(int id) const { return Get<u8>(Pointer(Main(0x9F8A80)) + u64(id)); }
    Bytes GearRecord(int id) const { return Memory(Pointer(Main(0x9F8A88)) + u64(id) * 0x44, 0x44); }
    /// A Persona's St, Ma, En, Ag, Lu with everything that adds to them while the player's character uses it (0x7C7A0).
    std::array<int, 5> Stats(const Persona& p) const {
        const int weapon = ReadGear(Worn(1, 0)).effect, armour = ReadGear(Worn(1, 1)).effect;
        const auto accessory = GearRecord(Worn(1, 2));
        static constexpr size_t field[5]{0x14, 0x18, 0x16, 0x1A, 0x1C};
        auto out = p.stats;
        for (size_t k = 0; k < 5; ++k) out[k] = std::clamp(out[k] + At<u16>(accessory, field[k]) + StatEffect(weapon, k) + StatEffect(armour, k), 0, 99);
        return out;
    }
    Gear ReadGear(int id) const { // 9: the weapons this version of the game added
        const auto r = GearRecord(id);
        const u32 kind = At<u32>(r, 0);
        return {kind == 9 ? 0 : kind, {At<u16>(r, 8), At<u16>(r, 0xA), At<u16>(r, 0x10), At<u16>(r, 0x12)}, At<u16>(r, 0x28), At<u16>(r, 0x30)};
    }
    /// What a member wears: 0 weapon, 1 armour, 2 accessory.
    int Worn(int member, int category) const { return member < 1 || member > 8 || category < 0 || category > 2 ? 0 : Get<u16>(Main(Members) + u64(member - 1) * 0x84 + 0x4C + u64(category) * 2); }
    /// The game's own lines about anything that can be bought or sold; what equipment adds comes first.
    std::string About(int id) const {
        static constexpr const char* files[]{"weapon_000", "armor_100", "accessory_200", "item_300", "eventitem_400", "material_500", "skill_card_000", "dress_000", "item2__000", "weapon2_000"};
        const size_t kind = size_t(id) >> 8;
        std::string text = kind < std::size(files) ? Help(files[kind], id & 0xFF) : "";
        if (const Gear gear = ReadGear(id); gear.kind < 3 && gear.effect)
                if (const auto adds = Help("addeffect_000", gear.effect); !adds.empty()) text = adds + (text.empty() ? "" : "  ") + text;
        return text;
    }
    /// Whether the battle has ended and only shows how.
    bool Over() const { const u64 work = Get<u64>(Pointer(Main(0x880528))); return work && Get<u32>(work + 0x458) == 14; }
    /// The battle's item list in the game's order.
    std::vector<Item> ReadItems() const {
        const u64 panel = Task("battle_panel");
        if (!panel) return {};
        const size_t n = Get<u16>(panel + 0x4C8);
        if (n > 256) throw std::runtime_error("invalid item list");
        const auto raw = Memory(panel + 0xDF4, n * 4 + 1);
        std::vector<Item> out;
        for (size_t i = 0; i < n; ++i) {
            Item item{At<u16>(raw, i * 4), At<u16>(raw, i * 4 + 2), {}};
            if (!item.id || item.id >= 0xA00) throw std::runtime_error("invalid item"); // 0x300 and on, and those that this version of the game added: 0x800 and on
            item.name = ItemName(item.id);
            out.push_back(std::move(item));
        }
        return out;
    }
    /// The game's own line about a skill ("skill_000" and on) or a battle item ("item_300" and on), empty if there is none.
    std::string Help(std::string_view first, int index) const {
        const auto table = Memory(Main(0x4A82F38), 64 * 0x40); // open message files
        for (size_t i = 0; i < 64; ++i) {
            const u64 file = At<u64>(table, i * 0x40), text = file ? Get<u64>(file + 8) : 0;
            if (!text || !host.is_mapped(host.userdata, text, 0x40) || Get<u32>(text + 8) != 0x3147534D) continue; // MSG1
            const auto name = Memory(Get<u64>(text + 0x38), 24);
            if (!std::equal(first.begin(), first.end(), name.begin()) || name[first.size()]) continue;
            if (index < 0 || u32(index) >= Get<u32>(text + 0x18)) return {};
            const u64 message = Get<u64>(text + 0x38 + u64(index) * 16);
            std::string out;
            if (!p3p_talk::Decode(Fill(Memory(Get<u64>(message + 0x20), 128)), names, out)) return {};
            std::replace(out.begin(), out.end(), '\n', ' ');
            return out;
        }
        return {};
    }
    /// The party as its panel has it, top to bottom; the player alone where the panel is not up.
    /// A member's row in the HP panel.
    struct Fellow { int id{}, hp{}, most{}, sp{}, most_sp{}; };
    static std::vector<Fellow> Rows(const std::vector<u8>& panel) {
        std::vector<Fellow> all;
        for (size_t at = 0; at + 0x48 <= panel.size(); at += 0x48)
            if (const int id = At<u16>(panel, at + 0x3A); At<u16>(panel, at + 0x30) && id >= 1 && id <= 8)
                all.push_back({id, At<u16>(panel, at + 0x32), At<u16>(panel, at + 0x34), At<u16>(panel, at + 0x36), At<u16>(panel, at + 0x38)});
        return all;
    }
    /// A member while there is no panel: the most is what the panel last said (0: it never did), a level gained since may have raised it.
    static Fellow Without(const std::vector<Fellow>& last, int id, int hp, int sp) {
        Fellow f{id, hp, 0, sp, 0};
        for (const auto& l : last) if (l.id == id) { f.most = l.most ? std::max(l.most, hp) : 0; f.most_sp = l.most_sp ? std::max(l.most_sp, sp) : 0; }
        return f;
    }
    /// The party in its order. Boss fights have no panel: then as it was last, with the members' own HP and SP; `else_` if it never was.
    std::vector<Fellow> Crew(const std::vector<int>& else_ = {}) const {
        if (const u64 panel = Task("cmpPartyPanelDraw"))
            if (auto rows = Rows(Memory(panel, 4 * 0x48)); !rows.empty()) return crew_ = rows;
        std::vector<int> ids; for (const auto& f : crew_) ids.push_back(f.id);
        std::vector<Fellow> all;
        for (const int id : ids.empty() ? else_ : ids) {
            const auto m = Memory(Main(Members) + u64(id - 1) * 0x84, 0x84);
            all.push_back(Without(crew_, id, At<u16>(m, 8), At<u16>(m, 10)));
        }
        return all;
    }
    std::vector<Spoil> Fellows() const {
        std::vector<Spoil> all;
        if (Task("cmpPartyPanelDraw")) for (const auto& f : Crew()) all.push_back({People[f.id], 0, 0, f.hp, f.most, f.sp, f.most_sp});
        return all;
    }
    /// The party and everyone's maximum HP as the game's own HP panel has them, top to bottom; empty if it is not up.
    /// A member's maximum HP: from the game's HP panel, or as it was there last; never less than `hp`, what they have now.
    int MaxHp(int id, int hp) const {
        for (const auto& f : Crew()) if (f.id == id) return std::max(f.most, hp);
        return hp;
    }
    /// Whose orders are being changed: the row of the list under the orders, 0 = everyone.
    int OrdersFor() const { return Get<u16>(Task("battle_panel") + 0x684); }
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
                if (!p3p_talk::Decode(Fill(raw), names, text) || text.empty()) text = "Choice " + std::to_string(c.options.size() + 1);
                std::replace(text.begin(), text.end(), '\n', ' ');
                c.options.push_back(std::move(text));
            }
            if (int(c.options.size()) != At<u16>(w, 0x82)) throw std::runtime_error("choice list changed");
            c.cursor = At<int16_t>(w, 0x7E); c.at = at + 0x7E;
            return c;
        }
        return {};
    }
    Scene ReadScene() const {
        Scene s;
        EachTask([&](std::string_view name, u64 work) {
            if (name == "movie play" || name == "logoDrawProc") s.movie = true; // the logos lie on black, like the film after them
            else if (name == "field root") s.field = true;
            else if (name == "Calendar" || name == "cldDayChange" || name == "cldTimeChange") s.calendar = true; // the day or the time changes
            else if (name == "mcProc") s.saves = true;
            else if (name == "mc_panel" && work) s.panel = Get<u16>(work + 0x3532);
            else if (name == "nameEntry") s.naming = true;
            else if (name == "evtEvent") s.event = true;
            else if (name == "skip noise") {
                const auto w = Memory(work, 0xC0);
                if (!At<u32>(w, 0x20)) return true;
                const int at = std::min<int>(At<u32>(w, 0xC), 10);
                s.noise = At<u32>(w, 0xB0) & 8 ? 10 - at : std::max(1, at); // 8: on its way out
                for (size_t i = 0; i < 4; ++i) s.bands[i] = At<float>(w, 0x48 + i * 0x10);
            }
            else if (name == "fadeCalc") s.black = Get<u32>(work + 4) == 3; // 2 fading out, 5 fading in
            else if (name == "cldDungeonIn" && work) {
                const auto w = Memory(work, 0x18), frames = Memory(At<u64>(w, 0x10), 0x18);
                if (At<u32>(w, 0) < 3) s.tunnel = {At<int>(w, 0), At<float>(w, 4), At<float>(frames, 8), At<float>(frames, 0x10)};
            }
            else if (name == "titleDrawProc") { s.title = Get<int32_t>(work); s.cursor = Get<int16_t>(work + 0x14); s.at = work + 0x14; s.turn = std::clamp(Get<float>(work + 0x1A44), 0.0f, 1.0f); s.hue = Get<u16>(work + 0x196C) % 6; s.flash = Whiteness(s.title, Get<int>(work + 0x1970), Get<float>(work + 0x1974)); }
            return true;
        });
        s.loading = Get<u16>(Main(0x4A1B9D8)) & 1;
        return s;
    }
    /// The state alone will not do: leaving a battle sets it once more, with nobody drawing.
    Dash ReadDash() const { if (!Task("battle_encount_fade")) return {}; const auto w = Memory(Main(0x885168), 8); return {int(w[0]), At<float>(w, 4), Get<int32_t>(Main(0x8855FC))}; }
    std::pair<float, float> ReadSpill() const {
        const u64 panel = Task("battle_result_simple"), cut = Task("btl_r_exitfade");
        return {panel && Get<int>(panel + 4) >= 3 ? Get<float>(panel + 0x5C0) : 0, cut ? Get<float>(cut) : 0};
    }
    Mesh TunnelFrame(uint32_t n) const {
        const auto entry = Memory(Main(0x758858) + n * 0x30, 0x30);
        const size_t corners = At<u16>(entry, 0x18), points = At<u16>(entry, 0x1C);
        const auto p = Memory(At<u64>(entry, 0x10), points * 4), c = Memory(At<u64>(entry, 0), corners * 2);
        Mesh m;
        for (size_t i = 0; i < points * 2; ++i) m.points.push_back(At<int16_t>(p, i * 2));
        for (size_t i = 0; i + 2 < corners; i += 3)
            for (size_t k = i; k < i + 3; ++k) {
                if (At<u16>(c, k * 2) >= points) throw std::runtime_error("tunnel shape changed");
                m.corners.push_back(At<u16>(c, k * 2));
            }
        return m;
    }
    /// The outline of the light before the frames, 43 points around a centre.
    std::array<float, 86> TunnelLight() const {
        const auto raw = Memory(Main(0x62F950), 86 * 4);
        std::array<float, 86> out;
        for (size_t i = 0; i < 86; ++i) out[i] = At<float>(raw, i * 4);
        return out;
    }
    /// The white before "Rank up!!", `at` thirtieths of a second into it: there at once, held, then slowly gone. Measured on the top screen.
    static float Flash(float at) {
        if (at < 0 || at >= 53) return 0;
        if (at < 13) return std::min(at / 3.5f, 1.0f);
        return std::asin(1 - std::pow((at - 13) / 40, 1.4f)) / 1.5707963f; // the curtain takes the sine of it
    }
    Fade ReadFade() const {
        const auto w = Memory(Get<u64>(Main(0x4A72770)), 20), hue = Memory(Main(0x4A72760), 12);
        Fade f = FadeAt(At<u32>(w, 4), At<u32>(w, 8), At<u32>(w, 12), At<float>(w, 16));
        f.white = At<u8>(hue, 0) + At<u8>(hue, 4) + At<u8>(hue, 8) > 382; // shortcut: only black and white, add colours if the game turns out to use one
        if (f.amount <= 0) if (const u64 up = Task("cmmRankUpSequence"); up && Get<u32>(up + 4) == 7) f = {Fade::Flat, Flash(Get<float>(up + 8)), Get<float>(up + 8) > 13, true};
        return f;
    }
    Face ReadFace() const {
        constexpr size_t Size = 0x250;
        const auto slots = Memory(Main(0x4A70DB8), Size * 10);
        Face f;
        for (size_t at = 0; at < slots.size(); at += Size) {
            const u64 texture = At<u64>(slots, at + 0x18);
            const int level = (slots[at + 0x2B] + 16) / 17;
            if (At<u16>(slots, at) != 4 || !texture || level <= f.level) continue; // 4: loaded and shown
            const auto t = Memory(texture, 0x20);
            const u32 w = At<u16>(t, 0), h = At<u16>(t, 2);
            if (At<u32>(t, 4) != 3 || !w || !h || w > 1024 || h > 1024 || !At<u64>(t, 0x18)) continue; // 3: plain RGBA
            f = {std::to_string(At<u16>(slots, at + 4)) + "_" + std::to_string(At<u16>(slots, at + 6)) + "_" + std::to_string(At<u16>(slots, at + 8)), level, w, h, At<u64>(t, 0x18)};
            const float right = At<float>(slots, at + 0xC) - 520; // its place is 520; the game brings it in from 541
            f.slide = right > 0 && right < 40 ? int(std::lround(right * 2)) : 0;
            const u64 closed = At<u64>(slots, at + 0x20);
            if (!closed) continue; // not everyone has eyes to close
            const auto c = Memory(closed, 0x20);
            const int down = At<int>(slots, at + 0x234) * int(w) / 512; // the portrait is 512 of the game's units wide
            if (At<u32>(c, 4) != 3 || At<u16>(c, 0) != w || !At<u16>(c, 2) || At<u16>(c, 2) > h || !At<u64>(c, 0x18) || down < 0 || down >= int(h)) continue;
            f.shut = At<u32>(slots, at + 0x64) && At<u32>(slots, at + 0x68); // some expressions never blink
            f.lids_w = w; f.lids_h = At<u16>(c, 2); f.lids = At<u64>(c, 0x18); f.lids_y = down;
        }
        return f;
    }
    /// Whether a portrait is on the screen or on its way: its window waits for it.
    bool Portrayed() const {
        const auto slots = Memory(Main(0x4A70DB8), 0x250 * 10);
        for (size_t at = 0; at < slots.size(); at += 0x250) if (At<u16>(slots, at)) return true;
        return false;
    }
    Bytes Pixels(u64 at, u32 w, u32 h) const { return Memory(at, size_t(w) * h * 4); }
    Talk ReadTalk() const {
        const auto table = Memory(Main(0x4A82F38), 64 * 0x40);
        for (size_t i = 0; i < 64; ++i) {
            const u64 at = At<u64>(table, i * 0x40);
            if (!at) continue;
            const auto w = Memory(at, 0x50);
            const u64 script = At<u64>(w, 8), message = At<u64>(w, 0x30);
            if (!At<u32>(w, 0) || !script || !message) continue;
            const int pages = Get<u16>(message + 0x18), speaker = Get<u16>(message + 0x1A);
            if (pages < 1 || pages > 64) continue;
            const int page = std::min<int>(At<u16>(w, 0x48), pages - 1); // finished: the last one stays
            Talk t{message * 64 + u64(page), {}, {}, Get<u64>(at + 0x250) == Main(0x206110)}; // what draws it
            const u64 text = Get<u64>(message + 0x20 + u64(page) * 8);
            Bytes raw;
            // The last page may lie right before the end of its file's memory. Only it ends in 0: the others run into the next one, which nobody has said yet.
            const u64 next = page + 1 < pages ? Get<u64>(message + 0x28 + u64(page) * 8) : 0;
            const size_t most = next > text && next - text < 1024 ? size_t(next - text) : 1024;
            for (size_t n = most; raw.empty() && n >= (next ? most : 64); n /= 2) try { raw = Memory(text, n); } catch (const std::exception&) {}
            if (raw.empty() || !p3p_talk::Decode(Fill(raw), names, t.text, &t.speaker)) t.text.clear();
            if (t.speaker.empty() && speaker != 0xFFFF) {
                const u64 table_at = script + 0x30 + u64(Get<u32>(script + 0x18)) * 16;
                if (u32(speaker) < Get<u32>(table_at + 8)) {
                    const auto name = Memory(Get<u64>(Get<u64>(table_at) + u64(speaker) * 8), 48);
                    if (!p3p_talk::Decode(Fill(name), names, t.speaker)) t.speaker.clear();
                }
            }
            t.at = at; t.open = (Get<u32>(at) & 7) >= 3; t.done = At<u16>(w, 0x48) >= pages;
            return t;
        }
        return {};
    }
    Floor ReadFloor() const {
        Floor f;
        const u64 seen = Get<u64>(Main(0x4A70C70)), me = Get<u64>(Pointer(Main(0x880AA8)) + 0x58);
        if (!seen || !me || !Get<u32>(Main(0x4A70C6C)) || !Task("YazySMapDraw")) return f;
        // What the game's own map goes by: items and skills that show the whole floor or its enemies; a floor without a map. Not 0x1013, all chests at once: they appear with their part of the map.
        const bool all = Flag(0x1416), foes = Flag(0x1012), blank = Flag(0x1417);
        const auto grid = Memory(Main(0x9FF068), 0xE0 + Floor::Rows * 0x100), walked = Memory(seen, Floor::Rows * 2);
        const auto inside = [](int c, int r) { return c >= 0 && c < Floor::Cols && r >= 0 && r < Floor::Rows; };
        const auto known = [&](int c, int r) { return inside(c, r) && At<u16>(walked, size_t(r) * 2) >> c & 1; };
        if (!blank)
            for (const auto& p : Floor::Pieces(grid)) if (all || known(p.col, p.row)) f.pieces.push_back(p);
        if (const auto [c, r] = Floor::Stairs(grid); c >= 0 && !blank && (all || known(c, r))) f.stairs.push_back({float(c) + 0.5f, float(r) + 0.5f});
        const auto spot = [](const Bytes& b, size_t i) { return Floor::Spot{At<float>(b, i) / Unit1200, At<float>(b, i + 8) / Unit1200}; };
        const auto walkedTo = [&](Floor::Spot s) { return known(int(std::lround(s.x)), int(std::lround(s.y))); };
        const auto place = Memory(me + 0x330, 0x40); // the model's matrix
        f.player = spot(place, 0x30);
        f.heading = std::atan2(At<float>(place, 0x20), -At<float>(place, 0x28));
        const auto objects = Memory(Pointer(Main(0x880AC8)), 8 * 0x190);
        for (size_t i = 0; i < 8; ++i)
            if (const size_t o = i * 0x190; At<u32>(objects, o) && At<u32>(objects, o + 8) != 1) // +8: opened
                if (const auto s = spot(objects, o + 0x170); all || walkedTo(s)) f.chests.push_back(s);
        for (const u64 work : Tasks("Y_NpcSymbolDraw"))
            if (const auto w = Memory(work, 0x1C); !w[0x1A] && walkedTo(spot(w, 0xC))) f.people.push_back(spot(w, 0xC));
        const float sight = foes ? 5 : 2;
        const u64 list = Pointer(Main(0x880B18));
        for (size_t i = 0; i < 15; ++i) {
            const auto e = Memory(list + i * 0x7C0 + 0x48, 0x20);
            const u64 model = At<u64>(e, 0x10);
            if (!At<u64>(e, 0) || !At<u64>(e, 0x18) || !model) continue;
            const auto s = spot(Memory(model + 0x360, 12), 0);
            if ((foes || walkedTo(s)) && std::hypot(s.x - f.player.x, s.y - f.player.y) < sight) f.enemies.push_back(s);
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
        names.surname = word(0x9B8A38); names.first = word(0x9B8A4A); names.full = names.surname + " " + names.first; // this game numbers the two the other way round: 0x81 is the given name
    }
    Bytes Fill(const Bytes& raw) const {
        const auto slot = [&](u32 n) { return n < 256 ? Get<u64>(Main(0x4A828A0) + u64(n) * 8) : 0; };
        return Filled(raw, [&](u32 n) {
            std::string s;
            for (const u64 at = slot(n); at && s.size() < 64;) { const u8 c = Get<u8>(at + s.size()); if (!c) break; s += char(c); }
            return s;
        }, [&](u32 n, bool meant) { const u64 at = meant ? slot(n) : 0; return meant && !at ? std::string{} : ItemName(int(meant ? Get<u32>(at) : n) & 0xFFFF); });
    }
    p3p_talk::Names names;
    /// Work pointer of the first running task with this name, 0 if there is none.
    u64 Task(std::string_view name) const { const auto all = Tasks(name, 1); return all.empty() ? 0 : all[0]; }
    std::vector<u64> Tasks(std::string_view name, size_t most = 16) const {
        std::vector<u64> found;
        EachTask([&](std::string_view task, u64 work) {
            if (task == name) found.push_back(work);
            return found.size() < most;
        });
        return found;
    }
    template<class F> void EachTask(F&& visit) const {
        const auto heads = Memory(Main(0x1D201AE0), 3 * 8);
        for (size_t h = 0; h < 3; ++h) {
            int left = 512; // a list changed mid-walk must not loop forever
            for (u64 t = At<u64>(heads, h * 8); t && left; --left) {
                const auto task = Memory(t, 0x58);
                const auto* name = reinterpret_cast<const char*>(task.data());
                if (!visit(std::string_view(name, strnlen(name, 24)), At<u64>(task, 0x48))) return;
                t = At<u64>(task, 0x50);
            }
        }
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
    mutable std::vector<Fellow> crew_; // the HP panel's rows when it was last up
    static constexpr u64 Members = 0x4A1C6AC, Stock = 0x4A1C468;
    struct Unit { bool enemy{}; int id{}, hp{}, sp{}, orders{}; bool mute{}; };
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
    /// The points a Persona needs for a level (0x7BC30): those of the party follow a table, the others a curve.
    std::function<int(int)> Needs(int id) const {
        if (id >= 0xC0 && id < 0xD8) {
            const int who = Get<u16>(Table(0x880738) + u64(id) * 0x26E - 0x1D280);
            if (who < 2 || who > 10) throw std::runtime_error("invalid Persona");
            return [this, at = Table(0x880740) + u64(who) * 0x188 - 0x318](int level) { return level < 2 ? 0 : Get<int>(at + u64(std::min(level, 99)) * 4); };
        }
        if (id > 0xFF) throw std::runtime_error("invalid Persona");
        const float slow = float(Get<u8>(Table(0x880730) + u64(id) * 14 + 3)) * -0.019f + 3.7f;
        return [slow](int level) { const float l = float(std::min(level, 99)); return level < 2 ? 0 : int(l * 1.4f * l * l * slow + 10); };
    }
    static Persona ParsePersona(const Bytes& b, size_t at) {
        Persona p{At<u16>(b, at + 2), At<u8>(b, at + 4), {}};
        for (size_t k = 0; k < 8; ++k) p.skills[k] = At<u16>(b, at + 12 + k * 2);
        for (size_t k = 0; k < 5; ++k) p.stats[k] = At<u8>(b, at + 28 + k) + At<int8_t>(b, at + 33 + k) + At<int8_t>(b, at + 38 + k);
        return p;
    }
    Unit ReadUnit(u64 action) const {
        const u64 unit = Pointer(action + 0x38);
        const auto stats = Memory(Pointer(unit + 0xCF0), 0x11);
        Unit u{Get<u8>(unit + 0xA2) != 0, At<u16>(stats, 2), At<u16>(stats, 8), At<u16>(stats, 10), stats[0x10], (At<u32>(stats, 0xC) & 0x80008) != 0}; // silenced or fallen, see 0x26F60
        if (u.enemy ? u.id >= 368 : u.id < 1 || u.id > 8) throw std::runtime_error("invalid unit");
        return u;
    }
    std::string Name(const Unit& u) const {
        return u.enemy ? Text(0x880558, 0x15, u.id, 368, "Enemy") : People[u.id];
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

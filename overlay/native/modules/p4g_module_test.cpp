// SPDX-License-Identifier: GPL-3.0-or-later
#include "p4g_art.h"
#include "p4g_reader.h"
#include <cstdio>
#include <cstring>
using namespace p4g;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "failed: %s\n", #x); return 1; } } while (0)
int main() {
    const auto is = [](int counter, int m, int d, int w) { const auto t = ToDate(counter); return t.month == m && t.day == d && t.weekday == w; };
    CHECK(is(0, 4, 1, 5) && is(10, 4, 11, 1) && is(66, 6, 6, 1) && is(128, 8, 7, 0));
    CHECK(is(274, 12, 31, 6) && is(275, 1, 1, 0) && is(334, 2, 29, 3) && is(335, 3, 1, 4) && is(365, 3, 31, 6));
    Skill fire{1, Fire, 4, 2, "Agi"}, heal{193, 16, 3, 2, "Dia"}, almighty{51, Almighty, 1, 2, "Megido"};
    Enemy weak{1, "a", {"?", "Wk", "?", "?", "?", "?", "?"}}, null{2, "b", {"?", "Nul", "?", "?", "?", "?", "?"}}, unknown{3, "c", {"?", "?", "?", "?", "?", "?", "?"}};
    CHECK(Advice(fire, {weak, null}) == 1 && Advice(fire, {null}) == -1 && Advice(fire, {null, unknown}) == 0);
    CHECK(Advice(heal, {weak}) == 0 && Advice(almighty, {weak}) == 0 && Advice(fire, {}) == 0);
    CHECK(!std::strcmp(AffinityLabel(0x0800), "Wk") && !std::strcmp(AffinityLabel(0x0014), "-") && !std::strcmp(AffinityLabel(0x0100), "Nul"));
    CHECK((Skill{0, 0, 14, 1, "a", 1}).Cost(408) == "58 HP" && (Skill{0, 0, 18, 1, "a", 1}).Cost(408) == "74 HP" && (Skill{0, 0, 16, 1, "a", 1}).Cost(408) == "66 HP"); // as the game lists them
    // Exact shares cost one more; Arms and Spell Master halve; the last HP cannot be spent.
    CHECK((Skill{0, 0, 10, 1, "a", 1}).Hp(100) == 11 && (Skill{0, 0, 10, 1, "a", 1, true}).Hp(100) == 5 && (Skill{0, 0, 9, 2, "a", 0, true}).Sp() == 4 && (Skill{0, 0, 1, 2, "a", 0, true}).Sp() == 1 && (Skill{0, 0, 4, 2, "a", 0, false, true}).Sp() == 12);
    const auto needs = [](int level) { return level * 100; };
    CHECK(Grow(4, 450, needs).level == 4 && Grow(4, 450, needs).left == 50 && Grow(4, 450, needs).way == 500);
    CHECK(Grow(4, 700, needs).level == 7 && Grow(4, 700, needs).left == 100 && Grow(98, 99999, needs).level == 99 && Grow(99, 99999, needs).left == 0);
    CHECK((Skill{0, 0, 10, 1, "a", 1}).Beyond(11, 100, 0) && !(Skill{0, 0, 10, 1, "a", 1}).Beyond(12, 100, 0) && (Skill{0, 0, 9, 2, "a"}).Beyond(1, 1, 8) && !(Skill{0, 0, 9, 2, "a"}).Beyond(1, 1, 9));
    CHECK(StatEffect(1, 0) == 1 && StatEffect(0x0F, 1) == 5 && StatEffect(0x5A, 4) == 10 && StatEffect(0x41, 2) == 3 && StatEffect(0x8B, 3) == 10 && StatEffect(26, 0) == 0);
    CHECK((Skill{0, 0, 14, 1, "a"}).Cost(99).find('%') == std::string::npos && (Skill{0, 0, 4, 2, "a"}).Cost(408) == "4 SP");
    const auto filled = [](std::vector<u8> raw) {
        raw.push_back(0);
        const auto out = Filled(raw, [](u32 n) { return n == 0x14 ? std::string("120") : std::string{}; }, [](u32 n, bool meant) { return (meant ? "M" : "I") + std::to_string(n); });
        return std::string(out.begin(), out.end() - 1);
    };
    CHECK(filled({'a', 0xF2, 0x44, 0x15, 0x01, 'b'}) == "a120b" && filled({0xF4, 0x45, 4, 1, 0, 0, 0x0F, 1}) == "M14" && filled({0xF4, 0x84, 4, 1, 2, 1, 0x1A, 5, '.'}) == "I1049.");
    CHECK(filled({0xF2, 0x44, 0x02, 0x01}) == "\xF2\x44\x02\x01" && filled({0xF1, 0x21, 'x', 0x82, 0xC3}) == "\xF1\x21x*"); // an unset word stays: the line is then left to the top screen
    CHECK(Plain("\x82\x6D\x82\x81 \x82\x50\x81\x40x\x81") == "Na 1 x?");
    // A tap puts the cursor on the row and confirms it only once the game has kept it there.
    const auto run = [](int from, int goal, int kept, int closes, int& presses, bool confirm = true) {
        Drive d; d.Start(Mode::Ring, goal, confirm); int cursor = from, writes = 0; presses = 0;
        for (int i = 0; i < 60 && d.Active(); ++i)
            presses += d.Step(i >= closes ? Mode::Target : Mode::Ring, cursor, [&](int g) { ++writes; cursor = kept < 0 ? g : kept; return true; }) == Button::A;
        return !d.Active() && writes == (from != goal);
    };
    int n = 0;
    CHECK(run(3, 0, -1, 9, n) && n == 1);
    CHECK(run(3, 3, -1, 9, n) && n == 1);   // there already
    CHECK(run(3, 0, -1, 60, n, false) && n == 0); // only shown
    CHECK(run(3, 1, 3, 9, n) && n == 0);    // the game puts it back: nothing is pressed
    CHECK(run(3, 0, -1, 2, n) && n == 0);   // the menu changed meanwhile
    CHECK(run(3, 3, -1, 60, n) && n == 2);  // the press was swallowed: once more, and no further
    { Drive d; d.Start(Mode::Velvet, 0); n = 0; for (int i = 0; i < 60; ++i) n += d.Step(Mode::Velvet, 0, [](int) { return true; }, i < 9 ? 1 : 2) == Button::A; CHECK(n == 1); } // another menu of the same kind followed
    // The game's fades: closing, closed, opening, none; the wipe leaves ten frames out.
    CHECK(FadeAt(0, 3, 30, 0).amount == 0 && FadeAt(2, 3, 30, 15).amount == 0.5f && FadeAt(3, 1, 30, 0).amount == 1 && FadeAt(5, 1, 5, 1).amount == 0.2f);
    CHECK(FadeAt(2, 2, 30, 25).amount == 1 && FadeAt(5, 2, 30, 10).amount == 0 && FadeAt(5, 2, 30, 20).amount == 0.5f && FadeAt(5, 1, 0, 0).amount == 1);
    CHECK(Outline(0, 0) == 1 && Outline(5, 0.7f) < 1.01f && std::abs(Outline(0, 0.4f) - 3) < 0.01f && std::abs(Outline(0, 0.6f) - 5) < 0.01f && std::abs(Outline(5, 1) - 4) < 0.01f);
    CHECK(Whiteness(3, 0, 0) == 1 && Whiteness(7, 2, 13) == 0.5f && Whiteness(8, 2, 45) == 0 && Whiteness(9, 2, 5) == 0 && Whiteness(29, 3, 0) == 0);
    {
        CHECK(Whole(2, 1) && Whole(3, 2) && !Whole(2, 0) && !Whole(4, 1)); // the last: a look at one enemy
        const auto t = [](u64 k) { return Turn{"", false, k}; };
        const auto keys = [](const std::vector<Turn>& v) { std::string s; for (const auto& x : v) s += char('0' + x.key); return s; };
        CHECK(keys(Ahead({t(1), t(2), t(3)}, 0, 7)) == "1231231" && keys(Ahead({t(3), t(1), t(2)}, 1, 7)) == "3121212" && Ahead({}, 0, 7).empty());
        Strip s; s.Next(Ahead({t(1), t(2), t(3)}, 0, 7)); CHECK(s.away[0] == 0 && s.left == 0); // the first one stands at once
        s.Next(Ahead({t(2), t(3), t(1)}, 0, 7)); CHECK(s.left == 1 && s.gone.key == 1 && std::ranges::all_of(s.away, [](float a) { return a == 1; }));
        for (int i = 0; i < 25; ++i) s.Step(); CHECK(s.away[0] == 0 && s.left == 0);
        s.Next({}); CHECK(s.now.empty() && s.left == 0);
    }
    {
        Spill s; s.Next(2.5f, 0); CHECK(s.Radius() == 0 && !s.Flooding() && !s.Glow());
        s.Next(4, 0); CHECK(s.Radius() == 261 && s.Flooding()); s.Next(11, 0); CHECK(!s.Flooding() && s.Glow() == 32); s.Next(40, 0); CHECK(!s.Glow());
        s.Next(40, 9.98f); int n = 0; while (s.edge > 0 && n < 99) { s.Next(0, 0); ++n; } // up there it is gone, down here it runs on
        CHECK(n == 7);
    }
    {
        Dash d; d.Next({2, 0, 12}); CHECK(d.On() && d.Veil() == 3 && d.Size() == 1100);
        d.Next({2, 0, 32}); d.Next({1, 0, 9}); CHECK(d.On() && d.Veil() == 8 && d.Size() == 1100); // still all black while the blur eases
        d.Next({1, 30, 0}); CHECK(d.Size() == 1664);
        int n = 0; while (d.On() && n < 99) { d.Next({0, 30, 0}); ++n; }
        CHECK(n == 30 && !Dash{}.On()); d.Next({0, 30, 0}); CHECK(!d.On());
        d.Next({2, 0, 4}); CHECK(d.On() && d.Veil() == 1 && d.Size() == 1100); // the next battle
    }
    {   // two planes: in from below and from above, at rest, and on in the same direction once the game frees the first panel
        Charge c; for (int i = 0; i < 40; ++i) c.Next(0); CHECK(!c.On() && !c.in);
        for (int i = 0; i < 11; ++i) c.Next(2); CHECK(c.On() && c.Away(0) > 0.7f && c.Away(1) < -0.7f);
        for (int i = 0; i < 9; ++i) c.Next(2); CHECK(c.Away(0) == 0 && c.Away(1) == 0);
        for (int i = 0; i < 60; ++i) c.Next(2); CHECK(c.On() && c.Away(1) == 0);
        for (int i = 0; i < 6; ++i) c.Next(1); CHECK(c.On() && c.Away(0) < -0.2f && c.Away(1) > 0.2f);
        for (int i = 0; i < 9; ++i) c.Next(1); CHECK(!c.On() && c.count == 2); c.Next(0); CHECK(!c.count);
        c.Next(1); for (int i = 0; i < 30; ++i) c.Next(1); CHECK(!c.On());
    }
    {   // the HP panel's rows, and what is known of a member without them
        std::vector<u8> panel(4 * 0x48); const auto put = [&](size_t at, u16 v) { std::memcpy(&panel[at], &v, 2); };
        put(0x30, 1); put(0x32, 90); put(0x34, 120); put(0x36, 7); put(0x38, 50); put(0x3A, 3); put(0x48 + 0x3A, 2); // the second is not shown
        const auto rows = Reader::Rows(panel);
        CHECK(rows.size() == 1 && rows[0].id == 3 && rows[0].hp == 90 && rows[0].most == 120 && rows[0].sp == 7 && rows[0].most_sp == 50);
        const auto known = Reader::Without(rows, 3, 130, 20), new_ = Reader::Without(rows, 2, 40, 10);
        CHECK(known.hp == 130 && known.most == 130 && known.most_sp == 50 && new_.hp == 40 && !new_.most && !new_.most_sp);
    }
    std::array<float, 96> letter; letter.fill(3); letter['W' - ' '] = 6;
    CHECK(TextSize("short", letter, 1000, 8, 4) == 8 && TextSize(std::string(50, 'a') + "\nb", letter, 1000, 8, 4) == 6);
    CHECK(TextSize("b\n" + std::string(25, 'W'), letter, 1000, 8, 4) == 6 && TextSize(std::string(500, 'a'), letter, 1000, 8, 4) == 4);
    {
        const Tunnel none, dark{0, 5, 0, 0.01f}, open{1, 40, 0, 0.01f}, fall{1, 87, 82, 22}, white{2, 1, 140, 1e9f};
        CHECK(none.Ground() == 24 && dark.Ground() == 0 && !dark.Light().on && open.Light().on && open.Ground() == 0 && white.Ground() == 24);
        CHECK(std::abs(open.Light().size - 5.4f) < 0.01f && std::abs(open.Light().angle - 8.5f) < 0.01f);
        CHECK(fall.Ground() == 12 && !fall.Light().on && !fall.Frame(0).on && fall.Frame(3).on && std::abs(fall.Frame(3).size - 6.93f) < 0.01f && fall.Frame(3).angle == -74);
        CHECK(!(Tunnel{1, 165, 150, 22}).Frame(3).on); // the game starts its count anew once all have passed
        CHECK(!fall.Frame(8).on && !white.Frame(3).on); // too small to reach this screen; over
    }
    {   // two of the party on both sides of three enemies: seen on the top screen as second, third, first
        const std::vector<std::pair<float, float>> foes{{325, 0}, {-225, 125}, {-100, -350}};
        const auto hero = LeftToRight({225, 550}, foes), friend_ = LeftToRight({-300, -800}, foes);
        CHECK(hero[1] < hero[2] && hero[2] < hero[0] && friend_[0] < friend_[1]);
    }
    CHECK(DiscAt(-1) == 0 && DiscAt(0) == 0 && DiscAt(10) == 577 && DiscAt(12) > 770 && DiscAt(19) < 2218 && DiscAt(20) > 2218 && ShutAt(0) < 0.001f && std::abs(ShutAt(15) - 0.646f) < 0.01f && ShutAt(30) == 1); // 770 and 2218: from its middle to the upper edge and to the far corner
    CHECK(WhiteOut(0) == 0 && WhiteOut(57) == 0 && WhiteOut(147) == 0.5f && WhiteOut(171) == 1 && WhiteOut(900) == 1);
    // What the game wrote for a Miss Gene that was knocked down after Matarukaja and Marakukaja, for a raised shield, and for lowered stages.
    Bytes status(0x26); status[0xE] = 0x10; status[0x14] = 0x0B; status[0x1C] = 0x11; status[0x1D] = 0x10;
    const Condition hurt = ConditionOf(status);
    CHECK(hurt.down && !hurt.mirror && !hurt.veil && hurt.attack == 1 && hurt.defense == 1 && hurt.agility == 0);
    CHECK(Stages(hurt) == "{c:#FFFFA83C}At+{/c} {c:#FFFFA83C}Df+{/c}" && Stages({}).empty());
    status[0xE] = 0; status[0x16] = 2; status[0x1C] = 0xEE; status[0x1D] = 0x0E;
    const Condition weakened = ConditionOf(status);
    CHECK(!weakened.down && weakened.mirror && !weakened.veil && weakened.attack == -1 && weakened.defense == 0 && weakened.agility == -1);
    status[0x16] = 4; CHECK(!ConditionOf(status).mirror && ConditionOf(status).veil);
    // A Red Wall and a broken resistance to wind; what is unknown stays unknown under a break.
    status[0x16] = 0x08; status[0x22] = 3; status[0x21] = 3;
    const Condition walled = ConditionOf(status);
    CHECK(walled.power && walled.wall[0] && !walled.wall[1] && !walled.wall[2] && walled.broken[3] && !walled.broken[2]);
    CHECK(Protection(walled) == "Red Wall (Fire), Power Charge" && Protection({}).empty());
    CHECK(Affinity("Wk", Fire, walled) == "Str" && Affinity("Nul", Fire, walled) == "Nul" && Affinity("Abs", Wind, walled) == "-" && Affinity("?", Wind, walled) == "?" && Affinity("Wk", Ice, walled) == "Wk" && Affinity("?", Fire, walled) == "?");
    { auto held = status; held[1] = 2; const Condition c = ConditionOf(held); CHECK(c.guard && Affinity("Wk", Ice, c) == "-" && Affinity("Wk", Fire, c) == "Str" && Affinity("Wk", Light, c) == "-"); }
    // Portraits: only a slot that is shown and holds a plain picture counts; the clearest one wins.
    static std::vector<uint8_t> ram; // stands in for the game's memory from the table on
    constexpr uint64_t Slots = 0x4A70DB8, Slot = 0x250, Picture = Slot * 10;
    ram.assign(Picture + 0x60, 0);
    const auto put = [&](uint64_t at, auto v) { std::memcpy(&ram[at], &v, sizeof v); };
    const auto slot = [&](int i, int state, int who, int alpha, uint64_t picture) {
        put(i * Slot, uint16_t(state)); put(i * Slot + 4, uint16_t(who)); put(i * Slot + 6, uint16_t(10)); put(i * Slot + 0x18, Slots + picture); ram[i * Slot + 0x2B] = uint8_t(alpha);
    };
    put(Picture, uint16_t(1024)); put(Picture + 2, uint16_t(1024)); put(Picture + 4, uint32_t(3)); put(Picture + 0x18, uint64_t(0x1000)); // as the game has it
    put(Picture + 0x30, uint16_t(256)); put(Picture + 0x32, uint16_t(256)); put(Picture + 0x34, uint32_t(9)); put(Picture + 0x48, uint64_t(0x1000)); // another format
    EdenDsmodHostApi game{};
    game.is_mapped = [](void*, uint64_t at, uint64_t n) -> EdenDsmodBool { return at >= Slots && at + n <= Slots + ram.size(); };
    game.read_memory = [](void*, uint64_t at, void* to, uint64_t n) -> EdenDsmodBool { std::memcpy(to, &ram[at - Slots], n); return 1; };
    const Reader reader(game);
    CHECK(!reader.ReadFace().level);
    slot(0, 4, 2, 40, Picture); slot(1, 3, 3, 255, Picture); slot(2, 4, 11, 255, Picture); slot(3, 4, 5, 255, Picture + 0x30);
    const Face face = reader.ReadFace();
    CHECK(face.id == "11_10_0" && face.level == 15 && face.slide == 0 && face.w == 1024 && face.pixels == 0x1000);
    CHECK(!face.lids && !face.shut);
    put(2 * Slot + 0xC, 541.0f); ram[2 * Slot + 0x2B] = 0x55; ram[1 * Slot] = 0; ram[3 * Slot] = 0; // on its way in, a third there
    ram[0] = 0; CHECK(reader.ReadFace().slide == 42 && reader.ReadFace().level == 5);
    put(2 * Slot + 0xC, 520.0f); ram[2 * Slot + 0x2B] = 255;
    // Closed eyes: 512 units of the screen are the portrait's 1024 pixels, so 100 units down is 200 pixels.
    ram.resize(Picture + 0x90); put(Picture + 0x60, uint16_t(1024)); put(Picture + 0x62, uint16_t(256)); put(Picture + 0x64, uint32_t(3)); put(Picture + 0x78, uint64_t(0x2000));
    put(2 * Slot + 0x20, Slots + Picture + 0x60); put(2 * Slot + 0x68, uint32_t(1)); put(2 * Slot + 0x234, uint32_t(100));
    CHECK(!reader.ReadFace().shut); // an expression that never blinks
    put(2 * Slot + 0x64, uint32_t(1));
    const Face blink = reader.ReadFace();
    CHECK(blink.shut && blink.lids == 0x2000 && blink.lids_h == 256 && blink.lids_y == 200);
    p4g_art::Image standing{2, 4, std::vector<uint8_t>(2 * 4 * 4)}; standing.rgba[(2 * 2 + 1) * 4 + 3] = 255; // ends in the third row of four
    CHECK(p4g_art::Feet(standing) == 768 && p4g_art::Feet({2, 2, std::vector<uint8_t>(16)}) == 0);
    // A shop's steps by the state it counts, and what a change of equipment reads like.
    CHECK(ShopStep(7) == Shop::Menu && ShopStep(8) == Shop::Who && ShopStep(10) == Shop::List && ShopStep(12) == Shop::Count && ShopStep(13) == Shop::Confirm);
    CHECK(ShopStep(18) == Shop::List && ShopStep(20) == Shop::Count && ShopStep(21) == Shop::Confirm && ShopStep(22) == Shop::Confirm && ShopStep(0) == -1 && ShopStep(30) == -1);
    Shop fresh; fresh.step = Shop::Menu; CHECK(fresh.News()); fresh.entries = {6, 10}; CHECK(!fresh.News());
    CHECK(Change(92, 74) == "{c:#FFFF6E50}-18{/c}" && Change(92, 95) == "{c:#FF5ADC78}+3{/c}" && Change(4, 4) == "{c:#FF8C8C8C}same{/c}");
    // The map of the town: its places and cursor, once they can be chosen; a count or cursor out of range is no map.
    ram.assign(0x50, 0); put(0, uint32_t(7)); put(0xC, uint32_t(1)); put(0x14, uint32_t(2)); put(0x28, uint32_t(3)); put(0x2C, uint32_t(4)); put(0x34, uint32_t(9));
    const Menu places = Reader::Town(ram, 0x1000);
    CHECK(places.mode == Mode::Town && places.ready && places.cursor == 2 && places.at == 0x1014 && (places.entries == std::vector<int>{4, 0, 9}));
    put(0, uint32_t(3)); CHECK(!Reader::Town(ram, 0x1000).ready); put(0x14, uint32_t(3)); CHECK(Reader::Town(ram, 0x1000).mode == Mode::None);
    // The fusion cards: two, the second chosen, with the pictures their kinds stand for; not while they slide, and none of an unknown kind.
    {
        Bytes fan(0x220), kinds(16); kinds[2 * 3] = 9; Menu cards;
        fan[0x1D0] = 3; fan[0x1D4] = 0; fan[0x1F0] = 2; fan[0x1F2] = 1;
        const auto dealt = Reader::Fan(fan, true, kinds, 0x1000, cards);
        CHECK(dealt.size() == 2 && dealt[0].card == 9 && dealt[1].card == 0 && cards.ready && cards.cursor == 1 && cards.count == 2 && cards.at == 0x11F2);
        fan[0x21C] = 1; Reader::Fan(fan, true, kinds, 0x1000, cards); CHECK(!cards.ready);
        fan[0x1D0] = 8; CHECK(Reader::Fan(fan, true, kinds, 0x1000, cards).empty() && Reader::Fan(fan, false, kinds, 0x1000, cards).empty());
    }
    // The commands the game refuses: none on a common turn; in the battle that takes only a skill, all the others.
    {
        Offer t{1, 2, 3, 4, true, true, false, true, false};
        CHECK(Shut(t) == 0);
        t.mayChange = false; CHECK(Shut(t) == 1 << 5);
        t.party = 1; t.items = 0; CHECK(Shut(t) == (1 << 5 | 1 << 1 | 1 << 6));
        t.sealed = true; t.mayEscape = false; CHECK(Shut(t) == (1 << 5 | 1 << 1 | 1 << 6 | 1 << 4 | 1 << 7));
        t = {0x215, 2, 3, 4, true, true, false, true, false}; CHECK(Shut(t) == 0xEF);
    }
    // The System page: its rows in the game's order; one this screen has no name for leaves the list to the game.
    {
        Bytes page(0x50); Inside in; page[0x2C] = 1; page[0x4E] = 3; page[0x3C] = 0; page[0x3E] = 5; page[0x40] = 4;
        Reader::System(page, 0x1000, 4, in);
        CHECK(!in.deep && in.what == Inside::System && (in.entries == std::vector<int>{0, 5, 4}) && in.row == 1 && in.rows == 3 && in.at == 0x102C && !in.strange);
        in = {}; page[0x3E] = 6; Reader::System(page, 0x1000, 4, in); CHECK(in.what == Inside::None && in.strange);
    }
    // Quests: the finished ones last, those not given yet left out.
    ram.assign(0x40, 0);
    for (int i = 0; i < 3; ++i) { put(0x10 + i * 16, uint32_t(i * 3 + 1)); put(0x14 + i * 16, uint32_t(i * 3 + 2)); put(0x18 + i * 16, uint32_t(i * 3 + 3)); put(0x1C + i * 16, int16_t(i + 7)); }
    CHECK((Reader::Given(ram, {0b00001100, 0b00000001}) == std::vector<Quest>{{2, 9, false, false}, {0, 7, false, true}}));
    CHECK(Reader::Flash(0) == 0 && Reader::Flash(5) == 1 && Reader::Flash(13) > 0.99f && Reader::Flash(33) > 0.3f && Reader::Flash(33) < 0.6f && Reader::Flash(52.9f) < 0.01f && Reader::Flash(53) == 0);
    // A question in battle is up while its picture is: a friend's, or the navigator's for running away.
    ram.assign(0x20, 0); put(0, uint16_t(1)); CHECK(!Reader::Question(ram)); put(8, uint64_t(0x40)); CHECK(Reader::Question(ram) == 1);
    put(0, uint16_t(5)); CHECK(!Reader::Question(ram)); put(0x18, uint64_t(0x40)); CHECK(Reader::Question(ram) == 5);
    // Its list keeps the row within the window, twice, and what is above the window.
    ram.assign(0x100, 0); put(0x34, uint32_t(3)); put(0x9E, uint16_t(1));
    game.write_memory = [](void*, uint64_t at, const void* from, uint64_t n) -> EdenDsmodBool { std::memcpy(&ram[at - Slots], from, n); return 1; };
    const Reader till(game);
    const auto word = [&](size_t at) { return At<uint16_t>(ram, at); };
    const Menu goods{Mode::ShopList, 4, 20, Slots + 0x9E, Slots + 0x34, 6};
    CHECK(till.Move(goods, 5) && word(0x34) == 3 && word(0x9E) == 2 && word(0x32) == 2);
    CHECK(till.Move(goods, 12) && word(0x34) == 7 && word(0x9E) == 5 && till.Move(goods, 0) && word(0x34) == 0 && word(0x9E) == 0 && !till.Move(goods, 20));
    // The pause menu's stripes: a picture per frame on the way, none at rest or gone, and at rest where the band stands.
    std::vector<u8> grid(0xE0 + Floor::Rows * 0x100);
    CHECK(Floor::Stairs(grid).first == -1);
    grid[0xCE] = 6; grid[0xCF] = 9; // the room starts at 6, 9; its square of 2 x 2 one cell further right
    for (const auto& [c, r] : {std::pair{7, 9}, {8, 9}, {7, 10}, {8, 10}}) grid[0xDC + size_t(r) * 0x100 + size_t(c) * 0x10 + 1] = 0x20;
    CHECK((Floor::Stairs(grid) == std::pair{7, 9}));
    grid[0xDC + 9 * 0x100 + 6 * 0x10] = 1; grid[0xDC + 9 * 0x100 + 6 * 0x10 + 1] |= 1; // a corridor of three cells along the square's side
    grid[0xDC + 9 * 0x100 + 6 * 0x10 + 4] = 12;
    const auto room = Floor::Pieces(grid);
    CHECK(room.size() == 2 && room[0].col == 6 && room[0].Wide() == 1 && room[0].Tall() == 3 && room[1].col == 7 && room[1].row == 9 && room[1].Wide() == 2);
    grid[0xDC + 9 * 0x100 + 6 * 0x10 + 5] = 1;
    CHECK(Floor::Pieces(grid)[0].row == 11 && Floor::Pieces(grid)[0].Wide() == 3);
    const auto pic = [](int move, float at) { return Reader::Stripes{move, at}.Picture(); };
    const Reader::Stripes almost{1, 6.9f}, listed{1, 7}, still{1, 9}, gone{2, 3.9f};
    CHECK(pic(1, 1).empty() && pic(1, 1.5f) == "module:p4g:sweep/i3" && pic(1, 8.4f) == "module:p4g:sweep/i17" && pic(1, 9).empty());
    CHECK(pic(2, 0) == "module:p4g:sweep/o0" && pic(2, 3.7f) == "module:p4g:sweep/o7" && pic(2, 3.9f).empty() && pic(8, 3).empty());
    CHECK(!almost.Listed() && listed.Listed() && !listed.Still() && still.Still() && gone.Gone());
    p4g_art::Image way, band; CHECK(p4g_art::Library::Sweep(false, 18, way) && p4g_art::Library::Stripe("base", band) && way.w == 620 && way.h == 135 && band.h == 270);
    const auto alike = [&](int top) { const int x = int((float(top) - 285) * p4g_art::Zoom); const auto *a = &way.rgba[(67 * 620 + size_t(x - 11) / 2) * 4], *b = &band.rgba[(135 * 655 + size_t(x)) * 4]; return a[3] == 255 && std::abs(a[0] - b[0]) < 12 && std::abs(a[1] - b[1]) < 12 && std::abs(a[2] - b[2]) < 12; };
    CHECK(alike(299) && alike(332) && alike(355) && alike(542) && alike(566) && alike(614) && alike(633));
    CHECK(p4g_art::Library::Sweep(false, 0, way) && std::ranges::all_of(way.rgba, [](uint8_t v) { return v == 0; }));
    // Its pages: which moves are theirs, when this screen changes with them, and one drawn from a table with a single stripe.
    const auto step = [](int move, float at, bool chosen = false) { Reader::Stripes s; s.move = move; s.at = at; s.span = 10; s.chosen = chosen; return s; };
    CHECK(step(8, 0).Entry() == 0 && step(29, 0).Entry() == 7 && step(30, 0).Exit() == 7 && step(2, 0).Entry() == -1 && step(2, 0).Exit() == -1);
    CHECK(step(2, 3).First(true) && !step(2, 5).First(true) && !step(2, 5).Between() && step(2, 5, true).Between() && !step(2, 3, true).Between() && !step(11, 0).First(true) && !step(13, 9).First(false) && step(13, 10).First(false) && step(1, 0).First(true) && !step(1, 0).First(false));
    CHECK(step(11, 3).Over() == "module:p4g:way/11/6" && step(11, 10).Over().empty() && step(4, 1).Over().empty());
    {
        std::vector<uint8_t> table(0x118A8);
        const auto set = [&](size_t at, auto v) { std::memcpy(&table[at], &v, sizeof v); };
        const size_t move = 0x65C + 11 * 0x650; // from the left edge to the right one, an arrow ahead
        set(move + 8, 960.0f); for (size_t o : {0x10, 0x14, 0x18}) set(move + o, 8.0f);
        table[move + 0x20] = table[move + 0x21] = 255; set(move + 0x28, 1.0f); set(move + 0x604, 10.0f); set(move + 0x60A, int16_t(3)); set(move + 0x60E, int16_t(1));
        set(0x115DC + 0x2C + 8 + 8, 46.0f); std::ranges::fill(table.begin() + 0x5E8, table.begin() + 0x5EC, uint8_t(200));
        const p4g_art::Moves lib{table};
        const auto first = lib.Ahead(11, 0), last = lib.Ahead(11, 10);
        CHECK(first.arrow == 1 && first.way == 1 && first.x < 0 && std::abs(last.x - p4g_art::Moves::Across(960)) < 1 && !lib.Ahead(10, 0).arrow);
        p4g_art::Image way; const auto clear = [&](int x) { return way.rgba[(size_t(way.h) / 2 * way.w + size_t(x)) * 4 + 3]; };
        CHECK(lib.Way(11, 0, way) && clear(int(way.w) - 1) == 255 && lib.Way(11, 20, way) && clear(int(way.w) - 1) == 0);
        CHECK(lib.Way(11, 4, way) && way.w == 620 && clear(2) == 0 && clear(619) == 255); // half across: the page behind it, the menu ahead
        CHECK(lib.Arrow(1, 1, 1, way) && way.w == 346 && !lib.Arrow(1, 5, 1, way) && !lib.Way(99, 0, way));
    }
    // Lettering fades in evenly and ends as the plain text.
    CHECK(FadeIn(0) == 0 && FadeIn(1) == 85 && FadeIn(3) == 255 && FadeIn(30) == 255);
    CHECK(Appearing("a\u00e9b", 127) == "{c:#7FFFFFFF}a\u00e9b{/c}" && Appearing("Yu", 0, "4B2A14") == "{c:#004B2A14}Yu{/c}" && Appearing("Good.", 255) == "Good.");
    // The font halved: advances by the game's units, full white, empty pixels clear.
    p5r_font::Atlas font;
    font.width = 64 * p5r_font::AtlasColumns; font.height = 64; font.line_height = 40;
    font.rgba.assign(size_t(font.width) * font.height * 4, 16);
    font.glyphs.assign(2, {});
    font.glyphs[1].x = 64; font.glyphs[1].w = 21; font.glyphs[1].h = 40;
    for (int y = 0; y < 40; ++y) for (int x = 0; x < 10; ++x) font.rgba[(size_t(y) * font.width + 64 + x) * 4 + 3] = 240;
    p4g_art::Fit(font, 20);
    const auto& bar = font.glyphs[1];
    const auto shade = [&](int x, int y) { return font.rgba[(size_t(bar.y + y) * font.width + bar.x + x) * 4 + 3]; };
    CHECK(font.line_height == 20 && font.glyphs[0].advance == 14 && bar.advance == 10);
    CHECK(shade(0, 0) == 255 && shade(4, 19) == 255 && shade(5, 0) == 0 && shade(0, 20) == 0);
    std::puts("ok");
}

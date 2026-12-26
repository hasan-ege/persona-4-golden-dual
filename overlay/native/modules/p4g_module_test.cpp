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
    CHECK((Skill{0, 0, 14, 1, "a"}).Cost(408) == "58 HP" && (Skill{0, 0, 18, 1, "a"}).Cost(408) == "74 HP" && (Skill{0, 0, 16, 1, "a"}).Cost(408) == "66 HP"); // as the game lists them
    CHECK((Skill{0, 0, 14, 1, "a"}).Cost(0) == "14% HP" && (Skill{0, 0, 4, 2, "a"}).Cost(408) == "4 SP");
    // A tap puts the cursor on the row and confirms it only once the game has kept it there.
    const auto run = [](int from, int goal, int kept, int closes, int& presses) {
        Drive d; d.Start(Mode::Ring, goal); int cursor = from, writes = 0; presses = 0;
        for (int i = 0; i < 60 && d.Active(); ++i)
            presses += d.Step(i >= closes ? Mode::Target : Mode::Ring, cursor, [&](int g) { ++writes; cursor = kept < 0 ? g : kept; return true; }) == Button::A;
        return !d.Active() && writes == (from != goal);
    };
    int n = 0;
    CHECK(run(3, 0, -1, 9, n) && n == 1);
    CHECK(run(3, 3, -1, 9, n) && n == 1);   // there already
    CHECK(run(3, 1, 3, 9, n) && n == 0);    // the game puts it back: nothing is pressed
    CHECK(run(3, 0, -1, 2, n) && n == 0);   // the menu changed meanwhile
    CHECK(run(3, 3, -1, 60, n) && n == 2);  // the press was swallowed: once more, and no further
    // The game's fades: closing, closed, opening, none; the wipe leaves ten frames out.
    CHECK(FadeAt(0, 3, 30, 0).amount == 0 && FadeAt(2, 3, 30, 15).amount == 0.5f && FadeAt(3, 1, 30, 0).amount == 1 && FadeAt(5, 1, 5, 1).amount == 0.2f);
    CHECK(FadeAt(2, 2, 30, 25).amount == 1 && FadeAt(5, 2, 30, 10).amount == 0 && FadeAt(5, 2, 30, 20).amount == 0.5f && FadeAt(5, 1, 0, 0).amount == 1);
    std::array<float, 96> letter; letter.fill(3); letter['W' - ' '] = 6;
    CHECK(TextSize("short", letter, 1000, 8, 4) == 8 && TextSize(std::string(50, 'a') + "\nb", letter, 1000, 8, 4) == 6);
    CHECK(TextSize("b\n" + std::string(25, 'W'), letter, 1000, 8, 4) == 6 && TextSize(std::string(500, 'a'), letter, 1000, 8, 4) == 4);
    CHECK(WhiteOut(0) == 0 && WhiteOut(57) == 0 && WhiteOut(147) == 0.5f && WhiteOut(171) == 1 && WhiteOut(900) == 1);
    // What the game wrote for a Miss Gene that was knocked down after Matarukaja and Marakukaja, for a raised shield, and for lowered stages.
    Bytes status(0x20); status[0xE] = 0x10; status[0x14] = 0x0B; status[0x1C] = 0x11; status[0x1D] = 0x10;
    const Condition hurt = ConditionOf(status);
    CHECK(hurt.down && !hurt.mirror && !hurt.veil && hurt.attack == 1 && hurt.defense == 1 && hurt.agility == 0);
    CHECK(Stages(hurt) == "{c:#FFFFA83C}At+{/c} {c:#FFFFA83C}Df+{/c}" && Stages({}).empty());
    status[0xE] = 0; status[0x16] = 2; status[0x1C] = 0xEE; status[0x1D] = 0x0E;
    const Condition weakened = ConditionOf(status);
    CHECK(!weakened.down && weakened.mirror && !weakened.veil && weakened.attack == -1 && weakened.defense == 0 && weakened.agility == -1);
    status[0x16] = 4; CHECK(!ConditionOf(status).mirror && ConditionOf(status).veil);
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

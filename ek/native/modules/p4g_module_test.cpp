// SPDX-License-Identifier: GPL-3.0-or-later
#include "p4g_reader.h"
#include <cstdio>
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
    // The drive walks a cursor to the tapped row, one press per Spacing samples, then confirms.
    const auto run = [](Mode mode, int from, int goal, int skip, bool moves, int& presses) {
        Drive d; d.Start(mode, goal); int cursor = from; presses = 0;
        for (int i = 0; i < 1000 && d.Active(); ++i) {
            const Button b = d.Step(mode, cursor);
            if (b == Button::A) return cursor;
            if (b == Button::None) continue;
            ++presses;
            const int step = b == Button::Up ? -1 : 1;
            if (moves) { cursor += step; if (cursor == skip) cursor += step; if (mode == Mode::Target) cursor %= 3; }
        }
        return -1;
    };
    int n = 0;
    CHECK(run(Mode::Ring, 3, 4, -9, true, n) == 4 && n == 1);
    CHECK(run(Mode::Ring, 3, 0, 1, true, n) == 0 && n == 2);
    CHECK(run(Mode::Ring, 3, 1, 1, true, n) == -1);          // greyed command: gives up, presses nothing else
    CHECK(run(Mode::Target, 2, 1, -9, true, n) == 1 && n == 2); // wraps around
    CHECK(run(Mode::Target, 0, 1, -9, false, n) == 0);       // hits all: confirms as it is
    CHECK(run(Mode::Skills, 0, 1, -9, false, n) == -1);      // cursor will not move: never confirms the wrong skill
    Drive gone; gone.Start(Mode::Skills, 2);
    CHECK(gone.Step(Mode::Target, 0) == Button::None && !gone.Active());
    std::puts("ok");
}

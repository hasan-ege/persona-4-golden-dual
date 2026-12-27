// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Turns a tap on a choice, command, skill, item, Persona, enemy or ally into the game's own selection: the
// game's cursor is put on the tapped entry and A confirms it once the game has taken it over. A
// menu that changed under it, or a cursor the game does not leave there, ends it without a press.
// A menu that is still opening swallows the press: if nothing came of it, it is given once more.
namespace p4g {
enum class Mode { None, Ring, Skills, Personas, Items, Tactics, Orders, Other, Target, Ally, Choice, Title, Camp, ShopMenu, ShopWho, ShopList, ShopCount, Slots, Town, Learn, Quests, System, Velvet };
enum class Button { None, A, B, X, Y, L, R };

class Drive {
public:
    static constexpr int Settle = 2; // samples for the game to see the new cursor
    static constexpr int Again = 24; // samples a confirmed menu may stay up
    /// Without `confirm` the cursor only goes there.
    void Start(Mode mode, int goal, bool confirm = true) { *this = {}; mode_ = mode; goal_ = goal; confirm_ = confirm; }
    bool Active() const { return mode_ != Mode::None; }
    /// `move(goal)` writes the game's cursor. `menu` tells menus of one mode apart: the next one must not get the second press.
    template <class Move>
    Button Step(Mode mode, int cursor, Move&& move, uint64_t menu = 0) {
        if (!Active()) return Button::None;
        if (!begun_) { begun_ = true; menu_ = menu; }
        if (mode != mode_ || menu != menu_) { *this = {}; return Button::None; }
        if (wait_ > 0) { --wait_; return Button::None; }
        if (cursor == goal_) {
            if (!confirm_) { *this = {}; return Button::None; }
            if (pressed_) *this = {}; else { pressed_ = true; wait_ = Again; }
            return Button::A;
        }
        if (moved_ || pressed_ || !move(goal_)) { *this = {}; return Button::None; }
        moved_ = true; wait_ = Settle;
        return Button::None;
    }

private:
    Mode mode_{Mode::None};
    int goal_{}, wait_{};
    uint64_t menu_{};
    bool begun_{}, moved_{}, pressed_{}, confirm_{true};
};
} // namespace p4g

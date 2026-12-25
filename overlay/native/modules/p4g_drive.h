// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Turns a tap on a choice, command, skill, Persona or enemy into the game's own button presses:
// it walks the game's cursor to the tapped entry and confirms. Every press is a reaction to where
// the cursor is now, and a menu that changed under it ends the walk.
namespace p4g {
enum class Mode { None, Ring, Skills, Personas, Other, Target, Choice };
enum class Button { None, A, B, X, Up, Down, Left, Right };

class Drive {
public:
    static constexpr int Spacing = 11; // samples from one press to the next: 5 held (the manifest's frames), 6 released
    void Start(Mode mode, int goal) { *this = {}; mode_ = mode; goal_ = goal; }
    bool Active() const { return mode_ != Mode::None; }
    Button Step(Mode mode, int cursor) {
        if (!Active()) return Button::None;
        if (mode != mode_ || presses_ > 40) { *this = {}; return Button::None; }
        if (wait_ > 0) { --wait_; return Button::None; }
        if (cursor == goal_) { *this = {}; return Button::A; }
        if (presses_ && cursor == last_) {
            if (++stuck_ == 3) {
                // A skill that hits everyone has no cursor to move: any enemy confirms it.
                const bool all = mode_ == Mode::Target;
                *this = {};
                return all ? Button::A : Button::None;
            }
        } else stuck_ = 0;
        const Button way = mode_ == Mode::Target ? Button::Right : goal_ > cursor ? Button::Down : Button::Up;
        if (way_ != Button::None && way != way_) { *this = {}; return Button::None; } // stepped over it: greyed out
        way_ = way; last_ = cursor; wait_ = Spacing - 1; ++presses_;
        return way;
    }

private:
    Mode mode_{Mode::None};
    Button way_{Button::None};
    int goal_{}, last_{-2}, stuck_{}, wait_{}, presses_{};
};
} // namespace p4g

// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#pragma once
#include "melodee/console/actions.h"
#include "melodee/model/pattern.h"
#include "surface/gamepad.h"
#include <array>
#include <atomic>
#include <cstdint>
#include <mutex>

// The console layer: Melodee driven by a game controller (the TrimUI Brick's
// keys and sticks, base surface/gamepad.h) instead of the MPC's surface, on
// the same shell, pages and jobs (the picks: melodee-brick's
// docs/CONTROLS.md, Kerem, 2026-11-28). Off on the MPC: nothing here runs without
// a gamepad event, and the MPC's frame is drawn as ever.
//
// NAV moves a focus through each page's anatomy: the soft row (B1-B3), the
// picture with the page's own cursor (the wheel), the three cards (K1-K3).
// A presses what has focus (the soft key, or the page's Push), B goes back,
// X opens Actions (HERE's jobs and the MPC's printed buttons), Menu opens
// Places (GO), L1 / R1 the page's tabs, L2 / R2 the track, Select is Shift,
// the right stick turns the card in hand (circling: a whole turn its range),
// R3 picks the next card, F1 plays and stops, F2 records. Start switches to
// LIVE: the D-pad and A B X Y are pads 1-8 (L1: 9-16).
//
// gamepad() and tick() run on the MIDI thread and go to the shell; view()
// and soft_row() on the screen thread, which draws the console's frame from
// them (console/frame.h).
namespace melodee {

class Shell;

namespace console {

enum class Layer : uint8_t { Nav, Live };
enum class Zone : uint8_t { Soft, Picture, Cards };
enum class Gesture : uint8_t { Circle, Hold }; // D4: the right stick circled, or pushed and held

// What the page drew on its soft row in the last frame (ui::SoftKeys), for the tabs on L1 / R1.
struct SoftRow {
    bool drawn = false;
    int active = -1;
    std::array<uint8_t, 3> dots {}, dot_at {};
    uint8_t toggles = 0;
    std::array<bool, 3> labelled {};
    std::array<std::array<char, 24>, 3> labels {}; // their names, for Actions
    // A grid of the pads' cells (Patterns, Sequences, the tracks: ui::report_cell), at 320 x 240; a bit each drawn.
    std::array<std::array<int16_t, 4>, 16> cells {};
    uint16_t cells_drawn = 0;
    // The key whose presses step a cycle of pages or sets (its dots): the page's own key when it has one, else
    // the one key with dots (Step Edit's NOTE: its card sets); -1 none.
    int cycle_key() const {
        if (active >= 0 && active < 3 && dots[size_t(active)] > 1) return active;
        int found = -1;
        for (int k = 0; k < 3; ++k)
            if (dots[size_t(k)] > 1) { if (found >= 0) return -1; found = k; }
        return found;
    }
};

// The console as the screen draws it: a copy taken under a short lock.
struct View {
    bool used = false; // a gamepad event has come
    Layer layer = Layer::Nav;
    Zone zone = Zone::Picture;
    uint8_t soft = 0;  // the soft key in focus
    uint8_t card = 0;  // the card in hand, K1-K3
    bool select = false, a_held = false;
    uint8_t half = 0;  // LIVE: pads 1-8 (0) or 9-16 (1)
    bool repeat = false, mute = false; // LIVE: Note Repeat and mute held
    uint16_t live_down = 0;            // LIVE: the pads held, a bit each
    bool actions = false;              // the Actions sheet
    uint8_t action = 0, action_top = 0; // its row in focus, the first row shown
    ActionList list;
    Gesture gesture = Gesture::Circle;
    bool turning = false;              // the right stick turns the card now
    uint32_t turned_ms = 0;
    int8_t cell = -1;                  // the cursor over a grid of pads (Patterns, Sequences, the tracks), the pad
    bool clip = false;                 // Step Edit: a step copied (Select + A), the next A pastes it
    bool grid = false;                 // L2 / R2 held: the sixteen tracks, the cursor picks one as they are let go
    bool marking = false;              // Roll: Y held, the D-pad marks notes
};

class Console {
public:
    explicit Console(Shell& shell) : shell(shell) {}
    // MIDI thread: a key or a stick.
    void gamepad(const GamepadEvent& event, uint32_t now_ms);
    // MIDI thread, every pass of the lights (about 5 ms): held keys repeat, a held stick scrolls or turns.
    void tick(uint32_t now_ms);
    // MIDI thread: the home (D7), Step Edit on the selected track, as the console's panel first shows: asked each
    // pass until 15 seconds after the start or the card's project loading (it opens Stage), or until a key is
    // pressed. True then.
    bool home(uint32_t now_ms);
    // Any thread: the right stick's gesture (D4), circling by default.
    void set_gesture(Gesture g);
    // Screen thread.
    View view() const;
    void soft_row(const SoftRow& row); // what the frame just drawn showed on its soft row

private:
    struct Held { bool down = false; uint32_t since = 0, next = 0; };
    void key(GamepadKey k, bool down, uint32_t now);
    void stick(GamepadStick s, float x, float y, uint32_t now);
    void nav_key(GamepadKey k, uint32_t now);
    void live_key(GamepadKey k, bool down, uint32_t now);
    void move(GamepadKey k, uint32_t now); // the D-pad, once (a press or a repeat)
    void button(int b, bool down, uint32_t now);
    void tap(int b, uint32_t now);
    void tap_unshifted(int b, uint32_t now); // with Select held: Shift up around it
    void wheel(int delta, uint32_t now);
    void back(uint32_t now);
    void tab(int way, uint32_t now);
    void track(int way, uint32_t now);
    void places(uint32_t now);
    void open_actions(uint32_t now);
    void run_action(uint32_t now);
    void next_card(int way);
    void turn_card(double turns, uint32_t now);
    void step_card(int way, uint32_t now);
    void pad(unsigned index, bool down, uint32_t now);
    void leave_live(uint32_t now);
    void publish();
    // Page profiles (console/profiles.cpp): a key the page's own; true when it took it.
    bool profile_key(GamepadKey k, bool down, uint32_t now);
    bool step_edit_key(GamepadKey k, bool down, uint32_t now);
    bool roll_key(GamepadKey k, bool down, uint32_t now);
    bool cells_key(GamepadKey k, bool down, uint32_t now);
    void step_lane(int way, uint32_t now);
    void hear(bool down, uint32_t now);
    void grid_start(uint32_t now);
    void grid_tick(uint32_t now); // L2 / R2 held long enough: the tracks
    void grid_end(uint32_t now);
    SoftRow row_seen() const;

    Shell& shell;
    View state;              // MIDI thread's; published to `shown`
    std::array<Held, size_t(GamepadKey::Count)> held {};
    std::array<int8_t, size_t(GamepadKey::Count)> live_pad {}; // LIVE: the pad a key holds down + 1, 0 none
    float lx = 0, ly = 0, rx = 0, ry = 0;
    bool dial_on = false;
    float dial_angle = 0;
    double carry = 0;        // a card's turn below one step, kept for the next
    uint32_t scroll_next = 0, hold_next = 0;
    uint32_t home_since = 0;   // when the home was first asked for, or the card's project last seen loading
    bool home_started = false;
    // Step Edit: the step copied (its lane's note on a kit, else the whole step), Y's sound held, A's pad held.
    Step clip_step {};
    int clip_lane = -1;
    int hearing = -1;          // the key Y sounds now, -1 none
    int a_pad = -1;            // the pad A holds down (a step on Step Edit, a cell of a grid), -1 none
    GamepadKey grid_key = GamepadKey::Count; // L2 / R2 held, waiting to become the track grid
    uint32_t grid_at = 0;
    bool y_moved = false;      // Roll: the D-pad marked while Y was held
    uint8_t cell_page = 255;   // the page the cell cursor is on
    std::atomic<uint8_t> gesture_now {uint8_t(Gesture::Circle)};
    mutable std::mutex lock; // `shown` and `seen`
    View shown;
    SoftRow seen;
};

// The pads the LIVE keys play (docs: Kerem's PLAY table): D-pad left down up right pads 1-4, Y B X A pads 5-8,
// pads 9-16 with L1; -1 for a key that is not a pad.
int live_pad_of(GamepadKey key, unsigned half);

} // namespace console
} // namespace melodee

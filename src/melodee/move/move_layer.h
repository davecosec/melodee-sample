// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#pragma once
#include "surface/move_surface.h"
#include <array>
#include <cstdint>
#include <functional>

struct SurfaceEvent;

namespace melodee {

class Shell;

namespace move {

// The Move layer: Melodee driven by Ableton Move's controls (base surface/move_surface.h) on the same shell,
// pages and jobs as the MPC and the console (melodee-move's docs/ONE_MELODEE.md, Kerem, 2026-11-29). Off on the
// MPC and the Brick: nothing here runs without a Move's input.
//
// The first map (the plan's phase 1), until the whole of melodee-move's MOVE_CONTROLS.md comes over:
//   Pads           the left four columns are the MPC's 16 pads (bottom left pad 1); the right four wait for phase 2
//   Wheel, push    the MPC's wheel and Push
//   Knobs 1-3      K1-K3, turned as the console turns them (endless, the card's range); knobs 4-6 their Shift cards
//   Row 1-3        B1-B3; Back is B1 too
//   Shift Play Rec Sample Mute Loop Delete      Shift, the transport (Play stops while playing), Seq Record,
//                  Sample Record, Mute, Loop, Erase
//   Left / Right   Minus / Plus
// input() runs on the MIDI thread and goes to the shell.
class MoveLayer {
public:
    explicit MoveLayer(Shell& shell) : shell(shell) {}
    void input(const MoveInput& event, uint32_t now_ms);
    // The jobs walk and the tests: every surface event the layer makes goes to `record` too, and to the shell
    // only while `deliver`.
    std::function<void(const SurfaceEvent&)> record;
    bool deliver = true;
    bool shift() const { return shift_held; }

private:
    void send(const SurfaceEvent& event, uint32_t now);
    void button(int b, bool down, uint32_t now);
    void tap(int b, uint32_t now);
    void wheel(int delta, uint32_t now);
    void pad(unsigned move_pad, bool down, uint8_t velocity, uint32_t now);
    void key(move_surface::Button b, bool down, uint32_t now);
    void knob(unsigned n, int delta, uint32_t now);

    Shell& shell;
    bool shift_held = false;
    std::array<int8_t, move_surface::pads> sounding {}; // the MPC pad a Move pad holds down + 1, 0 none
};

// The MPC pad (0-15) and bank step (0 this bank, 1 the next) a Move pad plays in the first map; -1 for none.
int mpc_pad_of(unsigned move_pad, int& bank_step);

} // namespace move
} // namespace melodee

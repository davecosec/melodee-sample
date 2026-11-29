// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#include "melodee/move/move_layer.h"
#include "melodee/shell/context.h"
#include "melodee/shell/shell.h"
#include "runtime/app.h"
#include "surface/pads.h"

namespace melodee::move {

using B = SurfaceButton;
using M = move_surface::Button;

int mpc_pad_of(unsigned move_pad, int& bank_step) {
    bank_step = 0;
    if (move_pad >= move_surface::pads) return -1;
    const unsigned row = move_surface::pad_row(move_pad), column = move_surface::pad_column(move_pad);
    if (column >= 4) return -1; // the right half: the next bank, with the whole map (phase 2)
    return int(row * 4 + column); // pad 1 bottom left, pad 13 top left, as the MPC prints them
}

void MoveLayer::send(const SurfaceEvent& event, uint32_t now) {
    if (record) record(event);
    if (deliver) shell.surface(event, now);
}

void MoveLayer::button(int b, bool down, uint32_t now) {
    SurfaceEvent event;
    event.input.kind = SurfaceInput::Kind::Button;
    event.input.index = uint8_t(b);
    event.input.pressed = down;
    send(event, now);
}

void MoveLayer::tap(int b, uint32_t now) {
    button(b, true, now);
    button(b, false, now);
}

void MoveLayer::wheel(int delta, uint32_t now) {
    SurfaceEvent event;
    event.input.kind = SurfaceInput::Kind::Control;
    event.input.index = uint8_t(SurfaceControl::Wheel);
    event.input.delta = delta;
    send(event, now);
}

void MoveLayer::pad(unsigned move_pad, bool down, uint8_t velocity, uint32_t now) {
    if (move_pad >= sounding.size()) return;
    int pad = -1;
    if (down) {
        int bank_step = 0;
        pad = mpc_pad_of(move_pad, bank_step);
        if (pad < 0) return;
        sounding[move_pad] = int8_t(pad + 1);
    } else {
        pad = sounding[move_pad] - 1; // the pad it pressed, whatever the map says now
        sounding[move_pad] = 0;
        if (pad < 0) return;
    }
    SurfaceEvent event;
    event.pad = pad;
    event.midi = {uint8_t(down ? 0x99 : 0x89), surface_pad_notes[size_t(pad)], uint8_t(down ? velocity : 0)};
    send(event, now);
}

void MoveLayer::knob(unsigned n, int delta, uint32_t now) {
    if (n < 3) shell.console_turn(n, false, delta, false, now);          // K1-K3
    else if (n < 6) shell.console_turn(n - 3, true, delta, false, now);  // their Shift cards
}

void MoveLayer::key(M b, bool down, uint32_t now) {
    switch (b) {
    case M::Shift: shift_held = down; button(int(B::Shift), down, now); return;
    case M::WheelPush: button(int(B::WheelPush), down, now); return;
    case M::Row1: case M::Back: button(int(B::TopLeft), down, now); return;
    case M::Row2: button(int(B::TopMiddle), down, now); return;
    case M::Row3: button(int(B::TopRight), down, now); return;
    case M::Left: button(int(B::Minus), down, now); return;
    case M::Right: button(int(B::Plus), down, now); return;
    case M::Rec: button(int(B::SeqRecord), down, now); return;
    case M::Sample: button(int(B::SampleRecord), down, now); return;
    case M::Mute: button(int(B::Mute), down, now); return;
    case M::Loop: button(int(B::Loop), down, now); return;
    case M::Delete: button(int(B::Erase), down, now); return;
    case M::Play: {
        if (!down) return;
        if (shift_held) { tap(int(B::Play), now); return; } // Shift + Play: the MPC's continue
        const bool playing = shell.console(now, [](Context& c) { return c.host.playing(); });
        tap(int(playing ? B::Stop : B::Play), now);
        return;
    }
    default: return; // the rest with the whole map (phase 2)
    }
}

void MoveLayer::input(const MoveInput& e, uint32_t now) {
    switch (e.kind) {
    case MoveInput::Kind::Pad: pad(e.index, e.down, e.value, now); return;
    case MoveInput::Kind::Button: key(e.button(), e.down, now); return;
    case MoveInput::Kind::Wheel: wheel(e.delta, now); return;
    case MoveInput::Kind::Knob: knob(e.index, e.delta, now); return;
    default: return; // pressure, steps, touches, the volume knob: phase 2
    }
}

} // namespace melodee::move

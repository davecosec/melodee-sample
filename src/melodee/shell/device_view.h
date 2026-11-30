// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#pragma once
#include "melodee/shell/ui_state.h"
#include <cstdint>
#include <vector>

// The Device View (UiState::device_focus; Ableton Move's wheel on Note Mode, docs/MOVE_CONTROLS.md): the selected
// track's items in a row the wheel walks: the track itself (its sounds), on a note track ARP and CHORD, its sound (a
// kit's last pad, a synth's engine), a kit pad's effects and the plus after them, the track's effects and the plus.
// The item in focus shows its own page, so K1-K3 turn it: Stage on its PRESET, ARP, CHORD, the engine's or the pad's
// first page or its FX at that slot, or the pad's FX page. Shift + the wheel walks Stage's pages; on a plus the push
// picks an effect; Delete + the push takes out the effect in focus (the rest close up) or the sound (the track stays,
// empty); Copy + the push keeps the effect in focus, and a push on another slot, Copy still held, pastes it there.
// MIDI thread, under the shell's lock.
namespace melodee {

class Context;
struct Project;

struct DeviceItem {
    enum class Kind : uint8_t { Track, Arp, Chord, Sound, PadFx, TrackFx } kind = Kind::Track;
    uint8_t slot = 0;   // an effect's; its chain's count for the plus after them
    bool plus = false;  // the plus: where an effect is added
};
std::vector<DeviceItem> device_items(const Project& project, const UiState& ui);

void device_focus(Context& c, int delta);  // the wheel: the next or previous item, its page shown
void device_page(Context& c, int delta);   // Shift + the wheel: Stage's next or previous page
bool device_push(Context& c);              // the push: on a plus, the picker (true); else nothing here (false)
void device_remove(Context& c);            // Delete + the push
void device_copy(Context& c);              // Copy + the push: kept, or (one kept) pasted onto the item in focus

} // namespace melodee

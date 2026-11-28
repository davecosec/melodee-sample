// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#include "melodee/console/actions.h"
#include "melodee/shell/menu.h"
#include "surface/controls.h"

namespace melodee::console {

ActionList actions_for(const Project& project, const UiState& ui) {
    ActionList out;
    auto add = [&](ActionItem item) { if (out.count < ActionList::max) out.items[out.count++] = item; };
    using B = SurfaceButton;
    // The printed buttons whose jobs no key of the controller has, in the MPC's own order, left to right.
    struct Printed { B button; const char* name; const char* key; };
    static constexpr Printed printed[] {
        {B::Sample, "SAMPLE", "MENU, STAGE"}, {B::Seq, "SEQ", "MENU, SEQUENCE"}, {B::PadFx, "PAD FX", ""},
        {B::KnobFx, "KNOB FX", ""}, {B::NoteRepeat, "NOTE REPEAT", "LIVE, R1"}, {B::SixteenLevels, "16 LEVELS", ""},
        {B::Mute, "MUTE", "LIVE, R2"}, {B::Loop, "LOOP", ""}, {B::Chop, "CHOP", "MENU, CHOP"},
        {B::SampleSelect, "SAMPLE SELECT", "MENU, BROWSER"}, {B::TapTempo, "TAP TEMPO", ""},
        {B::PadBank, "PAD BANK", "LIVE, L2"}, {B::Erase, "ERASE", "SELECT + B"}, {B::Minus, "MINUS", "SELECT + \xe2\x86\x93"},
        {B::Plus, "PLUS", "SELECT + \xe2\x86\x91"},
    };
    for (const auto& p : printed) add({ActionItem::Kind::Button, uint8_t(p.button), p.name, p.key, false});
    // HERE: the page's own jobs (shell/menu.h), their MPC shortcuts left out: the controller has none of them.
    std::array<MenuItem, menu_here_max> here {};
    unsigned n = menu_here(project, ui, here);
    for (unsigned k = 0; k < n; ++k) add({ActionItem::Kind::Here, uint8_t(k), here[k].name, "", here[k].danger});
    return out;
}

} // namespace melodee::console

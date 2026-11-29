// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#include "melodee/console/actions.h"
#include "melodee/shell/menu.h"
#include "surface/controls.h"
#include <cstdio>

namespace melodee::console {

ActionList actions_for(const Project& project, const UiState& ui, const std::array<std::array<char, 24>, 3>& soft) {
    ActionList out;
    auto add = [&](ActionItem::Kind kind, unsigned index, const char* name, const char* key, bool danger = false, bool shift = false) {
        if (out.count >= ActionList::max || !name[0]) return;
        auto& item = out.items[out.count++];
        item.kind = kind; item.index = uint8_t(index); item.shift = shift; item.key = key; item.danger = danger;
        std::snprintf(item.name.data(), item.name.size(), "%s", name);
    };
    using B = SurfaceButton;
    using Kind = ActionItem::Kind;
    // The soft keys as drawn, then the Shift jobs no label shows (Step Edit, Patterns).
    for (unsigned k = 0; k < 3; ++k) add(Kind::Soft, k, soft[k].data(), "");
    if (ui.page == PageId::StepEdit && ui.sounds_step < 0) {
        add(Kind::Soft, 0, ui.step_pads ? "PADS: PLAY TO WRITE" : "PADS: THE STEPS", "", false, true);
        add(Kind::Soft, 1, "TIE", "", false, true);
        add(Kind::Soft, 2, "INSERT STEP", "", false, true);
    }
    if (ui.page == PageId::Patterns && !ui.sheet_open) {
        add(Kind::Soft, 0, "SCENE", "", false, true);
        add(Kind::Soft, 1, "FOLLOW", "", false, true);
        add(Kind::Soft, 2, "VARY", "", false, true);
    }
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
    for (const auto& p : printed) add(Kind::Button, unsigned(p.button), p.name, p.key);
    // HERE: the page's own jobs (shell/menu.h), their MPC shortcuts left out: the controller has none of them.
    std::array<MenuItem, menu_here_max> here {};
    unsigned n = menu_here(project, ui, here);
    for (unsigned k = 0; k < n; ++k) add(Kind::Here, k, here[k].name, "", here[k].danger);
    return out;
}

} // namespace melodee::console

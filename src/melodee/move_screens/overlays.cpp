// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
// The overlays over a page on the Move, as the MPC's draw_overlays() (pages/overlays.cpp) picks them.
#include "melodee/move_screens/common.h"
#include "melodee/move_screens/move_screens.h"

namespace melodee::move_screens {

void draw_overlays(Screen& s, const Snapshot& snap) {
    const char* open = snap.ui.update.phase ? "UPDATING" : snap.ui.loading ? "LOADING" : snap.ui.name.open() ? "NAME"
                     : snap.ui.exit_open ? "POWER" : snap.ui.ask != UiState::Ask::None ? "QUESTION" : snap.ui.menu ? "MENU"
                     : snap.ui.history ? "UNDO" : snap.ui.options != UiState::Options::None ? "OPTIONS"
                     : snap.ui.colour_sheet ? "TRACK COLOUR" : nullptr;
    if (open) {
        sheet(s, 8, 20, width - 16, 24);
        s.label(8, 28, width - 16, open, Align::Centre);
    }
    if (snap.ui.notice[0]) {
        s.fill(0, height - 10, width, 10, false);
        s.hline(0, height - 10, width);
        s.name(1, height - 8, width - 2, snap.ui.notice);
    }
}

} // namespace melodee::move_screens

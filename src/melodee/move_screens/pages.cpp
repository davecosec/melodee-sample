// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
// Which pages have a Move drawing of their own (the rest: the generic layout, generic.cpp).
#include "melodee/move_screens/move_screens.h"
#include "melodee/move_screens/pages.h"

namespace melodee::move_screens {

PageDraw page_draw(PageId page) {
    switch (page) {
    case PageId::Stage: case PageId::Trim: return draw_stage;
    case PageId::Patterns: return draw_session;
    case PageId::StepEdit: return draw_step_edit;
    case PageId::Overview: return draw_overview;
    case PageId::Song: return draw_song;
    case PageId::Mixer: case PageId::Tracks: case PageId::Sends: return draw_mixer;
    default: return nullptr;
    }
}

} // namespace melodee::move_screens

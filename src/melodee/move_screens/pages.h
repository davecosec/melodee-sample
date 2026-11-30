// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#pragma once
#include "melodee/move_screens/screen.h"
#include "melodee/shell/snapshot.h"

// The pages with a Move drawing of their own (move_screens/page_*.cpp), as pages.cpp maps PageId to them.
namespace melodee::move_screens {

void draw_stage(Screen& s, const Snapshot& snap);      // the Device View (page_stage.cpp)
void draw_session(Screen& s, const Snapshot& snap);    // Patterns: Session's grid (page_sequence.cpp)
void draw_loop(Screen& s, const Snapshot& snap);       // Loop Mode over Stage
void draw_held_step(Screen& s, const Snapshot& snap);  // a step held, on any page but Step Edit
void draw_step_edit(Screen& s, const Snapshot& snap);
void draw_overview(Screen& s, const Snapshot& snap);   // the Set Overview (page_set.cpp)
void draw_song(Screen& s, const Snapshot& snap);
void draw_mixer(Screen& s, const Snapshot& snap);
void draw_knob_fx(Screen& s, const Snapshot& snap);    // the effects (page_fx.cpp)
void draw_punch(Screen& s, const Snapshot& snap);
void draw_flex(Screen& s, const Snapshot& snap);
void draw_chain(Screen& s, const Snapshot& snap);
void draw_samples(Screen& s, const Snapshot& snap);    // the browsers and lists (page_lists.cpp)
void draw_sounds(Screen& s, const Snapshot& snap);
void draw_plugins(Screen& s, const Snapshot& snap);
void draw_plugin_presets(Screen& s, const Snapshot& snap);
void draw_projects(Screen& s, const Snapshot& snap);
void draw_settings(Screen& s, const Snapshot& snap);
void draw_workflow(Screen& s, const Snapshot& snap);
void draw_chop(Screen& s, const Snapshot& snap);       // sampling and the rest (page_sampler.cpp)
void draw_record(Screen& s, const Snapshot& snap);
void draw_tempo(Screen& s, const Snapshot& snap);
void draw_keys(Screen& s, const Snapshot& snap);
void draw_looper(Screen& s, const Snapshot& snap);
void draw_print(Screen& s, const Snapshot& snap);
void draw_pads(Screen& s, const Snapshot& snap);
void draw_scenes(Screen& s, const Snapshot& snap);

} // namespace melodee::move_screens

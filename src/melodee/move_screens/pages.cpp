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
    case PageId::KnobFx: return draw_knob_fx;
    case PageId::Punch: return draw_punch;
    case PageId::FlexBeat: return draw_flex;
    case PageId::Rack: case PageId::Bus: case PageId::Master: case PageId::PadFx: return draw_chain;
    case PageId::Samples: return draw_samples;
    case PageId::Sounds: return draw_sounds;
    case PageId::Plugins: return draw_plugins;
    case PageId::PluginPresets: return draw_plugin_presets;
    case PageId::Project: return draw_projects;
    case PageId::SettingsPage: return draw_settings;
    case PageId::Workflow: return draw_workflow;
    case PageId::Chop: return draw_chop;
    case PageId::Record: return draw_record;
    case PageId::Tempo: return draw_tempo;
    case PageId::Keys: return draw_keys;
    case PageId::Looper: return draw_looper;
    case PageId::Print: return draw_print;
    case PageId::Pads: return draw_pads;
    case PageId::Scenes: return draw_scenes;
    default: return nullptr;
    }
}

} // namespace melodee::move_screens

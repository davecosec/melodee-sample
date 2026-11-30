// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#pragma once
#include "melodee/shell/bindings.h"
#include "melodee/shell/ui_state.h"
#include <string>

// Workflow (PageId::Workflow; Ableton Move's Shift + Step 3, its Workflow Settings): the settings that shape how
// patterns are played in and stepped, in one list. QUANTIZE (the pattern's feel strength), STEP GRID (its Q),
// COUNT-IN, REC QUANTIZE, TIME SIG, METRONOME (off, always, or only while Seq Record runs) and TEMPO (the sequence in
// hand's own, or none). The wheel walks the rows, Push gives the row its next value, K1 turns a row that is a card.
// Each is the same setting its own page turns. MIDI thread.
namespace melodee {

class Context;
struct Project;
struct Pattern;

enum WorkflowRow : uint8_t {
    workflow_quantize, workflow_grid, workflow_count_in, workflow_rec_quantize, workflow_signature, workflow_metronome,
    workflow_tempo, workflow_rows
};
const char* workflow_row_name(unsigned row);
// The row's setting as a card, where it is one (K1 turns it); none for the switches.
Binding workflow_card(const Project& project, const UiState& ui, const Pattern& pattern, unsigned row);
// A switch's value as the list shows it ("On", "Rec only"); "" for a card's (its card names it).
std::string workflow_switch(const UiState& ui, unsigned row);

void workflow_wheel(Context& c, int delta);
void workflow_push(Context& c);

} // namespace melodee

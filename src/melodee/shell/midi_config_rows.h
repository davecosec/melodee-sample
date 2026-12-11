// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#pragma once
#include "melodee/model/midi_config.h"
#include "melodee/model/project.h"
#include "melodee/shell/settings.h"
#include <string>

// MIDI Config's rows (Shift + Pad 8, parity phase 9) in the MPC's order, with
// Melodee's track channel and its input after Out channel, Scale on white keys after Pad MIDI in, the Remote rows after
// Receive and Send program change (the transport's play and record CCs, issue 7, after the sequence CC; then the
// Looper MIDI switch, which opens the Looper's own pedal page; the preset CC and how its knob sends after that; Push on
// a Remote CC row learns it), MIDI input test (a monitor of every input port, opened by Push or B2), and the three
// takeover rows the MPC keeps here (Melodee lists them in Settings > KNOBS only: midi_row_shown), then Melodee's MIDI
// Panic (docs/MIDI_TRACKS.md). Reset factory settings is Settings > SYSTEM's (step 8).
// The Looper's pedal table is its own page: MIDI Config shows only Looper MIDI.
namespace melodee {

enum MidiRow : uint8_t {
    MidiPortRow, MidiTestRow, InChannelRow, OutChannelRow, TrackChannelRow, TrackInRow, PadInRow, ScaleKeysRow, PadOutRow, SyncInRow, SyncOutRow, ThruRow,
    ProgramChangeRow, SendProgramRow, RemoteChannelRow, TrackCcRow, PatternCcRow, SceneCcRow, PlayCcRow, RecordCcRow,
    LooperMidiRow, LoopCcRow, LoopChannelRow, LoopActionRow, NextCcRow, NextChannelRow, NextActionRow,
    PunchCcRow, PunchChannelRow, PunchActionRow, LoopPlayCcRow, LoopPlayChannelRow, LoopPlayActionRow,
    LoopStopCcRow, LoopStopChannelRow, LoopStopActionRow, OverdubCcRow, OverdubChannelRow, OverdubActionRow,
    UndoCcRow, UndoChannelRow, UndoActionRow, SaveCcRow, SaveChannelRow, SaveActionRow, LoopTargetRow,
    UnitCcRow, UnitChannelRow, UnitTapRow, UnitDoubleRow, UnitHoldRow, UnitTapHoldRow,
    ClearAllCcRow, ClearAllChannelRow, ClearAllActionRow,
    Loop1CcRow, Loop1ChannelRow, Loop1TapRow, Loop1DoubleRow, Loop1HoldRow, Loop1TapHoldRow,
    Loop2CcRow, Loop2ChannelRow, Loop2TapRow, Loop2DoubleRow, Loop2HoldRow, Loop2TapHoldRow,
    Loop3CcRow, Loop3ChannelRow, Loop3TapRow, Loop3DoubleRow, Loop3HoldRow, Loop3TapHoldRow,
    Loop4CcRow, Loop4ChannelRow, Loop4TapRow, Loop4DoubleRow, Loop4HoldRow, Loop4TapHoldRow,
    PresetCcRow, PresetKnobRow, CvOutRow,
    CvBaseRow, CvDivisionRow, KnobTakeoverRow, KnobFxTakeoverRow, FaderTakeoverRow, PanicRow, ResetRow,
    MidiRows
};

// The rows MIDI Config lists (step 8): the takeover rows live in Settings > KNOBS alone, Reset factory settings in
// Settings > SYSTEM. The enum keeps them, for the settings they set and the stock profile's own MIDI Config.
inline bool midi_row_shown(unsigned row) { return row < MidiRows && !(row >= KnobTakeoverRow && row <= FaderTakeoverRow) && row != ResetRow; }
constexpr unsigned midi_rows_shown = MidiRows - 4;
// The listed row `n` places down, and a row's place in the list (a row not listed: the one listed before it).
inline unsigned midi_shown_row(unsigned n) {
    for (unsigned row = 0, k = 0; row < MidiRows; ++row)
        if (midi_row_shown(row) && k++ == n) return row;
    return PanicRow;
}
inline unsigned midi_shown_index(unsigned row) {
    unsigned k = 0;
    for (unsigned r = 0; r < MidiRows && r <= row; ++r) k += midi_row_shown(r);
    return k ? k - 1 : 0;
}
// A pedal's rows: six a pedal (CC, channel, then the job of tap, double tap, hold and tap then hold).
inline bool unit_pedal_row(unsigned row) { return row >= UnitCcRow && row <= UnitTapHoldRow; }
inline bool loop_pedal_row(unsigned row) { return row >= Loop1CcRow && row <= Loop4TapHoldRow; }
inline unsigned loop_pedal_index(unsigned row) { return (row - Loop1CcRow) / 6; }
inline unsigned loop_pedal_field(unsigned row) { return (row - Loop1CcRow) % 6; }
inline bool clear_all_row(unsigned row) { return row >= ClearAllCcRow && row <= ClearAllActionRow; }

inline constexpr unsigned pedal_table_fields = 6;

unsigned midi_config_row_count();
unsigned midi_config_row(unsigned cursor);
unsigned looper_midi_row_count();
unsigned looper_midi_row(unsigned cursor);
bool looper_midi_is_cc(unsigned row);
const char* midi_row_name(unsigned row);
std::string midi_row_value(const Settings& s, const Track& track, unsigned row);
void midi_row_step(Settings& s, Track& track, unsigned row, int way);
bool midi_row_learns(unsigned row);
unsigned midi_row_choices(unsigned row);
unsigned midi_row_choice(const Settings& s, const Track& track, unsigned row);
void midi_row_set(Settings& s, unsigned row, unsigned n);
void midi_row_set(Settings& s, Track& track, unsigned row, unsigned n);

} // namespace melodee

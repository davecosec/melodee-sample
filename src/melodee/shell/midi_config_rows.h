// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#pragma once
#include "melodee/model/midi_config.h"
#include "melodee/model/project.h"
#include "melodee/shell/settings.h"
#include <string>

// MIDI Config's rows (Shift + Pad 8, parity phase 9) in the MPC's order, with
// Melodee's track channel and its input after Out channel, Scale on white keys after Pad MIDI in, the Remote rows after
// Receive and Send program change (the transport's play and record CCs, issue 7, after the sequence CC; the Looper's
// master switch, pedal CCs, each pedal's own channel and its one-loop / all-loops target after them; the preset CC and
// how its knob sends after those; Push on a Remote CC row learns it) and the
// three takeover rows the
// MPC keeps here (Melodee lists them in Settings > KNOBS only: midi_row_shown), then Melodee's MIDI Panic
// (docs/MIDI_TRACKS.md) and Reset Factory Settings (Melodee: Settings > SYSTEM).
namespace melodee {

enum MidiRow : uint8_t {
    MidiPortRow, InChannelRow, OutChannelRow, TrackChannelRow, TrackInRow, PadInRow, ScaleKeysRow, PadOutRow, SyncInRow, SyncOutRow, ThruRow,
    ProgramChangeRow, SendProgramRow, RemoteChannelRow, TrackCcRow, PatternCcRow, SceneCcRow, PlayCcRow, RecordCcRow,
    LooperMidiRow, LoopCcRow, LoopChannelRow, PunchCcRow, PunchChannelRow, LoopPlayCcRow, LoopPlayChannelRow,
    LoopStopCcRow, LoopStopChannelRow, OverdubCcRow, OverdubChannelRow, UndoCcRow, UndoChannelRow, SaveCcRow,
    SaveChannelRow, LoopTargetRow, PresetCcRow, PresetKnobRow, CvOutRow,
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

inline const char* midi_row_name(unsigned row) {
    static const char* const names[] {"MIDI port", "MIDI in channel", "MIDI out channel", "Track channel", "Track MIDI in",
                                      "Pad MIDI in", "Scale on white keys", "Pad MIDI out", "MIDI sync in", "MIDI sync out", "MIDI thru",
                                      "Receive program change", "Send program change", "Remote channel", "Remote track CC", "Remote pattern CC",
                                      "Remote sequence CC", "Remote play CC", "Remote record CC", "Looper MIDI", "Remote loop CC",
                                      "Remote loop channel", "Remote punch CC", "Remote punch channel", "Remote loop play CC",
                                      "Remote loop play channel", "Remote loop stop CC", "Remote loop stop channel", "Remote overdub CC",
                                      "Remote overdub channel", "Remote undo CC", "Remote undo channel", "Remote save CC",
                                      "Remote save channel", "Remote loop target", "Remote preset CC", "Remote preset knob", "CV/sync out",
                                      "CV/sync base", "CV/sync division", "Parameter takeover",
                                      "Knob FX takeover", "Fader takeover", "MIDI panic", "Reset factory settings"};
    return names[row % MidiRows];
}

inline std::string midi_row_value(const Settings& s, const Track& track, unsigned row) {
    const auto& m = s.midi;
    switch (row) {
    case MidiPortRow: return midi_port_name(m.port);
    case InChannelRow: return midi_channel_text(m.in_channel, "All");
    case OutChannelRow: return std::to_string(m.out_channel);
    case TrackChannelRow: return midi_channel_text(track.midi_channel, "Off");
    case TrackInRow: return track_midi_in_name(track.midi_in);
    case PadInRow: return m.pad_in ? "On" : "Off";
    case ScaleKeysRow: return s.scale_keys ? "On" : "Off";
    case PadOutRow: return pad_midi_out_name(m.pad_out);
    case SyncInRow: return midi_sync_name(m.sync_in);
    case SyncOutRow: return midi_sync_name(m.sync_out);
    case ThruRow: return m.thru ? "On" : "Off";
    case ProgramChangeRow: return program_change_name(m.program_change);
    case SendProgramRow: return m.send_program ? "On" : "Off";
    case RemoteChannelRow: return midi_channel_text(m.remote_channel, "Off");
    case TrackCcRow: return midi_channel_text(m.track_cc, "Off");
    case PatternCcRow: return midi_channel_text(m.pattern_cc, "Off");
    case SceneCcRow: return midi_channel_text(m.scene_cc, "Off");
    case PlayCcRow: return midi_channel_text(m.play_cc, "Off");
    case RecordCcRow: return midi_channel_text(m.record_cc, "Off");
    case LooperMidiRow: return m.looper_midi ? "On" : "Off";
    case LoopCcRow: return midi_channel_text(m.loop_cc, "Off");
    case LoopChannelRow: return midi_channel_text(m.loop_channel, "Remote");
    case PunchCcRow: return midi_channel_text(m.punch_cc, "Off");
    case PunchChannelRow: return midi_channel_text(m.punch_channel, "Remote");
    case LoopPlayCcRow: return midi_channel_text(m.loop_play_cc, "Off");
    case LoopPlayChannelRow: return midi_channel_text(m.play_channel, "Remote");
    case LoopStopCcRow: return midi_channel_text(m.loop_stop_cc, "Off");
    case LoopStopChannelRow: return midi_channel_text(m.stop_channel, "Remote");
    case OverdubCcRow: return midi_channel_text(m.overdub_cc, "Off");
    case OverdubChannelRow: return midi_channel_text(m.overdub_channel, "Remote");
    case UndoCcRow: return midi_channel_text(m.undo_cc, "Off");
    case UndoChannelRow: return midi_channel_text(m.undo_channel, "Remote");
    case SaveCcRow: return midi_channel_text(m.save_cc, "Off");
    case SaveChannelRow: return midi_channel_text(m.save_channel, "Remote");
    case LoopTargetRow: return loop_target_name(m.loop_target);
    case PresetCcRow: return midi_channel_text(m.preset_cc, "Off");
    case PresetKnobRow: return knob_mode_name(m.preset_knob);
    case CvOutRow: return m.cv_out ? "On" : "Off";
    case CvBaseRow: return std::to_string(m.cv_base);
    case CvDivisionRow: return std::to_string(m.cv_division);
    case KnobTakeoverRow: return takeover_name(s.knob_takeover);
    case KnobFxTakeoverRow: return takeover_name(s.knob_fx_takeover);
    case FaderTakeoverRow: return takeover_name(s.fader_takeover);
    default: return "";
    }
}

// One step along a row (lists go round, numbers stop at their ends). The
// takeover rows go through Settings::step, so both pages agree.
inline void midi_row_step(Settings& s, Track& track, unsigned row, int way) {
    auto& m = s.midi;
    int w = way < 0 ? -1 : 1;
    auto round = [w](int value, int count) { return (value + count + w) % count; };
    auto stop = [w](int value, int lo, int hi) { return std::clamp(value + w, lo, hi); };
    switch (row) {
    case MidiPortRow: m.port = MidiPort(round(int(m.port), int(MidiPort::Count))); break;
    case InChannelRow: m.in_channel = uint8_t(stop(m.in_channel, 0, 16)); break;
    case OutChannelRow: m.out_channel = uint8_t(stop(m.out_channel, 1, 16)); break;
    case TrackChannelRow: track.midi_channel = uint8_t(stop(track.midi_channel, 0, 16)); break;
    case TrackInRow: track.midi_in = TrackMidiIn(round(int(track.midi_in), int(TrackMidiIn::Count))); break;
    case PadInRow: m.pad_in = !m.pad_in; break;
    case ScaleKeysRow: s.scale_keys = !s.scale_keys; break;
    case PadOutRow: m.pad_out = PadMidiOut(round(int(m.pad_out), int(PadMidiOut::Count))); break;
    case SyncInRow: m.sync_in = MidiSync(round(int(m.sync_in), int(MidiSync::Count))); break;
    case SyncOutRow: m.sync_out = MidiSync(round(int(m.sync_out), int(MidiSync::Count))); break;
    case ThruRow: m.thru = !m.thru; break;
    case ProgramChangeRow: m.program_change = uint8_t(round(m.program_change, program_choices)); break;
    case SendProgramRow: m.send_program = !m.send_program; break;
    case RemoteChannelRow: m.remote_channel = uint8_t(stop(m.remote_channel, 0, 16)); break;
    case TrackCcRow: m.track_cc = uint8_t(stop(m.track_cc, 0, 127)); break;
    case PatternCcRow: m.pattern_cc = uint8_t(stop(m.pattern_cc, 0, 127)); break;
    case SceneCcRow: m.scene_cc = uint8_t(stop(m.scene_cc, 0, 127)); break;
    case PlayCcRow: m.play_cc = uint8_t(stop(m.play_cc, 0, 127)); break;
    case RecordCcRow: m.record_cc = uint8_t(stop(m.record_cc, 0, 127)); break;
    case LooperMidiRow: m.looper_midi = !m.looper_midi; break;
    case LoopCcRow: m.loop_cc = uint8_t(stop(m.loop_cc, 0, 127)); break;
    case LoopChannelRow: m.loop_channel = uint8_t(stop(m.loop_channel, 0, 16)); break;
    case PunchCcRow: m.punch_cc = uint8_t(stop(m.punch_cc, 0, 127)); break;
    case PunchChannelRow: m.punch_channel = uint8_t(stop(m.punch_channel, 0, 16)); break;
    case LoopPlayCcRow: m.loop_play_cc = uint8_t(stop(m.loop_play_cc, 0, 127)); break;
    case LoopPlayChannelRow: m.play_channel = uint8_t(stop(m.play_channel, 0, 16)); break;
    case LoopStopCcRow: m.loop_stop_cc = uint8_t(stop(m.loop_stop_cc, 0, 127)); break;
    case LoopStopChannelRow: m.stop_channel = uint8_t(stop(m.stop_channel, 0, 16)); break;
    case OverdubCcRow: m.overdub_cc = uint8_t(stop(m.overdub_cc, 0, 127)); break;
    case OverdubChannelRow: m.overdub_channel = uint8_t(stop(m.overdub_channel, 0, 16)); break;
    case UndoCcRow: m.undo_cc = uint8_t(stop(m.undo_cc, 0, 127)); break;
    case UndoChannelRow: m.undo_channel = uint8_t(stop(m.undo_channel, 0, 16)); break;
    case SaveCcRow: m.save_cc = uint8_t(stop(m.save_cc, 0, 127)); break;
    case SaveChannelRow: m.save_channel = uint8_t(stop(m.save_channel, 0, 16)); break;
    case LoopTargetRow: m.loop_target = uint8_t(m.loop_target ? 0 : 1); break;
    case PresetCcRow: m.preset_cc = uint8_t(stop(m.preset_cc, 0, 127)); break;
    case PresetKnobRow: m.preset_knob = uint8_t(round(m.preset_knob, knob_modes)); break;
    case CvOutRow: m.cv_out = !m.cv_out; break;
    case CvBaseRow: m.cv_base = uint8_t(stop(m.cv_base, 1, 8)); break;
    case CvDivisionRow: m.cv_division = uint8_t(stop(m.cv_division, 1, 24)); break;
    case KnobTakeoverRow: s.step(Settings::KnobTakeover, way); break;
    case KnobFxTakeoverRow: s.step(Settings::KnobFxTakeover, way); break;
    case FaderTakeoverRow: s.step(Settings::FaderTakeover, way); break;
    default: break;
    }
}

// A row's values as a list, for K1 (pages/midi_config_page.cpp): how many, which one it is at, and set to one.
// MIDI Panic and Reset Factory Settings have none (Push does them).
// The Remote CC rows, which Push learns (shell/midi_io.cpp): a control moved takes the row and its channel the
// Remote channel (a foot pedal pressed for the play, record and Looper pedal rows).
inline bool midi_row_learns(unsigned row) {
    return row == TrackCcRow || row == PatternCcRow || row == SceneCcRow || row == PlayCcRow || row == RecordCcRow ||
           row == LoopCcRow || row == PunchCcRow || row == LoopPlayCcRow || row == LoopStopCcRow ||
           row == OverdubCcRow || row == UndoCcRow || row == SaveCcRow || row == PresetCcRow;
}

// The Looper MIDI page (Shift + B3 on the Looper): the master switch, the Remote channel, each pedal's channel and
// CC, and the one/all target, in the order they sit on the page.
inline constexpr MidiRow looper_midi_rows[] {LooperMidiRow, RemoteChannelRow,
                                             LoopCcRow, LoopChannelRow, PunchCcRow, PunchChannelRow,
                                             LoopPlayCcRow, LoopPlayChannelRow, LoopStopCcRow, LoopStopChannelRow,
                                             OverdubCcRow, OverdubChannelRow, UndoCcRow, UndoChannelRow,
                                             SaveCcRow, SaveChannelRow, LoopTargetRow};
inline constexpr unsigned looper_midi_row_count = sizeof(looper_midi_rows) / sizeof(looper_midi_rows[0]);
inline unsigned looper_midi_row(unsigned cursor) { return unsigned(looper_midi_rows[cursor % looper_midi_row_count]); }
inline bool looper_midi_is_cc(unsigned row) {
    return row == LoopCcRow || row == PunchCcRow || row == LoopPlayCcRow || row == LoopStopCcRow ||
           row == OverdubCcRow || row == UndoCcRow || row == SaveCcRow;
}

inline unsigned midi_row_choices(unsigned row) {
    switch (row) {
    case MidiPortRow: return unsigned(MidiPort::Count);
    case InChannelRow: case TrackChannelRow: case RemoteChannelRow: return 17; // Off (or All), 1..16
    case LoopChannelRow: case PunchChannelRow: case LoopPlayChannelRow: case LoopStopChannelRow:
    case OverdubChannelRow: case UndoChannelRow: case SaveChannelRow: return 17; // Remote, 1..16
    case OutChannelRow: return 16;
    case TrackInRow: return unsigned(TrackMidiIn::Count);
    case PadOutRow: return unsigned(PadMidiOut::Count);
    case SyncInRow: case SyncOutRow: return unsigned(MidiSync::Count);
    case ProgramChangeRow: return program_choices;
    case TrackCcRow: case PatternCcRow: case SceneCcRow: case PlayCcRow: case RecordCcRow:
    case LoopCcRow: case PunchCcRow: case LoopPlayCcRow: case LoopStopCcRow: case OverdubCcRow: case UndoCcRow:
    case SaveCcRow: case PresetCcRow: return 128;
    case LooperMidiRow: case LoopTargetRow: return 2;
    case PresetKnobRow: return knob_modes;
    case CvBaseRow: return 8;
    case CvDivisionRow: return 24;
    case KnobTakeoverRow: case KnobFxTakeoverRow: case FaderTakeoverRow: return unsigned(Takeover::Count);
    case PanicRow: case ResetRow: return 0;
    default: return row < MidiRows ? 2 : 0; // On / Off
    }
}

inline unsigned midi_row_choice(const Settings& s, const Track& track, unsigned row) {
    const auto& m = s.midi;
    switch (row) {
    case MidiPortRow: return unsigned(m.port);
    case InChannelRow: return m.in_channel;
    case OutChannelRow: return m.out_channel ? m.out_channel - 1u : 0u;
    case TrackChannelRow: return track.midi_channel;
    case TrackInRow: return unsigned(track.midi_in);
    case PadInRow: return m.pad_in;
    case ScaleKeysRow: return s.scale_keys;
    case PadOutRow: return unsigned(m.pad_out);
    case SyncInRow: return unsigned(m.sync_in);
    case SyncOutRow: return unsigned(m.sync_out);
    case ThruRow: return m.thru;
    case ProgramChangeRow: return m.program_change;
    case SendProgramRow: return m.send_program;
    case RemoteChannelRow: return m.remote_channel;
    case TrackCcRow: return m.track_cc;
    case PatternCcRow: return m.pattern_cc;
    case SceneCcRow: return m.scene_cc;
    case PlayCcRow: return m.play_cc;
    case RecordCcRow: return m.record_cc;
    case LooperMidiRow: return m.looper_midi;
    case LoopCcRow: return m.loop_cc;
    case LoopChannelRow: return m.loop_channel;
    case PunchCcRow: return m.punch_cc;
    case PunchChannelRow: return m.punch_channel;
    case LoopPlayCcRow: return m.loop_play_cc;
    case LoopPlayChannelRow: return m.play_channel;
    case LoopStopCcRow: return m.loop_stop_cc;
    case LoopStopChannelRow: return m.stop_channel;
    case OverdubCcRow: return m.overdub_cc;
    case OverdubChannelRow: return m.overdub_channel;
    case UndoCcRow: return m.undo_cc;
    case UndoChannelRow: return m.undo_channel;
    case SaveCcRow: return m.save_cc;
    case SaveChannelRow: return m.save_channel;
    case LoopTargetRow: return m.loop_target;
    case PresetCcRow: return m.preset_cc;
    case PresetKnobRow: return m.preset_knob;
    case CvOutRow: return m.cv_out;
    case CvBaseRow: return m.cv_base ? m.cv_base - 1u : 0u;
    case CvDivisionRow: return m.cv_division ? m.cv_division - 1u : 0u;
    case KnobTakeoverRow: return s.choice(Settings::KnobTakeover);
    case KnobFxTakeoverRow: return s.choice(Settings::KnobFxTakeover);
    case FaderTakeoverRow: return s.choice(Settings::FaderTakeover);
    default: return 0;
    }
}

// The rows Settings keeps (every row but the track's own two).
inline void midi_row_set(Settings& s, unsigned row, unsigned n) {
    unsigned count = midi_row_choices(row);
    if (!count) return;
    n = std::min(n, count - 1);
    auto& m = s.midi;
    switch (row) {
    case MidiPortRow: m.port = MidiPort(n); break;
    case InChannelRow: m.in_channel = uint8_t(n); break;
    case OutChannelRow: m.out_channel = uint8_t(n + 1); break;
    case PadInRow: m.pad_in = n; break;
    case ScaleKeysRow: s.scale_keys = n; break;
    case PadOutRow: m.pad_out = PadMidiOut(n); break;
    case SyncInRow: m.sync_in = MidiSync(n); break;
    case SyncOutRow: m.sync_out = MidiSync(n); break;
    case ThruRow: m.thru = n; break;
    case ProgramChangeRow: m.program_change = uint8_t(n); break;
    case SendProgramRow: m.send_program = n; break;
    case RemoteChannelRow: m.remote_channel = uint8_t(n); break;
    case TrackCcRow: m.track_cc = uint8_t(n); break;
    case PatternCcRow: m.pattern_cc = uint8_t(n); break;
    case SceneCcRow: m.scene_cc = uint8_t(n); break;
    case PlayCcRow: m.play_cc = uint8_t(n); break;
    case RecordCcRow: m.record_cc = uint8_t(n); break;
    case LooperMidiRow: m.looper_midi = n; break;
    case LoopCcRow: m.loop_cc = uint8_t(n); break;
    case LoopChannelRow: m.loop_channel = uint8_t(n); break;
    case PunchCcRow: m.punch_cc = uint8_t(n); break;
    case PunchChannelRow: m.punch_channel = uint8_t(n); break;
    case LoopPlayCcRow: m.loop_play_cc = uint8_t(n); break;
    case LoopPlayChannelRow: m.play_channel = uint8_t(n); break;
    case LoopStopCcRow: m.loop_stop_cc = uint8_t(n); break;
    case LoopStopChannelRow: m.stop_channel = uint8_t(n); break;
    case OverdubCcRow: m.overdub_cc = uint8_t(n); break;
    case OverdubChannelRow: m.overdub_channel = uint8_t(n); break;
    case UndoCcRow: m.undo_cc = uint8_t(n); break;
    case UndoChannelRow: m.undo_channel = uint8_t(n); break;
    case SaveCcRow: m.save_cc = uint8_t(n); break;
    case SaveChannelRow: m.save_channel = uint8_t(n); break;
    case LoopTargetRow: m.loop_target = uint8_t(n); break;
    case PresetCcRow: m.preset_cc = uint8_t(n); break;
    case PresetKnobRow: m.preset_knob = uint8_t(n); break;
    case CvOutRow: m.cv_out = n; break;
    case CvBaseRow: m.cv_base = uint8_t(n + 1); break;
    case CvDivisionRow: m.cv_division = uint8_t(n + 1); break;
    case KnobTakeoverRow: s.set_choice(Settings::KnobTakeover, n); break;
    case KnobFxTakeoverRow: s.set_choice(Settings::KnobFxTakeover, n); break;
    case FaderTakeoverRow: s.set_choice(Settings::FaderTakeover, n); break;
    default: break;
    }
}
inline void midi_row_set(Settings& s, Track& track, unsigned row, unsigned n) {
    unsigned count = midi_row_choices(row);
    if (row == TrackChannelRow) track.midi_channel = uint8_t(std::min(n, count - 1));
    else if (row == TrackInRow) track.midi_in = TrackMidiIn(std::min(n, count - 1));
    else midi_row_set(s, row, n);
}

} // namespace melodee

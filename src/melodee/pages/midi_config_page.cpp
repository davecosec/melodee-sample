// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
// MIDI CONFIG (Shift + Pad 8, parity phase 9), the MPC's rows: the wheel runs
// down them, K1 sets the one under the cursor (its card), Minus / Plus step
// it. MIDI Port
// (External jacks or USB), In channel (All or 1-16: what plays the selected
// track), Out channel, Melodee's Track Channel (the selected track's own:
// notes on it play that track wherever you are, and its notes go out on it),
// Track MIDI In (where that channel is heard: Any port, External, USB), Pad MIDI In, Scale on white keys (on the
// Scale and Chords layouts a keyboard's white keys play the scale, shell/scale_keys.h), Pad MIDI Out (Never, Always,
// Empty), Sync In and Out (Off, MIDI Clock, MTC), Thru, Receive Program Change (Off, Sequence, Plug-in), the Remote
// rows (a channel, the CCs that select a track, launch a pattern or a scene by their value, and the preset knob with
// how it sends; Push on a CC row learns it from the control moved), CV/Sync Out with
// its Base and Division (pulses a quarter: base x division), MIDI input test (Push on its row, or B2: every message any
// input port sends, as it comes), and MIDI Panic (Push: every note off, everywhere). The takeover modes are Settings >
// KNOBS' and Reset factory settings Settings > SYSTEM's (step 8). B1 goes back. The pads play, so what they send can be
// tried; IN and OUT in the header light as MIDI passes.
#include "melodee/pages/common.h"
#include "melodee/ui/widgets.h"
#include "melodee/pages/pages.h"
#include "melodee/shell/midi_config_rows.h"
#include <algorithm>

namespace melodee {
namespace {
using namespace ui;

constexpr unsigned shown_rows = list_rows; // Settings' rows: the same height and type

void draw(Paint& p, const Snapshot& s) {
    auto c = colour_of(s);
    Header h = header_of(s);
    h.left.push_back(pill("MIDI CONFIG"));
    bool in = s.ui.midi_in_at && s.now - s.ui.midi_in_at < 150, out = s.ui.midi_out_at && s.now - s.ui.midi_out_at < 150;
    h.right.push_back(pill("IN", in ? colour::text : colour::dim));
    h.right.push_back(pill("OUT", out ? colour::text : colour::dim));
    h.right.push_back(tag_of(s, s.ui.track));
    frame(p, s, {{"BACK", "INPUT TEST", ""}, -1, c, {KeyIcon::Back, KeyIcon::None, KeyIcon::None}}, h);

    constexpr float rh = list_row_h + list_row_gap;
    const unsigned cursor = s.ui.midi_cursor % midi_config_row_count();
    unsigned first = cursor < shown_rows / 2 ? 0 : std::min(cursor - shown_rows / 2 + 1, midi_config_row_count() - shown_rows);
    float x = zone::pad, w = zone::width - 2 * zone::pad - 6, y = zone::picture_y + 1;
    const auto& track = s.track();
    for (unsigned at = first; at < first + shown_rows && at < midi_config_row_count(); ++at, y += rh) {
        const unsigned row = midi_config_row(at);
        ListRow r;
        r.current = at == cursor; r.accent = c;
        r.name = midi_row_name(row);
        juce::String value = midi_row_value(s.ui.settings, track, row);
        if (row == TrackChannelRow || row == TrackInRow) value = "T" + juce::String(s.ui.track + 1) + "  " + value;
        if (row == CvDivisionRow && s.ui.settings.midi.cv_out) value += "  (" + juce::String(s.ui.settings.midi.cv_ppqn()) + " PPQN)";
        if (row == MidiTestRow || row == LooperMidiRow) value = r.current ? "OPEN" : "Open";
        else if (row == PanicRow) value = r.current ? "PUSH" : "";
        if (midi_row_learns(row) && s.ui.midi_learn_until && s.now < s.ui.midi_learn_until && s.ui.midi_learn_row == row) value = "Learning";
        r.value = value;
        list_row(p, x, y, w, r);
    }
    // Where the rows in view sit in the list.
    float bar_x = zone::width - zone::pad - 3, top = zone::picture_y + 1, height = shown_rows * rh - 2;
    p.fill(bar_x, top, 2, height, colour::quiet, 1);
    p.fill(bar_x, top + height * first / midi_config_row_count(), 2, height * shown_rows / midi_config_row_count(), colour::mid, 1);
}

void wheel(Context& c, int delta) {
    c.ui.midi_cursor = uint8_t(std::clamp(int(c.ui.midi_cursor) + delta, 0, int(midi_config_row_count()) - 1));
}
void push(Context& c) { // the rows that do something, and Learn on the Remote CC rows; the others are K1's
    const unsigned row = midi_config_row(c.ui.midi_cursor);
    if (row == MidiTestRow) c.open(PageId::MidiInputTest);
    else if (row == LooperMidiRow) c.open(PageId::LooperMidi);
    else if (row == PanicRow) c.midi_panic();
    else if (midi_row_learns(row)) c.midi_learn(row);
}
void nudge(Context& c, int way) {
    const unsigned row = midi_config_row(c.ui.midi_cursor);
    if (row == MidiTestRow || row == LooperMidiRow || row == PanicRow) return;
    if (midi_row_choices(row)) c.change_midi(row, way);
}
void soft(Context& c, int key) {
    if (key == 0) c.back();
    else if (key == 1) c.open(PageId::MidiInputTest); // INPUT TEST from anywhere in the list
}
} // namespace

const PageSpec midi_config_page {draw, play_pad, wheel, push, soft, nudge};

} // namespace melodee

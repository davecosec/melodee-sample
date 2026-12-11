// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
// LOOPER MIDI (Shift + B3 on the Looper): one pedal table. ALL acts on every
// loop; L1-L4 act on their own loop. Each pedal has a CC, a channel and a job
// for tap, double tap, hold and tap then hold: Off, Select, Arm, Record or
// Stop. L1 starts as CC 64 on channel 1, tap Record, double tap Stop, hold Arm,
// tap then hold Off. The wheel walks the cells, K1 sets the cell under it,
// Minus / Plus step it. Push or B2 LEARN learns a CC on its first press; B3
// CLEAR CC sets a CC back to Off. Push on Looper MIDI turns every pedal row off
// or on. B1 goes back to the Looper.
#include "melodee/pages/common.h"
#include "melodee/pages/pages.h"
#include "melodee/shell/midi_config_rows.h"
#include <algorithm>

namespace melodee {
namespace {
using namespace ui;

constexpr unsigned header_cells = 2;
constexpr unsigned pedal_rows = unsigned(loop_tracks) + 1; // ALL, L1-L4
constexpr unsigned pedal_first = header_cells;
constexpr unsigned total_lines = 1 + pedal_rows;
constexpr unsigned shown_lines = total_lines;

unsigned cursor_row(const UiState& ui) { return looper_midi_row(ui.looper_midi_cursor); }

juce::String pedal_value(const Snapshot& s, unsigned cell) {
    const unsigned first = pedal_first + ((cell - pedal_first) / pedal_table_fields) * pedal_table_fields;
    const unsigned field = cell - first;
    const unsigned cc = midi_row_choice(s.ui.settings, s.track(), looper_midi_row(first));
    if (!cc) return "--";
    if (field == 0) return juce::String(int(cc));
    if (field == 1) {
        const unsigned channel = midi_row_choice(s.ui.settings, s.track(), looper_midi_row(first + 1));
        return channel ? juce::String(int(channel)) : juce::String("R");
    }
    return looper_pedal_job_name(midi_row_choice(s.ui.settings, s.track(), looper_midi_row(first + field)));
}

void draw(Paint& p, const Snapshot& s) {
    auto c = colour_of(s);
    Header h = header_of(s);
    h.left.push_back(pill("LOOPER MIDI"));
    const auto& m = s.ui.settings.midi;
    h.right.push_back(pill(m.looper_midi ? "MIDI ON" : "MIDI OFF", m.looper_midi ? colour::text : colour::dim));
    h.right.push_back(pill(m.remote_channel ? juce::String("CH ") + juce::String(m.remote_channel) : juce::String("NO CH"),
                           m.remote_channel ? colour::text : colour::dim));
    const unsigned cursor = unsigned(s.ui.looper_midi_cursor) % looper_midi_row_count();
    const unsigned row = cursor_row(s.ui);
    const bool learnable = midi_row_learns(row),
               learning = learnable && s.ui.midi_learn_until && s.now < s.ui.midi_learn_until &&
                          s.ui.midi_learn_row == row;
    juce::String learn = learning ? juce::String("CANCEL") : juce::String("LEARN");
    juce::String clear = looper_midi_is_cc(row) ? juce::String("CLEAR CC") : juce::String();
    ui::SoftKeys keys {{"BACK", learnable ? learn : juce::String(), clear}, 0, c, {KeyIcon::Back, KeyIcon::None, KeyIcon::None}};
    keys.glyphs[1] = learnable ? Icon::Din : Icon::None;
    keys.glyphs[2] = clear.isNotEmpty() ? Icon::Trash : Icon::None;
    keys.tints[1] = learnable ? c : colour::dim;
    keys.tints[2] = clear.isNotEmpty() ? colour::mid : colour::dim;
    frame(p, s, keys, h);

    constexpr float rh = 15;
    constexpr float x = zone::pad, w = zone::width - 2 * zone::pad - 10;
    constexpr float col1 = 54, col2 = 84, col3 = 110, col4 = 152, col5 = 202, col6 = 242;
    const float cx[7] {x, x + col1, x + col2, x + col3, x + col4, x + col5, x + col6};
    const float cw[7] {50, 28, 24, 40, 48, 38, w - col6};
    auto heading = [&](float yy, float cx_, float cw_, const char* text, bool left = false) {
        p.text(text, cx_ + (left ? 3 : 0), yy, cw_, rh - 1, caps_text(colour::dim),
               left ? juce::Justification::centredLeft : juce::Justification::centred);
    };
    auto cell = [&](float yy, float cx_, float cw_, juce::String value, bool here, juce::Colour accent, juce::Colour ink) {
        if (here) { p.fill(cx_, yy, cw_, rh - 1, colour::raised, 3); p.fill(cx_, yy, 2, rh - 1, accent, 1); }
        auto style = plain(ink, type::small, Weight::Medium);
        p.text(value, cx_ + 3, yy, cw_ - 4, rh - 1, p.fit(value, style, cw_ - 4, type::floor),
               juce::Justification::centred);
    };

    float y = zone::picture_y + 1;
    for (unsigned ln = 0; ln < total_lines; ++ln, y += rh) {
        if (ln == 0) { // the pedal table's columns
            heading(y, cx[0], cw[0], "PEDAL", true);
            heading(y, cx[1], cw[1], "CC");
            heading(y, cx[2], cw[2], "CH");
            heading(y, cx[3], cw[3], "TAP");
            heading(y, cx[4], cw[4], "DOUBLE");
            heading(y, cx[5], cw[5], "HOLD");
            heading(y, cx[6], cw[6], "TAP+HOLD");
            continue;
        }
        const unsigned pedal = ln - 1;
        const unsigned first_cell = pedal_first + pedal * pedal_table_fields;
        const bool row_here = cursor >= first_cell && cursor < first_cell + pedal_table_fields;
        const juce::String label = pedal == 0 ? juce::String("ALL") : juce::String("L") + juce::String(int(pedal));
        p.text(label, cx[0] + 3, y, cw[0] - 4, rh - 1,
               plain(row_here ? colour::text : colour::sec, type::small, Weight::Medium),
               juce::Justification::centredLeft);
        const unsigned cc = midi_row_choice(s.ui.settings, s.track(), looper_midi_row(first_cell));
        for (unsigned f = 0; f < pedal_table_fields; ++f) {
            const unsigned at = first_cell + f;
            const bool here = at == cursor;
            const unsigned at_row = looper_midi_row(at);
            juce::String value = pedal_value(s, at);
            const bool at_learning = learning && s.ui.midi_learn_row == at_row && f == 0;
            if (at_learning) value = "LEARN";
            juce::Colour ink = at_learning ? colour::amber : here ? colour::text : cc ? colour::mid : colour::dim;
            cell(y, cx[f + 1], cw[f + 1], value, here, looper_midi_is_cc(at_row) ? c : colour::sec, ink);
        }
    }
    // Where the table sits in the six lines.
    float bar_x = zone::width - zone::pad - 3, top = zone::picture_y + 1, height = shown_lines * rh - 2;
    p.fill(bar_x, top, 2, height, colour::quiet, 1);
    p.fill(bar_x, top, 2, height * shown_lines / total_lines, colour::mid, 1);
    // What the cell under the cursor does.
    juce::String hint = row == LooperMidiRow ? juce::String("PUSH: MIDI ON / OFF")
                       : row == RemoteChannelRow ? juce::String("K1: REMOTE CHANNEL   -/+: STEP")
                       : learnable ? (learning ? juce::String("PRESS THE PEDAL")
                                               : juce::String("PUSH: LEARN   -/+: STEP"))
                       : juce::String("K1: SET   -/+: STEP");
    p.text(hint, x, zone::picture_y + shown_lines * rh + 2, w, 12,
           caps_text(learning ? colour::amber : colour::dim));
}

void wheel(Context& c, int delta) {
    c.ui.looper_midi_cursor = uint8_t(std::clamp<int>(int(c.ui.looper_midi_cursor) + delta, 0, int(looper_midi_row_count()) - 1));
}

// Push: learn the CC cell, or switch the Looper MIDI in.
void push(Context& c) {
    unsigned row = cursor_row(c.ui);
    if (midi_row_learns(row)) c.midi_learn(row);
    else if (row == LooperMidiRow) c.change_midi(row, 1);
}

// B1 back to the Looper; B2 learn; B3 clear a CC cell.
void soft(Context& c, int key) {
    unsigned row = cursor_row(c.ui);
    if (key == 0) c.open(PageId::Looper);
    else if (key == 1 && midi_row_learns(row)) c.midi_learn(row);
    else if (key == 2 && looper_midi_is_cc(row)) {
        c.set_midi(row, 0);
        c.notice("Looper MIDI: cleared");
    }
}

void nudge(Context& c, int way) { c.change_midi(cursor_row(c.ui), way); }

} // namespace

const PageSpec looper_midi_page {draw, play_pad, wheel, push, soft, nudge};

} // namespace melodee

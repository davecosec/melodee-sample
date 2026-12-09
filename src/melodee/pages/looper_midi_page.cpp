// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
// LOOPER MIDI (Shift + B3 on the Looper): a table, not a long list. One pedal
// on L1 starts on tap, overdubs on double tap, stops on hold and clears on tap
// then hold; L2-L4, the unit pedal and the advanced rows start blank, ready to
// be assigned. The wheel walks the cells, K1 sets the cell under it, Minus /
// Plus step it. Push or B2 LEARN learns a CC (and the gesture it was played
// with) on a pedal row; B3 CLEAR CC sets a CC back to Off. Push on Looper MIDI
// turns every pedal row off or on. B1 goes back to the Looper.
#include "melodee/pages/common.h"
#include "melodee/pages/pages.h"
#include "melodee/shell/midi_config_rows.h"
#include <algorithm>

namespace melodee {
namespace {

constexpr unsigned header_cells = 3;
constexpr unsigned pedal_rows = unsigned(loop_tracks) + 1; // Unit, L1-L4
constexpr unsigned pedal_first = header_cells;
constexpr unsigned advanced_rows = 8;
constexpr unsigned advanced_first = pedal_first + pedal_rows * pedal_table_fields;
constexpr unsigned total_lines = 1 + pedal_rows + 1 + advanced_rows;
constexpr unsigned shown_lines = 9;

const char* const advanced_label[] {"Loop next", "Punch", "Play", "Stop", "Overdub", "Undo/Redo", "Save", "Clear all"};

unsigned cursor_row(const UiState& ui) { return looper_midi_row(ui.looper_midi_cursor); }

// Where the cursor sits in the drawn table: the pedal table's lines are 1..5, the advanced table's 7..14.
unsigned cursor_line(unsigned cursor) {
    if (cursor < pedal_first) return 0;
    if (cursor < advanced_first) return 1 + (cursor - pedal_first) / pedal_table_fields;
    return pedal_rows + 2 + (cursor - advanced_first) / advanced_table_fields;
}

juce::String short_job(unsigned job) {
    juce::String name = looper_pedal_job_name(job);
    return name == "Next loop" ? juce::String("Next") : name;
}
juce::String short_action(unsigned action) {
    static const char* const names[] {"Tap", "Double", "Hold", "Tap+hold"};
    return names[action % PedalActionCount];
}

// The value in a pedal cell; a blank pedal reads "--" in every column.
juce::String pedal_value(const Snapshot& s, unsigned cell) {
    const unsigned first = pedal_first + ((cell - pedal_first) / pedal_table_fields) * pedal_table_fields;
    const unsigned field = cell - first;
    const unsigned cc = midi_row_choice(s.ui.settings, s.track(), looper_midi_rows[first]);
    if (!cc) return "--";
    if (field == 0) return juce::String(int(cc));
    if (field == 1) {
        const unsigned channel = midi_row_choice(s.ui.settings, s.track(), looper_midi_rows[first + 1]);
        return channel ? juce::String(int(channel)) : juce::String("R");
    }
    return short_job(midi_row_choice(s.ui.settings, s.track(), looper_midi_rows[first + field]));
}

// The value in an advanced cell; a blank row reads "--" in every column.
juce::String advanced_value(const Snapshot& s, unsigned cell) {
    const unsigned first = advanced_first + ((cell - advanced_first) / advanced_table_fields) * advanced_table_fields;
    const unsigned field = cell - first;
    const unsigned cc = midi_row_choice(s.ui.settings, s.track(), looper_midi_rows[first]);
    if (!cc) return "--";
    if (field == 0) return juce::String(int(cc));
    if (field == 1) {
        const unsigned channel = midi_row_choice(s.ui.settings, s.track(), looper_midi_rows[first + 1]);
        return channel ? juce::String(int(channel)) : juce::String("R");
    }
    return short_action(midi_row_choice(s.ui.settings, s.track(), looper_midi_rows[first + 2]));
}

void draw(Paint& p, const Snapshot& s) {
    auto c = colour_of(s);
    Header h = header_of(s);
    h.left.push_back(pill("LOOPER MIDI"));
    const auto& m = s.ui.settings.midi;
    h.right.push_back(pill(m.looper_midi ? "MIDI ON" : "MIDI OFF", m.looper_midi ? colour::text : colour::dim));
    h.right.push_back(pill(m.remote_channel ? juce::String("CH ") + juce::String(m.remote_channel) : juce::String("NO CH"),
                           m.remote_channel ? colour::text : colour::dim));
    h.right.push_back(pill(juce::String(loop_target_name(m.loop_target)).toUpperCase(), colour::sec));
    const unsigned cursor = unsigned(s.ui.looper_midi_cursor) % looper_midi_row_count;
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
    const unsigned line = cursor_line(cursor);
    const unsigned first = line < shown_lines / 2 ? 0
                          : std::min(line - shown_lines / 2, total_lines - shown_lines);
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
    for (unsigned ln = first; ln < first + shown_lines && ln < total_lines; ++ln, y += rh) {
        if (ln == 0) { // PEDAL table's columns
            heading(y, cx[0], cw[0], "PEDAL", true);
            heading(y, cx[1], cw[1], "CC");
            heading(y, cx[2], cw[2], "CH");
            heading(y, cx[3], cw[3], "TAP");
            heading(y, cx[4], cw[4], "DOUBLE");
            heading(y, cx[5], cw[5], "HOLD");
            heading(y, cx[6], cw[6], "TAP+HOLD");
            continue;
        }
        if (ln == pedal_rows + 1) { // ADVANCED table's columns
            heading(y, cx[0], cw[0], "ADVANCED", true);
            heading(y, cx[1], cw[1], "CC");
            heading(y, cx[2], cw[2], "CH");
            heading(y, cx[3], cx[6] + cw[6] - cx[3], "GESTURE");
            continue;
        }
        if (ln <= pedal_rows) {
            const unsigned pedal = ln - 1;
            const unsigned first_cell = pedal_first + pedal * pedal_table_fields;
            const bool row_here = cursor >= first_cell && cursor < first_cell + pedal_table_fields;
            const juce::String label = pedal == 0 ? juce::String("Unit") : juce::String("L") + juce::String(int(pedal));
            p.text(label, cx[0] + 3, y, cw[0] - 4, rh - 1,
                   plain(row_here ? colour::text : colour::sec, type::small, Weight::Medium),
                   juce::Justification::centredLeft);
            const unsigned cc = midi_row_choice(s.ui.settings, s.track(), looper_midi_rows[first_cell]);
            for (unsigned f = 0; f < pedal_table_fields; ++f) {
                const unsigned at = first_cell + f;
                const bool here = at == cursor;
                const unsigned at_row = looper_midi_rows[at];
                juce::String value = pedal_value(s, at);
                const bool at_learning = learning && s.ui.midi_learn_row == at_row && f == 0;
                if (at_learning) value = "LEARN";
                juce::Colour ink = at_learning ? colour::amber : here ? colour::text : cc ? colour::mid : colour::dim;
                cell(y, cx[f + 1], cw[f + 1], value, here, looper_midi_is_cc(at_row) ? c : colour::sec, ink);
            }
            continue;
        }
        const unsigned adv = ln - (pedal_rows + 2);
        const unsigned first_cell = advanced_first + adv * advanced_table_fields;
        const bool row_here = cursor >= first_cell && cursor < first_cell + advanced_table_fields;
        p.text(advanced_label[adv], cx[0] + 3, y, cw[0] - 4, rh - 1,
               plain(row_here ? colour::text : colour::sec, type::small, Weight::Medium),
               juce::Justification::centredLeft);
        const unsigned cc = midi_row_choice(s.ui.settings, s.track(), looper_midi_rows[first_cell]);
        for (unsigned f = 0; f < advanced_table_fields; ++f) {
            const unsigned at = first_cell + f;
            const bool here = at == cursor;
            const unsigned at_row = looper_midi_rows[at];
            juce::String value = advanced_value(s, at);
            const bool at_learning = learning && s.ui.midi_learn_row == at_row && f == 0;
            if (at_learning) value = "LEARN";
            juce::Colour ink = at_learning ? colour::amber : here ? colour::text : cc ? colour::mid : colour::dim;
            const float width = f == 2 ? cx[6] + cw[6] - cx[3] : cw[f + 1];
            cell(y, f == 2 ? cx[3] : cx[f + 1], width, value, here, looper_midi_is_cc(at_row) ? c : colour::sec, ink);
        }
    }
    // Where the table sits in the fifteen lines.
    float bar_x = zone::width - zone::pad - 3, top = zone::picture_y + 1, height = shown_lines * rh - 2;
    p.fill(bar_x, top, 2, height, colour::quiet, 1);
    p.fill(bar_x, top + height * first / total_lines, 2, height * shown_lines / total_lines, colour::mid, 1);
    // What the cell under the cursor does.
    juce::String hint = row == LooperMidiRow ? juce::String("PUSH: MIDI ON / OFF")
                       : row == LoopTargetRow ? juce::String("PUSH: ONE / ALL LOOPS")
                       : row == RemoteChannelRow ? juce::String("K1: REMOTE CHANNEL   -/+: STEP")
                       : learnable ? (learning ? juce::String("TAP / DOUBLE / HOLD / TAP+HOLD")
                                               : juce::String("PUSH: LEARN   -/+: STEP"))
                       : juce::String("K1: SET   -/+: STEP");
    p.text(hint, x, zone::picture_y + shown_lines * rh + 2, w, 12,
           caps_text(learning ? colour::amber : colour::dim));
}

void wheel(Context& c, int delta) {
    c.ui.looper_midi_cursor = uint8_t(std::clamp<int>(int(c.ui.looper_midi_cursor) + delta, 0, int(looper_midi_row_count) - 1));
}

// Push: learn the CC cell, switch the Looper MIDI in, or turn the one/all target.
void push(Context& c) {
    unsigned row = cursor_row(c.ui);
    if (midi_row_learns(row)) c.midi_learn(row);
    else if (row == LooperMidiRow || row == LoopTargetRow) c.change_midi(row, 1);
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

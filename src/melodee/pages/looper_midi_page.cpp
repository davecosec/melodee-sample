// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
// LOOPER MIDI (Shift + B3 on the Looper): the Looper's foot-pedal CCs, each on
// the Remote channel or a channel of its own, on one screen, so a pedal is
// learned where it is used. The wheel runs down the rows; K1 sets the row
// under the cursor (its card), Minus / Plus step it. Push or B2 LEARN learns a
// CC row from the control moved (the pedal's channel becomes that row's channel); B3
// CLEAR CC sets a CC row back to Off; Push on Looper MIDI turns them all off or
// on. B1 goes back to the Looper.
#include "melodee/pages/common.h"
#include "melodee/pages/pages.h"
#include "melodee/shell/midi_config_rows.h"
#include <algorithm>

namespace melodee {
namespace {
using namespace ui;

constexpr unsigned shown_rows = 8;

unsigned cursor_row(const UiState& ui) { return ui.looper_midi_cursor % looper_midi_row_count; }

void draw(Paint& p, const Snapshot& s) {
    auto c = colour_of(s);
    Header h = header_of(s);
    h.left.push_back(pill("LOOPER MIDI"));
    const auto& m = s.ui.settings.midi;
    h.right.push_back(pill(m.looper_midi ? "MIDI ON" : "MIDI OFF", m.looper_midi ? colour::text : colour::dim));
    h.right.push_back(pill(m.remote_channel ? juce::String("CH ") + juce::String(m.remote_channel) : juce::String("NO CH"),
                                     m.remote_channel ? colour::text : colour::dim));
    h.right.push_back(pill(juce::String(loop_target_name(m.loop_target)).toUpperCase(), colour::sec));
    unsigned cursor = cursor_row(s.ui);
    unsigned row = looper_midi_row(cursor);
    bool learnable = midi_row_learns(row), learning = learnable && s.ui.midi_learn_until && s.now < s.ui.midi_learn_until &&
                                                        s.ui.midi_learn_row == row;
    juce::String learn = learning ? juce::String("CANCEL") : juce::String("LEARN");
    juce::String clear = looper_midi_is_cc(row) ? juce::String("CLEAR CC") : juce::String();
    ui::SoftKeys keys {{"BACK", learnable ? learn : juce::String(), clear}, 0, c, {KeyIcon::Back, KeyIcon::None, KeyIcon::None}};
    keys.glyphs[1] = learnable ? Icon::Din : Icon::None;
    keys.glyphs[2] = clear.isNotEmpty() ? Icon::Trash : Icon::None;
    keys.tints[1] = learnable ? c : colour::dim;
    keys.tints[2] = clear.isNotEmpty() ? colour::mid : colour::dim;
    frame(p, s, keys, h);

    constexpr float rh = 18; // eight rows in the picture's height
    constexpr float x = zone::pad;
    constexpr float w = zone::width - 2 * zone::pad - 12;
    unsigned first = cursor < shown_rows / 2 ? 0
                    : std::min(cursor - shown_rows / 2 + 1, unsigned(looper_midi_row_count) - shown_rows);
    float y = zone::picture_y + 2;
    for (unsigned n = first; n < first + shown_rows && n < looper_midi_row_count; ++n, y += rh) {
        const unsigned at = looper_midi_row(n);
        const bool here = n == cursor;
        if (here) { p.fill(x, y, w, rh - 2, colour::raised, 4); p.fill(x, y, 3, rh - 2, looper_midi_is_cc(at) ? c : colour::sec); }
        auto ink = here ? colour::text : colour::sec;
        p.text(midi_row_name(at), x + 9, y, w * 0.60f, rh - 2, plain(ink, type::body, Weight::Medium));
        juce::String value = midi_row_value(s.ui.settings, s.track(), at);
        bool this_learning = midi_row_learns(at) && s.ui.midi_learn_until && s.now < s.ui.midi_learn_until &&
                              s.ui.midi_learn_row == at;
        if (this_learning) value = "Learning";
        auto style = plain(here ? colour::text : colour::mid, type::small, Weight::Medium);
        float vw = p.width(value, style), vx = x + w - 7 - vw;
        p.text(value, vx, y, vw, rh - 2, style);
    }
    // Where the eight rows sit in the list.
    float bar_x = zone::width - zone::pad - 4, top = zone::picture_y + 1, height = shown_rows * rh - 2;
    p.fill(bar_x, top, 2, height, colour::quiet, 1);
    p.fill(bar_x, top + height * first / looper_midi_row_count, 2, height * shown_rows / looper_midi_row_count, colour::mid, 1);
    // What a row does: learn it from a pedal, clear a CC back to Off, or switch the Looper MIDI in.
    juce::String hint = row == LooperMidiRow ? juce::String("PUSH: MIDI ON / OFF")
                       : learnable ? (learning ? juce::String("PRESS THE PEDAL NOW") : juce::String("PUSH: LEARN   -/+: STEP"))
                       : juce::String("K1: SET   -/+: STEP");
    p.text(hint, x, zone::picture_y + shown_rows * rh + 2, w, 13, caps_text(learning ? colour::amber : colour::dim));
}

void wheel(Context& c, int delta) {
    c.ui.looper_midi_cursor = uint8_t(std::clamp<int>(int(c.ui.looper_midi_cursor) + delta, 0, int(looper_midi_row_count) - 1));
}

// Push: learn the CC row, switch the Looper MIDI in, or turn the one/all target.
void push(Context& c) {
    unsigned row = looper_midi_row(cursor_row(c.ui));
    if (midi_row_learns(row)) c.midi_learn(row);
    else if (row == LooperMidiRow || row == LoopTargetRow) c.change_midi(row, 1);
}

// B1 back to the Looper; B2 learn; B3 clear a CC row.
void soft(Context& c, int key) {
    unsigned row = looper_midi_row(cursor_row(c.ui));
    if (key == 0) c.open(PageId::Looper);
    else if (key == 1 && midi_row_learns(row)) c.midi_learn(row);
    else if (key == 2 && looper_midi_is_cc(row)) {
        c.set_midi(row, 0);
        c.notice("Looper MIDI: cleared");
    }
}

void nudge(Context& c, int way) { c.change_midi(looper_midi_row(cursor_row(c.ui)), way); }

} // namespace

const PageSpec looper_midi_page {draw, play_pad, wheel, push, soft, nudge};

} // namespace melodee

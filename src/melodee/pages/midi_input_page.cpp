// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
// MIDI INPUT TEST (MIDI Config's MIDI input test row): every message any input port sends, before MIDI Config decides
// what it is for, so a controller's setup can be seen working (or not). The newest is at the top; the wheel goes back
// through the last few, CLEAR empties it and HOLD leaves it as it is while MIDI goes on. Clock pulses and active
// sensing are counted in the status line, not kept as rows. B1 goes back.
#include "melodee/pages/common.h"
#include "melodee/pages/pages.h"
#include <algorithm>
#include <cstdio>
#include <string>

namespace melodee {
namespace {

using namespace ui;

constexpr unsigned shown_rows = 7; // under the status line: eight rows of 18 px

std::string hex(unsigned value) {
    char text[8];
    std::snprintf(text, sizeof(text), "%02X", value);
    return text;
}

std::string note_name(unsigned note) {
    static const char* const names[] {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    return std::string(names[note % 12]) + std::to_string(int(note / 12) - 1);
}

// What a message is, in a few words: note, controller, program, bend, clock, SysEx, or the raw bytes of something
// this page does not know.
std::string heard_text(const UiState::MidiHeard& h) {
    if (!h.size) return "Empty";
    const unsigned status = h.bytes[0];
    auto byte = [&](unsigned n) -> unsigned { return n < h.size ? h.bytes[n] : 0; };
    char text[72];
    if (status < 0x80) {
        std::string raw = "Data";
        for (unsigned n = 0; n < h.size; ++n) raw += " " + hex(h.bytes[n]);
        return raw;
    }
    if (status >= 0xf0) {
        switch (status) {
        case 0xf0: std::snprintf(text, sizeof(text), "SysEx %u bytes", unsigned(h.total_size)); return text;
        case 0xf1: std::snprintf(text, sizeof(text), "MTC quarter frame %u", byte(1)); return text;
        case 0xf2: std::snprintf(text, sizeof(text), "Song position %u", byte(1) | byte(2) << 7); return text;
        case 0xf3: std::snprintf(text, sizeof(text), "Song select %u", byte(1)); return text;
        case 0xf6: return "Tune request";
        case 0xf7: return "End of SysEx";
        case 0xfa: return "Start";
        case 0xfb: return "Continue";
        case 0xfc: return "Stop";
        case 0xfd: return "Active sensing";
        case 0xff: return "Reset";
        default: std::snprintf(text, sizeof(text), "System %02X", status); return text;
        }
    }
    const unsigned channel = (status & 0x0f) + 1;
    const unsigned first = byte(1), second = byte(2);
    switch (status & 0xf0) {
    case 0x80: std::snprintf(text, sizeof(text), "Ch%u note off %s %u", channel, note_name(first).c_str(), second); break;
    case 0x90: std::snprintf(text, sizeof(text), "Ch%u note on %s %u", channel, note_name(first).c_str(), second); break;
    case 0xa0: std::snprintf(text, sizeof(text), "Ch%u aftertouch %u %u", channel, first, second); break;
    case 0xb0: std::snprintf(text, sizeof(text), "Ch%u CC %u = %u", channel, first, second); break;
    case 0xc0: std::snprintf(text, sizeof(text), "Ch%u program %u", channel, first + 1); break;
    case 0xd0: std::snprintf(text, sizeof(text), "Ch%u pressure %u", channel, first); break;
    default: std::snprintf(text, sizeof(text), "Ch%u bend %+d", channel, int(first | second << 7) - 8192); break;
    }
    return text;
}

std::string age_text(uint32_t ms) {
    char text[24];
    if (ms < 1000) std::snprintf(text, sizeof(text), "%u ms", unsigned(ms));
    else if (ms < 60000) std::snprintf(text, sizeof(text), "%.1f s", double(ms) / 1000.0);
    else std::snprintf(text, sizeof(text), "%u m", unsigned(ms / 60000));
    return text;
}

// A port's name in the column it has: the end of a long USB device name goes ("Pocket Cont...").
juce::String shorten(Paint& p, const juce::String& text, const Paint::Text& style, float w) {
    if (p.width(text, style) <= w) return text;
    for (int n = text.length() - 1; n > 0; --n) {
        juce::String cut = text.substring(0, n) + "...";
        if (p.width(cut, style) <= w) return cut;
    }
    return "...";
}

void draw(Paint& p, const Snapshot& s) {
    auto c = colour_of(s);
    Header h = header_of(s);
    h.left.push_back(pill("MIDI TEST"));
    bool in = s.ui.midi_in_at && s.now - s.ui.midi_in_at < 150;
    h.right.push_back(pill("IN", in ? colour::text : colour::dim));
    h.right.push_back(tag_of(s, s.ui.track));
    SoftKeys keys {{"BACK", "CLEAR", "HOLD"}, -1, c, {KeyIcon::Back, KeyIcon::None, KeyIcon::None}};
    keys.toggles = 4; // HOLD's LED
    keys.lit = s.ui.midi_test_hold ? 4 : 0;
    frame(p, s, keys, h);

    constexpr float rh = 18;
    float x = zone::pad, w = zone::width - 2 * zone::pad - 6, y = zone::picture_y + 0.5f;
    // The status line: all inputs, and what came in (the clock and active sensing counted here instead of rows).
    auto status = plain(colour::mid, type::small, Weight::Medium);
    p.text("ALL INPUTS", x + 9, y, 92, rh - 1, caps_text(colour::sec));
    juce::String counts = juce::String(s.ui.midi_heard_count) + " in";
    if (s.ui.midi_clock_count) counts += "  " + juce::String(s.ui.midi_clock_count) + " clk";
    if (s.ui.midi_active_count) counts += "  " + juce::String(s.ui.midi_active_count) + " act";
    float cw = p.width(counts, status);
    p.text(counts, x + w - 9 - cw, y, cw + 1, rh - 1, status);
    y += rh;

    unsigned available = std::min<unsigned>(s.ui.midi_heard_count, UiState::midi_heard_capacity);
    unsigned first = std::min<unsigned>(s.ui.midi_test_scroll, available);
    for (unsigned n = 0; n < shown_rows; ++n) {
        unsigned at = first + n;
        if (at >= available) break;
        unsigned index = (unsigned(s.ui.midi_heard_next) + UiState::midi_heard_capacity - 1u - at) % UiState::midi_heard_capacity;
        const auto& heard = s.ui.midi_heard[index];
        float ry = y + n * rh;
        auto port_style = plain(colour::sec, type::small, Weight::Medium);
        juce::String port = shorten(p, juce::String(heard.port.data()), port_style, 80);
        p.text(port, x + 9, ry, 80, rh - 1, port_style);
        juce::String said = heard_text(heard).c_str();
        auto style = plain(colour::text, type::small);
        float text_x = x + 9 + 80 + 6;
        float room = x + w - 9 - 44 - text_x; // 44 px kept for the age
        p.text(said, text_x, ry, room, rh - 1, p.fit(said, style, room, type::floor));
        juce::String age = age_text(s.now > heard.at ? s.now - heard.at : 0).c_str();
        float aw = p.width(age, style);
        p.text(age, x + w - 9 - aw, ry, aw + 1, rh - 1, plain(colour::mid, type::small));
    }
    if (available == 0) {
        bool clock_only = s.ui.midi_clock_count || s.ui.midi_active_count;
        p.text(clock_only ? "Clock only" : "Nothing heard yet", x, y + 8, w, 18,
               plain(colour::text, type::body, Weight::Medium), juce::Justification::centred);
        juce::String inputs = "Inputs: ";
        if (!s.ui.midi_input_count) inputs += "none";
        else {
            for (unsigned n = 0; n < s.ui.midi_input_count; ++n) inputs += (n ? ", " : "") + juce::String(s.ui.midi_inputs[n].data());
        }
        auto style = plain(colour::mid, type::small);
        p.text(shorten(p, inputs, style, w), x, y + 28, w, 16, style, juce::Justification::centred);
        p.text(clock_only ? "No notes or CCs yet" : "Move a control or press the pedal", x, y + 46, w, 16,
               plain(colour::dim, type::small), juce::Justification::centred);
    } else if (available > shown_rows) { // more than the rows: a small bar in the right margin, as MIDI Config has
        float top = y + 1, height = shown_rows * rh - 2, bar_x = zone::width - zone::pad - 3;
        p.fill(bar_x, top, 2, height, colour::quiet, 1);
        p.fill(bar_x, top + height * first / available, 2, height * shown_rows / available, colour::mid, 1);
    }
}

void clear(Context& c) {
    auto& ui = c.ui;
    ui.midi_heard_next = 0;
    ui.midi_heard_count = 0;
    ui.midi_clock_count = 0;
    ui.midi_active_count = 0;
    ui.midi_clock_at = 0;
    ui.midi_test_scroll = 0;
    ui.midi_heard.fill(UiState::MidiHeard {});
}

void wheel(Context& c, int delta) {
    unsigned available = std::min<unsigned>(c.ui.midi_heard_count, UiState::midi_heard_capacity);
    unsigned last = available > shown_rows ? available - shown_rows : 0;
    c.ui.midi_test_scroll = uint8_t(std::clamp(int(c.ui.midi_test_scroll) + delta, 0, int(last)));
}

void push(Context& c) { clear(c); }

void nudge(Context& c, int way) { wheel(c, -way); }

void soft(Context& c, int key) {
    if (key == 0) c.back();
    else if (key == 1) clear(c);
    else if (key == 2) c.ui.midi_test_hold = !c.ui.midi_test_hold;
}

} // namespace

const PageSpec midi_input_page {draw, play_pad, wheel, push, soft, nudge};

} // namespace melodee

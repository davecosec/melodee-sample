// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
// The console's page profiles (Phase 2, step sequencing first): where a page's own keys do more than the generic
// focus. Step Edit (the home, STEPS): left and right the caret, up and down the lane (a kit's pad with a sound, a
// synth's note in the scale), A sets or clears the step (held: as a finger on it, so the cards lock its lanes, up
// and down move its note, left and right its length), Y hears the lane, Select + A copies the step and A pastes it,
// Select + B clears it. Roll: left and right the step, up and down the pitch, A writes a note (on one: its sheet),
// Y held + left and right marks notes (a tap hears the note). Grids of pads (Patterns, Sequences, the tracks): the
// D-pad moves a cursor over the cells, A presses that pad. L2 / R2 held: the sixteen tracks, let go to pick one.
#include "melodee/console/console.h"
#include "melodee/model/scales.h"
#include "melodee/shell/menu.h"
#include "melodee/shell/roll.h"
#include "melodee/shell/shell.h"
#include "melodee/shell/spare_bar.h"
#include "melodee/shell/step_edit.h"
#include "melodee/shell/step_lane.h"
#include "surface/controls.h"
#include <algorithm>
#include <climits>
#include <string>

namespace melodee::console {
namespace {

using B = SurfaceButton;
using K = GamepadKey;
constexpr uint32_t grid_hold_ms = 350; // L2 / R2 held this long: the tracks
constexpr uint8_t hear_velocity = 100;

struct PageFacts {
    PageId page = PageId::Stage;
    bool sheet = false;     // a question, the MENU, Name, Exit, the undo list, a colour or 16 Levels' sheet
    bool page_sheet = false; // the page's own sheet (Roll's note sheet, Patterns' VARY)
    bool steps = false;     // Step Edit's pads on the steps (STEPS), not step entry
    bool sounds = false;    // Step Edit's sounds on the pads
    bool kit = false;
    int lane = -1;          // Step Edit's lane: its key on a kit or Drums, -1 a synth's whole step
    bool focus = false;     // Roll: a note in focus
    unsigned caret = 0;     // Step Edit's caret
};

PageFacts page_facts(Shell& shell, uint32_t now) {
    return shell.console(now, [](Context& c) {
        const auto& ui = c.ui;
        PageFacts f;
        f.page = ui.page;
        f.sheet = ui.ask != UiState::Ask::None || ui.menu || ui.name.open() || ui.exit_open || ui.history || ui.colour_sheet || ui.levels_sheet;
        f.page_sheet = ui.sheet_open;
        f.steps = ui.step_pads;
        f.sounds = ui.sounds_step >= 0;
        f.kit = c.track().engine == EngineKind::Sampler;
        f.lane = steps_lane(c.track());
        f.focus = ui.page == PageId::Roll && roll_focus(c.pattern(), ui, roll_lane(c.track())) >= 0;
        f.caret = edit_caret(ui, c.pattern());
        return f;
    });
}

bool dpad(K k) { return k == K::Up || k == K::Down || k == K::Left || k == K::Right; }

// The next note of the project's scale from `key`, `way` up or down.
int scale_next(const Project& project, int key, int way) {
    std::array<uint8_t, 12> degrees {};
    const unsigned count = scale_degrees(project.scale, degrees);
    for (int n = key + way; n >= 0 && n <= 127; n += way) {
        const int degree = ((n - int(project.root)) % 12 + 12) % 12;
        for (unsigned d = 0; d < count; ++d) if (degrees[d] == degree) return n;
    }
    return key;
}

} // namespace

SoftRow Console::row_seen() const {
    std::lock_guard<std::mutex> guard(lock);
    return seen;
}

bool Console::profile_key(GamepadKey k, bool down, uint32_t now) {
    if (state.actions) return false; // the Actions sheet has the keys
    if (state.grid && k == grid_key && !down) { grid_end(now); grid_key = K::Count; return true; } // the track picked
    if (state.grid) return cells_key(k, down, now);
    if (k == K::L2 || k == K::R2) { // a tap: the track before or after; held: the sixteen tracks (grid_start, tick)
        if (state.select) return false; // Select: the pattern (generic)
        if (down) { grid_key = k; grid_at = now; return false; } // the step happens now, as the generic tap
        if (k == grid_key) grid_key = K::Count;
        return true;
    }
    const PageFacts f = page_facts(shell, now);
    if (uint8_t(f.page) != cell_page) { cell_page = uint8_t(f.page); state.cell = -1; } // a new page: its own cursor
    if (f.sheet) return false;
    if (f.page == PageId::StepEdit && !f.sounds) return step_edit_key(k, down, now);
    if (f.page == PageId::Roll) return roll_key(k, down, now);
    if (f.page == PageId::Patterns || f.page == PageId::Scenes) return cells_key(k, down, now);
    return false;
}

void Console::hear(bool down, uint32_t now) {
    if (!down) {
        if (hearing >= 0) {
            const int key = hearing;
            shell.console(now, [&](Context& c) { c.note(c.ui.track, key, 0); });
        }
        hearing = -1;
        return;
    }
    if (hearing >= 0) return;
    hearing = shell.console(now, [](Context& c) {
        if (!c.track().used()) return -1;
        const int key = c.ui.page == PageId::Roll ? int(c.ui.roll_key) : int(c.track().step_note());
        c.note(c.ui.track, key, hear_velocity);
        return key;
    });
}

// ---- Step Edit

void Console::step_lane(int way, uint32_t now) {
    shell.console(now, [&](Context& c) {
        auto& t = c.track();
        if (!t.used()) return;
        if (t.engine == EngineKind::Sampler) { // the next pad of the kit with a sound, the bank following it
            for (int n = int(t.last_pad) + way; n >= 0 && n < int(sampler_pads); n += way)
                if (t.pads[unsigned(n)].used()) {
                    t.last_pad = uint8_t(n);
                    t.last_note = uint8_t(sampler_first_note + unsigned(n));
                    t.bank = uint8_t(unsigned(n) / 16 % sampler_banks);
                    c.notice(key_label(t, int(t.last_note)) + " lane");
                    return;
                }
            return;
        }
        t.last_note = uint8_t(scale_next(c.project, int(t.last_note), way)); // a synth: the note its steps write
        c.notice(key_label(t, int(t.last_note)));
    });
}

bool Console::step_edit_key(GamepadKey k, bool down, uint32_t now) {
    const PageFacts f = page_facts(shell, now);
    if (k == K::Y) { hear(down, now); return true; }
    if (k == K::A) {
        if (!down) { // a step let go: a tap set or cleared it, a hold kept it
            if (a_pad >= 0) { pad(unsigned(a_pad), false, now); a_pad = -1; }
            return true;
        }
        if (state.select) { // copy the caret's step (on a kit its lane's note): A pastes it, B lets it go
            state.clip = shell.console(now, [&](Context& c) {
                const auto& p = c.pattern();
                const unsigned st = edit_caret(c.ui, p);
                if (in_spare(c.ui, p) || p.step(st).empty() || (f.lane >= 0 && !step_velocity(p, st, f.lane))) {
                    c.notice("Nothing to copy on step " + std::to_string(st + 1));
                    return false;
                }
                clip_step = p.step(st);
                clip_lane = f.lane;
                if (f.lane >= 0) {
                    clip_step = Step {};
                    clip_step.notes[0] = {uint8_t(f.lane), uint8_t(step_velocity(p, st, f.lane))};
                }
                c.notice("Step " + std::to_string(st + 1) + " copied");
                return true;
            });
            return true;
        }
        if (state.clip) { // paste at the caret, one undo
            shell.console(now, [&](Context& c) {
                auto& p = c.pattern();
                const unsigned st = edit_caret(c.ui, p);
                if (st >= p.steps() && !grow_to_step(c, st)) return;
                c.edit_pattern(c.ui.track, c.track().pattern, "Paste step", [&] {
                    if (clip_lane >= 0 && c.track().engine == EngineKind::Sampler) { // the lane's note, the others left
                        clear_lane(c.pattern(), st, clip_lane);
                        add_lane_note(c.pattern(), st, uint8_t(clip_lane), clip_step.notes[0].velocity);
                    } else {
                        c.set_step(c.ui.track, st, clip_step);
                    }
                });
                c.sync_pattern(c.ui.track, c.track().pattern);
                c.notice("Pasted on step " + std::to_string(st + 1));
            });
            return true;
        }
        if (f.steps) a_pad = int(f.caret % 16); // STEPS: the caret's step on its pad
        else if (f.kit) a_pad = int(shell.console(now, [](Context& c) { return c.track().last_pad % 16u; })); // step entry: the lane's pad
        else return true; // a synth's step entry plays its pads' notes: in LIVE
        pad(unsigned(a_pad), true, now);
        return true;
    }
    if (k == K::B && down) {
        if (state.clip) { state.clip = false; return true; }
        if (!state.select) return false; // Back
        shell.console(now, [&](Context& c) { // Select + B: the caret's step out (on a kit its lane's note)
            const unsigned st = edit_caret(c.ui, c.pattern());
            if (in_spare(c.ui, c.pattern())) return;
            c.edit_pattern(c.ui.track, c.track().pattern, "Erase step", [&] {
                if (f.lane < 0) c.set_step(c.ui.track, st, Step {});
                else clear_lane(c.pattern(), st, f.lane);
            });
            c.sync_pattern(c.ui.track, c.track().pattern);
            c.notice("Step " + std::to_string(st + 1) + " cleared");
        });
        return true;
    }
    if (!dpad(k)) return false;
    if (!down) return true;
    if (state.select) return false; // undo, redo, the octave or bank (generic)
    const bool vertical = k == K::Up || k == K::Down;
    if (state.a_held && a_pad >= 0) { // a step held
        if (vertical) { // its note: a kit's lane to the pad before or after, a synth's a semitone
            const int way = f.lane >= 0 ? (k == K::Down ? 1 : -1) : (k == K::Up ? 1 : -1);
            wheel(way, now);
            return true;
        }
        shell.console(now, [&](Context& c) { // its length, a step of Q at a time
            const auto& p = c.pattern();
            const unsigned st = edit_caret(c.ui, p);
            if (f.lane >= 0) select_key(c, f.lane);
            const int e = selected_event(p, c.ui);
            if (e < 0) return;
            const int q = int(std::max(1u, p.q())), steps = std::max(1, int(p.events[size_t(e)].length + unsigned(q) / 2) / q);
            set_event_length(c, std::max(1, steps + (k == K::Right ? 1 : -1)));
            c.ui.held_edited = true; // the release keeps the step
            c.ui.step_cursor = int16_t(st);
        });
        return true;
    }
    if (vertical) { step_lane(k == K::Down ? 1 : -1, now); return true; }
    wheel(k == K::Right ? 1 : -1, now); // the caret
    return true;
}

// ---- Roll

bool Console::roll_key(GamepadKey k, bool down, uint32_t now) {
    const PageFacts f = page_facts(shell, now);
    if (f.page_sheet) { // its sheet: Accent, Slide, Tie, Delete
        if (dpad(k)) { if (down) wheel(k == K::Up || k == K::Left ? -1 : 1, now); return true; }
        if (k == K::A) { if (down) tap(int(B::WheelPush), now); return true; }
        if (k == K::B) { if (down) tap(int(B::TopLeft), now); return true; }
        return false;
    }
    if (k == K::Y) { // held: Shift, the D-pad marks notes along its walk; a tap hears the note at the cursor
        if (state.select) return true;
        if (down) { state.marking = true; y_moved = false; button(int(B::Shift), true, now); return true; }
        if (!state.marking) return true;
        state.marking = false;
        button(int(B::Shift), false, now);
        if (!y_moved) { hear(true, now); hear(false, now); }
        return true;
    }
    if (k == K::A) {
        if (!down || state.select) return !down; // Select + A: copy (generic)
        if (f.focus) { tap(int(B::WheelPush), now); return true; } // a note there: its sheet
        shell.console(now, [](Context& c) { // none: one written there, NEW NOTE long
            if (!c.track().used()) { c.notice("An empty track: Stage first"); return; }
            roll_write(c, int(c.ui.roll_key), hear_velocity);
        });
        return true;
    }
    if (!dpad(k)) return false;
    if (!down) return true;
    if (state.select && !state.marking) return false; // undo, redo, octave (generic)
    const bool vertical = k == K::Up || k == K::Down;
    if (state.marking) {
        if (!vertical) { wheel(k == K::Right ? 1 : -1, now); y_moved = true; } // Shift + wheel: marks
        return true;
    }
    if (vertical) tap(int(k == K::Up ? B::Plus : B::Minus), now); // the pitch (Minus / Plus)
    else wheel(k == K::Right ? 1 : -1, now);                      // the step
    return true;
}

// ---- Grids of pads

bool Console::cells_key(GamepadKey k, bool down, uint32_t now) {
    const SoftRow row = row_seen();
    if (!row.cells_drawn) return false;
    auto drawn = [&](int n) { return n >= 0 && n < 16 && ((row.cells_drawn >> n) & 1); };
    if (!drawn(state.cell)) { // the cursor starts on what is in hand
        state.cell = int8_t(shell.console(now, [&](Context& c) {
            if (state.grid) return int(c.ui.track % 16);
            if (c.ui.page == PageId::Scenes) return int(c.project.scene % 16);
            for (unsigned n = 0; n < 16; ++n) if (c.ui.pad_pattern(n) == c.track().pattern) return int(n);
            return 0;
        }));
        if (!drawn(state.cell)) for (int n = 0; n < 16; ++n) if (drawn(n)) { state.cell = int8_t(n); break; }
    }
    if (dpad(k)) {
        if (!down) return true;
        // The nearest cell that way, by the cells' middles.
        const auto& from = row.cells[size_t(state.cell)];
        const int fx = from[0] + from[2] / 2, fy = from[1] + from[3] / 2;
        int best = -1, best_d = INT_MAX;
        for (int n = 0; n < 16; ++n) {
            if (!drawn(n) || n == state.cell) continue;
            const auto& to = row.cells[size_t(n)];
            const int dx = to[0] + to[2] / 2 - fx, dy = to[1] + to[3] / 2 - fy;
            const bool ahead = k == K::Left ? dx < -2 : k == K::Right ? dx > 2 : k == K::Up ? dy < -2 : dy > 2;
            if (!ahead) continue;
            const int along = k == K::Left || k == K::Right ? std::abs(dx) : std::abs(dy), across = k == K::Left || k == K::Right ? std::abs(dy) : std::abs(dx);
            const int d = along + 3 * across;
            if (d < best_d) { best_d = d; best = n; }
        }
        if (best >= 0) state.cell = int8_t(best);
        return true;
    }
    if (state.grid) return k == K::A || k == K::B || k == K::X; // the tracks: let go of the shoulder to pick
    if (k == K::A) {
        if (down && state.select) { // copy: Shift + Erase arms it, the cell in focus is what it copies
            tap(int(B::Erase), now);
            pad(unsigned(state.cell), true, now);
            pad(unsigned(state.cell), false, now);
            state.clip = true;
            return true;
        }
        if (down) { a_pad = state.cell; pad(unsigned(a_pad), true, now); } // launch; with a copy armed, where it goes
        else if (a_pad >= 0) { pad(unsigned(a_pad), false, now); a_pad = -1; state.clip = false; }
        return true;
    }
    if (k == K::B && down && state.clip) { tap_unshifted(int(B::Erase), now); state.clip = false; return true; } // copy off
    if (k == K::B && down && state.select) { // Erase + the cell's pad: cleared, asked first where the MPC asks
        button(int(B::Shift), false, now);
        button(int(B::Erase), true, now);
        pad(unsigned(state.cell), true, now);
        pad(unsigned(state.cell), false, now);
        button(int(B::Erase), false, now);
        button(int(B::Shift), true, now);
        return true;
    }
    return false;
}

void Console::grid_tick(uint32_t now) {
    if (grid_key == K::Count || state.grid || state.layer != Layer::Nav || state.actions) return;
    if (!held[size_t(grid_key)].down) { grid_key = K::Count; return; }
    if (now - grid_at >= grid_hold_ms) grid_start(now);
}

void Console::grid_start(uint32_t now) {
    state.grid = true;
    state.cell = -1;
    button(int(B::PadBank), true, now); // Pad Bank held: the tracks over the page, a pad picks one
}

void Console::grid_end(uint32_t now) {
    if (!state.grid) return;
    state.grid = false;
    const SoftRow row = row_seen();
    if (state.cell >= 0 && ((row.cells_drawn >> state.cell) & 1)) {
        pad(unsigned(state.cell), true, now);
        pad(unsigned(state.cell), false, now);
    }
    button(int(B::PadBank), false, now);
    state.cell = -1;
}

} // namespace melodee::console

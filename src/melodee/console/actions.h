// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#pragma once
#include <array>
#include <cstdint>

// The console's Actions (X): every job of the page in view that no key of the
// controller does, in one list: the page's soft keys B1-B3 (and the Shift jobs
// of those on Step Edit and Patterns, which no label shows), the MPC's printed
// buttons (each pressed as on the MPC; with Select held, its Shift job), then
// the MENU's HERE (the page's own jobs, shell/menu.h). Each row names its
// controller shortcut where it has one, so the list teaches the keys. Pure,
// for the console, the screen and the tests.
namespace melodee {

struct Project;
struct UiState;

namespace console {

struct ActionItem {
    enum class Kind : uint8_t { Soft, Button, Here } kind = Kind::Button;
    uint8_t index = 0;    // B1-B3 (0-2), SurfaceButton, or the HERE row
    bool shift = false;   // Soft: with Shift
    std::array<char, 24> name {};
    const char* key = ""; // the controller's shortcut, "" none
    bool danger = false;
};
struct ActionList {
    static constexpr unsigned max = 36;
    std::array<ActionItem, max> items {};
    uint8_t count = 0;
};
// `soft`: the soft keys' labels as the page drew them ("" none).
ActionList actions_for(const Project& project, const UiState& ui, const std::array<std::array<char, 24>, 3>& soft);

} // namespace console
} // namespace melodee

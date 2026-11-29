// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#pragma once
#include "drivers/display_canvas.h"
#include <juce_graphics/juce_graphics.h>
#include <functional>

namespace melodee::move {

// Ableton Move's screen (128 x 64, one colour) for now: the MPC's 320 x 240 page drawn as ever, then shrunk onto
// the Move's pixels, a pixel lit where its patch of the page is light. A stand-in for the plan's phase 1 only, so
// the Move shows something of every page from the start; phase 3 draws each page for the Move's size itself
// (melodee-move's docs/ONE_MELODEE.md). Screen thread.
class MoveScreen {
public:
    void draw(juce::Graphics& g, const DisplayCanvas& canvas, const std::function<void(juce::Graphics&)>& paint_page);
    // A pixel is lit where its patch's light (0-1, the mean of its pixels' brightest channel) passes this.
    static constexpr float threshold = 0.42f;

private:
    juce::Image page {juce::Image::ARGB, DisplayCanvas::screen_width, DisplayCanvas::screen_height, true};
    juce::Image shown;
};

} // namespace melodee::move

// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#include "melodee/move/move_screen.h"
#include <algorithm>

namespace melodee::move {

void MoveScreen::draw(juce::Graphics& g, const DisplayCanvas& canvas, const std::function<void(juce::Graphics&)>& paint_page) {
    {
        juce::Graphics p(page);
        p.fillAll(juce::Colours::black);
        paint_page(p);
    }
    const int w = std::max(1, canvas.width), h = std::max(1, canvas.height);
    if (shown.getWidth() != w || shown.getHeight() != h) shown = juce::Image(juce::Image::ARGB, w, h, true);
    const juce::Image::BitmapData from(page, juce::Image::BitmapData::readOnly);
    juce::Image::BitmapData to(shown, juce::Image::BitmapData::writeOnly);
    const int pw = page.getWidth(), ph = page.getHeight();
    for (int y = 0; y < h; ++y) {
        const int y0 = y * ph / h, y1 = std::max(y0 + 1, (y + 1) * ph / h);
        for (int x = 0; x < w; ++x) {
            const int x0 = x * pw / w, x1 = std::max(x0 + 1, (x + 1) * pw / w);
            float light = 0;
            for (int sy = y0; sy < y1; ++sy)
                for (int sx = x0; sx < x1; ++sx) {
                    const juce::Colour c = from.getPixelColour(sx, sy);
                    light += std::max({c.getFloatRed(), c.getFloatGreen(), c.getFloatBlue()});
                }
            light /= float((y1 - y0) * (x1 - x0));
            const bool lit = light > threshold;
            to.setPixelColour(x, y, lit ? juce::Colours::white : juce::Colours::black);
        }
    }
    g.drawImageAt(shown, 0, 0);
}

} // namespace melodee::move

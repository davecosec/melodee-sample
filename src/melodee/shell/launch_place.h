// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#pragma once
#include <algorithm>
#include <cstdint>

// Seq Record while a launch waits for its bar (Launch: Next bar or Pattern end; a new take, shell/seq_layer.cpp): the
// shell already edits the pattern launched, while the old one plays on. The launched pattern starts from its top on
// tick `takeover`, so a hit on tick `heard` before it lands as far before that top as it was played: a position below
// 0, which wrap_tick() and lane_tick() (shell/record_place.h) take round to the pattern's last bars, where its pass
// before would have played it. `num` / `den`: the track's speed (written ticks per played tick, model/pattern.h).
// Plain arithmetic, for host tests.
namespace melodee {

inline int before_launch(uint32_t heard, uint32_t takeover, unsigned num, unsigned den) {
    const uint64_t early = takeover > heard ? takeover - heard : 0;
    return -int(early * num / std::max(den, 1u));
}

} // namespace melodee

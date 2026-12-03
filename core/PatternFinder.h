#pragma once

#include "CycleDeriver.h"

#include <string>
#include <vector>

namespace cadence {

/// A sign that keeps showing up at the same point around her period (§8.10).
struct Pattern {
    std::string sign;
    std::string label;
    int from = 0;   ///< first offset from the period start (0 = the start day)
    int to = 0;     ///< last offset
    int cycles = 0; ///< distinct cycles with the sign inside the window
    int of = 0;     ///< cycles with any sign logged near their start
    std::string words; ///< "1–2 days before your period"
};

/// One row of the sign × day grid: distinct cycles per offset −7 … +5.
struct PatternGridRow {
    std::string sign;
    std::string label;
    std::vector<int> counts;
};

struct PatternReport {
    std::vector<Pattern> list; ///< strongest first
    std::vector<PatternGridRow> grid;
    int tracked = 0;
};

/// §8.10: needs ≥ 3 cycles in the best 3-day window and ≥ 60% of that
/// sign's logs inside it — two coincidences are not a pattern.
PatternReport findPatterns(const CycleLog &log, const std::vector<Cycle> &cycles, Date today);

/// Patterns whose window overlaps the next 3 days, relative to the most
/// likely start. Empty when the period is late: there is nothing to aim at.
std::vector<Pattern> headsUps(const PatternReport &patterns, Date mostLikelyStart,
                              Date today, bool late);

/// "2 days before your period", "on days 1–2 of your period", …
std::string patternWindowWords(int from, int to);

} // namespace cadence

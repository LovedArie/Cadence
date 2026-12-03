#pragma once

#include "Predictor.h"

#include <optional>
#include <string>
#include <vector>

namespace cadence {

/// What she chose to share with one person (§8.13). All off by default.
struct ShareScope {
    bool period = false;  ///< logged period days
    bool predict = false; ///< the next three ranges
    bool phase = false;   ///< today's phase name
    bool fertile = false; ///< possible fertile days
    bool body = false;    ///< pain and body signs, last 7 days
    bool feel = false;    ///< feelings, last 7 days
    bool markers = false; ///< temperatures, LH, mucus, this cycle
};

struct SharedSigns {
    Date day;
    std::vector<std::string> signs;
};

struct SharedSignal {
    Date day;
    std::optional<double> temp;
    LhTest lh = LhTest::None;
    Mucus mucus = Mucus::None;
};

struct SharedRange {
    Date lo;
    Date hi;
};

/// The next start as a range. Deliberately not `PredictedCycle`: that type
/// also carries the fertile estimate, which has its own scope.
struct SharedPrediction {
    Date lo;
    Date mostLikely;
    Date hi;
};

/// Exactly what one Viewer may see. This type has no field for notes, sex,
/// tags, flags or patterns, so they cannot leak by accident: the compiler
/// enforces the "never" row of §8.13.
struct SharedView {
    std::string name;
    Date updated;
    std::vector<std::string> layers;

    std::optional<std::vector<Date>> periodDays;
    bool late = false;
    std::optional<SharedPrediction> next; ///< unset when late or not shared
    int periodLength = 0;
    std::vector<SharedRange> ahead;
    std::optional<Phase> phase;
    std::optional<int> cycleDay; ///< only together with the period scope
    std::optional<SharedRange> fertile;
    std::optional<std::vector<SharedSigns>> body;
    std::optional<std::vector<SharedSigns>> feel;
    std::optional<std::vector<SharedSignal>> markers;
};

/// The only path data takes to a Viewer (Protected Variations). A private
/// day is left out of every layer; predictions still learn from it.
SharedView filterForViewer(const CycleLog &log, const Analysis &analysis,
                           const ShareScope &scope, Date today);

/// Snapshot size after padding to 16 KB steps, so size does not leak scope.
int paddedSnapshotSize(int payloadBytes);

} // namespace cadence

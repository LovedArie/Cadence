#pragma once

#include "CycleDeriver.h"
#include "Stats.h"

#include <optional>
#include <string>
#include <vector>

namespace cadence {

/// "Worth asking a clinician": what was seen, why it can matter, and the
/// published source. Never a diagnosis (ADR-012).
struct HealthFlag {
    std::string id; ///< freq, reg, long, heavy, between, absent
    std::string title;
    std::string saw;
    std::string why;
    std::string source;
};

struct FlagInput {
    const CycleLog &log;
    const std::vector<Cycle> &cycles;
    const std::vector<Date> &between;
    const WeightedStats &stats;
    std::optional<Date> currentStart;
    Date today;
};

/// §8.11: the rules table. Flags she hid are left out until the hide ends.
std::vector<HealthFlag> evaluateFlags(const FlagInput &in);

} // namespace cadence

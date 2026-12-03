#pragma once

#include "CycleLog.h"
#include "Date.h"

#include <optional>
#include <vector>

namespace cadence {

enum class Marker { None, Temperature, Lh, Mucus };
enum class Confidence { Estimate, Possible, Likely, Confirmed };

/// One detected ovulation inside a cycle (§8.9).
struct Ovulation {
    int day = 0; ///< cycle day (the period start is day 1)
    Marker marker = Marker::None;
    Confidence confidence = Confidence::Estimate;
    Date on; ///< the date of the reading that settled it
};

struct Period {
    Date start;
    Date end;
    int length = 0;
    /// From her set-up answer, not from logged days.
    bool isVirtual = false;
};

/// Derived, never stored (§8.1). The last cycle is open: no `next`.
struct Cycle {
    int index = 0;
    Date start;
    std::optional<Date> next;
    std::optional<int> length;
    Period period;
    bool suspect = false;  ///< looks like a missed log (§8.8.2)
    bool missed = false;   ///< she confirmed she missed logging a period
    bool excluded = false; ///< she excluded it, or confirmed a missed log
    bool usable = false;   ///< completed and fit for learning
    std::optional<Ovulation> ovulation;
};

struct Derivation {
    std::vector<Cycle> cycles;
    /// Bleeding under 18 days after a start that she has not classified yet.
    std::vector<Date> pending;
    /// Bleeding she marked "between periods".
    std::vector<Date> between;
};

/// §8.8.1 and §8.8.2: day records up to `today` → periods, cycles and
/// suspected gaps. Markers are not resolved here (see OvulationDetector).
Derivation deriveCycles(const CycleLog &log, Date today);

/// §8.8.2: marks `suspect`, `missed`, `excluded` and `usable` on every
/// cycle. Called by deriveCycles; exposed for tests.
void detectGaps(std::vector<Cycle> &cycles, const CycleLog &log);

/// The logged days inside `cycle`, up to `today` for the open cycle.
std::vector<std::pair<Date, const DayRecord *>> cycleDays(const CycleLog &log,
                                                          const Cycle &cycle, Date today);

} // namespace cadence

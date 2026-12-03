#pragma once

#include "CycleDeriver.h"
#include "FlagRules.h"
#include "PatternFinder.h"
#include "Stats.h"

#include <optional>
#include <vector>

namespace cadence {

enum class Method { History, Temperature, Lh };
enum class Phase { Menstrual, Follicular, Ovulatory, Luteal, WithdrawalBleed, OnBirthControl };
enum class Learning { Learning, GettingThere, Learned };
enum class ChanceLevel { Lower, Medium, Higher, AfterOvulation };

/// One cycle's part in the prediction: the numbers behind it (UC-04).
struct UsedCycle {
    Date start;
    int length = 0;
    double weight = 0;
};

/// A predicted period start as a range, with that cycle's own fertile estimate.
struct PredictedCycle {
    Date lo;
    Date mostLikely;
    Date hi;
    Date ovulation;         ///< estimated ovulation date in that cycle
    double ovulationSd = 0; ///< its spread, in days
    Date fertileFrom;
    Date fertileTo;
};

/// Where ovulation falls in the current cycle, as cycle days.
struct OvulationEstimate {
    int lo = 0;
    int mid = 0;
    int hi = 0;
    Marker marker = Marker::None;
    Confidence confidence = Confidence::Estimate;
    std::optional<int> mucusDay;
};

/// One backtested prediction: would the real start have been inside the range?
struct TrackRow {
    Date start;
    int length = 0;
    int lo = 0;
    int hi = 0;
    bool hit = false;
};

struct FertilityToday {
    ChanceLevel level = ChanceLevel::Lower;
    bool inWindow = false;
    bool mucusSign = false;
    double window = 0;
    double pregnancy = 0;
};

/// Everything derived from the log for one "today".
struct Analysis {
    Date today;
    std::vector<Cycle> cycles;
    std::vector<Date> pending;
    std::vector<Date> between;

    WeightedStats stats;
    std::vector<UsedCycle> used; ///< newest first
    double luteal = 0;
    double lutealSd = 0;
    int lutealCount = 0;
    int periodLength = 0;

    /// No period logged yet: everything below is unset.
    bool empty = true;

    int current = -1; ///< index of the open cycle in `cycles`
    int cycleDay = 0;
    PredictedCycle next;
    Method method = Method::History;
    OvulationEstimate ovulation;
    Date ovulationDate;
    double ovulationSd = 0;
    Date fertileFrom;
    Date fertileTo;
    std::vector<PredictedCycle> ahead;
    bool late = false;
    std::vector<TrackRow> track; ///< at most the last 6
    Phase phase = Phase::Follicular;
    int atlasDay = 1;
    std::optional<FertilityToday> fertility;
    Learning learning = Learning::Learning;

    PatternReport patterns;
    std::vector<Pattern> headsUps;
    std::vector<HealthFlag> flags;

    const Cycle &currentCycle() const { return cycles[static_cast<std::size_t>(current)]; }
};

/// The whole pipeline (arc42 §6 R1): derive → gaps → markers → predict →
/// track record → flags → patterns. Pure: same log and today, same result.
Analysis analyze(const CycleLog &log, Date today);

/// §8.8.8 for any date in this cycle or the cycles ahead. Empty when
/// fertility is off, the period is late, or the date is before this cycle.
std::optional<Chance> chanceOnDate(const CycleLog &log, const Analysis &a, Date date);

struct ChanceDay {
    Date date;
    int cycleDay = 0;
    Chance chance;
};
enum class WhichCycle { This, Next };

/// UC-22: every day of this cycle or the next, with both percentages.
std::vector<ChanceDay> chanceSeries(const CycleLog &log, const Analysis &a, WhichCycle which);

} // namespace cadence

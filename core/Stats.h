#pragma once

#include "Date.h"

#include <string>
#include <vector>

namespace cadence {

/// Rounds half up (2.5 → 3, −2.5 → −2), like the prototype's Math.round.
/// std::round rounds half away from zero; using it would move a range by
/// a day on negative halves and break the golden fixture.
int roundHalfUp(double x);

/// 0 for an empty list.
double median(std::vector<int> values);

/// Standard normal CDF (Abramowitz & Stegun 7.1.26, error < 1.5e-7).
double normalCdf(double z);

struct WeightedStats {
    double mean = 0;
    double sd = 0;
    int n = 0;
    std::vector<double> weights; ///< one per value, newest first
};

/// §8.8.3: decayed mean and spread of `values` (newest first), pulled
/// toward the prior (`priorMean`, `priorSd`) which counts as one value.
WeightedStats weightedStats(const std::vector<int> &values, double priorMean, double priorSd);

/// §8.8.8: two answers for one date.
struct Chance {
    double window = 0;    ///< chance the date is one of her fertile days
    double pregnancy = 0; ///< chance one act of unprotected sex leads to pregnancy
};

/// Chance on `date`, with ovulation expected on `ovulation` and spread
/// `sd` days. `sd == 0` means ovulation is known (temperature-confirmed).
Chance chanceAt(Date date, Date ovulation, double sd);

/// Whole percent; "under 1%" below 1. No day has zero chance (ADR-008).
std::string percentText(double fraction);

} // namespace cadence

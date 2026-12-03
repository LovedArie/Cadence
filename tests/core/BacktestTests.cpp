// The iteration plan's backtest: a long synthetic history with known
// variability. Checks calibration (Q9), gap detection on unlogged
// periods (R-05) and recompute speed (Q8).
#include "catch.hpp"

#include "TestSupport.h"
#include "core/Rules.h"

#include <algorithm>
#include <chrono>
#include <cmath>

using namespace cadence;
using namespace cadence::test;

namespace {

struct Synthetic {
    CycleLog log;
    std::vector<Date> realStarts;
    std::vector<Date> skipped; ///< periods she "forgot" to log
    Date end;
};

/// `cycles` cycles with length ~ N(mean, sd), each period logged unless
/// skipped with probability `skipChance`.
Synthetic synthesize(Random &rng, int cycles, double mean, double sd, double skipChance)
{
    Synthetic out;
    out.log = blankLog();
    Date s = Date::fromYmd(2016, 1, 4);
    for (int i = 0; i < cycles; ++i) {
        out.realStarts.push_back(s);
        const bool skip = i > 2 && i < cycles - 1 && rng.next() < skipChance;
        if (skip)
            out.skipped.push_back(s);
        else
            addPeriod(out.log, s, rng.between(3, 6));
        const int length = std::max(21, roundHalfUp(mean + sd * rng.normal()));
        s += length;
    }
    out.end = s - 3;
    return out;
}

} // namespace

TEST_CASE("backtest: about 80% of real starts fall inside the predicted range (Q9)")
{
    Random rng(20261203);
    int hits = 0, total = 0;
    for (int user = 0; user < 300; ++user) {
        // Each user has her own usual length and her own variability.
        const double mean = 25 + rng.next() * 10;
        const double sd = 1.0 + rng.next() * 3.0;
        const Synthetic syn = synthesize(rng, 16, mean, sd, 0.0);
        for (const TrackRow &row : analyze(syn.log, syn.end).track) {
            ++total;
            hits += row.hit ? 1 : 0;
        }
    }
    const double coverage = static_cast<double>(hits) / total;
    INFO("coverage " << coverage << " over " << total << " predictions");
    CHECK(total == 300 * 6);
    CHECK(coverage >= 0.75);
    CHECK(coverage <= 0.90);
}

TEST_CASE("backtest: ten irregular years, every unlogged period is caught as a gap (R-05)")
{
    Random rng(5);
    const Synthetic syn = synthesize(rng, 125, 29.5, 3.0, 0.06);
    REQUIRE(syn.skipped.size() >= 3);
    const Analysis a = analyze(syn.log, syn.end);

    int suspects = 0, caught = 0;
    for (const Cycle &c : a.cycles) {
        if (!c.suspect)
            continue;
        ++suspects;
        const bool holdsSkipped = std::any_of(syn.skipped.begin(), syn.skipped.end(),
                                              [&c](Date d) { return d > c.start && d < *c.next; });
        if (holdsSkipped)
            ++caught;
    }
    CHECK(caught == suspects); // no false alarms
    CHECK(caught >= static_cast<int>(syn.skipped.size()) - 1); // back-to-back skips share one gap
    // The prediction is not dragged up by the doubled cycles.
    CHECK(a.stats.mean == Approx(29.5).margin(1.5));
}

TEST_CASE("recompute over ten years of logs stays fast (Q8)")
{
    Random rng(11);
    Synthetic syn = synthesize(rng, 125, 29.5, 3.0, 0.0);
    for (Date d = syn.realStarts.front(); d <= syn.end; d += 1) {
        DayRecord r = syn.log.at(d);
        r.temp = 36.3 + rng.next() * 0.5;
        if (rng.next() < 0.3)
            r.pain = {"cramps"};
        syn.log.upsert(d, r);
    }
    REQUIRE(syn.log.days().size() > 3600);

    const auto t0 = std::chrono::steady_clock::now();
    const int runs = 5;
    for (int i = 0; i < runs; ++i)
        analyze(syn.log, syn.end);
    const auto ms = std::chrono::duration<double, std::milli>(
                        std::chrono::steady_clock::now() - t0).count() / runs;
    INFO("analyze: " << ms << " ms");
    // Q8 asks 50 ms on a mid-range phone. CI runners are noisy and debug
    // builds are slow, so this guards only against an accidental O(n²).
    CHECK(ms < 250.0);
}

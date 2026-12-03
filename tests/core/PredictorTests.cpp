// §8.8.3–§8.8.8: ranges, luteal learning, phase, chance.
#include "catch.hpp"

#include "TestSupport.h"
#include "core/Rules.h"

using namespace cadence;
using namespace cadence::test;

TEST_CASE("rounding matches the prototype: halves go up")
{
    CHECK(roundHalfUp(2.5) == 3);
    CHECK(roundHalfUp(-2.5) == -2);
    CHECK(roundHalfUp(2.4999) == 2);
    CHECK(roundHalfUp(-0.5) == 0);
}

TEST_CASE("nothing logged: an empty analysis, no crash")
{
    const Analysis a = analyze(blankLog(), kToday);
    CHECK(a.empty);
    CHECK(a.stats.n == 0);
    CHECK(a.stats.mean == Approx(rules::kPriorMean));
    CHECK(a.periodLength == 5);
    CHECK(a.flags.empty());
}

TEST_CASE("no history: prior 29 with a wide but honest range")
{
    CycleLog log = blankLog();
    addPeriod(log, kToday - 5, 5);
    const Analysis a = analyze(log, kToday);
    REQUIRE_FALSE(a.empty);
    CHECK(a.next.mostLikely == kToday - 5 + 29);
    CHECK(a.next.lo == kToday - 5 + 24); // 29 − 1.28 × 4 = 23.9
    CHECK(a.next.hi == kToday - 5 + 34);
    CHECK(a.learning == Learning::Learning);
    CHECK(a.cycleDay == 6);
}

TEST_CASE("her stated cycle length is the prior, with a tighter spread")
{
    CycleLog log = blankLog();
    log.setup.cycleLength = 32;
    addPeriod(log, kToday - 5, 5);
    const Analysis a = analyze(log, kToday);
    CHECK(a.next.mostLikely == kToday - 5 + 32);
    CHECK(a.next.hi - a.next.lo == 6); // 32 ∓ 1.28 × 2.5 → 29 … 35
}

TEST_CASE("weighted mean: newer cycles count more, the prior counts as one")
{
    const WeightedStats s = weightedStats({30, 26}, 29, 4);
    // (1·30 + 0.85·26 + 1·29) / (1 + 0.85 + 1)
    CHECK(s.mean == Approx((30 + 0.85 * 26 + 29) / 2.85));
    CHECK(s.n == 2);
    CHECK(s.weights[1] == Approx(0.85));
    // Identical cycles and a matching prior still leave the minimum spread.
    CHECK(weightedStats({28, 28, 28, 28, 28, 28, 28, 28}, 28, 0).sd == Approx(1.0));
}

TEST_CASE("only the last 12 usable cycles are used")
{
    CycleLog log = blankLog();
    Date s = kToday - 10 - 28 * 15;
    for (int i = 0; i < 16; ++i) {
        addPeriod(log, s, 4);
        s += 28;
    }
    const Analysis a = analyze(log, kToday);
    CHECK(a.stats.n == 12);
    CHECK(a.used.size() == 12);
    CHECK(a.used.front().start > a.used.back().start); // newest first
    CHECK(a.learning == Learning::Learned);
}

TEST_CASE("a confirmed ovulation narrows the range, and luteal length is learned")
{
    CycleLog log = blankLog();
    Date s = kToday - 19 - 30 * 5;
    for (int i = 0; i < 6; ++i) {
        addPeriod(log, s, 5);
        s += 30;
    }
    const Date start = kToday - 19;
    const Analysis before = analyze(log, kToday);
    CHECK(before.method == Method::History);

    for (int cd = 3; cd <= 20; ++cd) { // shift on cycle day 17
        DayRecord r = log.at(start + (cd - 1));
        r.temp = cd >= 17 ? 36.75 : 36.30;
        log.upsert(start + (cd - 1), r);
    }
    const Analysis after = analyze(log, kToday);
    CHECK(after.method == Method::Temperature);
    CHECK(after.ovulation.mid == 16);
    CHECK(after.next.hi - after.next.lo < before.next.hi - before.next.lo);
    CHECK(after.next.mostLikely == start + 16 + 12); // ovulation day + round(12.4)
    CHECK(after.ovulationSd == 0.0);
    CHECK(after.fertileTo == start + 15); // stops at ovulation
    REQUIRE(after.fertility);
    CHECK(after.fertility->level == ChanceLevel::AfterOvulation);
    CHECK(after.phase == Phase::Luteal);

    // When the next period comes, that cycle's luteal length joins her history.
    addPeriod(log, start + 30, 4);
    const Analysis learned = analyze(log, start + 33);
    CHECK(learned.lutealCount == 1);
    CHECK(learned.luteal == Approx((14 + 12.4) / 2)); // 30 − 16 = 14
}

TEST_CASE("late: past the range with no period")
{
    CycleLog log = blankLog();
    addPeriod(log, kToday - 40, 5);
    const Analysis a = analyze(log, kToday);
    CHECK(a.late);
    CHECK_FALSE(a.fertility); // no fertility estimate without a start to anchor it
    CHECK(a.headsUps.empty());
    CHECK(a.ahead.size() == 2);
    CHECK(a.ahead[0].mostLikely == kToday + 1 + 29);
}

TEST_CASE("three cycles are shown ahead, each wider than the last")
{
    CycleLog log = blankLog();
    Date s = kToday - 10 - 29 * 4;
    for (int len : {29, 31, 27, 30}) {
        addPeriod(log, s, 5);
        s += len;
    }
    addPeriod(log, s, 5);
    const Analysis a = analyze(log, kToday);
    REQUIRE(a.ahead.size() == 2);
    const int w0 = a.next.hi - a.next.lo;
    const int w1 = a.ahead[0].hi - a.ahead[0].lo;
    const int w2 = a.ahead[1].hi - a.ahead[1].lo;
    CHECK(w1 >= w0);
    CHECK(w2 >= w1);
    CHECK(a.ahead[0].mostLikely > a.next.mostLikely);
}

TEST_CASE("track record: needs three earlier cycles, shows at most six")
{
    CycleLog log = blankLog();
    Date s = kToday - 10 - 29 * 3;
    for (int i = 0; i < 4; ++i) {
        addPeriod(log, s, 5);
        s += 29;
    }
    CHECK(analyze(log, kToday).track.empty()); // 3 completed cycles: nothing to backtest

    CycleLog longer = blankLog();
    s = kToday - 10 - 29 * 12;
    for (int i = 0; i < 13; ++i) {
        addPeriod(longer, s, 5);
        s += 29;
    }
    const Analysis a = analyze(longer, kToday);
    REQUIRE(a.track.size() == 6);
    for (const TrackRow &row : a.track) {
        CHECK(row.hit);
        CHECK(row.length == 29);
    }
}

TEST_CASE("phase follows the cycle day")
{
    CycleLog log = blankLog();
    const Date start = kToday - 40;
    addPeriod(log, start, 5);
    // Prior only: mean 29, luteal 12 → ovulation estimate on day 17.
    CHECK(analyze(log, start + 1).phase == Phase::Menstrual);
    CHECK(analyze(log, start + 9).phase == Phase::Follicular);  // day 10
    CHECK(analyze(log, start + 14).phase == Phase::Follicular); // day 15
    CHECK(analyze(log, start + 15).phase == Phase::Ovulatory);  // day 16
    CHECK(analyze(log, start + 17).phase == Phase::Ovulatory);  // day 18
    CHECK(analyze(log, start + 18).phase == Phase::Luteal);     // day 19
}

TEST_CASE("atlas day: the first half stretches, the second half holds")
{
    CycleLog log = blankLog();
    log.setup.cycleLength = 35;
    const Date start = kToday - 60;
    addPeriod(log, start, 5);
    // Expected length 35, luteal 12 → ovulation day 23 maps to atlas day 14.
    CHECK(analyze(log, start + 22).atlasDay == 14);
    CHECK(analyze(log, start + 34).atlasDay == 28);
    CHECK(analyze(log, start).atlasDay == 1);
    for (int cd = 1; cd <= 60; ++cd) {
        const int day = analyze(log, start + (cd - 1)).atlasDay;
        CHECK(day >= 1);
        CHECK(day <= 28);
    }
}

TEST_CASE("birth-control mode: no fertility, markers ignored, phases hidden")
{
    CycleLog log = blankLog();
    log.setup.mode = Mode::Hbc;
    addPeriod(log, kToday - 15, 4);
    DayRecord r;
    r.lh = LhTest::Positive;
    log.upsert(kToday - 3, r);
    const Analysis a = analyze(log, kToday);
    CHECK_FALSE(a.fertility);
    CHECK(a.method == Method::History);
    CHECK(a.phase == Phase::OnBirthControl);
    CHECK(chanceSeries(log, a, WhichCycle::This).empty());
    CHECK_FALSE(chanceOnDate(log, a, kToday));
}

TEST_CASE("chance: peaks near ovulation, never shown as 0%, capped at 33%")
{
    const Date ov = kToday + 14;
    const auto at = [&](int d) { return chanceAt(kToday + d, ov, 2.4); };
    CHECK(at(12).pregnancy > at(5).pregnancy);
    CHECK(at(12).pregnancy > at(20).pregnancy);
    for (int d = -10; d <= 30; ++d) {
        CHECK(at(d).pregnancy <= 0.33 + 1e-9);
        CHECK(at(d).window <= 1 + 1e-9);
    }
    CHECK(percentText(0) == "under 1%");
    CHECK(percentText(0.004) == "under 1%");
    CHECK(percentText(0.126) == "13%");

    const Chance known = chanceAt(ov - 1, ov, 0); // ovulation known: the day before = 31%
    CHECK(known.pregnancy == Approx(0.31));
    CHECK(known.window == Approx(1.0));
    CHECK(chanceAt(ov + 1, ov, 0).pregnancy == 0.0); // the UI still prints "under 1%"
}

TEST_CASE("chance words follow the number")
{
    CycleLog log = blankLog();
    Date s = kToday - 28 * 6;
    for (int i = 0; i < 6; ++i) {
        addPeriod(log, s, 5);
        s += 28;
    }
    for (int back = 0; back < 27; ++back) {
        const Analysis a = analyze(log, s - 28 + back);
        if (!a.fertility)
            continue;
        const double p = a.fertility->pregnancy;
        const ChanceLevel want = p < rules::kChanceLower ? ChanceLevel::Lower
                                 : p < rules::kChanceMedium ? ChanceLevel::Medium
                                                            : ChanceLevel::Higher;
        CHECK(a.fertility->level == want);
    }
}

TEST_CASE("day-by-day series covers the cycle, matches today, peaks in the fertile days")
{
    CycleLog log = blankLog();
    Date s = kToday - 11 - 29 * 6;
    for (int i = 0; i < 7; ++i) {
        addPeriod(log, s, 5);
        s += 29;
    }
    const Analysis a = analyze(log, kToday);
    const std::vector<ChanceDay> series = chanceSeries(log, a, WhichCycle::This);
    REQUIRE_FALSE(series.empty());
    CHECK(series.front().date == a.currentCycle().start);
    CHECK(series.back().date == a.next.mostLikely - 1);
    const ChanceDay *peak = &series.front();
    for (const ChanceDay &d : series) {
        if (d.date == kToday) {
            CHECK(d.chance.pregnancy == Approx(a.fertility->pregnancy));
            CHECK(d.chance.window == Approx(a.fertility->window));
        }
        if (d.chance.pregnancy > peak->chance.pregnancy)
            peak = &d;
    }
    CHECK(peak->date >= a.fertileFrom);
    CHECK(peak->date <= a.fertileTo);
    CHECK(chanceSeries(log, a, WhichCycle::Next).size() > 20);
}

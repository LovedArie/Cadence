// §8.9 markers at their boundaries.
#include "catch.hpp"

#include "TestSupport.h"

using namespace cadence;
using namespace cadence::test;

namespace {

void setTemp(CycleLog &log, Date day, double temp)
{
    DayRecord r = log.at(day);
    r.temp = temp;
    log.upsert(day, r);
}

/// Six low readings (coverline 36.33), then three high ones.
CycleLog temperatureCycle(double third)
{
    CycleLog log = blankLog();
    addPeriod(log, kToday - 20, 4);
    const double lows[] = {36.30, 36.32, 36.28, 36.31, 36.30, 36.33};
    for (int i = 0; i < 6; ++i)
        setTemp(log, kToday - 14 + i, lows[i]);
    setTemp(log, kToday - 8, 36.45);
    setTemp(log, kToday - 7, 36.46);
    setTemp(log, kToday - 6, third);
    return log;
}

} // namespace

TEST_CASE("three-over-six: the third high reading must be at least 0.2 C above the coverline")
{
    Analysis a = analyze(temperatureCycle(36.53), kToday);
    REQUIRE(a.currentCycle().ovulation);
    CHECK(a.currentCycle().ovulation->marker == Marker::Temperature);
    CHECK(a.currentCycle().ovulation->confidence == Confidence::Confirmed);
    // Ovulation = the day before the first high reading.
    CHECK(a.currentCycle().ovulation->day == (kToday - 8) - (kToday - 20));
    CHECK(a.method == Method::Temperature);

    a = analyze(temperatureCycle(36.52), kToday); // 0.19 above, no fourth reading
    CHECK_FALSE(a.currentCycle().ovulation);
    CHECK(a.method == Method::History);
}

TEST_CASE("three-over-six: a fourth reading above the coverline also confirms")
{
    CycleLog log = temperatureCycle(36.52);
    setTemp(log, kToday - 5, 36.40);
    const Analysis a = analyze(log, kToday);
    REQUIRE(a.currentCycle().ovulation);
    CHECK(a.currentCycle().ovulation->marker == Marker::Temperature);
    CHECK(a.currentCycle().ovulation->on == kToday - 5);
}

TEST_CASE("a disturbed reading is ignored")
{
    CycleLog log = temperatureCycle(36.53);
    DayRecord r = log.at(kToday - 7);
    r.tempOff = true;
    log.upsert(kToday - 7, r);
    CHECK_FALSE(analyze(log, kToday).currentCycle().ovulation);
}

TEST_CASE("the six low readings must fit in ten days")
{
    CycleLog log = blankLog();
    addPeriod(log, kToday - 30, 4);
    const double lows[] = {36.30, 36.32, 36.28, 36.31, 36.30, 36.33};
    for (int i = 0; i < 6; ++i)
        setTemp(log, kToday - 25 + i * 2, lows[i]); // spread over 11 days
    setTemp(log, kToday - 8, 36.60);
    setTemp(log, kToday - 7, 36.61);
    setTemp(log, kToday - 6, 36.62);
    CHECK_FALSE(analyze(log, kToday).currentCycle().ovulation);
}

TEST_CASE("LH positive: ovulation the next day, labelled likely")
{
    CycleLog log = blankLog();
    addPeriod(log, kToday - 15, 4);
    DayRecord r;
    r.lh = LhTest::Positive;
    log.upsert(kToday - 3, r);
    const Analysis a = analyze(log, kToday);
    REQUIRE(a.currentCycle().ovulation);
    CHECK(a.currentCycle().ovulation->marker == Marker::Lh);
    CHECK(a.currentCycle().ovulation->confidence == Confidence::Likely);
    CHECK(a.currentCycle().ovulation->day == (kToday - 3) - (kToday - 15) + 2);
    CHECK(a.method == Method::Lh);
}

TEST_CASE("temperature beats LH")
{
    CycleLog log = temperatureCycle(36.53);
    DayRecord r = log.at(kToday - 12);
    r.lh = LhTest::Positive;
    log.upsert(kToday - 12, r);
    CHECK(analyze(log, kToday).currentCycle().ovulation->marker == Marker::Temperature);
}

TEST_CASE("mucus peak is only 'possible' and never moves the prediction")
{
    CycleLog log = blankLog();
    addPeriod(log, kToday - 16, 4);
    const Analysis before = analyze(log, kToday);

    const Mucus days[] = {Mucus::Creamy, Mucus::Watery, Mucus::EggWhite, Mucus::Sticky};
    for (int i = 0; i < 4; ++i) {
        DayRecord r;
        r.mucus = days[i];
        log.upsert(kToday - 6 + i, r);
    }
    const Analysis after = analyze(log, kToday);
    REQUIRE(after.currentCycle().ovulation);
    CHECK(after.currentCycle().ovulation->marker == Marker::Mucus);
    CHECK(after.currentCycle().ovulation->confidence == Confidence::Possible);
    CHECK(after.currentCycle().ovulation->on == kToday - 4); // the last egg-white day
    CHECK(after.method == Method::History);
    CHECK(after.next.lo == before.next.lo);
    CHECK(after.next.hi == before.next.hi);
    REQUIRE(after.ovulation.mucusDay);
}

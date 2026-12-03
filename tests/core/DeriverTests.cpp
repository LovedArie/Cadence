// §8.8.1 and §8.8.2 at their boundaries. Twin of the prototype's
// engine.test.js: the same cases must hold in both.
#include "catch.hpp"

#include "TestSupport.h"
#include "core/CycleDeriver.h"

using namespace cadence;
using namespace cadence::test;

TEST_CASE("spotting never starts a period")
{
    CycleLog log = blankLog();
    DayRecord r;
    r.flow = Flow::Spotting;
    log.upsert(kToday - 3, r);
    CHECK(deriveCycles(log, kToday).cycles.empty());
}

TEST_CASE("a new period needs 7 dry days before it")
{
    CycleLog log = blankLog();
    addPeriod(log, kToday - 40, 5);
    addPeriod(log, kToday - 30, 1); // 5 days after the period ended
    CHECK(deriveCycles(log, kToday).cycles.size() == 1);

    CycleLog later = blankLog();
    addPeriod(later, kToday - 60, 5);
    addPeriod(later, kToday - 30, 1); // a full cycle later
    CHECK(deriveCycles(later, kToday).cycles.size() == 2);
}

TEST_CASE("under 18 days: Cadence asks instead of guessing")
{
    CycleLog log = blankLog();
    addPeriod(log, kToday - 40, 4);
    addPeriod(log, kToday - 25, 2); // 15 days after the start, 11 dry days
    Derivation d = deriveCycles(log, kToday);
    CHECK(d.cycles.size() == 1);
    REQUIRE(d.pending.size() == 1);
    CHECK(d.pending[0] == kToday - 25);

    DayRecord r = log.at(kToday - 25);
    r.startsPeriod = StartAnswer::NewPeriod;
    log.upsert(kToday - 25, r);
    d = deriveCycles(log, kToday);
    CHECK(d.cycles.size() == 2);
    CHECK(d.pending.empty());

    r.startsPeriod = StartAnswer::BetweenPeriods;
    log.upsert(kToday - 25, r);
    d = deriveCycles(log, kToday);
    CHECK(d.cycles.size() == 1);
    REQUIRE(d.between.size() == 1);
    CHECK(d.between[0] == kToday - 25);
}

TEST_CASE("exactly 18 days after the last start is a new period")
{
    CycleLog log = blankLog();
    addPeriod(log, kToday - 40, 4);
    addPeriod(log, kToday - 22, 3);
    const Derivation d = deriveCycles(log, kToday);
    REQUIRE(d.cycles.size() == 2);
    CHECK(*d.cycles[0].length == 18);
}

TEST_CASE("a period runs through a one-day gap, and its length is counted")
{
    CycleLog log = blankLog();
    addPeriod(log, kToday - 30, 3);
    addPeriod(log, kToday - 26, 2); // one dry day in between
    const Derivation d = deriveCycles(log, kToday);
    REQUIRE(d.cycles.size() == 1);
    CHECK(d.cycles[0].period.length == 6);
    CHECK_FALSE(d.cycles[0].length); // the last cycle is open
}

TEST_CASE("days after today are ignored")
{
    CycleLog log = blankLog();
    addPeriod(log, kToday + 2, 4);
    CHECK(deriveCycles(log, kToday).cycles.empty());
}

TEST_CASE("the set-up answer acts as a start until she logs one")
{
    CycleLog log = blankLog();
    log.setup.lastStart = kToday - 10;
    log.setup.periodLength = 4;
    Derivation d = deriveCycles(log, kToday);
    REQUIRE(d.cycles.size() == 1);
    CHECK(d.cycles[0].period.isVirtual);
    CHECK(d.cycles[0].period.length == 4);

    addPeriod(log, kToday - 10, 5); // she logs the same period for real
    d = deriveCycles(log, kToday);
    REQUIRE(d.cycles.size() == 1);
    CHECK_FALSE(d.cycles[0].period.isVirtual);
}

TEST_CASE("gap detection: a cycle twice as long as the others is suspect until she answers")
{
    CycleLog log = blankLog();
    Date s = kToday - 5 - 29 * 6;
    std::vector<Date> starts;
    for (int i = 0; i < 7; ++i) {
        starts.push_back(s);
        if (i != 3)
            addPeriod(log, s, 5); // she forgot to log the fourth period
        s += 29;
    }
    Derivation d = deriveCycles(log, kToday);
    const Cycle *gap = nullptr;
    for (const Cycle &c : d.cycles) {
        if (c.length && *c.length == 58)
            gap = &c;
    }
    REQUIRE(gap);
    CHECK(gap->suspect);
    CHECK_FALSE(gap->usable);
    const Date gapStart = gap->start;

    log.gapAnswers[gapStart] = GapAnswer::Real; // "it really was that long"
    d = deriveCycles(log, kToday);
    CHECK(d.cycles[2].usable);
    CHECK_FALSE(d.cycles[2].suspect);

    log.gapAnswers[gapStart] = GapAnswer::Missed;
    d = deriveCycles(log, kToday);
    CHECK_FALSE(d.cycles[2].usable);
    CHECK(d.cycles[2].excluded);
}

TEST_CASE("gap detection: 45 days is fine, and long cycles in a long-cycle history are fine")
{
    CycleLog log = blankLog();
    Date s = kToday - 300;
    for (int len : {28, 28, 45, 28, 28}) {
        addPeriod(log, s, 4);
        s += len;
    }
    addPeriod(log, s, 4);
    for (const Cycle &c : deriveCycles(log, kToday).cycles)
        CHECK_FALSE(c.suspect); // 45 is not > 45

    CycleLog slow = blankLog();
    s = kToday - 320;
    for (int len : {44, 50, 46, 48}) {
        addPeriod(slow, s, 4);
        s += len;
    }
    addPeriod(slow, s, 4);
    for (const Cycle &c : deriveCycles(slow, kToday).cycles)
        CHECK_FALSE(c.suspect); // over 45, but not 1.6 × her median
}

TEST_CASE("an excluded cycle is not usable")
{
    CycleLog log = blankLog();
    addPeriod(log, kToday - 70, 4);
    addPeriod(log, kToday - 40, 4);
    addPeriod(log, kToday - 10, 4);
    log.excluded.insert(kToday - 70);
    const Derivation d = deriveCycles(log, kToday);
    REQUIRE(d.cycles.size() == 3);
    CHECK_FALSE(d.cycles[0].usable);
    CHECK(d.cycles[1].usable);
    CHECK_FALSE(d.cycles[2].usable); // open
}

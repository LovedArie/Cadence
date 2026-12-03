// §8.13 and quality scenario Q10: random logs × random scopes — no private
// day and nothing outside the chosen scope ever reaches a Viewer.
#include "catch.hpp"

#include "TestSupport.h"
#include "core/Rules.h"
#include "core/ShareFilter.h"

#include <set>

using namespace cadence;
using namespace cadence::test;

namespace {

CycleLog randomLog(Random &rng, std::set<Date> &privateDays)
{
    CycleLog log = blankLog();
    log.setup.name = "Maya";
    Date s = kToday - 200;
    while (s < kToday) {
        const Flow flows[] = {Flow::Light, Flow::Medium, Flow::Heavy};
        addPeriod(log, s, rng.between(3, 6), flows[rng.between(0, 2)]);
        s += rng.between(24, 35);
    }
    for (Date d = kToday - 200; d <= kToday; d += 1) {
        if (rng.next() >= 0.3)
            continue;
        DayRecord r = log.at(d);
        if (rng.next() < 0.5)
            r.pain = {kPainSigns[rng.between(0, 3)].id};
        if (rng.next() < 0.5)
            r.feel = {kFeelSigns[rng.between(0, 8)].id};
        if (rng.next() < 0.3)
            r.body = {kBodySigns[rng.between(0, 5)].id};
        if (rng.next() < 0.3)
            r.temp = 36.2 + rng.next() * 0.6;
        if (rng.next() < 0.2)
            r.lh = rng.next() < 0.5 ? LhTest::Positive : LhTest::Negative;
        if (rng.next() < 0.2)
            r.mucus = Mucus::Creamy;
        if (rng.next() < 0.2)
            r.note = "NOTE";
        if (rng.next() < 0.2)
            r.sex = true;
        if (rng.next() < 0.25) {
            r.isPrivate = true;
            privateDays.insert(d);
        }
        log.upsert(d, r);
    }
    return log;
}

} // namespace

TEST_CASE("ShareFilter: private days never reach a Viewer (Q10, 10,000 cases)")
{
    Random rng(7);
    for (int run = 0; run < 10000; ++run) {
        std::set<Date> privateDays;
        const CycleLog log = randomLog(rng, privateDays);
        const Analysis a = analyze(log, kToday);
        ShareScope scope;
        scope.period = rng.next() < 0.6;
        scope.predict = rng.next() < 0.6;
        scope.phase = rng.next() < 0.6;
        scope.fertile = rng.next() < 0.6;
        scope.body = rng.next() < 0.6;
        scope.feel = rng.next() < 0.6;
        scope.markers = rng.next() < 0.6;
        const SharedView v = filterForViewer(log, a, scope, kToday);

        std::vector<Date> dated;
        if (v.periodDays)
            dated.insert(dated.end(), v.periodDays->begin(), v.periodDays->end());
        if (v.body)
            for (const SharedSigns &s : *v.body)
                dated.push_back(s.day);
        if (v.feel)
            for (const SharedSigns &s : *v.feel)
                dated.push_back(s.day);
        if (v.markers)
            for (const SharedSignal &s : *v.markers)
                dated.push_back(s.day);
        bool leaked = false;
        for (Date d : dated)
            leaked = leaked || privateDays.count(d) > 0;
        REQUIRE_FALSE(leaked);

        // Nothing outside the scope she chose.
        REQUIRE(v.periodDays.has_value() == scope.period);
        REQUIRE(v.body.has_value() == scope.body);
        REQUIRE(v.feel.has_value() == scope.feel);
        REQUIRE(v.markers.has_value() == scope.markers);
        REQUIRE(v.phase.has_value() == scope.phase);
        if (!scope.predict) {
            REQUIRE_FALSE(v.next);
            REQUIRE(v.ahead.empty());
        }
        if (!scope.fertile)
            REQUIRE_FALSE(v.fertile);
        // Phase alone must not reveal the cycle day.
        if (!scope.period)
            REQUIRE_FALSE(v.cycleDay);
    }
}

TEST_CASE("ShareFilter: nothing is shared by default")
{
    CycleLog log = blankLog();
    addPeriod(log, kToday - 10, 5);
    const SharedView v = filterForViewer(log, analyze(log, kToday), ShareScope{}, kToday);
    CHECK(v.layers.empty());
    CHECK_FALSE(v.periodDays);
    CHECK_FALSE(v.next);
    CHECK_FALSE(v.phase);
    CHECK_FALSE(v.fertile);
    CHECK(v.updated == kToday); // a date, never a time of day
}

TEST_CASE("ShareFilter: body signs cover the last seven days only")
{
    CycleLog log = blankLog();
    addPeriod(log, kToday - 20, 5);
    for (int back : {0, 6, 7}) {
        DayRecord r;
        r.pain = {"cramps"};
        r.note = "private thought";
        log.upsert(kToday - back, r);
    }
    ShareScope scope;
    scope.body = true;
    const SharedView v = filterForViewer(log, analyze(log, kToday), scope, kToday);
    REQUIRE(v.body);
    REQUIRE(v.body->size() == 2);
    CHECK(v.body->front().day == kToday - 6);
}

TEST_CASE("ShareFilter: fertile days are hidden in birth-control mode and when she turned them off")
{
    CycleLog log = blankLog();
    addPeriod(log, kToday - 10, 5);
    ShareScope scope;
    scope.fertile = true;
    CHECK(filterForViewer(log, analyze(log, kToday), scope, kToday).fertile);
    log.settings.showFertility = false;
    CHECK_FALSE(filterForViewer(log, analyze(log, kToday), scope, kToday).fertile);
    log.settings.showFertility = true;
    log.setup.mode = Mode::Hbc;
    CHECK_FALSE(filterForViewer(log, analyze(log, kToday), scope, kToday).fertile);
}

TEST_CASE("snapshots are padded to 16 KB steps")
{
    CHECK(paddedSnapshotSize(7) == 16384);
    CHECK(paddedSnapshotSize(16383) == 16384);
    CHECK(paddedSnapshotSize(16384) == 32768);
}

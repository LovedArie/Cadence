// §8.10 patterns and §8.11 health flags at their boundaries.
#include "catch.hpp"

#include "TestSupport.h"

#include <algorithm>

using namespace cadence;
using namespace cadence::test;

namespace {

bool hasFlag(const Analysis &a, const std::string &id)
{
    return std::any_of(a.flags.begin(), a.flags.end(),
                       [&id](const HealthFlag &f) { return f.id == id; });
}

/// Six periods `length` days apart, the last one starting 5 days ago.
CycleLog evenCycles(int length, int periodLength = 5)
{
    CycleLog log = blankLog();
    Date s = kToday - 5 - 5 * length;
    for (int i = 0; i < 6; ++i) {
        addPeriod(log, s, periodLength);
        s += length;
    }
    return log;
}

void addSign(CycleLog &log, Date day, const std::string &sign)
{
    DayRecord r = log.at(day);
    r.pain.push_back(sign);
    log.upsert(day, r);
}

} // namespace

TEST_CASE("FIGO cycle length: 38 is fine, two cycles of 39 raise a flag")
{
    CHECK_FALSE(hasFlag(analyze(evenCycles(38), kToday), "freq"));
    CHECK(hasFlag(analyze(evenCycles(39), kToday), "freq"));
    CHECK_FALSE(hasFlag(analyze(evenCycles(24), kToday), "freq"));
    CHECK(hasFlag(analyze(evenCycles(23), kToday), "freq"));
}

TEST_CASE("FIGO period length: 8 days fine, 9 days flagged")
{
    const auto make = [](int periodLength) {
        CycleLog log = blankLog();
        addPeriod(log, kToday - 60, 5);
        addPeriod(log, kToday - 30, periodLength);
        addPeriod(log, kToday - 1, 1);
        return analyze(log, kToday);
    };
    CHECK_FALSE(hasFlag(make(8), "long"));
    CHECK(hasFlag(make(9), "long"));
}

TEST_CASE("FIGO regularity: 9 days apart is fine, 10 is flagged")
{
    const auto make = [](int longest) {
        CycleLog log = blankLog();
        Date s = kToday - 200;
        for (int len : {26, longest, 26, 27, 26}) {
            addPeriod(log, s, 4);
            s += len;
        }
        addPeriod(log, s, 4);
        return analyze(log, s + 6);
    };
    CHECK_FALSE(hasFlag(make(35), "reg"));
    CHECK(hasFlag(make(36), "reg"));
}

TEST_CASE("heavy flow: two soaked days in one period, or one in two of the last three")
{
    const auto soak = [](CycleLog &log, Date day) {
        DayRecord r = log.at(day);
        r.soak = true;
        log.upsert(day, r);
    };
    CycleLog one = evenCycles(29);
    soak(one, kToday - 5);
    CHECK_FALSE(hasFlag(analyze(one, kToday), "heavy"));

    CycleLog twoDays = one;
    soak(twoDays, kToday - 4);
    CHECK(hasFlag(analyze(twoDays, kToday), "heavy"));

    CycleLog twoPeriods = one;
    soak(twoPeriods, kToday - 5 - 29);
    CHECK(hasFlag(analyze(twoPeriods, kToday), "heavy"));
}

TEST_CASE("bleeding between periods: two of the last three cycles")
{
    CycleLog log = evenCycles(29);
    const auto mark = [&log](Date day) {
        DayRecord r;
        r.flow = Flow::Light;
        r.startsPeriod = StartAnswer::BetweenPeriods;
        log.upsert(day, r);
    };
    mark(kToday - 5 - 29 + 14);
    CHECK_FALSE(hasFlag(analyze(log, kToday), "between"));
    mark(kToday - 5 - 58 + 14);
    const Analysis a = analyze(log, kToday);
    CHECK(hasFlag(a, "between"));
    CHECK(a.cycles.size() == 6); // the marked days split no cycle
}

TEST_CASE("no period: three usual cycles for a regular history")
{
    CycleLog log = blankLog();
    Date s = kToday - 400;
    for (int i = 0; i < 6; ++i) {
        addPeriod(log, s, 5);
        s += 30;
    }
    const Date last = s - 30;
    CHECK_FALSE(hasFlag(analyze(log, last + 89), "absent"));
    CHECK(hasFlag(analyze(log, last + 90), "absent"));
}

TEST_CASE("birth-control mode switches the cycle-length flags off")
{
    CycleLog log = evenCycles(39);
    log.setup.mode = Mode::Hbc;
    const Analysis a = analyze(log, kToday + 200);
    CHECK_FALSE(hasFlag(a, "freq"));
    CHECK_FALSE(hasFlag(a, "reg"));
    CHECK_FALSE(hasFlag(a, "absent"));
}

TEST_CASE("a hidden flag stays away until the hide ends")
{
    CycleLog log = evenCycles(39);
    log.hiddenFlags["freq"] = kToday + 30;
    CHECK_FALSE(hasFlag(analyze(log, kToday), "freq"));
    CHECK_FALSE(hasFlag(analyze(log, kToday + 29), "freq"));
    log.hiddenFlags["freq"] = kToday;
    CHECK(hasFlag(analyze(log, kToday), "freq"));
}

TEST_CASE("flag wording never diagnoses (ADR-012)")
{
    CycleLog log = evenCycles(39, 9);
    for (const HealthFlag &f : analyze(log, kToday + 200).flags) {
        for (const std::string &text : {f.title, f.saw, f.why}) {
            CHECK(text.find("abnormal") == std::string::npos);
            CHECK(text.find("You have") == std::string::npos);
            CHECK(text.find("irregular") == std::string::npos);
        }
        CHECK_FALSE(f.source.empty());
    }
}

TEST_CASE("patterns: three cycles make one, two do not")
{
    CycleLog log = evenCycles(29);
    const Date last = kToday - 5;
    addSign(log, last - 2, "headache");
    addSign(log, last - 29 - 2, "headache");
    CHECK(analyze(log, kToday).patterns.list.empty());

    addSign(log, last - 58 - 1, "headache");
    const Analysis a = analyze(log, kToday);
    REQUIRE(a.patterns.list.size() == 1);
    const Pattern &p = a.patterns.list[0];
    CHECK(p.sign == "headache");
    CHECK(p.label == "Headache");
    CHECK(p.cycles == 3);
    CHECK(p.from == -2);
    CHECK(p.to == -1);
    CHECK(p.words == "1\xE2\x80\x93" "2 days before your period");
}

TEST_CASE("patterns: scattered logs are not a pattern")
{
    CycleLog log = evenCycles(29);
    const Date last = kToday - 5;
    // Three cycles in one window, but most logs are elsewhere: 3 of 7 < 60%.
    for (int i = 0; i < 3; ++i)
        addSign(log, last - 29 * i - 2, "headache");
    for (int off : {-9, 5, -6, 7})
        addSign(log, last - 29 * 3 + off, "headache");
    CHECK(analyze(log, kToday).patterns.list.empty());
}

TEST_CASE("pattern words")
{
    CHECK(patternWindowWords(-1, -1) == "1 day before your period");
    CHECK(patternWindowWords(-3, -3) == "3 days before your period");
    CHECK(patternWindowWords(0, 0) == "on day 1 of your period");
    CHECK(patternWindowWords(0, 1) == "on days 1\xE2\x80\x93" "2 of your period");
    CHECK(patternWindowWords(-1, 1) == "around the day your period starts");
}

TEST_CASE("heads-up: only when the window is within the next three days")
{
    CycleLog log = evenCycles(29);
    const Date last = kToday - 5;
    for (int i = 0; i < 4; ++i)
        addSign(log, last - 29 * i - 2, "headache");
    // Next start is most likely last + 29; the headache window is 2 days before.
    CHECK(analyze(log, last + 20).headsUps.empty());
    const Analysis near = analyze(log, last + 25);
    REQUIRE(near.headsUps.size() == 1);
    CHECK(near.headsUps[0].sign == "headache");
}

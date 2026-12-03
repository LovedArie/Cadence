// The golden fixture (arc42 §8.5, iteration plan E1): the C++ core must
// produce the same values as the prototype's engine.js from the same log —
// to the day.
#include "catch.hpp"

#include "AppTestSupport.h"
#include "core/ShareFilter.h"

#include <QJsonArray>

#include <algorithm>
#include <cmath>

using namespace cadence;
using namespace cadence::test;

namespace {

std::string key(const QJsonValue &v) { return v.toString().toStdString(); }

std::string markerName(Marker m)
{
    switch (m) {
    case Marker::Temperature: return "temp";
    case Marker::Lh: return "lh";
    case Marker::Mucus: return "mucus";
    case Marker::None: break;
    }
    return "";
}

double round3(double x) { return std::round(x * 1000.0) / 1000.0; }

} // namespace

TEST_CASE("golden fixture: the fixture itself loads")
{
    const Fixture f = loadFixture();
    REQUIRE(f.today == Date::fromYmd(2026, 12, 3));
    REQUIRE(f.log.days().size() > 150);
    REQUIRE(f.log.setup.name == "Maya");
    REQUIRE_FALSE(f.expected.isEmpty());
}

TEST_CASE("golden fixture: cycles match the prototype")
{
    const Fixture f = loadFixture();
    const Analysis a = analyze(f.log, f.today);
    const QJsonArray want = f.expected.value(QLatin1String("cycles")).toArray();
    REQUIRE(a.cycles.size() == static_cast<std::size_t>(want.size()));
    for (qsizetype i = 0; i < want.size(); ++i) {
        const QJsonObject w = want.at(i).toObject();
        const Cycle &c = a.cycles[static_cast<std::size_t>(i)];
        INFO("cycle " << i << " starting " << c.start.key());
        CHECK(c.start.key() == key(w.value(QLatin1String("start"))));
        if (w.value(QLatin1String("len")).isNull())
            CHECK_FALSE(c.length);
        else
            CHECK(c.length.value_or(-1) == w.value(QLatin1String("len")).toInt());
        CHECK(c.period.length == w.value(QLatin1String("periodLen")).toInt());
        CHECK(c.usable == w.value(QLatin1String("usable")).toBool());
        CHECK(c.suspect == w.value(QLatin1String("suspect")).toBool());
        const QJsonValue ov = w.value(QLatin1String("ovulation"));
        if (ov.isNull()) {
            // The prototype's fixture lists only what its resolver found.
            CHECK_FALSE(c.ovulation);
        } else {
            REQUIRE(c.ovulation);
            CHECK(c.ovulation->day == ov.toObject().value(QLatin1String("day")).toInt());
            CHECK(markerName(c.ovulation->marker) == key(ov.toObject().value(QLatin1String("marker"))));
        }
    }
}

TEST_CASE("golden fixture: the prediction matches the prototype to the day")
{
    const Fixture f = loadFixture();
    const Analysis a = analyze(f.log, f.today);
    const QJsonObject &e = f.expected;

    CHECK(round3(a.stats.mean) == e.value(QLatin1String("mean")).toDouble());
    CHECK(round3(a.stats.sd) == e.value(QLatin1String("sd")).toDouble());
    CHECK(round3(a.luteal) == e.value(QLatin1String("luteal")).toDouble());
    CHECK(a.periodLength == e.value(QLatin1String("periodLen")).toInt());

    const QJsonObject next = e.value(QLatin1String("next")).toObject();
    CHECK(a.next.lo.key() == key(next.value(QLatin1String("lo"))));
    CHECK(a.next.mostLikely.key() == key(next.value(QLatin1String("ml"))));
    CHECK(a.next.hi.key() == key(next.value(QLatin1String("hi"))));

    const QJsonObject fertile = e.value(QLatin1String("fertile")).toObject();
    CHECK(a.fertileFrom.key() == key(fertile.value(QLatin1String("from"))));
    CHECK(a.fertileTo.key() == key(fertile.value(QLatin1String("to"))));

    CHECK(e.value(QLatin1String("phase")).toString() == QLatin1String("follicular"));
    CHECK(a.phase == Phase::Follicular);
    CHECK(a.atlasDay == e.value(QLatin1String("atlasDay")).toInt());

    const QJsonObject chance = e.value(QLatin1String("chanceToday")).toObject();
    REQUIRE(a.fertility);
    CHECK(round3(a.fertility->window) == chance.value(QLatin1String("win")).toDouble());
    CHECK(round3(a.fertility->pregnancy) == chance.value(QLatin1String("preg")).toDouble());
    CHECK(chance.value(QLatin1String("level")).toString() == QLatin1String("medium"));
    CHECK(a.fertility->level == ChanceLevel::Medium);
}

TEST_CASE("golden fixture: track record, patterns and flags match the prototype")
{
    const Fixture f = loadFixture();
    const Analysis a = analyze(f.log, f.today);

    const QJsonArray track = f.expected.value(QLatin1String("track")).toArray();
    REQUIRE(a.track.size() == static_cast<std::size_t>(track.size()));
    for (qsizetype i = 0; i < track.size(); ++i) {
        const QJsonObject w = track.at(i).toObject();
        const TrackRow &row = a.track[static_cast<std::size_t>(i)];
        CHECK(row.length == w.value(QLatin1String("len")).toInt());
        CHECK(row.lo == w.value(QLatin1String("lo")).toInt());
        CHECK(row.hi == w.value(QLatin1String("hi")).toInt());
        CHECK(row.hit == w.value(QLatin1String("hit")).toBool());
    }

    // Order between patterns with the same count is not part of the rule
    // (the prototype's order follows JavaScript key order), so compare by sign.
    const QJsonArray patterns = f.expected.value(QLatin1String("patterns")).toArray();
    REQUIRE(a.patterns.list.size() == static_cast<std::size_t>(patterns.size()));
    for (const QJsonValue &v : patterns) {
        const QJsonObject w = v.toObject();
        const std::string sign = key(w.value(QLatin1String("sign")));
        const auto it = std::find_if(a.patterns.list.begin(), a.patterns.list.end(),
                                     [&sign](const Pattern &p) { return p.sign == sign; });
        INFO("pattern " << sign);
        REQUIRE(it != a.patterns.list.end());
        CHECK(it->from == w.value(QLatin1String("a")).toInt());
        CHECK(it->to == w.value(QLatin1String("b")).toInt());
        CHECK(it->cycles == w.value(QLatin1String("cycles")).toInt());
    }
    for (std::size_t i = 1; i < a.patterns.list.size(); ++i)
        CHECK(a.patterns.list[i - 1].cycles >= a.patterns.list[i].cycles);

    const QJsonArray flags = f.expected.value(QLatin1String("flags")).toArray();
    REQUIRE(a.flags.size() == static_cast<std::size_t>(flags.size()));
    for (qsizetype i = 0; i < flags.size(); ++i)
        CHECK(a.flags[static_cast<std::size_t>(i)].id == key(flags.at(i)));
}

TEST_CASE("sample data: the 58-day cycle is a suspected gap until she answers")
{
    Fixture f = loadFixture();
    Analysis a = analyze(f.log, f.today);
    const auto gap = std::find_if(a.cycles.begin(), a.cycles.end(),
                                  [](const Cycle &c) { return c.length && *c.length == 58; });
    REQUIRE(gap != a.cycles.end());
    CHECK(gap->suspect);
    CHECK_FALSE(gap->usable);
    f.log.gapAnswers[gap->start] = GapAnswer::Real;
    a = analyze(f.log, f.today);
    CHECK(std::any_of(a.cycles.begin(), a.cycles.end(),
                      [](const Cycle &c) { return c.length && *c.length == 58 && c.usable; }));
}

TEST_CASE("sample data: birth-control mode hides fertility and keeps length flags off")
{
    Fixture f = loadFixture();
    f.log.setup.mode = Mode::Hbc;
    const Analysis a = analyze(f.log, f.today);
    CHECK_FALSE(a.fertility);
    CHECK(a.method == Method::History);
    for (const HealthFlag &flag : a.flags) {
        CHECK(flag.id != "freq");
        CHECK(flag.id != "reg");
        CHECK(flag.id != "absent");
    }
    CHECK(chanceSeries(f.log, a, WhichCycle::This).empty());
}

TEST_CASE("sample data: the private day and the notes never reach a Viewer")
{
    const Fixture f = loadFixture();
    const Analysis a = analyze(f.log, f.today);
    ShareScope everything;
    everything.period = everything.predict = everything.phase = everything.fertile = true;
    everything.body = everything.feel = everything.markers = true;

    // Move "today" through the whole log so every day falls in a shared window once.
    int privateDays = 0;
    for (const auto &[date, record] : f.log.days())
        privateDays += record.isPrivate ? 1 : 0;
    REQUIRE(privateDays >= 1);
    for (Date day = f.today - 120; day <= f.today; day += 1) {
        const Analysis then = analyze(f.log, day);
        const SharedView v = filterForViewer(f.log, then, everything, day);
        const auto isPrivate = [&f](Date d) {
            const DayRecord *r = f.log.find(d);
            return r && r->isPrivate;
        };
        for (Date d : v.periodDays.value_or(std::vector<Date>{}))
            REQUIRE_FALSE(isPrivate(d));
        for (const SharedSigns &s : v.body.value_or(std::vector<SharedSigns>{}))
            REQUIRE_FALSE(isPrivate(s.day));
        for (const SharedSigns &s : v.feel.value_or(std::vector<SharedSigns>{}))
            REQUIRE_FALSE(isPrivate(s.day));
        for (const SharedSignal &s : v.markers.value_or(std::vector<SharedSignal>{}))
            REQUIRE_FALSE(isPrivate(s.day));
    }
    CHECK(filterForViewer(f.log, a, everything, f.today).name == "Maya");
}

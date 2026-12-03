// The view models' wording and state against the honesty rules (arc42
// §8.7): ranges not dates, chance not certainty, never 0%.
#include "catch.hpp"

#include "AppTestSupport.h"
#include "services/AtlasLibrary.h"
#include "services/CycleService.h"
#include "vm/CalendarModel.h"
#include "vm/InsightsVM.h"
#include "vm/LearnVM.h"
#include "vm/LogVM.h"
#include "vm/SettingsVM.h"
#include "vm/TodayVM.h"

#include <QRegularExpression>

using namespace cadence;
using namespace cadence::test;

namespace {

const Date kToday = Date::fromYmd(2026, 12, 3);

AtlasLibrary sourceAtlas()
{
    AtlasLibrary::Paths paths;
    paths.dataDir = sourcePath("data/atlas/data");
    paths.cadenceGlossary = sourcePath("data/cadence-glossary.json");
    paths.sources = sourcePath("data/atlas/SOURCES.md");
    return AtlasLibrary(paths);
}

struct App {
    App() : atlas(sourceAtlas()), today(&service, &atlas), calendar(&service), log(&service),
            insights(&service), learn(&service, &atlas), settings(&service)
    {
        service.setToday(kToday);
    }
    void sample() { REQUIRE(service.loadSample(sourcePath("tests/fixtures/maya.json"))); }

    CycleService service;
    AtlasLibrary atlas;
    TodayVM today;
    CalendarModel calendar;
    LogVM log;
    InsightsVM insights;
    LearnVM learn;
    SettingsVM settings;
};

int countCells(const CalendarModel &m, int role)
{
    int n = 0;
    for (int i = 0; i < m.rowCount(); ++i) {
        const QVariant v = m.data(m.index(i), role);
        n += (v.userType() == QMetaType::Bool ? v.toBool() : v.toInt() > 0) ? 1 : 0;
    }
    return n;
}

} // namespace

TEST_CASE("first run asks for set-up; an empty log shows no numbers")
{
    App app;
    CHECK(app.today.needsSetup());
    CHECK(app.today.empty());
    CHECK(app.today.nextTitle().isEmpty());
    CHECK_FALSE(app.today.chanceShown());
    CHECK_FALSE(app.insights.hasData());
    CHECK_FALSE(app.learn.forYouShown());

    app.settings.completeSetup(QStringLiteral(" Maya "), app.settings.daysAgoKey(10), 30, 4, false);
    CHECK_FALSE(app.today.needsSetup());
    CHECK(app.settings.name() == QLatin1String("Maya"));
    CHECK_FALSE(app.today.empty()); // her set-up answer starts the first cycle
    CHECK(app.today.cycleDay() == 11);
    CHECK(app.today.nextDetail().contains(QStringLiteral("still learning")));
}

TEST_CASE("two taps log a period day (Q7)")
{
    App app;
    app.settings.completeSetup({}, {}, 0, 5, false);
    // Tap 1 opened the app on Today; tap 2 is the chip.
    app.today.setTodayFlow(3);
    CHECK(app.today.todayFlow() == 3);
    CHECK(app.today.cycleDay() == 1);
    CHECK(app.today.phaseLabel() == QLatin1String("Menstrual phase"));
    CHECK(app.today.nextTitle().startsWith(QStringLiteral("Next period likely ")));

    app.today.setTodayFlow(4);
    app.today.setTodaySoak(true);
    CHECK(app.today.todaySoak());
    app.today.setTodayFlow(2); // no longer heavy: the soak answer goes with it
    CHECK_FALSE(app.today.todaySoak());
    app.today.setTodayFlow(0);
    CHECK(app.today.empty());
    CHECK(app.service.log().days().empty()); // an empty day is not stored
}

TEST_CASE("Today on the sample data: a range, never a single date")
{
    App app;
    app.sample();
    CHECK(app.today.cycleDay() == 12);
    CHECK(app.today.nextTitle() == QStringLiteral("Next period likely Dec 19 – Dec 25"));
    CHECK(app.today.nextDetail().startsWith(QStringLiteral("Most likely Tue, Dec 22 · learned from 8 cycles")));
    CHECK(app.today.nextDetail().endsWith(QStringLiteral("4 of last 5 inside the range")));
    CHECK(app.today.phaseKey() == QLatin1String("follicular"));

    CHECK(app.today.chanceShown());
    CHECK(app.today.pregnancyText() == QLatin1String("10%"));
    CHECK(app.today.fertileDayText() == QLatin1String("57%"));
    CHECK(app.today.chanceLevel() == QLatin1String("Medium chance"));
    CHECK(app.today.chanceNote().contains(QStringLiteral("Nov 30 – Dec 11")));

    const QVariantList ring = app.today.ringDays();
    REQUIRE(ring.size() == 33); // through the last day the period may start
    CHECK(ring.at(0).toMap().value(QStringLiteral("kind")).toString() == QLatin1String("bleed"));
    CHECK(ring.at(11).toMap().value(QStringLiteral("today")).toBool());
    CHECK(ring.at(11).toMap().value(QStringLiteral("kind")).toString() == QLatin1String("fertile"));
    CHECK(ring.at(30).toMap().value(QStringLiteral("kind")).toString() == QLatin1String("range"));

    CHECK_FALSE(app.today.atlasNote().isEmpty());
    CHECK(app.today.atlasDayText().contains(QStringLiteral("day 12 is shown as day 10")));
    REQUIRE(app.today.flags().size() == 1);
    CHECK(app.today.flags().first().toMap().value(QStringLiteral("id")).toString() == QLatin1String("heavy"));
    app.today.hideFlag(QStringLiteral("heavy"));
    CHECK(app.today.flags().isEmpty());
}

TEST_CASE("the gap question appears, and either answer settles it")
{
    App app;
    app.sample();
    REQUIRE(app.today.hasGapQuestion());
    CHECK(app.today.gapText().contains(QStringLiteral("58 days")));
    app.today.answerGap(QStringLiteral("miss"));
    CHECK_FALSE(app.today.hasGapQuestion());
    CHECK(app.service.analysis().stats.n == 8); // still left out

    App other;
    other.sample();
    other.today.answerGap(QStringLiteral("real"));
    CHECK_FALSE(other.today.hasGapQuestion());
    CHECK(other.service.analysis().stats.n == 9); // now it counts
}

TEST_CASE("bleeding soon after a start is asked about, not guessed")
{
    App app;
    app.settings.completeSetup({}, {}, 0, 5, false);
    DayRecord r;
    r.flow = Flow::Medium;
    for (int back : {20, 19, 18})
        app.service.upsertDay(kToday - back, r);
    app.today.setTodayFlow(2); // 20 days after the start? no: 20 ≥ 18 is a new period
    CHECK_FALSE(app.today.hasPending());
    app.today.setTodayFlow(0);

    app.service.upsertDay(kToday - 5, r); // 15 days after the start
    REQUIRE(app.today.hasPending());
    CHECK(app.today.pendingText().contains(QStringLiteral("only 15 days after")));
    app.log.open(app.settings.daysAgoKey(5));
    CHECK(app.log.askStart());
    app.today.answerPending(false);
    CHECK_FALSE(app.today.hasPending());
    CHECK(app.service.analysis().cycles.size() == 1);
    CHECK(app.log.startAnswer() == 2);
    app.log.setStartAnswer(1);
    CHECK(app.service.analysis().cycles.size() == 2);
}

TEST_CASE("birth-control mode hides phases, fertility and markers")
{
    App app;
    app.sample();
    app.settings.setBirthControl(true);
    CHECK(app.today.birthControl());
    CHECK_FALSE(app.today.chanceShown());
    CHECK_FALSE(app.today.bodyShown());
    CHECK(app.today.phaseKey().isEmpty());
    CHECK(app.today.nextTitle().startsWith(QStringLiteral("Next bleed likely")));
    CHECK(app.today.ovulationIndex() == -1);
    CHECK_FALSE(app.log.markersShown());
    CHECK(app.log.chanceText().isEmpty());
    CHECK_FALSE(app.insights.chanceShown());
    CHECK_FALSE(app.learn.forYouShown());
    CHECK(countCells(app.calendar, CalendarModel::FertileRole) == 0);
    CHECK(countCells(app.calendar, CalendarModel::OvulationRole) == 0);
    for (const QVariant &f : app.insights.facts())
        CHECK_FALSE(f.toMap().value(QStringLiteral("label")).toString().contains(QStringLiteral("Ovulation")));
}

TEST_CASE("calendar: 42 cells with the month's layers")
{
    App app;
    app.sample();
    CHECK(app.calendar.rowCount() == 42);
    CHECK(app.calendar.title() == QLocale().toString(QDate(2026, 12, 1), QStringLiteral("MMMM yyyy")));
    CHECK(app.calendar.weekdayNames().size() == 7);
    CHECK(app.calendar.showsToday());
    CHECK(countCells(app.calendar, CalendarModel::TodayRole) == 1);
    CHECK(countCells(app.calendar, CalendarModel::InMonthRole) == 31);
    CHECK(countCells(app.calendar, CalendarModel::RangeRole) >= 7);   // Dec 19–25
    CHECK(countCells(app.calendar, CalendarModel::LikelyRole) >= 5);  // from Dec 22
    CHECK(countCells(app.calendar, CalendarModel::FertileRole) >= 12);
    CHECK(countCells(app.calendar, CalendarModel::OvulationRole) == 1);

    for (int i = 0; i < 42; ++i) {
        const QModelIndex cell = app.calendar.index(i);
        const QString spoken = app.calendar.data(cell, CalendarModel::SpokenRole).toString();
        CHECK_FALSE(spoken.isEmpty()); // every cell reads as words (§8.14)
        // A logged period day is never also drawn as a prediction.
        if (app.calendar.data(cell, CalendarModel::FutureRole).toBool())
            CHECK(app.calendar.data(cell, CalendarModel::FlowRole).toInt() == 0);
    }

    app.calendar.previousMonth();
    CHECK_FALSE(app.calendar.showsToday());
    CHECK(countCells(app.calendar, CalendarModel::FlowRole) >= 5); // November's period
    CHECK(countCells(app.calendar, CalendarModel::OvulationRole) >= 1);
    for (int i = 0; i < 13; ++i)
        app.calendar.nextMonth(); // across a year boundary
    CHECK(app.calendar.title() == QLocale().toString(QDate(2027, 12, 1), QStringLiteral("MMMM yyyy")));
    app.calendar.goToToday();
    CHECK(app.calendar.showsToday());

    app.settings.setShowPredictions(false);
    CHECK(countCells(app.calendar, CalendarModel::RangeRole) == 0);
}

TEST_CASE("log sheet: every field saves at once, and typos are refused")
{
    App app;
    app.settings.completeSetup({}, {}, 0, 5, false);
    app.log.open(QStringLiteral("2026-12-01"));
    CHECK(app.log.dateKey() == QLatin1String("2026-12-01"));
    CHECK_FALSE(app.log.isFuture());

    app.log.setFlow(4);
    app.log.setSoak(true);
    app.log.toggleSign(QStringLiteral("pain"), QStringLiteral("cramps"));
    app.log.toggleSign(QStringLiteral("feel"), QStringLiteral("calm"));
    app.log.toggleSign(QStringLiteral("body"), QStringLiteral("tired"));
    app.log.toggleSign(QStringLiteral("body"), QStringLiteral("tired")); // off again
    app.log.setMucus(5);
    app.log.setLh(2);
    app.log.setSex(true);
    app.log.setNote(QStringLiteral("a note"));
    app.log.setPrivate(true);
    CHECK(app.log.setTemp(QStringLiteral("36,45"))); // comma decimal accepted

    const DayRecord r = app.service.log().at(Date::fromYmd(2026, 12, 1));
    CHECK(r.flow == Flow::Heavy);
    CHECK(r.soak);
    CHECK(r.pain == std::vector<std::string>{"cramps"});
    CHECK(r.feel == std::vector<std::string>{"calm"});
    CHECK(r.body.empty());
    CHECK(r.mucus == Mucus::EggWhite);
    CHECK(r.lh == LhTest::Positive);
    CHECK(r.sex);
    CHECK(r.note == "a note");
    CHECK(r.isPrivate);
    CHECK(r.temp.value_or(0) == Approx(36.45));
    CHECK(app.log.signs() == QStringList({QStringLiteral("cramps"), QStringLiteral("calm")}));
    CHECK(app.log.tempText() == QLatin1String("36.45"));

    // §8.3: outside 35.00–38.50 °C is a typo; the old value stays.
    for (const char *bad : {"34.99", "38.51", "98.6", "abc"}) {
        CHECK_FALSE(app.log.setTemp(QLatin1String(bad)));
        CHECK_FALSE(app.log.tempError().isEmpty());
        CHECK(app.log.tempText() == QLatin1String("36.45"));
    }
    CHECK(app.log.setTemp(QStringLiteral("35")));
    CHECK(app.log.setTemp(QStringLiteral("38.5")));
    CHECK(app.log.tempError().isEmpty());
    CHECK(app.log.setTemp(QString()));
    CHECK(app.log.tempText().isEmpty());

    app.log.clearDay();
    CHECK(app.service.log().days().empty());

    app.log.open(QStringLiteral("2026-12-25"));
    CHECK(app.log.isFuture());
    app.log.open(QStringLiteral("nonsense")); // ignored
    CHECK(app.log.dateKey() == QLatin1String("2026-12-25"));
}

TEST_CASE("insights: the numbers behind the prediction (UC-04)")
{
    App app;
    app.sample();
    REQUIRE(app.insights.hasData());
    const QVariantList facts = app.insights.facts();
    REQUIRE(facts.size() == 4);
    CHECK(facts.at(0).toMap().value(QStringLiteral("value")).toString() == QLatin1String("29.9 days"));
    CHECK(facts.at(1).toMap().value(QStringLiteral("value")).toString() == QStringLiteral("± 2.2 days"));
    CHECK(facts.at(2).toMap().value(QStringLiteral("value")).toString() == QLatin1String("12.6 days"));
    CHECK(facts.at(3).toMap().value(QStringLiteral("value")).toString() == QLatin1String("5 days"));

    const QVariantList used = app.insights.usedCycles();
    REQUIRE(used.size() == 8);
    CHECK(used.first().toMap().value(QStringLiteral("weight")).toInt() == 100);
    CHECK(used.at(1).toMap().value(QStringLiteral("weight")).toInt() == 85);
    CHECK(app.insights.trackSummary().startsWith(QStringLiteral("4 of your last 5 periods")));
    CHECK(app.insights.trackRows().size() == 5);
    CHECK(app.insights.patterns().size() == 5);
    CHECK(app.insights.cycles().size() == 10);
    CHECK(app.insights.cycles().first().toMap().value(QStringLiteral("open")).toBool());

    // Leaving a cycle out changes what the prediction learned from.
    const QString newest = used.first().toMap().value(QStringLiteral("startText")).toString();
    const QVariantMap lastDone = app.insights.cycles().at(1).toMap();
    CHECK(lastDone.value(QStringLiteral("startText")).toString() == newest);
    app.insights.setExcluded(lastDone.value(QStringLiteral("startKey")).toString(), true);
    CHECK(app.insights.usedCycles().size() == 7);
    CHECK(app.insights.cycles().at(1).toMap().value(QStringLiteral("excluded")).toBool());
}

TEST_CASE("fertile days, day by day (UC-22): no day is shown as 0%")
{
    App app;
    app.sample();
    REQUIRE(app.insights.chanceShown());
    const QVariantList days = app.insights.chanceDays();
    REQUIRE(days.size() == 30);
    int todays = 0;
    const QRegularExpression zero(QStringLiteral("^0\\s*%$"));
    for (const QVariant &d : days) {
        const QVariantMap m = d.toMap();
        todays += m.value(QStringLiteral("today")).toBool() ? 1 : 0;
        CHECK_FALSE(zero.match(m.value(QStringLiteral("pregnancy")).toString()).hasMatch());
        CHECK_FALSE(zero.match(m.value(QStringLiteral("fertileDay")).toString()).hasMatch());
        CHECK(m.value(QStringLiteral("bar")).toDouble() <= 1.0);
    }
    CHECK(todays == 1);
    app.insights.setNextCycle(true);
    CHECK(app.insights.chanceDays().size() > 20);
    CHECK(app.insights.chanceDays().first().toMap().value(QStringLiteral("cycleDay")).toInt() == 1);

    app.settings.setShowFertility(false);
    CHECK_FALSE(app.insights.chanceShown());
    CHECK(app.insights.chanceDays().isEmpty());
    CHECK_FALSE(app.today.chanceShown());
}

TEST_CASE("learn: every schematic number carries its badge")
{
    App app;
    app.sample();
    REQUIRE(app.learn.forYouShown());
    CHECK(app.learn.phaseLabel() == QLatin1String("Follicular phase"));
    CHECK_FALSE(app.learn.dayNote().isEmpty());
    CHECK_FALSE(app.learn.phaseBody().isEmpty());
    CHECK_FALSE(app.learn.phaseMind().isEmpty());
    int schematic = 0;
    for (const QVariant &f : app.learn.dayFacts()) {
        const QVariantMap m = f.toMap();
        CHECK_FALSE(m.value(QStringLiteral("badge")).toString().isEmpty());
        schematic += m.value(QStringLiteral("badge")).toString() == QLatin1String("Schematic") ? 1 : 0;
    }
    CHECK(schematic == 3); // lining, temperature, hormone curves
    CHECK(app.learn.sections().size() == 8);
    CHECK(app.learn.sectionRows(QStringLiteral("anatomy")).size() > 50);

    app.learn.setQuery(QStringLiteral("luteal"));
    CHECK(app.learn.glossary().size() < 230);
    CHECK(app.learn.glossary().size() >= 1);
    CHECK_FALSE(app.learn.define(QStringLiteral("pregnancy chance")).isEmpty());
}

TEST_CASE("learn: every drawing has its words, and the curves are complete")
{
    App app;
    CHECK(app.learn.atlasDay() == 0); // nothing mapped: no drawing, no caption
    CHECK(app.learn.ovaryCaption().isEmpty());
    CHECK(app.learn.hormoneCaption().isEmpty());

    app.sample();
    const int day = app.learn.atlasDay();
    CHECK(day >= 1);
    CHECK(day <= 28);
    CHECK(app.learn.liningMm() > 0);
    // The caption is also what a screen reader says: never empty (§8.14).
    CHECK(app.learn.ovaryCaption().startsWith(QLatin1String("Ovary: ")));
    CHECK(app.learn.liningCaption().contains(QLatin1String(" mm")));
    CHECK(app.learn.mucusCaption().startsWith(QLatin1String("Cervical mucus: ")));
    // Schematic curves must say what they are not (PROVENANCE.md).
    CHECK(app.learn.hormoneCaption().contains(QLatin1String("not blood levels")));

    const QVariantMap series = app.learn.hormoneSeries();
    CHECK(series.size() == 4);
    for (const QVariant &curve : series) {
        const QVariantList values = curve.toList();
        REQUIRE(values.size() == 28);
        for (const QVariant &v : values) {
            CHECK(v.toDouble() >= 0);
            CHECK(v.toDouble() <= 100);
        }
    }
    CHECK(app.atlas.series(QStringLiteral("no_such_curve")).isEmpty());
}

TEST_CASE("wording: nothing a view model says breaks the honesty rules (Q4)")
{
    const QRegularExpression forbidden(
        QStringLiteral("\\bsafe\\b|can[’']?t get pregnant|cannot get pregnant|infertile|\\babnormal\\b|\\b0%"),
        QRegularExpression::CaseInsensitiveOption);
    // Walk the sample cycle day by day, in both modes, and read every string.
    for (bool hbc : {false, true}) {
        App app;
        app.sample();
        app.settings.setBirthControl(hbc);
        for (int ahead = 0; ahead < 45; ++ahead) {
            app.service.setToday(kToday + ahead);
            QStringList said{app.today.nextTitle(), app.today.nextDetail(), app.today.lateText(),
                             app.today.chanceLevel(), app.today.chanceNote(),
                             app.today.pregnancyText(), app.today.fertileDayText(),
                             app.today.becauseText(), app.today.atlasNote(), app.today.bodyText(),
                             app.today.gapText(), app.today.pendingText(),
                             app.insights.learningText(), app.insights.trackSummary(),
                             app.log.chanceText()};
            said << app.today.headsUps();
            for (const QVariant &f : app.today.flags())
                said << f.toMap().value(QStringLiteral("title")).toString()
                     << f.toMap().value(QStringLiteral("saw")).toString()
                     << f.toMap().value(QStringLiteral("why")).toString();
            for (const QVariant &f : app.insights.facts())
                said << f.toMap().value(QStringLiteral("detail")).toString();
            for (const QString &text : said) {
                INFO(text.toStdString());
                CHECK_FALSE(forbidden.match(text).hasMatch());
            }
            // Every fertility view says "not birth control".
            if (!app.log.chanceText().isEmpty())
                CHECK(app.log.chanceText().contains(QStringLiteral("Not birth control")));
        }
    }
}

TEST_CASE("settings: diagnostics hold counts and versions only (§8.6)")
{
    App app;
    app.sample();
    const QString d = app.settings.diagnostics();
    CHECK(d.contains(QStringLiteral("10 cycles")));
    CHECK_FALSE(d.contains(QStringLiteral("Maya")));
    CHECK_FALSE(d.contains(QRegularExpression(QStringLiteral("\\d{4}-\\d{2}-\\d{2}"))));

    app.settings.eraseEverything();
    CHECK(app.today.needsSetup());
    CHECK(app.settings.message().contains(QStringLiteral("deleted")));
}

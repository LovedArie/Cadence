// UC-08: the page for a clinician. What it must hold, what it must never
// hold, and that it is one self-contained file.
#include "catch.hpp"

#include "AppTestSupport.h"
#include "core/Predictor.h"
#include "services/CycleService.h"
#include "vm/ReportBuilder.h"
#include "vm/SettingsVM.h"

#include <QFile>
#include <QTemporaryDir>
#include <QUrl>

using namespace cadence;
using namespace cadence::test;

namespace {

const Date kToday = Date::fromYmd(2026, 12, 3);

/// Seven regular cycles, one very long bleed, temperatures in the newest
/// completed cycle, a repeating sign and things that must stay out.
CycleLog busyLog()
{
    CycleLog log;
    log.setup.done = true;
    log.setup.name = "Zephyrine <b>";
    const auto set = [&log](Date day, const std::function<void(DayRecord &)> &edit) {
        DayRecord r = log.at(day);
        edit(r);
        log.upsert(day, r);
    };
    for (int k = 0; k < 8; ++k) {
        const Date start = kToday - 10 - 28 * k;
        const int bleed = k == 1 ? 9 : 5; // one bleed over 8 days
        for (int i = 0; i < bleed; ++i)
            set(start + i, [&](DayRecord &r) { r.flow = i == 1 ? Flow::Heavy : Flow::Medium; });
        set(start - 2, [](DayRecord &r) { r.pain = {"headache"}; });
    }
    const Date chart = kToday - 38; // the newest completed cycle
    for (int day = 6; day <= 24; ++day)
        set(chart + day - 1, [&](DayRecord &r) { r.temp = day < 15 ? 36.40 + 0.01 * (day % 3) : 36.75 + 0.01 * (day % 3); });
    set(chart + 9, [](DayRecord &r) { r.tempOff = true; r.temp = 37.30; });
    set(chart + 12, [](DayRecord &r) { r.lh = LhTest::Positive; });
    set(chart + 1, [](DayRecord &r) { r.soak = true; });

    set(kToday - 3, [](DayRecord &r) { r.note = "MARKER-NOTE"; r.sex = true; r.tags = {"MARKER-TAG"}; });
    set(kToday - 4, [](DayRecord &r) {
        r.isPrivate = true;
        r.note = "MARKER-PRIVATE";
        r.temp = 38.88;
        r.body = {"MARKER-SIGN"};
    });
    log.hiddenFlags["long"] = kToday + 20; // she hid the long-bleed card
    return log;
}

} // namespace

TEST_CASE("report: holds her last six cycles, the flags, the patterns and a chart")
{
    const CycleLog log = busyLog();
    const QString page = ReportBuilder::html(log, kToday);

    CHECK(page.startsWith(QLatin1String("<!DOCTYPE html>")));
    CHECK(page.contains(QLatin1String("Cycle summary")));
    CHECK(page.contains(QLatin1String("Prepared 3 Dec 2026")));
    CHECK(page.contains(QLatin1String("not a diagnosis")));

    // Six rows, newest first, though eight cycles are logged.
    CHECK(page.contains(QLatin1String("Last 6 cycles")));
    CHECK(page.count(QLatin1String("<tr><td>")) >= 6);
    CHECK(page.contains(QLatin1String("In progress, day 11")));
    CHECK(page.contains(QLatin1String("28 days")));
    CHECK(page.contains(QLatin1String("9 days, heaviest: heavy")));
    CHECK(page.contains(QLatin1String("Soaked through in under 2 hours on 1 day")));
    CHECK(page.indexOf(QLatin1String("23 Nov 2026")) < page.indexOf(QLatin1String("26 Oct 2026")));
    CHECK_FALSE(page.contains(QLatin1String("11 May 2026"))); // the eighth

    // The flag she hid in the app is still on the page, with its source.
    const Analysis shown = analyze(log, kToday);
    const Analysis full = analyze(ReportBuilder::reportLog(log), kToday);
    REQUIRE(full.flags.size() > shown.flags.size());
    for (const HealthFlag &f : full.flags) {
        INFO(f.id);
        CHECK(page.contains(QString::fromStdString(f.title).toHtmlEscaped()));
        CHECK(page.contains(QString::fromStdString(f.source).toHtmlEscaped()));
    }

    // The repeating sign.
    REQUIRE_FALSE(full.patterns.list.empty());
    CHECK(page.contains(QLatin1String("Headache")));
    CHECK(page.contains(QLatin1String("of 8 cycles")) != page.contains(QLatin1String("of 7 cycles")));

    // The chart: a line, a hollow dot for the disturbed reading, the LH mark.
    CHECK(page.contains(QLatin1String("<svg")));
    CHECK(page.contains(QLatin1String("<polyline")));
    CHECK(page.count(QLatin1String("fill=\"#fff\" stroke=")) == 1);
    CHECK(page.count(QLatin1String("<path d=\"M")) == 1);
    CHECK(page.contains(QLatin1String("Cycle that started 26 Oct 2026")));
}

TEST_CASE("report: notes, sex, tags and a private day's details never appear")
{
    const CycleLog log = busyLog();
    for (const bool withName : {false, true}) {
        ReportBuilder::Options options;
        options.withName = withName;
        const QString page = ReportBuilder::html(log, kToday, options);
        CHECK_FALSE(page.contains(QLatin1String("MARKER")));
        CHECK_FALSE(page.contains(QLatin1String("38.9")));
        CHECK_FALSE(page.contains(QLatin1String("38.88")));
        CHECK_FALSE(page.toLower().contains(QLatin1String("sex")));
        // Her name only when she asks, and never as markup.
        CHECK(page.contains(QLatin1String("Zephyrine")) == withName);
        CHECK_FALSE(page.contains(QLatin1String("Zephyrine <b>")));
        if (withName)
            CHECK(page.contains(QLatin1String("Zephyrine &lt;b&gt;")));
    }

    // A private day keeps its bleeding (cycle dates need it), nothing else.
    CycleLog withPrivatePeriod = log;
    DayRecord r = withPrivatePeriod.at(kToday - 10);
    r.isPrivate = true;
    r.pain = {"cramps"};
    withPrivatePeriod.upsert(kToday - 10, r);
    const CycleLog used = ReportBuilder::reportLog(withPrivatePeriod);
    CHECK(used.at(kToday - 10).flow == Flow::Medium);
    CHECK(used.at(kToday - 10).pain.empty());
    CHECK_FALSE(used.at(kToday - 10).isPrivate);
    CHECK(used.find(kToday - 4) == nullptr); // nothing but details: gone
    CHECK(used.hiddenFlags.empty());
    CHECK(ReportBuilder::html(withPrivatePeriod, kToday).contains(QLatin1String("23 Nov 2026")));
}

TEST_CASE("report: one self-contained file — nothing loaded, nothing run")
{
    const QString page = ReportBuilder::html(busyLog(), kToday).toLower();
    for (const char *reach : {"http", "<script", "<link", "<img", "<iframe", "url(", "@import", "src=", "href="}) {
        INFO(reach);
        CHECK_FALSE(page.contains(QLatin1String(reach)));
    }
}

TEST_CASE("report: says so plainly when there is little or nothing to show")
{
    CycleLog empty;
    const QString none = ReportBuilder::html(empty, kToday);
    CHECK(none.contains(QLatin1String("No period has been logged yet")));
    CHECK(none.endsWith(QLatin1String("</html>\n")));

    CycleLog one;
    DayRecord r;
    r.flow = Flow::Light;
    one.upsert(kToday - 2, r);
    const QString page = ReportBuilder::html(one, kToday);
    CHECK(page.contains(QLatin1String("In progress, day 3")));
    CHECK(page.contains(QLatin1String("<h2>This cycle</h2>")));
    CHECK(page.contains(QLatin1String("Fewer than 3 waking temperatures")));
    CHECK(page.contains(QLatin1String("No sign has repeated")));

    // Birth-control mode: withdrawal bleeds, no ovulation column, no chart.
    CycleLog hbc = busyLog();
    hbc.setup.mode = Mode::Hbc;
    const QString pill = ReportBuilder::html(hbc, kToday);
    CHECK(pill.contains(QLatin1String("withdrawal bleeds")));
    CHECK_FALSE(pill.contains(QLatin1String("Ovulation")));
    CHECK_FALSE(pill.contains(QLatin1String("<svg")));
}

TEST_CASE("report: Settings saves it as a file and says where")
{
    QTemporaryDir dir;
    CycleService service;
    service.setToday(kToday);
    REQUIRE(service.loadSample(sourcePath("tests/fixtures/maya.json")));
    SettingsVM settings(&service);

    const QString path = dir.filePath(QStringLiteral("for-the-clinic.html"));
    settings.saveReport(QUrl::fromLocalFile(path), false);
    CHECK(settings.message().startsWith(QLatin1String("Saved to ")));
    QFile file(path);
    REQUIRE(file.open(QIODevice::ReadOnly));
    const QByteArray saved = file.readAll();
    CHECK(saved == ReportBuilder::html(service.log(), kToday).toUtf8());
    CHECK(saved.contains("Cycle summary"));

    settings.saveReport(QUrl::fromLocalFile(dir.filePath(QStringLiteral("no/such/folder/x.html"))), false);
    CHECK(settings.message().startsWith(QLatin1String("Could not write")));
}

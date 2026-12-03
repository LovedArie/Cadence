// arc42 §8.2: the file format round-trips, saves are atomic, and a
// corrupt file is moved aside — never overwritten.
#include "catch.hpp"

#include "AppTestSupport.h"
#include "services/CycleService.h"
#include "services/JsonStore.h"

#include <QDir>
#include <QTemporaryDir>

using namespace cadence;
using namespace cadence::test;

namespace {

DayRecord fullRecord()
{
    DayRecord r;
    r.flow = Flow::Heavy;
    r.soak = true;
    r.startsPeriod = StartAnswer::BetweenPeriods;
    r.pain = {"cramps", "back"};
    r.feel = {"low"};
    r.body = {"tired"};
    r.mucus = Mucus::EggWhite;
    r.temp = 36.47;
    r.tempOff = true;
    r.lh = LhTest::Positive;
    r.sex = true;
    r.note = "Exam week — “quoted”, émoji-free";
    r.tags = {"travel"};
    r.isPrivate = true;
    return r;
}

} // namespace

TEST_CASE("codec: every field of a day survives a round trip")
{
    const DayRecord in = fullRecord();
    const DayRecord out = JsonCodec::dayFromJson(JsonCodec::dayToJson(in));
    CHECK(out.flow == in.flow);
    CHECK(out.soak == in.soak);
    CHECK(out.startsPeriod == in.startsPeriod);
    CHECK(out.pain == in.pain);
    CHECK(out.feel == in.feel);
    CHECK(out.body == in.body);
    CHECK(out.mucus == in.mucus);
    CHECK(out.temp == in.temp);
    CHECK(out.tempOff == in.tempOff);
    CHECK(out.lh == in.lh);
    CHECK(out.sex == in.sex);
    CHECK(out.note == in.note);
    CHECK(out.tags == in.tags);
    CHECK(out.isPrivate == in.isPrivate);
    CHECK(JsonCodec::dayToJson(DayRecord{}).isEmpty()); // nothing logged, nothing written
}

TEST_CASE("codec: the whole log survives a round trip, and nothing derived is stored")
{
    CycleLog in = loadFixture().log;
    in.setup.lastStart = Date::fromYmd(2026, 1, 1);
    in.setup.cycleLength = 31;
    in.setup.mode = Mode::Hbc;
    in.settings.showFertility = false;
    in.excluded.insert(Date::fromYmd(2026, 3, 28));
    in.gapAnswers[Date::fromYmd(2026, 4, 27)] = GapAnswer::Missed;
    in.hiddenFlags["heavy"] = Date::fromYmd(2027, 1, 2);

    const QJsonObject json = JsonCodec::toJson(in);
    CHECK(json.value(QLatin1String("schema")).toInt() == 1);
    for (const char *derived : {"cycles", "prediction", "patterns", "flags", "analysis"})
        CHECK_FALSE(json.contains(QLatin1String(derived)));

    CycleLog out;
    REQUIRE(JsonCodec::fromJson(json, out));
    CHECK(JsonCodec::toJson(out) == json);
    CHECK(out.days().size() == in.days().size());
    CHECK(out.setup.mode == Mode::Hbc);
    CHECK(out.setup.cycleLength == 31);
    CHECK(out.excluded == in.excluded);
    CHECK(out.gapAnswers == in.gapAnswers);
    CHECK(out.hiddenFlags == in.hiddenFlags);
    CHECK_FALSE(out.settings.showFertility);
}

TEST_CASE("codec: bad documents are refused, and the log is left alone")
{
    CycleLog log;
    DayRecord r;
    r.flow = Flow::Light;
    log.upsert(Date::fromYmd(2026, 12, 1), r);
    QString error;

    CHECK_FALSE(JsonCodec::fromJson(QJsonObject{}, log, &error));
    CHECK_FALSE(error.isEmpty());

    QJsonObject newer = JsonCodec::toJson(log);
    newer[QStringLiteral("schema")] = 99;
    CHECK_FALSE(JsonCodec::fromJson(newer, log, &error));

    QJsonObject badDate{{QStringLiteral("days"), QJsonObject{{QStringLiteral("2026-02-30"), QJsonObject{}}}}};
    CHECK_FALSE(JsonCodec::fromJson(badDate, log, &error));
    CHECK(log.days().size() == 1);
}

TEST_CASE("store: save then load gives the same log")
{
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("nested/cadence.json"));
    const CycleLog in = loadFixture().log;

    JsonStore store(path);
    CycleLog none;
    CHECK(store.load(none) == JsonStore::LoadResult::NoFile);
    REQUIRE(store.save(in));

    CycleLog out;
    REQUIRE(JsonStore(path).load(out) == JsonStore::LoadResult::Loaded);
    CHECK(JsonCodec::toJson(out) == JsonCodec::toJson(in));
    // QSaveFile leaves no temporary file behind.
    CHECK(QDir(dir.filePath(QStringLiteral("nested"))).entryList(QDir::Files).size() == 1);
}

TEST_CASE("store: a corrupt file is moved aside, never overwritten")
{
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("cadence.json"));
    {
        QFile f(path);
        REQUIRE(f.open(QIODevice::WriteOnly));
        f.write("{ \"days\": { \"2026-12-01\": { \"flow\": \"med\" ");  // cut off mid-write
    }
    CycleService service(std::make_unique<JsonStore>(path));
    service.start();
    CHECK(service.log().days().empty());
    CHECK_FALSE(service.storageNotice().isEmpty());
    CHECK_FALSE(QFile::exists(path));

    const QStringList aside = QDir(dir.path()).entryList({QStringLiteral("*.corrupt-*.json")});
    REQUIRE(aside.size() == 1);
    QFile kept(dir.filePath(aside.first()));
    REQUIRE(kept.open(QIODevice::ReadOnly));
    CHECK(kept.readAll().contains("2026-12-01")); // her data is still there to recover

    // Logging after that writes a fresh file and leaves the kept one alone.
    DayRecord r;
    r.flow = Flow::Light;
    service.upsertDay(service.today(), r);
    CHECK(QFile::exists(path));
    CHECK(QDir(dir.path()).entryList({QStringLiteral("*.corrupt-*.json")}).size() == 1);
}

TEST_CASE("service: every edit is saved and recomputed")
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("cadence.json"));
    CycleService service(std::make_unique<JsonStore>(path));
    service.setToday(Date::fromYmd(2026, 12, 3));
    service.start();
    int notified = 0;
    QObject::connect(&service, &CycleService::changed, [&notified] { ++notified; });

    CHECK(service.analysis().empty);
    DayRecord r;
    r.flow = Flow::Medium;
    service.upsertDay(service.today() - 2, r);
    CHECK(notified == 1);
    CHECK_FALSE(service.analysis().empty);
    CHECK(service.analysis().cycleDay == 3);

    CycleLog reloaded;
    REQUIRE(JsonStore(path).load(reloaded) == JsonStore::LoadResult::Loaded);
    CHECK(reloaded.days().size() == 1);

    service.eraseEverything();
    CHECK(service.analysis().empty);
    CHECK_FALSE(QFile::exists(path));
}

TEST_CASE("service: the sample log is replayed to end today, and export/import round-trips")
{
    QTemporaryDir dir;
    CycleService service;
    service.setToday(Date::fromYmd(2027, 3, 15));
    REQUIRE(service.loadSample(sourcePath("tests/fixtures/maya.json")));
    // Same shape as the fixture, 102 days later.
    CHECK(service.analysis().cycleDay == 12);
    CHECK(service.analysis().next.mostLikely == Date::fromYmd(2026, 12, 22) + 102);
    CHECK(service.analysis().cycles.size() == 10);

    const QString copy = dir.filePath(QStringLiteral("copy.json"));
    REQUIRE(service.exportTo(copy));
    CycleService other;
    other.setToday(service.today());
    QString error;
    REQUIRE(other.importFrom(copy, &error));
    CHECK(JsonCodec::toJson(other.log()) == JsonCodec::toJson(service.log()));
    CHECK_FALSE(other.importFrom(dir.filePath(QStringLiteral("missing.json")), &error));
}

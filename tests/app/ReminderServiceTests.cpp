// UC-21: the system's waiting reminders follow the log, their wording
// follows her choice, and the settings survive a save.
#include "catch.hpp"

#include "AppTestSupport.h"
#include "services/CycleService.h"
#include "services/ReminderService.h"
#include "vm/SettingsVM.h"

#include <QRegularExpression>

using namespace cadence;
using namespace cadence::test;

namespace {

class FakeBackend final : public ReminderBackend {
public:
    bool isAvailable() const override { return available; }
    bool isAllowed() const override { return allowed; }
    void ask() override { ++asked; }
    void replaceAll(const QList<Notice> &notices) override
    {
        waiting = notices;
        ++replaced;
    }
    void showNow(const Notice &notice) override { shown.append(notice); }

    bool available = true;
    bool allowed = true;
    int asked = 0;
    int replaced = 0;
    QList<Notice> waiting;
    QList<Notice> shown;
};

const QDateTime kNow(QDate(2026, 12, 3), QTime(12, 0));

struct Rig {
    Rig() : reminders(&service, &backend), settings(&service)
    {
        service.setToday(toDate(kNow.date()));
        reminders.setClock([] { return kNow; });
        settings.setReminders(&reminders);
        REQUIRE(service.loadSample(sourcePath("tests/fixtures/maya.json")));
    }
    CycleService service;
    FakeBackend backend;
    ReminderService reminders;
    SettingsVM settings;
};

} // namespace

TEST_CASE("reminders: nothing waits until she asks, then the plan reaches the system")
{
    Rig rig;
    CHECK(rig.backend.waiting.isEmpty());

    rig.settings.setPeriodReminder(true);
    REQUIRE(rig.backend.waiting.size() == 1);
    const Notice &n = rig.backend.waiting.first();
    const Date lo = rig.service.analysis().next.lo;
    CHECK(n.when == QDateTime(toQDate(lo - 2), QTime(9, 0)));
    CHECK(n.when > kNow);

    rig.settings.setReminderDaysBefore(4);
    CHECK(rig.backend.waiting.first().when.date() == toQDate(lo - 4));

    rig.settings.setPeriodReminder(false);
    CHECK(rig.backend.waiting.isEmpty());
}

TEST_CASE("reminders: discreet by default; plain words only when she chooses them")
{
    Rig rig;
    CHECK(rig.settings.discreetReminders());
    rig.settings.setPeriodReminder(true);
    rig.settings.setDailyReminder(true);
    REQUIRE(rig.backend.waiting.size() > 1);

    const QRegularExpression telling(QStringLiteral("period|bleed|cycle|fertil|ovulat|log"),
                                     QRegularExpression::CaseInsensitiveOption);
    for (const Notice &n : rig.backend.waiting) {
        CHECK(n.title == QLatin1String("Cadence"));
        CHECK(n.text == QLatin1String("Cadence reminder"));
        CHECK_FALSE(telling.match(n.title + n.text).hasMatch());
    }
    CHECK(rig.settings.reminderPreview() == QLatin1String("Cadence reminder"));

    rig.settings.setDiscreetReminders(false);
    bool mentionsPeriod = false;
    for (const Notice &n : rig.backend.waiting) {
        CHECK(n.title == QLatin1String("Cadence")); // the title never tells
        mentionsPeriod = mentionsPeriod || n.text.contains(QLatin1String("period"));
        // Honest wording even here: an estimate, never a promise (§8.7).
        CHECK_FALSE(n.text.contains(QLatin1String("will start")));
    }
    CHECK(mentionsPeriod);
    CHECK(rig.settings.reminderPreview().contains(QLatin1String("estimate")));
}

TEST_CASE("reminders: logging today removes today's nudge; idle changes do not churn")
{
    Rig rig;
    rig.settings.setDailyReminder(true);
    rig.settings.setDailyReminderMinute(20 * 60);
    const Date today = rig.service.today();
    REQUIRE_FALSE(rig.service.log().find(today));
    CHECK(rig.backend.waiting.first().when == QDateTime(kNow.date(), QTime(20, 0)));
    CHECK(rig.settings.dailyReminderTime() == QLatin1String("20:00"));

    DayRecord r;
    r.feel.push_back("calm");
    rig.service.upsertDay(today, r);
    CHECK(rig.backend.waiting.first().when.date() == kNow.date().addDays(1));

    // A change that leaves the plan as it was does not touch the system.
    const int before = rig.backend.replaced;
    rig.settings.setName(QStringLiteral("M"));
    CHECK(rig.backend.replaced == before);
}

TEST_CASE("reminders: permission is asked for when one is first switched on")
{
    Rig rig;
    rig.backend.allowed = false;
    CHECK_FALSE(rig.settings.remindersAllowed());
    rig.settings.setDiscreetReminders(false); // not a request to be notified
    CHECK(rig.backend.asked == 0);
    rig.settings.setPeriodReminder(true);
    CHECK(rig.backend.asked == 1);

    // The test button asks instead of failing silently, and shows nothing.
    rig.settings.sendTestReminder();
    CHECK(rig.backend.asked == 2);
    CHECK(rig.backend.shown.isEmpty());

    rig.backend.allowed = true;
    rig.settings.sendTestReminder();
    REQUIRE(rig.backend.shown.size() == 1);
    CHECK(rig.backend.shown.first().text == rig.settings.reminderPreview());
}

TEST_CASE("reminders: a system without notifications says so and sets nothing")
{
    CycleService service;
    FakeBackend backend;
    backend.available = false;
    ReminderService reminders(&service, &backend);
    SettingsVM settings(&service);
    CHECK_FALSE(settings.remindersAvailable()); // no service given
    settings.setReminders(&reminders);
    CHECK_FALSE(settings.remindersAvailable());
    settings.setPeriodReminder(true);
    CHECK(backend.replaced == 0);
}

TEST_CASE("reminders: the settings are saved with the log, and old files default to off")
{
    CycleLog log;
    log.settings.reminders = {true, 4, true, 7 * 60 + 30, false};
    CycleLog back;
    REQUIRE(JsonCodec::fromJson(JsonCodec::toJson(log), back, nullptr));
    CHECK(back.settings.reminders.periodSoon);
    CHECK(back.settings.reminders.daysBefore == 4);
    CHECK(back.settings.reminders.dailyLog);
    CHECK(back.settings.reminders.dailyMinute == 7 * 60 + 30);
    CHECK_FALSE(back.settings.reminders.discreet);

    QJsonObject old = JsonCodec::toJson(CycleLog{});
    QJsonObject settings = old.value(QLatin1String("settings")).toObject();
    settings.remove(QLatin1String("remind"));
    old[QLatin1String("settings")] = settings;
    REQUIRE(JsonCodec::fromJson(old, back, nullptr));
    CHECK_FALSE(back.settings.reminders.periodSoon);
    CHECK_FALSE(back.settings.reminders.dailyLog);
    CHECK(back.settings.reminders.discreet);
}

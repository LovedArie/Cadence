// UC-21: which reminders are waiting, as a pure function of the log and
// the clock.
#include "catch.hpp"

#include "TestSupport.h"
#include "core/ReminderPlan.h"
#include "core/Rules.h"

#include <algorithm>

using namespace cadence;
using namespace cadence::test;

namespace {

/// Three regular 28-day cycles; the last period started 10 days ago.
CycleLog regularLog()
{
    CycleLog log = blankLog();
    for (int back : {94, 66, 38, 10})
        addPeriod(log, kToday - back, 5);
    return log;
}

int count(const std::vector<Reminder> &plan, ReminderKind kind)
{
    return static_cast<int>(std::count_if(plan.begin(), plan.end(),
                                          [kind](const Reminder &r) { return r.kind == kind; }));
}

const int kNoon = 12 * 60;

} // namespace

TEST_CASE("reminders: none unless she switches one on")
{
    const CycleLog log = regularLog();
    CHECK(planReminders(log, analyze(log, kToday), kToday, kNoon).empty());
}

TEST_CASE("reminders: the period heads-up comes before the range opens, once")
{
    CycleLog log = regularLog();
    log.settings.reminders.periodSoon = true;
    log.settings.reminders.daysBefore = 2;
    const Analysis a = analyze(log, kToday);
    REQUIRE_FALSE(a.empty);
    REQUIRE_FALSE(a.late);

    const auto plan = planReminders(log, a, kToday, kNoon);
    REQUIRE(plan.size() == 1);
    CHECK(plan[0].kind == ReminderKind::PeriodSoon);
    CHECK(plan[0].day == a.next.lo - 2);
    CHECK(plan[0].minuteOfDay == rules::kPeriodReminderMinute);

    // An out-of-range setting is held to the allowed days, not obeyed.
    log.settings.reminders.daysBefore = 99;
    CHECK(planReminders(log, a, kToday, kNoon)[0].day == a.next.lo - rules::kReminderMaxDaysBefore);
    log.settings.reminders.daysBefore = -4;
    CHECK(planReminders(log, a, kToday, kNoon)[0].day == a.next.lo - rules::kReminderMinDaysBefore);
}

TEST_CASE("reminders: nothing in the past, and the minute decides on the day itself")
{
    CycleLog log = regularLog();
    log.settings.reminders.periodSoon = true;
    log.settings.reminders.daysBefore = 2;
    const Analysis a = analyze(log, kToday);
    const Date day = a.next.lo - 2;

    CHECK(planReminders(log, a, day, rules::kPeriodReminderMinute - 1).size() == 1);
    CHECK(planReminders(log, a, day, rules::kPeriodReminderMinute).empty()); // that minute is now
    CHECK(planReminders(log, a, day + 1, 0).empty());
}

TEST_CASE("reminders: no period heads-up when there is nothing honest to say")
{
    CycleLog log = blankLog();
    log.settings.reminders.periodSoon = true;
    CHECK(planReminders(log, analyze(log, kToday), kToday, kNoon).empty()); // nothing logged

    log = regularLog();
    log.settings.reminders.periodSoon = true;
    log.settings.showPredictions = false; // she hid predictions: a reminder would leak one
    CHECK(planReminders(log, analyze(log, kToday), kToday, kNoon).empty());

    log.settings.showPredictions = true;
    const Date muchLater = kToday + 60; // the period is late: no date to count down to
    const Analysis late = analyze(log, muchLater);
    REQUIRE(late.late);
    CHECK(planReminders(log, late, muchLater, kNoon).empty());
}

TEST_CASE("reminders: the daily one skips days that already have an entry")
{
    CycleLog log = regularLog();
    log.settings.reminders.dailyLog = true;
    log.settings.reminders.dailyMinute = 20 * 60;
    const Analysis a = analyze(log, kToday);

    auto plan = planReminders(log, a, kToday, kNoon);
    CHECK(count(plan, ReminderKind::DailyLog) == rules::kDailyReminderDays);
    CHECK(plan.front().day == kToday);
    CHECK(plan.front().minuteOfDay == 20 * 60);
    CHECK(std::is_sorted(plan.begin(), plan.end(), [](const Reminder &x, const Reminder &y) {
        return x.day < y.day || (x.day == y.day && x.minuteOfDay < y.minuteOfDay);
    }));

    // Today is logged: no nudge for today.
    DayRecord r = log.at(kToday);
    r.feel.push_back("calm");
    log.upsert(kToday, r);
    plan = planReminders(log, a, kToday, kNoon);
    CHECK(count(plan, ReminderKind::DailyLog) == rules::kDailyReminderDays - 1);
    CHECK(plan.front().day == kToday + 1);

    // After her chosen time, today's has passed.
    log.remove(kToday);
    plan = planReminders(log, a, kToday, 21 * 60);
    CHECK(plan.front().day == kToday + 1);
}

TEST_CASE("reminders: both kinds together, soonest first")
{
    CycleLog log = regularLog();
    log.settings.reminders.periodSoon = true;
    log.settings.reminders.dailyLog = true;
    const auto plan = planReminders(log, analyze(log, kToday), kToday, kNoon);
    CHECK(count(plan, ReminderKind::PeriodSoon) == 1);
    CHECK(count(plan, ReminderKind::DailyLog) >= rules::kDailyReminderDays - 1);
    for (std::size_t i = 1; i < plan.size(); ++i)
        CHECK_FALSE(plan[i].day < plan[i - 1].day);
}

#pragma once

#include "CycleLog.h"
#include "Predictor.h"

#include <vector>

namespace cadence {

enum class ReminderKind {
    PeriodSoon, ///< a few days before the range for the next period opens
    DailyLog,   ///< "log today", on days with nothing logged yet
};

/// One notification to show: a day and a minute of that day, local time.
struct Reminder {
    Date day;
    int minuteOfDay = 0;
    ReminderKind kind = ReminderKind::PeriodSoon;

    bool operator==(const Reminder &o) const
    {
        return day == o.day && minuteOfDay == o.minuteOfDay && kind == o.kind;
    }
};

/// The reminders that should be waiting right now (UC-21), soonest first.
/// A pure function of the log and the clock, so it is re-run after every
/// change and the old set is replaced. Nothing in the past is returned.
///
/// - PeriodSoon: once, `daysBefore` days before the range opens. Not when
///   predictions are hidden, the period is late, or nothing is known yet.
/// - DailyLog: each of the next `rules::kDailyReminderDays` days at her
///   chosen time, skipping a day that already has an entry.
std::vector<Reminder> planReminders(const CycleLog &log, const Analysis &analysis, Date today,
                                    int minuteNow);

} // namespace cadence

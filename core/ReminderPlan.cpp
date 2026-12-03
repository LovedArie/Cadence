#include "ReminderPlan.h"

#include "Rules.h"

#include <algorithm>

namespace cadence {

std::vector<Reminder> planReminders(const CycleLog &log, const Analysis &analysis, Date today,
                                    int minuteNow)
{
    std::vector<Reminder> out;
    const ReminderSettings &s = log.settings.reminders;
    const auto isAhead = [&](Date day, int minute) {
        return day > today || (day == today && minute > minuteNow);
    };

    if (s.periodSoon && log.settings.showPredictions && !analysis.empty && !analysis.late) {
        const int before = std::clamp(s.daysBefore, rules::kReminderMinDaysBefore,
                                      rules::kReminderMaxDaysBefore);
        const Date day = analysis.next.lo - before;
        if (isAhead(day, rules::kPeriodReminderMinute))
            out.push_back({day, rules::kPeriodReminderMinute, ReminderKind::PeriodSoon});
    }

    if (s.dailyLog) {
        const int minute = std::clamp(s.dailyMinute, 0, 24 * 60 - 1);
        for (int i = 0; i < rules::kDailyReminderDays; ++i) {
            const Date day = today + i;
            if (isAhead(day, minute) && !log.find(day))
                out.push_back({day, minute, ReminderKind::DailyLog});
        }
    }

    std::sort(out.begin(), out.end(), [](const Reminder &a, const Reminder &b) {
        return a.day != b.day ? a.day < b.day : a.minuteOfDay < b.minuteOfDay;
    });
    return out;
}

} // namespace cadence

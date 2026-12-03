#pragma once

#include "Date.h"
#include "DayRecord.h"

#include <map>
#include <optional>
#include <set>
#include <string>

namespace cadence {

/// `Track`: all features. `Hbc` (hormonal birth control): no ovulation,
/// fertility, phases or markers (§8.15).
enum class Mode { Track, Hbc };

/// Her answer about a suspiciously long cycle (§8.8.2).
enum class GapAnswer { None, Real, Missed };

/// What she told Cadence at set-up. Zero means "not given".
struct Setup {
    bool done = false;
    std::string name;
    std::optional<Date> lastStart;
    int periodLength = 0;
    int cycleLength = 0;
    Mode mode = Mode::Track;
};

/// Reminders are off until she asks for one (UC-21), and discreet by
/// default: a lock screen is public (§8.6).
struct ReminderSettings {
    bool periodSoon = false;
    int daysBefore = 2;
    bool dailyLog = false;
    int dailyMinute = 20 * 60; ///< minute of the day, local time
    bool discreet = true;
};

struct Settings {
    bool showFertility = true;
    bool showPredictions = true;
    bool headsUps = true;
    ReminderSettings reminders;
};

/// Everything that is stored: day records and her answers. Cycles,
/// predictions, patterns and flags are derived, never stored (§8.1).
class CycleLog {
public:
    using Days = std::map<Date, DayRecord>;

    const Days &days() const { return m_days; }
    /// The record for `date`, or nullptr when nothing was logged.
    const DayRecord *find(Date date) const;
    /// A copy of the record for `date`; empty when nothing was logged.
    DayRecord at(Date date) const;
    /// Stores `record`; an empty record removes the day instead.
    void upsert(Date date, const DayRecord &record);
    void remove(Date date);
    void clearDays() { m_days.clear(); }

    Setup setup;
    Settings settings;
    /// Cycles (by start date) she asked the predictor to skip.
    std::set<Date> excluded;
    /// Her answers about suspected gaps, by cycle start date.
    std::map<Date, GapAnswer> gapAnswers;
    /// Flag id → the date until which she hid it.
    std::map<std::string, Date> hiddenFlags;

private:
    Days m_days;
};

} // namespace cadence

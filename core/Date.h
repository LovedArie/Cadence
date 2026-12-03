#pragma once

#include <string>

namespace cadence {

/// A calendar day as whole days since 1970-01-01.
///
/// Whole days mean no time zones and no daylight-saving bugs: "today" is
/// passed in by the caller, core/ never reads a clock (arc42 §8.5).
class Date {
public:
    constexpr Date() = default;
    constexpr explicit Date(int daysSinceEpoch) : m_days(daysSinceEpoch) {}

    static Date fromYmd(int year, int month, int day);
    /// Parses "YYYY-MM-DD". Returns false and leaves `out` alone on bad input.
    static bool fromKey(const std::string &key, Date &out);

    constexpr int days() const { return m_days; }
    void ymd(int &year, int &month, int &day) const;
    /// 0 = Sunday … 6 = Saturday.
    int weekday() const;
    /// "YYYY-MM-DD": the key used in the data file.
    std::string key() const;
    /// "Dec 3"
    std::string shortText() const;
    /// "Thu, Dec 3"
    std::string weekdayText() const;

    constexpr Date operator+(int n) const { return Date(m_days + n); }
    constexpr Date operator-(int n) const { return Date(m_days - n); }
    constexpr int operator-(Date other) const { return m_days - other.m_days; }
    Date &operator+=(int n) { m_days += n; return *this; }

    constexpr bool operator==(Date o) const { return m_days == o.m_days; }
    constexpr bool operator!=(Date o) const { return m_days != o.m_days; }
    constexpr bool operator<(Date o) const { return m_days < o.m_days; }
    constexpr bool operator<=(Date o) const { return m_days <= o.m_days; }
    constexpr bool operator>(Date o) const { return m_days > o.m_days; }
    constexpr bool operator>=(Date o) const { return m_days >= o.m_days; }

private:
    int m_days = 0;
};

/// "Dec 12 – Dec 16", or "Dec 12" when both ends are the same day.
std::string rangeText(Date from, Date to);

} // namespace cadence

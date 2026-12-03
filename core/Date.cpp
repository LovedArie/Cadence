#include "Date.h"

#include <cstdio>

namespace cadence {

namespace {

const char *const kMonths[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                               "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
const char *const kWeekdays[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};

// Civil-date arithmetic after Howard Hinnant's public-domain algorithms
// (https://howardhinnant.github.io/date_algorithms.html). C++17 has no
// calendar in <chrono>, and core/ must not depend on Qt.
int daysFromCivil(int y, int m, int d)
{
    y -= m <= 2;
    const int era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy = (153u * static_cast<unsigned>(m + (m > 2 ? -3 : 9)) + 2u) / 5u
                         + static_cast<unsigned>(d) - 1u;
    const unsigned doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;
    return era * 146097 + static_cast<int>(doe) - 719468;
}

void civilFromDays(int z, int &y, int &m, int &d)
{
    z += 719468;
    const int era = (z >= 0 ? z : z - 146096) / 146097;
    const unsigned doe = static_cast<unsigned>(z - era * 146097);
    const unsigned yoe = (doe - doe / 1460u + doe / 36524u - doe / 146096u) / 365u;
    const unsigned doy = doe - (365u * yoe + yoe / 4u - yoe / 100u);
    const unsigned mp = (5u * doy + 2u) / 153u;
    d = static_cast<int>(doy - (153u * mp + 2u) / 5u + 1u);
    m = static_cast<int>(mp < 10u ? mp + 3u : mp - 9u);
    y = static_cast<int>(yoe) + era * 400 + (m <= 2 ? 1 : 0);
}

bool isDigits(const std::string &s, std::size_t from, std::size_t count)
{
    for (std::size_t i = from; i < from + count; ++i) {
        if (s[i] < '0' || s[i] > '9')
            return false;
    }
    return true;
}

} // namespace

Date Date::fromYmd(int year, int month, int day)
{
    return Date(daysFromCivil(year, month, day));
}

bool Date::fromKey(const std::string &key, Date &out)
{
    if (key.size() != 10 || key[4] != '-' || key[7] != '-'
        || !isDigits(key, 0, 4) || !isDigits(key, 5, 2) || !isDigits(key, 8, 2))
        return false;
    const int y = std::stoi(key.substr(0, 4));
    const int m = std::stoi(key.substr(5, 2));
    const int d = std::stoi(key.substr(8, 2));
    if (m < 1 || m > 12 || d < 1 || d > 31)
        return false;
    const Date parsed = fromYmd(y, m, d);
    if (parsed.key() != key) // rejects Feb 30 and friends
        return false;
    out = parsed;
    return true;
}

void Date::ymd(int &year, int &month, int &day) const
{
    civilFromDays(m_days, year, month, day);
}

int Date::weekday() const
{
    // 1970-01-01 was a Thursday (4).
    const int w = (m_days + 4) % 7;
    return w < 0 ? w + 7 : w;
}

std::string Date::key() const
{
    int y, m, d;
    ymd(y, m, d);
    char buf[32];
    std::snprintf(buf, sizeof buf, "%04d-%02d-%02d", y, m, d);
    return buf;
}

std::string Date::shortText() const
{
    int y, m, d;
    ymd(y, m, d);
    return std::string(kMonths[m - 1]) + " " + std::to_string(d);
}

std::string Date::weekdayText() const
{
    return std::string(kWeekdays[weekday()]) + ", " + shortText();
}

std::string rangeText(Date from, Date to)
{
    if (from == to)
        return from.shortText();
    return from.shortText() + " \xE2\x80\x93 " + to.shortText(); // en dash
}

} // namespace cadence

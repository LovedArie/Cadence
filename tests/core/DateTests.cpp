#include "catch.hpp"

#include "core/Date.h"

using cadence::Date;

TEST_CASE("Date: days since epoch round-trip through year, month, day")
{
    CHECK(Date::fromYmd(1970, 1, 1).days() == 0);
    CHECK(Date::fromYmd(2026, 12, 3).key() == "2026-12-03");
    for (int n = -800; n < 40000; n += 37) {
        int y, m, d;
        Date(n).ymd(y, m, d);
        CHECK(Date::fromYmd(y, m, d).days() == n);
    }
}

TEST_CASE("Date: leap years")
{
    CHECK(Date::fromYmd(2024, 3, 1) - Date::fromYmd(2024, 2, 28) == 2);
    CHECK(Date::fromYmd(2026, 3, 1) - Date::fromYmd(2026, 2, 28) == 1);
    CHECK(Date::fromYmd(2000, 3, 1) - Date::fromYmd(2000, 2, 28) == 2);
    CHECK(Date::fromYmd(2100, 3, 1) - Date::fromYmd(2100, 2, 28) == 1);
}

TEST_CASE("Date: keys parse strictly")
{
    Date d;
    REQUIRE(Date::fromKey("2026-12-03", d));
    CHECK(d == Date::fromYmd(2026, 12, 3));
    CHECK_FALSE(Date::fromKey("2026-02-30", d));
    CHECK_FALSE(Date::fromKey("2026-13-01", d));
    CHECK_FALSE(Date::fromKey("2026-1-01", d));
    CHECK_FALSE(Date::fromKey("not a date", d));
    CHECK(d == Date::fromYmd(2026, 12, 3)); // untouched by failed parses
}

TEST_CASE("Date: words")
{
    const Date d = Date::fromYmd(2026, 12, 3);
    CHECK(d.weekday() == 4); // a Thursday
    CHECK(d.shortText() == "Dec 3");
    CHECK(d.weekdayText() == "Thu, Dec 3");
    CHECK(cadence::rangeText(d, d) == "Dec 3");
    CHECK(cadence::rangeText(d, d + 2) == "Dec 3 \xE2\x80\x93 Dec 5");
}

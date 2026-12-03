#include "FlagRules.h"

#include "Rules.h"

#include <algorithm>

namespace cadence {

namespace {

template <typename T>
std::vector<T> lastN(const std::vector<T> &v, std::size_t n)
{
    if (v.size() <= n)
        return v;
    return std::vector<T>(v.end() - static_cast<std::ptrdiff_t>(n), v.end());
}

const char *const kEnDash = "\xE2\x80\x93";

} // namespace

std::vector<HealthFlag> evaluateFlags(const FlagInput &in)
{
    std::vector<HealthFlag> out;
    const bool hbc = in.log.setup.mode == Mode::Hbc;

    std::vector<Cycle> done;
    for (const Cycle &c : in.cycles) {
        if (c.length && c.usable)
            done.push_back(c);
    }

    // Cycle length: ≥ 2 of the last 6 cycles outside 24–38 days.
    const std::vector<Cycle> last6 = lastN(done, rules::kFlagCycleWindow);
    std::vector<int> odd;
    for (const Cycle &c : last6) {
        if (*c.length < rules::kFigoShort || *c.length > rules::kFigoLong)
            odd.push_back(*c.length);
    }
    if (!hbc && odd.size() >= 2) {
        std::string lengths;
        for (std::size_t i = 0; i < odd.size(); ++i)
            lengths += (i ? ", " : "") + std::to_string(odd[i]) + " days";
        out.push_back({"freq",
                       std::string("Cycles outside 24") + kEnDash + "38 days",
                       std::to_string(odd.size()) + " of your last "
                           + std::to_string(last6.size()) + " cycles were " + lengths + ".",
                       "Cycle length is one of the four things clinicians check about bleeding.",
                       "FIGO 2018"});
    }

    // Regularity: ≥ 4 cycles in 12 months and longest − shortest > 9 days.
    std::vector<int> year;
    for (const Cycle &c : done) {
        if (c.start >= in.today - 365)
            year.push_back(*c.length);
    }
    if (!hbc && year.size() >= 4) {
        const int shortest = *std::min_element(year.begin(), year.end());
        const int longest = *std::max_element(year.begin(), year.end());
        if (longest - shortest > rules::kFigoRegular) {
            out.push_back({"reg", "Cycle lengths moved a lot this year",
                           "Your cycles ranged from " + std::to_string(shortest) + " to "
                               + std::to_string(longest) + " days ("
                               + std::to_string(longest - shortest) + " days apart).",
                           std::string("FIGO calls cycles regular when they stay within 7")
                               + kEnDash + "9 days of each other, depending on age.",
                           "FIGO 2018"});
        }
    }

    // Long period: any of the last 3 periods > 8 days.
    std::vector<Period> periods;
    for (const Cycle &c : in.cycles) {
        if (!c.period.isVirtual)
            periods.push_back(c.period);
    }
    const std::vector<Period> last3 = lastN(periods, rules::kFlagPeriodWindow);
    const Period *longPeriod = nullptr;
    for (const Period &p : last3) {
        if (p.length > rules::kFigoPeriod)
            longPeriod = &p;
    }
    if (longPeriod) {
        out.push_back({"long", "A period lasted more than 8 days",
                       "Your period starting " + longPeriod->start.shortText() + " lasted "
                           + std::to_string(longPeriod->length) + " days.",
                       "Bleeding for more than 8 days is outside the usual range.",
                       "FIGO 2018"});
    }

    // Heavy flow: soaked through on ≥ 2 days in one period, or in 2 of the last 3.
    int periodsWithSoak = 0;
    bool twoDaysInOne = false;
    for (const Period &p : last3) {
        int soakDays = 0;
        for (Date d = p.start; d <= p.end; d += 1) {
            const DayRecord *r = in.log.find(d);
            if (r && r->soak)
                ++soakDays;
        }
        if (soakDays >= 1)
            ++periodsWithSoak;
        if (soakDays >= 2)
            twoDaysInOne = true;
    }
    if (twoDaysInOne || periodsWithSoak >= 2) {
        out.push_back({"heavy", "Very heavy flow",
                       "You noted soaking through a pad or tampon in under 2 hours in "
                           + std::to_string(periodsWithSoak) + " of your last "
                           + std::to_string(last3.size()) + " periods.",
                       "Needing a change in under 2 hours is a sign of heavy menstrual bleeding.",
                       "CDC"});
    }

    // Between periods: marked in 2 of the last 3 completed cycles.
    std::vector<Cycle> completed;
    for (const Cycle &c : in.cycles) {
        if (c.length)
            completed.push_back(c);
    }
    const std::vector<Cycle> last3Cycles = lastN(completed, rules::kFlagPeriodWindow);
    int withBetween = 0;
    for (const Cycle &c : last3Cycles) {
        const bool any = std::any_of(in.between.begin(), in.between.end(), [&c](Date d) {
            return d > c.start && d < *c.next;
        });
        if (any)
            ++withBetween;
    }
    if (withBetween >= 2) {
        out.push_back({"between", "Bleeding between periods",
                       "You marked bleeding between periods in " + std::to_string(withBetween)
                           + " of your last " + std::to_string(last3Cycles.size()) + " cycles.",
                       "Bleeding between periods is worth mentioning, even when it is light.",
                       "FIGO 2018"});
    }

    // No period: ≥ 3 × her usual cycle (regular) or ≥ 183 days (irregular).
    if (!hbc && in.currentStart) {
        const int since = in.today - *in.currentStart;
        const bool regular = in.stats.sd <= rules::kRegularSd;
        const int limit = regular ? std::max(rules::kAbsentMinDays,
                                             rules::kAbsentFactor * roundHalfUp(in.stats.mean))
                                  : rules::kAbsentIrregular;
        if (since >= limit) {
            out.push_back({"absent", "No period for a long time",
                           "Your last period started " + std::to_string(since) + " days ago.",
                           "A period that stops for months has many possible causes, "
                           "including pregnancy.",
                           "StatPearls"});
        }
    }

    out.erase(std::remove_if(out.begin(), out.end(),
                             [&in](const HealthFlag &f) {
                                 const auto it = in.log.hiddenFlags.find(f.id);
                                 return it != in.log.hiddenFlags.end() && it->second > in.today;
                             }),
              out.end());
    return out;
}

} // namespace cadence

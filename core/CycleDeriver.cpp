#include "CycleDeriver.h"

#include "Rules.h"
#include "Stats.h"

#include <map>

namespace cadence {

namespace {
enum class Kind { Period, Between };
}

Derivation deriveCycles(const CycleLog &log, Date today)
{
    Derivation out;

    std::vector<std::pair<Date, const DayRecord *>> bleeds;
    for (const auto &[date, record] : log.days()) {
        if (date <= today && isBleeding(record.flow))
            bleeds.emplace_back(date, &record);
    }

    std::map<Date, Kind> kind;
    std::vector<Date> starts;
    const std::pair<Date, const DayRecord *> *prev = nullptr;
    for (const auto &bleed : bleeds) {
        const Date day = bleed.first;
        const DayRecord &record = *bleed.second;
        const bool near = prev && day - prev->first <= rules::kStartDryDays;
        if (!near) {
            const bool farEnough = starts.empty()
                                   || day - starts.back() >= rules::kMinStartGap;
            if (record.startsPeriod == StartAnswer::BetweenPeriods) {
                kind[day] = Kind::Between;
                out.between.push_back(day);
            } else if (record.startsPeriod == StartAnswer::NewPeriod || farEnough) {
                starts.push_back(day);
                kind[day] = Kind::Period;
            } else {
                kind[day] = Kind::Between;
                out.pending.push_back(day);
            }
        } else {
            const Kind prevKind = kind[prev->first];
            const bool continues = prevKind == Kind::Period
                                   && day - prev->first <= rules::kPeriodMaxStep;
            kind[day] = continues ? Kind::Period : Kind::Between;
            if (!continues && prevKind == Kind::Between
                && record.startsPeriod == StartAnswer::BetweenPeriods)
                out.between.push_back(day);
        }
        prev = &bleed;
    }

    // Her set-up answer acts as a start until she logs a later one.
    std::optional<Date> virtualStart;
    if (log.setup.lastStart) {
        const Date v = *log.setup.lastStart;
        if (v <= today && (starts.empty() || v - starts.back() >= rules::kMinStartGap)) {
            virtualStart = v;
            starts.push_back(v);
        }
    }

    std::map<Date, Date> ends;
    for (Date s : starts)
        ends[s] = s;
    for (const auto &bleed : bleeds) {
        const Date day = bleed.first;
        if (kind[day] != Kind::Period)
            continue;
        std::optional<Date> owner;
        for (Date s : starts) {
            if (s <= day)
                owner = s;
        }
        if (owner && day > ends[*owner])
            ends[*owner] = day;
    }

    for (std::size_t i = 0; i < starts.size(); ++i) {
        Cycle c;
        c.index = static_cast<int>(i);
        c.start = starts[i];
        if (i + 1 < starts.size()) {
            c.next = starts[i + 1];
            c.length = starts[i + 1] - starts[i];
        }
        const bool isVirtual = virtualStart && c.start == *virtualStart;
        const int setupLength = log.setup.periodLength > 0 ? log.setup.periodLength
                                                           : rules::kPriorPeriodLength;
        c.period.start = c.start;
        c.period.end = isVirtual ? c.start + (setupLength - 1) : ends[c.start];
        c.period.length = c.period.end - c.start + 1;
        c.period.isVirtual = isVirtual;
        out.cycles.push_back(c);
    }

    detectGaps(out.cycles, log);
    return out;
}

void detectGaps(std::vector<Cycle> &cycles, const CycleLog &log)
{
    for (Cycle &c : cycles) {
        c.usable = false;
        c.suspect = false;
        c.missed = false;
        c.excluded = false;
        if (!c.length)
            continue;
        std::vector<int> others;
        for (const Cycle &o : cycles) {
            if (&o != &c && o.length)
                others.push_back(*o.length);
        }
        GapAnswer answer = GapAnswer::None;
        const auto it = log.gapAnswers.find(c.start);
        if (it != log.gapAnswers.end())
            answer = it->second;
        c.suspect = others.size() >= 2 && *c.length > rules::kGapLength
                    && *c.length > rules::kGapFactor * median(others)
                    && answer != GapAnswer::Real;
        c.missed = answer == GapAnswer::Missed;
        c.excluded = log.excluded.count(c.start) > 0 || c.missed;
        c.usable = !c.excluded && !c.suspect;
    }
}

std::vector<std::pair<Date, const DayRecord *>> cycleDays(const CycleLog &log,
                                                          const Cycle &cycle, Date today)
{
    const Date end = cycle.next ? *cycle.next - 1 : today;
    std::vector<std::pair<Date, const DayRecord *>> out;
    const auto &days = log.days();
    for (auto it = days.lower_bound(cycle.start); it != days.end() && it->first <= end; ++it)
        out.emplace_back(it->first, &it->second);
    return out;
}

} // namespace cadence

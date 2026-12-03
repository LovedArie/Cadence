#include "PatternFinder.h"

#include "Rules.h"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <set>

namespace cadence {

namespace {

struct Occurrence {
    int offset;
    Date cycleStart;
};

const char *const kEnDash = "\xE2\x80\x93";

int distinctCycles(const std::vector<Occurrence> &occ, int from, int to, int *count = nullptr)
{
    std::set<Date> cycles;
    int n = 0;
    for (const Occurrence &o : occ) {
        if (o.offset >= from && o.offset <= to) {
            cycles.insert(o.cycleStart);
            ++n;
        }
    }
    if (count)
        *count = n;
    return static_cast<int>(cycles.size());
}

} // namespace

std::string patternWindowWords(int from, int to)
{
    if (to < 0) {
        if (from == to)
            return std::to_string(-from) + (from == -1 ? " day" : " days") + " before your period";
        return std::to_string(-to) + kEnDash + std::to_string(-from) + " days before your period";
    }
    if (from >= 0) {
        if (from == to)
            return "on day " + std::to_string(from + 1) + " of your period";
        return "on days " + std::to_string(from + 1) + kEnDash + std::to_string(to + 1)
               + " of your period";
    }
    return "around the day your period starts";
}

PatternReport findPatterns(const CycleLog &log, const std::vector<Cycle> &cycles, Date today)
{
    PatternReport out;
    std::vector<Date> starts;
    for (const Cycle &c : cycles) {
        if (!c.period.isVirtual)
            starts.push_back(c.start);
    }
    if (starts.size() < 2)
        return out;

    // Each logged sign gets an offset from the nearest period start.
    std::map<std::string, std::vector<Occurrence>> occ;
    std::set<Date> tracked;
    for (const auto &[date, record] : log.days()) {
        if (date > today)
            continue;
        const std::vector<std::string> signs = record.signs();
        if (signs.empty())
            continue;
        Date best = starts.front();
        for (Date s : starts) {
            if (std::abs(date - s) < std::abs(date - best))
                best = s;
        }
        const int offset = date - best;
        if (offset < rules::kPatternFrom || offset > rules::kPatternTo)
            continue;
        tracked.insert(best);
        for (const std::string &sign : signs)
            occ[sign].push_back({offset, best});
    }
    out.tracked = static_cast<int>(tracked.size());

    const int span = rules::kPatternWindow - 1;
    for (const auto &[sign, list] : occ) {
        int bestFrom = 0, bestCycles = -1, bestCount = 0;
        for (int a = rules::kPatternFrom; a <= rules::kPatternTo - span; ++a) {
            int count = 0;
            const int cyc = distinctCycles(list, a, a + span, &count);
            if (cyc > bestCycles || (cyc == bestCycles && count > bestCount)) {
                bestFrom = a;
                bestCycles = cyc;
                bestCount = count;
            }
        }
        if (bestCycles < rules::kPatternMinCycles
            || static_cast<double>(bestCount) / static_cast<double>(list.size())
                   < rules::kPatternShare)
            continue;
        // Shrink the window to the offsets actually seen ("days 1–2", not "0–3").
        int lo = bestFrom + span, hi = bestFrom;
        for (const Occurrence &o : list) {
            if (o.offset >= bestFrom && o.offset <= bestFrom + span) {
                lo = std::min(lo, o.offset);
                hi = std::max(hi, o.offset);
            }
        }
        out.list.push_back({sign, signLabel(sign), lo, hi, bestCycles, out.tracked,
                            patternWindowWords(lo, hi)});
    }
    std::stable_sort(out.list.begin(), out.list.end(),
                     [](const Pattern &a, const Pattern &b) { return a.cycles > b.cycles; });

    std::vector<std::pair<std::string, std::size_t>> bySize;
    for (const auto &[sign, list] : occ)
        bySize.emplace_back(sign, list.size());
    std::stable_sort(bySize.begin(), bySize.end(),
                     [](const auto &a, const auto &b) { return a.second > b.second; });
    if (bySize.size() > 7)
        bySize.resize(7);
    for (const auto &entry : bySize) {
        PatternGridRow row{entry.first, signLabel(entry.first), {}};
        for (int offset = -7; offset <= 5; ++offset)
            row.counts.push_back(distinctCycles(occ[entry.first], offset, offset));
        out.grid.push_back(row);
    }
    return out;
}

std::vector<Pattern> headsUps(const PatternReport &patterns, Date mostLikelyStart,
                              Date today, bool late)
{
    std::vector<Pattern> out;
    if (late)
        return out;
    for (const Pattern &p : patterns.list) {
        const Date from = mostLikelyStart + p.from;
        const Date to = mostLikelyStart + p.to;
        if (to >= today && from <= today + rules::kHeadsUpDays)
            out.push_back(p);
    }
    return out;
}

} // namespace cadence

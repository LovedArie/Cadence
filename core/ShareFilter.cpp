#include "ShareFilter.h"

#include "Rules.h"

namespace cadence {

namespace {

template <typename Pick>
std::vector<SharedSigns> recentSigns(const CycleLog &log, Date today, Pick pick)
{
    std::vector<SharedSigns> out;
    for (Date d = today - (rules::kSharedSignDays - 1); d <= today; d += 1) {
        const DayRecord *r = log.find(d);
        if (!r || r->isPrivate)
            continue;
        std::vector<std::string> signs = pick(*r);
        if (!signs.empty())
            out.push_back({d, std::move(signs)});
    }
    return out;
}

} // namespace

SharedView filterForViewer(const CycleLog &log, const Analysis &a, const ShareScope &scope,
                           Date today)
{
    SharedView v;
    v.name = log.setup.name.empty() ? "Her" : log.setup.name;
    v.updated = today;
    if (scope.period) v.layers.push_back("period");
    if (scope.predict) v.layers.push_back("predict");
    if (scope.phase) v.layers.push_back("phase");
    if (scope.fertile) v.layers.push_back("fertile");
    if (scope.body) v.layers.push_back("body");
    if (scope.feel) v.layers.push_back("feel");
    if (scope.markers) v.layers.push_back("signals");
    if (a.empty)
        return v;

    const auto isPrivate = [&log](Date d) {
        const DayRecord *r = log.find(d);
        return r && r->isPrivate;
    };

    if (scope.period) {
        std::vector<Date> days;
        for (const Cycle &c : a.cycles) {
            if (c.period.isVirtual || c.start < today - rules::kSharedHistoryDays)
                continue;
            for (Date d = c.period.start; d <= c.period.end; d += 1) {
                const DayRecord *r = log.find(d);
                if (r && !r->isPrivate && isBleeding(r->flow))
                    days.push_back(d);
            }
        }
        v.periodDays = std::move(days);
    }
    if (scope.predict) {
        v.late = a.late;
        if (!a.late) {
            v.next = SharedPrediction{a.next.lo, a.next.mostLikely, a.next.hi};
            v.periodLength = a.periodLength;
        }
        for (const PredictedCycle &later : a.ahead)
            v.ahead.push_back({later.lo, later.hi});
    }
    if (scope.phase) {
        v.phase = a.phase;
        if (scope.period)
            v.cycleDay = a.cycleDay;
    }
    if (scope.fertile && log.setup.mode != Mode::Hbc && log.settings.showFertility && !a.late)
        v.fertile = SharedRange{a.fertileFrom, a.fertileTo};
    if (scope.body) {
        v.body = recentSigns(log, today, [](const DayRecord &r) {
            std::vector<std::string> s = r.pain;
            s.insert(s.end(), r.body.begin(), r.body.end());
            return s;
        });
    }
    if (scope.feel)
        v.feel = recentSigns(log, today, [](const DayRecord &r) { return r.feel; });
    if (scope.markers) {
        std::vector<SharedSignal> found;
        for (Date d = a.currentCycle().start; d <= today; d += 1) {
            const DayRecord *r = log.find(d);
            if (!r || isPrivate(d))
                continue;
            SharedSignal s;
            s.day = d;
            if (r->temp && !r->tempOff)
                s.temp = r->temp;
            s.lh = r->lh;
            s.mucus = r->mucus;
            if (s.temp || s.lh != LhTest::None || s.mucus != Mucus::None)
                found.push_back(s);
        }
        v.markers = std::move(found);
    }
    return v; // never: note, sex, tags, private days, flags, patterns
}

int paddedSnapshotSize(int payloadBytes)
{
    const int step = rules::kSnapshotStep;
    return (payloadBytes + 1 + step - 1) / step * step;
}

} // namespace cadence

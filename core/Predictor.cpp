#include "Predictor.h"

#include "OvulationDetector.h"
#include "Rules.h"

#include <algorithm>
#include <cmath>

namespace cadence {

namespace {

bool isStrongMarker(Marker m) { return m == Marker::Temperature || m == Marker::Lh; }

bool fertilityShown(const CycleLog &log)
{
    return log.setup.mode != Mode::Hbc && log.settings.showFertility;
}

} // namespace

Analysis analyze(const CycleLog &log, Date today)
{
    using namespace rules;

    Analysis out;
    out.today = today;

    Derivation derived = deriveCycles(log, today);
    const OvulationResolver resolver;
    for (Cycle &c : derived.cycles)
        c.ovulation = resolver.resolve(c, cycleDays(log, c, today));
    out.cycles = std::move(derived.cycles);
    out.pending = std::move(derived.pending);
    out.between = std::move(derived.between);
    const std::vector<Cycle> &cycles = out.cycles;

    // --- §8.8.3 learning set: usable cycles, newest first, at most 12 ---
    const bool lengthGiven = log.setup.cycleLength > 0;
    const double priorMean = lengthGiven ? log.setup.cycleLength : kPriorMean;
    const double priorSd = lengthGiven ? kPriorSdKnown : kPriorSdUnknown;

    std::vector<const Cycle *> usable;
    for (const Cycle &c : cycles) {
        if (c.usable)
            usable.push_back(&c);
    }
    std::vector<int> learn;
    std::vector<Date> learnStarts;
    for (std::size_t i = usable.size(); i-- > 0 && learn.size() < static_cast<std::size_t>(kLearnMax);) {
        learn.push_back(*usable[i]->length);
        learnStarts.push_back(usable[i]->start);
    }
    out.stats = weightedStats(learn, priorMean, priorSd);
    for (std::size_t k = 0; k < learn.size(); ++k)
        out.used.push_back({learnStarts[k], learn[k], out.stats.weights[k]});
    const WeightedStats &stats = out.stats;

    // --- §8.8.4 her luteal length, from temperature- or LH-marked cycles ---
    std::vector<int> luteals;
    for (const Cycle *c : usable) {
        if (!c->ovulation || !isStrongMarker(c->ovulation->marker))
            continue;
        const int l = *c->length - c->ovulation->day;
        if (l >= kLutealMin && l <= kLutealMax)
            luteals.push_back(l);
    }
    double lutealSum = 0;
    for (int l : luteals)
        lutealSum += l;
    const double n1 = static_cast<double>(luteals.size()) + 1.0;
    out.luteal = (lutealSum + kLutealPrior) / n1;
    double lutealVar = 0;
    for (int l : luteals)
        lutealVar += (l - out.luteal) * (l - out.luteal);
    out.lutealSd = std::max(kMinSd, std::sqrt((lutealVar + kLutealSdPrior * kLutealSdPrior) / n1));
    out.lutealCount = static_cast<int>(luteals.size());
    const double luteal = out.luteal, lutealSd = out.lutealSd;

    // --- period length: the last 6 finished, logged periods ---
    const Cycle *cur = cycles.empty() ? nullptr : &cycles.back();
    std::vector<int> finished;
    for (const Cycle &c : cycles) {
        if (!c.period.isVirtual && (&c != cur || c.period.end < today - 1))
            finished.push_back(c.period.length);
    }
    if (finished.size() > static_cast<std::size_t>(kPeriodWindow))
        finished.erase(finished.begin(), finished.end() - kPeriodWindow);
    double periodSum = log.setup.periodLength > 0 ? log.setup.periodLength : kPriorPeriodLength;
    for (int p : finished)
        periodSum += p;
    out.periodLength = roundHalfUp(periodSum / (static_cast<double>(finished.size()) + 1.0));

    out.empty = cur == nullptr;
    if (!cur)
        return out;
    out.current = cur->index;

    const Date start = cur->start;
    const int cycleDay = today - start + 1;
    out.cycleDay = cycleDay;
    const int lutealDays = roundHalfUp(luteal);
    const int meanDays = roundHalfUp(stats.mean);
    const int loDays = roundHalfUp(stats.mean - kZ80 * stats.sd);
    const int hiDays = roundHalfUp(stats.mean + kZ80 * stats.sd);

    // --- next period: a strong marker beats the calendar (§8.8.4) ---
    const bool hbc = log.setup.mode == Mode::Hbc;
    const Ovulation *marker = (!hbc && cur->ovulation && isStrongMarker(cur->ovulation->marker))
                                  ? &*cur->ovulation : nullptr;
    OvulationEstimate &ov = out.ovulation;
    PredictedCycle &next = out.next;
    if (marker) {
        const int half = std::max(1, roundHalfUp(kZ80 * lutealSd));
        next.mostLikely = start + (marker->day + lutealDays);
        next.lo = next.mostLikely - half;
        next.hi = next.mostLikely + half;
        out.method = marker->marker == Marker::Temperature ? Method::Temperature : Method::Lh;
        ov = {marker->day, marker->day, marker->day, marker->marker, marker->confidence, {}};
    } else {
        next.lo = start + loDays;
        next.hi = start + hiDays;
        next.mostLikely = start + meanDays;
        out.method = Method::History;
        ov.lo = loDays - lutealDays;
        ov.mid = meanDays - lutealDays;
        ov.hi = hiDays - lutealDays;
        if (cur->ovulation) {
            ov.marker = cur->ovulation->marker;
            ov.confidence = cur->ovulation->confidence;
            if (ov.marker == Marker::Mucus)
                ov.mucusDay = cur->ovulation->day;
        }
    }
    ov.lo = std::max(ov.lo, kEarliestOvulationDay);
    ov.mid = std::max(ov.mid, ov.lo);
    ov.hi = std::max(ov.hi, ov.mid);

    out.late = today > next.hi;
    out.fertileFrom = start + (ov.lo - 1 - 5);
    out.fertileTo = start + (ov.hi - 1);

    // --- §8.8.8 ovulation date and its spread, for the percentages ---
    out.ovulationDate = start + (ov.mid - 1);
    if (marker)
        out.ovulationSd = marker->marker == Marker::Temperature ? 0.0 : kLhSd;
    else
        out.ovulationSd = std::sqrt(stats.sd * stats.sd + lutealSd * lutealSd);

    // A future cycle starting around `ml` (spread `startSd`) gets its own estimate.
    const auto futureOvulation = [&](PredictedCycle &cycle, Date ml, double startSd) {
        const double sd = std::sqrt(startSd * startSd + stats.sd * stats.sd + lutealSd * lutealSd);
        const Date centre = ml + (meanDays - lutealDays - 1);
        const int half = roundHalfUp(kZ80 * sd);
        cycle.ovulation = centre;
        cycle.ovulationSd = sd;
        cycle.fertileFrom = centre - 5 - half;
        cycle.fertileTo = centre + half;
    };
    const double baseSd = (next.hi - next.lo) / 2.0 / kZ80;
    const Date anchor = out.late ? today + 1 : next.mostLikely;
    futureOvulation(next, anchor, baseSd);
    for (int k = 1; k < kCyclesAhead; ++k) {
        PredictedCycle later;
        later.mostLikely = anchor + roundHalfUp(k * stats.mean);
        const int half = roundHalfUp(kZ80 * std::sqrt(baseSd * baseSd + k * stats.sd * stats.sd));
        later.lo = later.mostLikely - half;
        later.hi = later.mostLikely + half;
        futureOvulation(later, later.mostLikely, half / kZ80);
        out.ahead.push_back(later);
    }

    // --- §8.8.5 track record: re-run the prediction with earlier cycles only ---
    std::vector<TrackRow> rows;
    for (std::size_t j = 3; j < usable.size(); ++j) {
        std::vector<int> prior;
        const std::size_t from = j > static_cast<std::size_t>(kLearnMax) ? j - kLearnMax : 0;
        for (std::size_t i = j; i-- > from;)
            prior.push_back(*usable[i]->length);
        const WeightedStats s = weightedStats(prior, priorMean, priorSd);
        TrackRow row;
        row.start = usable[j]->start;
        row.length = *usable[j]->length;
        row.lo = roundHalfUp(s.mean - kZ80 * s.sd);
        row.hi = roundHalfUp(s.mean + kZ80 * s.sd);
        row.hit = row.length >= row.lo && row.length <= row.hi;
        rows.push_back(row);
    }
    if (rows.size() > 6)
        rows.erase(rows.begin(), rows.end() - 6);
    out.track = rows;

    // --- §8.8.6 atlas day: the follicular part stretches, the luteal part holds ---
    const int expectedLength = marker ? marker->day + lutealDays : meanDays;
    const int ovulationDay = std::max(2, expectedLength - lutealDays);
    double atlas;
    if (cycleDay <= ovulationDay)
        atlas = 1.0 + (cycleDay - 1) * 13.0 / (ovulationDay - 1);
    else
        atlas = 14.0 + (cycleDay - ovulationDay) * 14.0 / std::max(1, expectedLength - ovulationDay);
    out.atlasDay = std::min(28, std::max(1, roundHalfUp(atlas)));

    // --- §8.8.7 phase today ---
    const DayRecord todayRecord = log.at(today);
    const bool bleedingNow = isBleeding(todayRecord.flow)
                             || (cycleDay <= std::max(out.periodLength, cur->period.length)
                                 && cur->period.end >= today - 1);
    if (hbc)
        out.phase = bleedingNow ? Phase::WithdrawalBleed : Phase::OnBirthControl;
    else if (bleedingNow)
        out.phase = Phase::Menstrual;
    else if (cycleDay < ov.mid - 1)
        out.phase = Phase::Follicular;
    else if (cycleDay <= ov.mid + 1 && !(marker && today > start + marker->day))
        out.phase = Phase::Ovulatory;
    else
        out.phase = Phase::Luteal;
    if (out.phase == Phase::Menstrual && out.atlasDay > 5)
        out.atlasDay = std::min(cycleDay, 5);

    // --- chance today (ADR-008: chance words, never "safe") ---
    if (fertilityShown(log) && !out.late) {
        FertilityToday f;
        f.inWindow = today >= out.fertileFrom && today <= out.fertileTo;
        const bool afterConfirmed = marker && marker->marker == Marker::Temperature
                                    && today > start + (marker->day - 1);
        const Chance c = chanceAt(today, out.ovulationDate, out.ovulationSd);
        f.window = c.window;
        f.pregnancy = c.pregnancy;
        f.mucusSign = todayRecord.mucus == Mucus::Watery || todayRecord.mucus == Mucus::EggWhite;
        if (afterConfirmed)
            f.level = ChanceLevel::AfterOvulation;
        else if (c.pregnancy < kChanceLower)
            f.level = ChanceLevel::Lower;
        else if (c.pregnancy < kChanceMedium)
            f.level = ChanceLevel::Medium;
        else
            f.level = ChanceLevel::Higher;
        out.fertility = f;
    }

    out.learning = stats.n < 3 ? Learning::Learning
                   : stats.n < 6 ? Learning::GettingThere : Learning::Learned;

    out.patterns = findPatterns(log, cycles, today);
    out.headsUps = headsUps(out.patterns, next.mostLikely, today, out.late);
    out.flags = evaluateFlags({log, cycles, out.between, stats, start, today});
    return out;
}

std::optional<Chance> chanceOnDate(const CycleLog &log, const Analysis &a, Date date)
{
    if (a.empty || !fertilityShown(log))
        return std::nullopt;
    if (date < a.currentCycle().start || a.late)
        return std::nullopt;
    if (date < a.next.mostLikely)
        return chanceAt(date, a.ovulationDate, a.ovulationSd);
    const PredictedCycle *cycle = &a.next;
    for (const PredictedCycle &later : a.ahead) {
        if (date >= later.mostLikely)
            cycle = &later;
    }
    return chanceAt(date, cycle->ovulation, cycle->ovulationSd);
}

std::vector<ChanceDay> chanceSeries(const CycleLog &log, const Analysis &a, WhichCycle which)
{
    std::vector<ChanceDay> out;
    if (a.empty || a.late)
        return out;
    Date from, to;
    if (which == WhichCycle::Next) {
        from = a.next.mostLikely;
        to = a.ahead.empty() ? a.next.mostLikely + (roundHalfUp(a.stats.mean) - 1)
                             : a.ahead.front().mostLikely - 1;
    } else {
        from = a.currentCycle().start;
        to = a.next.mostLikely - 1;
    }
    for (Date d = from; d <= to; d += 1) {
        const std::optional<Chance> c = chanceOnDate(log, a, d);
        if (!c)
            return {};
        out.push_back({d, d - from + 1, *c});
    }
    return out;
}

} // namespace cadence

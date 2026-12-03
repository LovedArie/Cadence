#include "OvulationDetector.h"

#include "Rules.h"

#include <algorithm>

namespace cadence {

namespace {

struct Reading {
    Date day;
    double temp;
};

bool isWet(Mucus m) { return m == Mucus::Watery || m == Mucus::EggWhite; }
bool isDry(Mucus m) { return m == Mucus::Dry || m == Mucus::Sticky || m == Mucus::Creamy; }

} // namespace

std::optional<Ovulation> TemperatureShift::detect(const Cycle &cycle,
                                                  const CycleDayList &days) const
{
    std::vector<Reading> t;
    for (const auto &[day, record] : days) {
        if (record->temp && !record->tempOff)
            t.push_back({day, *record->temp});
    }
    for (std::size_t i = 6; i + 2 < t.size(); ++i) {
        if (t[i - 1].day - t[i - 6].day > rules::kSixSpanDays - 1)
            continue;
        double cover = t[i - 6].temp;
        for (std::size_t k = i - 5; k < i; ++k)
            cover = std::max(cover, t[k].temp);
        const Reading &first = t[i];
        const Reading &second = t[i + 1];
        const Reading &third = t[i + 2];
        if (first.temp > cover && second.temp > cover && third.temp > cover) {
            const int day = first.day - cycle.start;
            // 1e-9: 36.53 − 36.33 must count as 0.2 despite binary floats.
            if (third.temp - cover >= rules::kTempShift - 1e-9)
                return Ovulation{day, Marker::Temperature, Confidence::Confirmed, third.day};
            if (i + 3 < t.size() && t[i + 3].temp > cover)
                return Ovulation{day, Marker::Temperature, Confidence::Confirmed, t[i + 3].day};
        }
    }
    return std::nullopt;
}

std::optional<Ovulation> LhSurge::detect(const Cycle &cycle, const CycleDayList &days) const
{
    for (const auto &[day, record] : days) {
        if (record->lh == LhTest::Positive)
            return Ovulation{day - cycle.start + 2, Marker::Lh, Confidence::Likely, day};
    }
    return std::nullopt;
}

std::optional<Ovulation> MucusPeak::detect(const Cycle &cycle, const CycleDayList &days) const
{
    std::optional<Date> peak;
    for (std::size_t i = 0; i < days.size(); ++i) {
        const Date day = days[i].first;
        if (!isWet(days[i].second->mucus))
            continue;
        // The next mucus observation within three days decides.
        for (std::size_t j = i + 1; j < days.size(); ++j) {
            const Mucus later = days[j].second->mucus;
            if (later == Mucus::None || days[j].first - day > rules::kMucusLookahead)
                continue;
            if (isDry(later))
                peak = day;
            break;
        }
    }
    if (!peak)
        return std::nullopt;
    return Ovulation{*peak - cycle.start + 1, Marker::Mucus, Confidence::Possible, *peak};
}

OvulationResolver::OvulationResolver()
{
    m_detectors.push_back(std::make_unique<TemperatureShift>());
    m_detectors.push_back(std::make_unique<LhSurge>());
    m_detectors.push_back(std::make_unique<MucusPeak>());
}

std::optional<Ovulation> OvulationResolver::resolve(const Cycle &cycle,
                                                    const CycleDayList &days) const
{
    for (const auto &detector : m_detectors) {
        if (auto found = detector->detect(cycle, days))
            return found;
    }
    return std::nullopt;
}

} // namespace cadence

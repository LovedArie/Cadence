#pragma once

#include "CycleDeriver.h"

#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace cadence {

using CycleDayList = std::vector<std::pair<Date, const DayRecord *>>;

/// One way of finding ovulation in a cycle's logged days (§8.9).
/// Strategy: each marker is its own class, so adding one touches nothing else.
class OvulationDetector {
public:
    virtual ~OvulationDetector() = default;
    virtual std::optional<Ovulation> detect(const Cycle &cycle,
                                            const CycleDayList &days) const = 0;
};

/// Three readings each above the previous six, the third ≥ 0.2 °C above
/// the coverline (else a fourth above it). Ovulation = the day before
/// the first high reading. **Confirmed.**
class TemperatureShift final : public OvulationDetector {
public:
    std::optional<Ovulation> detect(const Cycle &cycle,
                                    const CycleDayList &days) const override;
};

/// First positive test → ovulation the next day (24–36 h). **Likely.**
class LhSurge final : public OvulationDetector {
public:
    std::optional<Ovulation> detect(const Cycle &cycle,
                                    const CycleDayList &days) const override;
};

/// Last egg-white or watery day before a drier day. **Possible** — it
/// never moves a prediction on its own.
class MucusPeak final : public OvulationDetector {
public:
    std::optional<Ovulation> detect(const Cycle &cycle,
                                    const CycleDayList &days) const override;
};

/// Picks the strongest marker: temperature > LH > mucus.
class OvulationResolver {
public:
    OvulationResolver();
    std::optional<Ovulation> resolve(const Cycle &cycle, const CycleDayList &days) const;

private:
    std::vector<std::unique_ptr<OvulationDetector>> m_detectors;
};

} // namespace cadence

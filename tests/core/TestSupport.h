#pragma once

#include "core/CycleLog.h"
#include "core/Predictor.h"

#include <cstdint>

namespace cadence::test {

/// A fixed "today" (2026-12-03), so no result ever depends on the clock.
inline const Date kToday = Date::fromYmd(2026, 12, 3);

/// A set-up log with nothing in it.
inline CycleLog blankLog()
{
    CycleLog log;
    log.setup.done = true;
    log.setup.periodLength = 5;
    return log;
}

/// Logs `length` bleeding days from `start`.
inline void addPeriod(CycleLog &log, Date start, int length, Flow flow = Flow::Medium)
{
    for (int i = 0; i < length; ++i) {
        DayRecord r = log.at(start + i);
        r.flow = flow;
        log.upsert(start + i, r);
    }
}

/// Small deterministic generator: the same test data on every machine.
/// (std:: distributions differ between standard libraries.)
class Random {
public:
    explicit Random(std::uint32_t seed) : m_state(seed) {}
    /// Uniform in [0, 1).
    double next()
    {
        m_state = m_state * 1664525u + 1013904223u;
        return (m_state >> 8) / 16777216.0;
    }
    /// Uniform integer in [lo, hi].
    int between(int lo, int hi) { return lo + static_cast<int>(next() * (hi - lo + 1)); }
    /// Roughly normal (sum of 12 uniforms), mean 0 and sd 1.
    double normal()
    {
        double sum = 0;
        for (int i = 0; i < 12; ++i)
            sum += next();
        return sum - 6.0;
    }

private:
    std::uint32_t m_state;
};

} // namespace cadence::test

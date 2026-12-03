#pragma once

#include "core/Date.h"
#include "core/Predictor.h"

#include <QString>

/// Small shared wording helpers for the view models. All UI wording that
/// depends on a rule lives in C++ so the honesty rules (arc42 §8.7) can be
/// tested; QML only lays text out.
namespace cadence::words {

inline QString text(const std::string &s) { return QString::fromStdString(s); }
inline QString shortDate(Date d) { return text(d.shortText()); }
inline QString weekdayDate(Date d) { return text(d.weekdayText()); }
inline QString range(Date a, Date b) { return text(rangeText(a, b)); }
inline QString percent(double fraction) { return text(percentText(fraction)); }
inline QString days(int n) { return n == 1 ? QStringLiteral("1 day") : QStringLiteral("%1 days").arg(n); }

/// The atlas's key for the phase; empty in birth-control mode.
QString phaseKey(Phase phase);
QString phaseLabel(Phase phase);

} // namespace cadence::words

#pragma once

#include "core/CycleLog.h"
#include "core/Date.h"

#include <QString>

namespace cadence {

/// The page she can print for a clinician (UC-08): her last cycles, the
/// "worth asking" flags, her patterns and a temperature chart.
///
/// One self-contained HTML file: no script, no link, no picture loaded
/// from anywhere, so it opens and prints the same on any device.
///
/// Never in it: notes, sex, tags, her name unless she asks, and anything
/// but the bleeding of a day she marked private. Flags she hid in the app
/// are included: hiding one quiets the card, it does not make it untrue.
namespace ReportBuilder {

inline constexpr int kCycles = 6;

struct Options {
    bool withName = false;
};

QString html(const CycleLog &log, Date today, const Options &options = {});

/// The log the report is computed from: private days keep only their
/// bleeding, and no flag is hidden.
CycleLog reportLog(const CycleLog &log);

} // namespace ReportBuilder

} // namespace cadence

#pragma once

#include "core/CycleLog.h"

#include <QDate>
#include <QJsonObject>
#include <QString>

namespace cadence {

/// The data file format (arc42 §8.2). Only what she logged and answered
/// is written; nothing derived.
namespace JsonCodec {

inline constexpr int kSchemaVersion = 1;

QJsonObject toJson(const CycleLog &log);

/// Reads a data file, or the prototype's state (its `sp`, `excl`, `gapAns`
/// names are accepted so the golden fixture loads unchanged).
/// Returns false and sets `error` when the document is not a Cadence log.
bool fromJson(const QJsonObject &json, CycleLog &log, QString *error = nullptr);

QJsonObject dayToJson(const DayRecord &record);
DayRecord dayFromJson(const QJsonObject &json);

/// Moves every date in the log by `days` — used to replay sample data
/// relative to today.
CycleLog shifted(const CycleLog &log, int days);

} // namespace JsonCodec

/// The one place core's `Date` meets `QDate` (docs/08_DevelopmentCase.md).
Date toDate(const QDate &date);
QDate toQDate(Date date);
QString toKey(Date date);

} // namespace cadence

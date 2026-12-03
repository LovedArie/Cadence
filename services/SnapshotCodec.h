#pragma once

#include "core/ShareFilter.h"

#include <QByteArray>

#include <optional>

namespace cadence {

/// A shared view as bytes, before it is sealed (ADR-006). Dates only —
/// never a time of day, so a Viewer cannot tell when she logged. A layer
/// that is not shared is absent from the bytes, not present and empty.
namespace SnapshotCodec {

inline constexpr int kFormat = 1;

QByteArray toBytes(const SharedView &view);
/// Nullopt when the bytes are not a snapshot of a format this app reads.
std::optional<SharedView> fromBytes(const QByteArray &bytes);

} // namespace SnapshotCodec

} // namespace cadence

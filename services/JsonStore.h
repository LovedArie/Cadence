#pragma once

#include "core/CycleLog.h"

#include <QString>

namespace cadence {

/// Loads and saves the log as one JSON file (arc42 §8.2).
///
/// Every save is atomic (`QSaveFile`: temp file, then rename), so a crash
/// leaves the old file intact. A file that cannot be read is moved aside
/// and never overwritten: don't destroy what might be recovered.
class JsonStore {
public:
    enum class LoadResult { Loaded, NoFile, Corrupt };

    explicit JsonStore(QString path);

    LoadResult load(CycleLog &log);
    bool save(const CycleLog &log);
    /// Deletes the file (UC-19 "delete everything").
    bool erase();

    QString path() const { return m_path; }
    /// Where a corrupt file was moved; empty unless load() returned Corrupt.
    QString movedAside() const { return m_movedAside; }
    QString errorText() const { return m_error; }

    /// The default location in the app's data folder.
    static QString defaultPath();

private:
    QString m_path;
    QString m_movedAside;
    QString m_error;
};

} // namespace cadence

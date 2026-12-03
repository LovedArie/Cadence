#pragma once

#include "JsonStore.h"
#include "core/CycleLog.h"
#include "core/Predictor.h"

#include <QObject>
#include <QString>

#include <memory>

namespace cadence {

/// Holds the log. Every edit goes through here: save, recompute, then
/// `changed()` (Controller; Observer through the signal — arc42 §5.3, §6 R1).
class CycleService : public QObject {
    Q_OBJECT
public:
    /// `store` may be null: then nothing is read or written (tests, demos).
    explicit CycleService(std::unique_ptr<JsonStore> store = nullptr, QObject *parent = nullptr);

    /// Loads the file. Call once after construction.
    void start();

    const CycleLog &log() const { return m_log; }
    const Analysis &analysis() const { return m_analysis; }
    Date today() const { return m_today; }
    /// Tests and the midnight rollover move "today"; core/ never reads a clock.
    void setToday(Date today);

    void upsertDay(Date date, const DayRecord &record);
    void setSetup(const Setup &setup);
    void setSettings(const Settings &settings);
    void answerGap(Date cycleStart, GapAnswer answer);
    void setExcluded(Date cycleStart, bool excluded);
    /// Hides a flag for 30 days (§8.11).
    void hideFlag(const QString &id);

    /// Replaces everything with the sample log, replayed so that it ends today.
    bool loadSample(const QString &path = QStringLiteral(":/sample/maya.json"));
    void replaceLog(const CycleLog &log);
    /// UC-19: removes every day, answer and setting, and the file itself.
    void eraseEverything();

    /// UC-19: her data as plain JSON, saved where she chooses.
    bool exportTo(const QString &path);
    /// Writes a whole file, replacing it safely; also takes an Android
    /// content:// address from the system file picker.
    static bool writeFile(const QString &path, const QByteArray &bytes);
    bool importFrom(const QString &path, QString *error = nullptr);

    /// Set when the data file could not be read and was moved aside.
    QString storageNotice() const { return m_notice; }
    QString storagePath() const;

signals:
    void changed();
    void saveFailed(const QString &why);

private:
    void commit();

    std::unique_ptr<JsonStore> m_store;
    CycleLog m_log;
    Analysis m_analysis;
    Date m_today;
    QString m_notice;
};

} // namespace cadence

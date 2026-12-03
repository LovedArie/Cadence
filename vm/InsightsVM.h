#pragma once

#include "services/CycleService.h"

#include <QObject>
#include <QVariantList>

namespace cadence {

/// "How I worked this out" (UC-04): the numbers behind a prediction, its
/// track record, her patterns, her cycle history and the day-by-day
/// chances (UC-22).
class InsightsVM : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool hasData READ hasData NOTIFY changed)
    Q_PROPERTY(QString learningText READ learningText NOTIFY changed)
    Q_PROPERTY(QVariantList facts READ facts NOTIFY changed)
    Q_PROPERTY(QVariantList usedCycles READ usedCycles NOTIFY changed)
    Q_PROPERTY(QString trackSummary READ trackSummary NOTIFY changed)
    Q_PROPERTY(QVariantList trackRows READ trackRows NOTIFY changed)
    Q_PROPERTY(QVariantList patterns READ patterns NOTIFY changed)
    Q_PROPERTY(QVariantList cycles READ cycles NOTIFY changed)
    Q_PROPERTY(bool chanceShown READ chanceShown NOTIFY changed)
    Q_PROPERTY(bool nextCycle READ nextCycle WRITE setNextCycle NOTIFY changed)
    Q_PROPERTY(QVariantList chanceDays READ chanceDays NOTIFY changed)

public:
    explicit InsightsVM(CycleService *service, QObject *parent = nullptr);

    bool hasData() const;
    QString learningText() const;
    /// {label, value, detail}: her usual cycle, its spread, luteal and period length.
    QVariantList facts() const;
    /// {startText, length, weight}: newest first; weight is 0–100.
    QVariantList usedCycles() const;
    QString trackSummary() const;
    /// {startText, length, rangeText, hit}
    QVariantList trackRows() const;
    /// {label, words, cycles, of}
    QVariantList patterns() const;
    /// {startKey, startText, lengthText, periodText, markerText, open,
    ///  suspect, missed, excluded}: newest first.
    QVariantList cycles() const;
    bool chanceShown() const;
    bool nextCycle() const { return m_nextCycle; }
    void setNextCycle(bool next);
    /// {dateText, cycleDay, fertileDay, pregnancy, bar, today}
    QVariantList chanceDays() const;

    Q_INVOKABLE void setExcluded(const QString &startKey, bool excluded);
    /// "real", "miss", or "" to take the answer back.
    Q_INVOKABLE void answerGap(const QString &startKey, const QString &answer);

signals:
    void changed();

private:
    const Analysis &a() const { return m_service->analysis(); }

    CycleService *m_service;
    bool m_nextCycle = false;
};

} // namespace cadence

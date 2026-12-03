#pragma once

#include "services/CycleService.h"

#include <QObject>
#include <QStringList>
#include <QVariantList>

namespace cadence {

/// The log sheet for one day (UC-01, UC-02). Every change is saved at once:
/// there is no Save button to forget.
class LogVM : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString dateKey READ dateKey NOTIFY changed)
    Q_PROPERTY(QString dateText READ dateText NOTIFY changed)
    Q_PROPERTY(bool isFuture READ isFuture NOTIFY changed)
    Q_PROPERTY(int flow READ flow NOTIFY changed)
    Q_PROPERTY(bool soak READ soak NOTIFY changed)
    Q_PROPERTY(bool askStart READ askStart NOTIFY changed)
    Q_PROPERTY(int startAnswer READ startAnswer NOTIFY changed)
    Q_PROPERTY(QStringList signs READ signs NOTIFY changed)
    Q_PROPERTY(int mucus READ mucus NOTIFY changed)
    Q_PROPERTY(QString tempText READ tempText NOTIFY changed)
    Q_PROPERTY(QString tempError READ tempError NOTIFY changed)
    Q_PROPERTY(bool tempOff READ tempOff NOTIFY changed)
    Q_PROPERTY(int lh READ lh NOTIFY changed)
    Q_PROPERTY(bool sex READ sex NOTIFY changed)
    Q_PROPERTY(QString note READ note NOTIFY changed)
    Q_PROPERTY(bool isPrivate READ isPrivate NOTIFY changed)
    Q_PROPERTY(bool markersShown READ markersShown NOTIFY changed)
    Q_PROPERTY(QString chanceText READ chanceText NOTIFY changed)
    Q_PROPERTY(QVariantList painOptions READ painOptions CONSTANT)
    Q_PROPERTY(QVariantList bodyOptions READ bodyOptions CONSTANT)
    Q_PROPERTY(QVariantList feelOptions READ feelOptions CONSTANT)

public:
    explicit LogVM(CycleService *service, QObject *parent = nullptr);

    QString dateKey() const;
    QString dateText() const;
    bool isFuture() const;
    int flow() const;
    bool soak() const;
    /// True when this bleeding day is close to the last start and unclassified.
    bool askStart() const;
    /// 0 unanswered, 1 new period, 2 between periods.
    int startAnswer() const;
    QStringList signs() const;
    int mucus() const;
    QString tempText() const;
    QString tempError() const { return m_tempError; }
    bool tempOff() const;
    int lh() const;
    bool sex() const;
    QString note() const;
    bool isPrivate() const;
    /// Mucus, temperature and LH are hidden in birth-control mode (§8.15).
    bool markersShown() const;
    /// Both chances for this date, or empty when fertility is not shown.
    QString chanceText() const;
    QVariantList painOptions() const;
    QVariantList bodyOptions() const;
    QVariantList feelOptions() const;

    /// Points the sheet at a day ("YYYY-MM-DD").
    Q_INVOKABLE void open(const QString &dateKey);
    Q_INVOKABLE void setFlow(int flow);
    Q_INVOKABLE void setSoak(bool soak);
    Q_INVOKABLE void setStartAnswer(int answer);
    /// `category` is pain, body or feel.
    Q_INVOKABLE void toggleSign(const QString &category, const QString &id);
    Q_INVOKABLE void setMucus(int mucus);
    /// Empty text clears it. Returns false (and sets tempError) for a typo.
    Q_INVOKABLE bool setTemp(const QString &text);
    Q_INVOKABLE void setTempOff(bool off);
    Q_INVOKABLE void setLh(int lh);
    Q_INVOKABLE void setSex(bool sex);
    Q_INVOKABLE void setNote(const QString &note);
    Q_INVOKABLE void setPrivate(bool isPrivate);
    Q_INVOKABLE void clearDay();

signals:
    void changed();

private:
    DayRecord record() const;
    void store(const DayRecord &record);

    CycleService *m_service;
    Date m_date;
    QString m_tempError;
};

} // namespace cadence

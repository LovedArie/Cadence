#pragma once

#include "services/AtlasLibrary.h"
#include "services/CycleService.h"

#include <QObject>
#include <QStringList>
#include <QVariantList>

namespace cadence {

/// The Today screen: this cycle at a glance, the 2-tap period log (Q7),
/// today's explanation and anything worth asking a clinician about.
class TodayVM : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool needsSetup READ needsSetup NOTIFY changed)
    Q_PROPERTY(bool empty READ empty NOTIFY changed)
    Q_PROPERTY(QString dateText READ dateText NOTIFY changed)
    Q_PROPERTY(QString todayKey READ todayKey NOTIFY changed)
    Q_PROPERTY(bool birthControl READ birthControl NOTIFY changed)
    Q_PROPERTY(int cycleDay READ cycleDay NOTIFY changed)
    Q_PROPERTY(QString phaseKey READ phaseKey NOTIFY changed)
    Q_PROPERTY(QString phaseLabel READ phaseLabel NOTIFY changed)
    Q_PROPERTY(bool predictionsOn READ predictionsOn NOTIFY changed)
    Q_PROPERTY(bool late READ late NOTIFY changed)
    Q_PROPERTY(QString lateText READ lateText NOTIFY changed)
    Q_PROPERTY(QString nextTitle READ nextTitle NOTIFY changed)
    Q_PROPERTY(QString nextDetail READ nextDetail NOTIFY changed)
    Q_PROPERTY(QVariantList ringDays READ ringDays NOTIFY changed)
    Q_PROPERTY(int ovulationIndex READ ovulationIndex NOTIFY changed)
    Q_PROPERTY(bool ovulationConfirmed READ ovulationConfirmed NOTIFY changed)
    Q_PROPERTY(int todayFlow READ todayFlow NOTIFY changed)
    Q_PROPERTY(bool todaySoak READ todaySoak NOTIFY changed)
    Q_PROPERTY(bool todayHasMore READ todayHasMore NOTIFY changed)
    Q_PROPERTY(bool hasPending READ hasPending NOTIFY changed)
    Q_PROPERTY(QString pendingText READ pendingText NOTIFY changed)
    Q_PROPERTY(bool hasGapQuestion READ hasGapQuestion NOTIFY changed)
    Q_PROPERTY(QString gapText READ gapText NOTIFY changed)
    Q_PROPERTY(QStringList headsUps READ headsUps NOTIFY changed)
    Q_PROPERTY(bool bodyShown READ bodyShown NOTIFY changed)
    Q_PROPERTY(QString atlasNote READ atlasNote NOTIFY changed)
    Q_PROPERTY(QString bodyText READ bodyText NOTIFY changed)
    Q_PROPERTY(QString mucusText READ mucusText NOTIFY changed)
    Q_PROPERTY(QString becauseText READ becauseText NOTIFY changed)
    Q_PROPERTY(QString atlasDayText READ atlasDayText NOTIFY changed)
    Q_PROPERTY(bool chanceShown READ chanceShown NOTIFY changed)
    Q_PROPERTY(QString pregnancyText READ pregnancyText NOTIFY changed)
    Q_PROPERTY(QString fertileDayText READ fertileDayText NOTIFY changed)
    Q_PROPERTY(QString chanceLevel READ chanceLevel NOTIFY changed)
    Q_PROPERTY(QString chanceNote READ chanceNote NOTIFY changed)
    Q_PROPERTY(double chanceBar READ chanceBar NOTIFY changed)
    Q_PROPERTY(QVariantList flags READ flags NOTIFY changed)
    Q_PROPERTY(QString storageNotice READ storageNotice NOTIFY changed)

public:
    TodayVM(CycleService *service, const AtlasLibrary *atlas, QObject *parent = nullptr);

    bool needsSetup() const;
    bool empty() const;
    QString dateText() const;
    QString todayKey() const;
    bool birthControl() const;
    int cycleDay() const;
    QString phaseKey() const;
    QString phaseLabel() const;
    bool predictionsOn() const;
    bool late() const;
    QString lateText() const;
    QString nextTitle() const;
    QString nextDetail() const;
    /// One entry per day of this cycle's ring: {kind, today}; kind is
    /// bleed, spot, range (next period may start), fertile or none.
    QVariantList ringDays() const;
    int ovulationIndex() const;
    bool ovulationConfirmed() const;
    int todayFlow() const;
    bool todaySoak() const;
    bool todayHasMore() const;
    bool hasPending() const;
    QString pendingText() const;
    bool hasGapQuestion() const;
    QString gapText() const;
    QStringList headsUps() const;
    bool bodyShown() const;
    QString atlasNote() const;
    QString bodyText() const;
    QString mucusText() const;
    QString becauseText() const;
    QString atlasDayText() const;
    bool chanceShown() const;
    QString pregnancyText() const;
    QString fertileDayText() const;
    QString chanceLevel() const;
    QString chanceNote() const;
    double chanceBar() const;
    QVariantList flags() const;
    QString storageNotice() const;

    /// 0 none, 1 spotting, 2 light, 3 medium, 4 heavy.
    Q_INVOKABLE void setTodayFlow(int flow);
    Q_INVOKABLE void setTodaySoak(bool soak);
    Q_INVOKABLE void answerPending(bool newPeriod);
    /// "real": it really was that long. "miss": she missed logging a period.
    Q_INVOKABLE void answerGap(const QString &answer);
    Q_INVOKABLE void hideFlag(const QString &id);

signals:
    void changed();

private:
    const Analysis &a() const { return m_service->analysis(); }
    const Cycle *gapCycle() const;

    CycleService *m_service;
    const AtlasLibrary *m_atlas;
};

} // namespace cadence

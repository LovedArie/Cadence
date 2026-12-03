#pragma once

#include "services/CycleService.h"

#include <QObject>
#include <QUrl>

namespace cadence {

/// Settings, set-up and the privacy controls (UC-18, UC-19).
class SettingsVM : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString name READ name WRITE setName NOTIFY changed)
    Q_PROPERTY(bool birthControl READ birthControl WRITE setBirthControl NOTIFY changed)
    Q_PROPERTY(bool showFertility READ showFertility WRITE setShowFertility NOTIFY changed)
    Q_PROPERTY(bool showPredictions READ showPredictions WRITE setShowPredictions NOTIFY changed)
    Q_PROPERTY(bool headsUps READ headsUps WRITE setHeadsUps NOTIFY changed)
    Q_PROPERTY(qreal textScale READ textScale WRITE setTextScale NOTIFY textScaleChanged)
    Q_PROPERTY(QString diagnostics READ diagnostics NOTIFY changed)
    Q_PROPERTY(QString message READ message NOTIFY messageChanged)

public:
    explicit SettingsVM(CycleService *service, QObject *parent = nullptr);

    QString name() const;
    void setName(const QString &name);
    bool birthControl() const;
    void setBirthControl(bool on);
    bool showFertility() const;
    void setShowFertility(bool on);
    bool showPredictions() const;
    void setShowPredictions(bool on);
    bool headsUps() const;
    void setHeadsUps(bool on);
    /// A preference of this device, not part of her log: 1.0 to 2.0.
    qreal textScale() const { return m_textScale; }
    void setTextScale(qreal scale);
    /// Versions and counts only — never a date, value or note (§8.6).
    QString diagnostics() const;
    QString message() const { return m_message; }

    /// Finishes set-up. Empty `lastStartKey` and zero lengths mean "not given".
    Q_INVOKABLE void completeSetup(const QString &name, const QString &lastStartKey,
                                   int cycleLength, int periodLength, bool birthControl);
    Q_INVOKABLE void loadSample();
    Q_INVOKABLE void exportTo(const QUrl &file);
    Q_INVOKABLE void importFrom(const QUrl &file);
    Q_INVOKABLE void eraseEverything();
    /// "2026-12-03" for N days before today: the set-up date picker's values.
    Q_INVOKABLE QString daysAgoKey(int days) const;
    Q_INVOKABLE QString daysAgoText(int days) const;

signals:
    void changed();
    void messageChanged();
    void textScaleChanged();

private:
    void say(const QString &message);

    CycleService *m_service;
    QString m_message;
    qreal m_textScale = 1.0;
};

} // namespace cadence

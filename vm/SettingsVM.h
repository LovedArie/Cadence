#pragma once

#include "services/CycleService.h"
#include "services/ReminderService.h"

#include <QObject>
#include <QUrl>

#include <functional>

namespace cadence {

/// Settings, set-up and the privacy controls (UC-18, UC-19).
class SettingsVM : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString name READ name WRITE setName NOTIFY changed)
    Q_PROPERTY(bool birthControl READ birthControl WRITE setBirthControl NOTIFY changed)
    Q_PROPERTY(bool showFertility READ showFertility WRITE setShowFertility NOTIFY changed)
    Q_PROPERTY(bool showPredictions READ showPredictions WRITE setShowPredictions NOTIFY changed)
    Q_PROPERTY(bool headsUps READ headsUps WRITE setHeadsUps NOTIFY changed)
    Q_PROPERTY(bool remindersAvailable READ remindersAvailable CONSTANT)
    Q_PROPERTY(bool remindersAllowed READ remindersAllowed NOTIFY changed)
    Q_PROPERTY(bool periodReminder READ periodReminder WRITE setPeriodReminder NOTIFY changed)
    Q_PROPERTY(int reminderDaysBefore READ reminderDaysBefore WRITE setReminderDaysBefore NOTIFY changed)
    Q_PROPERTY(bool dailyReminder READ dailyReminder WRITE setDailyReminder NOTIFY changed)
    Q_PROPERTY(int dailyReminderMinute READ dailyReminderMinute WRITE setDailyReminderMinute NOTIFY changed)
    Q_PROPERTY(QString dailyReminderTime READ dailyReminderTime NOTIFY changed)
    Q_PROPERTY(bool discreetReminders READ discreetReminders WRITE setDiscreetReminders NOTIFY changed)
    Q_PROPERTY(QString reminderPreview READ reminderPreview NOTIFY changed)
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
    /// Reminders (UC-21). Without a reminder service (tests, systems with
    /// no notifications) they are shown as unavailable.
    void setReminders(ReminderService *reminders) { m_reminders = reminders; }
    bool remindersAvailable() const { return m_reminders && m_reminders->isAvailable(); }
    bool remindersAllowed() const { return m_reminders && m_reminders->isAllowed(); }
    bool periodReminder() const;
    void setPeriodReminder(bool on);
    int reminderDaysBefore() const;
    void setReminderDaysBefore(int days);
    bool dailyReminder() const;
    void setDailyReminder(bool on);
    int dailyReminderMinute() const;
    void setDailyReminderMinute(int minute);
    QString dailyReminderTime() const;
    bool discreetReminders() const;
    void setDiscreetReminders(bool on);
    /// Exactly what a period reminder will say with the current choice.
    QString reminderPreview() const;
    Q_INVOKABLE void sendTestReminder();
    /// The system's answer to "allow notifications?" may have changed
    /// while the app was in the background.
    void recheckPermission() { emit changed(); }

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
    /// The printable page for a clinician (UC-08), as one HTML file.
    Q_INVOKABLE void saveReport(const QUrl &file, bool withName);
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

    void editReminders(const std::function<void(ReminderSettings &)> &edit, bool turningOn = false);

    CycleService *m_service;
    ReminderService *m_reminders = nullptr;
    QString m_message;
    qreal m_textScale = 1.0;
};

} // namespace cadence

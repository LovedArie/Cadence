#pragma once

#include "core/ReminderPlan.h"

#include <QDateTime>
#include <QList>
#include <QObject>
#include <QString>

#include <functional>

namespace cadence {

class CycleService;

/// One notification as the system sees it.
struct Notice {
    QDateTime when; ///< local time
    QString title;
    QString text;

    bool operator==(const Notice &o) const
    {
        return when == o.when && title == o.title && text == o.text;
    }
};

/// The system's notification service. Android has one; where there is
/// none, reminders are shown as unavailable instead of silently lost.
class ReminderBackend {
public:
    virtual ~ReminderBackend() = default;
    virtual bool isAvailable() const = 0;
    /// Has she allowed Cadence to notify?
    virtual bool isAllowed() const = 0;
    /// Shows the system's own permission question.
    virtual void ask() = 0;
    /// Replaces every waiting reminder with `notices`.
    virtual void replaceAll(const QList<Notice> &notices) = 0;
    virtual void showNow(const Notice &notice) = 0;
};

/// The backend for this system; never null.
ReminderBackend *systemReminderBackend();

/// Keeps the system's waiting reminders equal to the plan (UC-21): after
/// every change to the log it plans again and replaces the old set.
class ReminderService : public QObject {
    Q_OBJECT

public:
    ReminderService(CycleService *service, ReminderBackend *backend, QObject *parent = nullptr);

    bool isAvailable() const { return m_backend->isAvailable(); }
    bool isAllowed() const { return m_backend->isAllowed(); }
    void ask() { m_backend->ask(); }
    /// The clock, replaceable in tests.
    void setClock(std::function<QDateTime()> clock) { m_clock = std::move(clock); }

    /// What a reminder says. Discreet: no period words (§8.6, S4).
    static QString titleFor(ReminderKind kind, bool discreet);
    static QString textFor(ReminderKind kind, bool discreet);

    /// A sample of the period reminder, with her current wording choice.
    void showTest();

public slots:
    void refresh();

private:
    CycleService *m_service;
    ReminderBackend *m_backend;
    std::function<QDateTime()> m_clock;
    QList<Notice> m_last;
    bool m_started = false;
};

} // namespace cadence

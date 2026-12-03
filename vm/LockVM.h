#pragma once

#include "services/AppLock.h"

#include <QObject>
#include <QTimer>

#include <functional>

namespace cadence {

class CycleService;

/// The app lock's screen state (UC-18): locked at start and after a
/// minute in the background, when she has set a PIN.
class LockVM : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool enabled READ enabled NOTIFY changed)
    Q_PROPERTY(bool locked READ locked NOTIFY changed)
    Q_PROPERTY(int waitSeconds READ waitSeconds NOTIFY waitChanged)
    Q_PROPERTY(QString message READ message NOTIFY changed)

public:
    /// Seconds in the background after which the app locks again (§8.6).
    static constexpr int kRelockSeconds = 60;

    LockVM(AppLock *lock, CycleService *service, QObject *parent = nullptr);

    bool enabled() const { return m_lock->isEnabled(); }
    bool locked() const { return m_locked; }
    int waitSeconds() const;
    QString message() const { return m_message; }

    /// The clock, replaceable in tests.
    void setClock(std::function<QDateTime()> clock) { m_clock = std::move(clock); }
    /// The app went to the background or came back.
    void setActive(bool active);

    Q_INVOKABLE bool acceptable(const QString &pin) const { return AppLock::isAcceptable(pin); }
    Q_INVOKABLE bool unlock(const QString &pin);
    Q_INVOKABLE bool setPin(const QString &pin);
    /// Needs the current PIN, so a borrowed phone cannot switch the lock off.
    Q_INVOKABLE bool removePin(const QString &pin);
    Q_INVOKABLE void lockNow();
    /// The only way back in without the PIN: everything on this device goes.
    Q_INVOKABLE void eraseAndUnlock();

signals:
    void changed();
    void waitChanged();

private:
    void setLocked(bool locked, const QString &message = {});
    QString waitMessage() const;

    AppLock *m_lock;
    CycleService *m_service;
    std::function<QDateTime()> m_clock;
    QTimer m_tick;
    QDateTime m_leftAt;
    bool m_locked = false;
    QString m_message;
};

} // namespace cadence

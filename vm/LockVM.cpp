#include "LockVM.h"

#include "services/CycleService.h"
#include "services/Platform.h"

namespace cadence {

LockVM::LockVM(AppLock *lock, CycleService *service, QObject *parent)
    : QObject(parent), m_lock(lock), m_service(service),
      m_clock([] { return QDateTime::currentDateTimeUtc(); }), m_locked(lock->isEnabled())
{
    m_tick.setInterval(1000);
    connect(&m_tick, &QTimer::timeout, this, [this] {
        emit waitChanged();
        if (waitSeconds() == 0) {
            m_tick.stop();
            if (m_locked)
                setLocked(true);
        }
    });
    if (m_locked && waitSeconds() > 0) {
        m_message = waitMessage();
        m_tick.start();
    }
    platform::setScreenHidden(m_lock->isEnabled());
}

int LockVM::waitSeconds() const { return m_lock->secondsToWait(m_clock()); }

QString LockVM::waitMessage() const
{
    const int s = waitSeconds();
    return s >= 120 ? QStringLiteral("Too many tries. Try again in about %1 minutes.").arg((s + 59) / 60)
                    : QStringLiteral("Too many tries. Try again in %1 seconds.").arg(s);
}

void LockVM::setLocked(bool locked, const QString &message)
{
    m_locked = locked;
    m_message = message;
    emit changed();
}

void LockVM::setActive(bool active)
{
    if (!active) {
        if (!m_leftAt.isValid())
            m_leftAt = m_clock();
        return;
    }
    const bool away = m_leftAt.isValid() && m_leftAt.secsTo(m_clock()) >= kRelockSeconds;
    m_leftAt = QDateTime();
    if (away && m_lock->isEnabled() && !m_locked)
        setLocked(true);
}

bool LockVM::unlock(const QString &pin)
{
    if (!m_locked)
        return true;
    if (waitSeconds() > 0) {
        setLocked(true, waitMessage());
        return false;
    }
    if (m_lock->check(pin, m_clock())) {
        setLocked(false);
        return true;
    }
    if (waitSeconds() > 0) {
        setLocked(true, waitMessage());
        emit waitChanged();
        m_tick.start();
    } else {
        const int left = AppLock::kFreeTries - m_lock->failedTries();
        setLocked(true, left == 1 ? QStringLiteral("That PIN is not right. 1 try left before a wait.")
                                  : QStringLiteral("That PIN is not right. %1 tries left before a wait.")
                                        .arg(left));
    }
    return false;
}

bool LockVM::setPin(const QString &pin)
{
    if (!m_lock->setPin(pin))
        return false;
    platform::setScreenHidden(true);
    emit changed();
    return true;
}

bool LockVM::removePin(const QString &pin)
{
    if (!m_lock->check(pin, m_clock())) {
        m_message = waitSeconds() > 0 ? waitMessage() : QStringLiteral("That PIN is not right.");
        emit changed();
        return false;
    }
    m_lock->clear();
    platform::setScreenHidden(false);
    setLocked(false);
    return true;
}

void LockVM::lockNow()
{
    if (m_lock->isEnabled())
        setLocked(true);
}

void LockVM::eraseAndUnlock()
{
    m_service->eraseEverything();
    m_lock->clear();
    m_tick.stop();
    platform::setScreenHidden(false);
    setLocked(false);
    emit waitChanged();
}

} // namespace cadence

#include "AppLock.h"

#include <QMessageAuthenticationCode>
#include <QRandomGenerator>
#include <QSettings>

#include <algorithm>

namespace cadence {

namespace {

const QLatin1String kHash("lock/hash");
const QLatin1String kSalt("lock/salt");
const QLatin1String kRounds("lock/iterations");
const QLatin1String kFailed("lock/failed");
const QLatin1String kWaitUntil("lock/waitUntil");

/// Compares every byte, so the time taken does not hint at where two
/// hashes first differ.
bool sameBytes(const QByteArray &a, const QByteArray &b)
{
    if (a.size() != b.size())
        return false;
    unsigned char diff = 0;
    for (qsizetype i = 0; i < a.size(); ++i)
        diff |= static_cast<unsigned char>(a[i] ^ b[i]);
    return diff == 0;
}

} // namespace

AppLock::AppLock(QSettings *settings) : m_settings(settings) {}

bool AppLock::isEnabled() const { return !m_settings->value(kHash).toByteArray().isEmpty(); }

bool AppLock::isAcceptable(const QString &pin)
{
    if (pin.size() < kMinDigits || pin.size() > kMaxDigits)
        return false;
    return std::all_of(pin.begin(), pin.end(),
                       [](QChar c) { return c >= QLatin1Char('0') && c <= QLatin1Char('9'); });
}

QByteArray AppLock::stretch(const QByteArray &password, const QByteArray &salt, int iterations,
                            int length)
{
    QByteArray out;
    for (quint32 block = 1; out.size() < length; ++block) {
        QByteArray index(4, '\0');
        index[0] = static_cast<char>(block >> 24);
        index[1] = static_cast<char>(block >> 16);
        index[2] = static_cast<char>(block >> 8);
        index[3] = static_cast<char>(block);
        QByteArray u = QMessageAuthenticationCode::hash(salt + index, password,
                                                        QCryptographicHash::Sha256);
        QByteArray t = u;
        for (int i = 1; i < iterations; ++i) {
            u = QMessageAuthenticationCode::hash(u, password, QCryptographicHash::Sha256);
            for (qsizetype k = 0; k < t.size(); ++k)
                t[k] = static_cast<char>(t[k] ^ u[k]);
        }
        out += t;
    }
    out.truncate(length);
    return out;
}

bool AppLock::setPin(const QString &pin)
{
    if (!isAcceptable(pin))
        return false;
    QByteArray salt(16, '\0');
    for (char &byte : salt)
        byte = static_cast<char>(QRandomGenerator::system()->bounded(256));
    m_settings->setValue(kSalt, salt);
    m_settings->setValue(kRounds, kIterations);
    m_settings->setValue(kHash, stretch(pin.toUtf8(), salt, kIterations));
    m_settings->remove(kFailed);
    m_settings->remove(kWaitUntil);
    return true;
}

void AppLock::clear()
{
    for (const QLatin1String &key : {kHash, kSalt, kRounds, kFailed, kWaitUntil})
        m_settings->remove(key);
}

int AppLock::failedTries() const { return m_settings->value(kFailed, 0).toInt(); }

int AppLock::secondsToWait(const QDateTime &now) const
{
    const QDateTime until = m_settings->value(kWaitUntil).toDateTime();
    if (!until.isValid())
        return 0;
    // A clock set back must not lengthen the wait beyond the longest one.
    return static_cast<int>(std::clamp<qint64>(now.secsTo(until), 0, kLongestWaitSeconds));
}

bool AppLock::check(const QString &pin, const QDateTime &now)
{
    if (!isEnabled() || secondsToWait(now) > 0)
        return false;
    const QByteArray salt = m_settings->value(kSalt).toByteArray();
    const int rounds = m_settings->value(kRounds, kIterations).toInt();
    if (isAcceptable(pin)
        && sameBytes(stretch(pin.toUtf8(), salt, rounds), m_settings->value(kHash).toByteArray())) {
        m_settings->remove(kFailed);
        m_settings->remove(kWaitUntil);
        return true;
    }
    const int failed = failedTries() + 1;
    m_settings->setValue(kFailed, failed);
    if (failed >= kFreeTries) {
        const int doublings = std::min(failed - kFreeTries, 10);
        const int wait = std::min(kFirstWaitSeconds << doublings, kLongestWaitSeconds);
        m_settings->setValue(kWaitUntil, now.addSecs(wait));
    }
    return false;
}

} // namespace cadence

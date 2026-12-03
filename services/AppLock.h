#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QString>

class QSettings;

namespace cadence {

/// The PIN behind the app lock (UC-18, §8.6). It keeps the screen from
/// someone holding her unlocked phone; it does not encrypt the data file.
/// Only a salted, stretched hash of the PIN is stored — never the PIN.
class AppLock {
public:
    static constexpr int kMinDigits = 4;
    static constexpr int kMaxDigits = 8;
    /// Wrong tries allowed before a wait starts.
    static constexpr int kFreeTries = 5;
    static constexpr int kFirstWaitSeconds = 30;
    static constexpr int kLongestWaitSeconds = 15 * 60;
    static constexpr int kIterations = 60000;

    /// `settings` is where this device's preferences live; not owned.
    explicit AppLock(QSettings *settings);

    bool isEnabled() const;
    /// 4 to 8 digits.
    static bool isAcceptable(const QString &pin);
    /// False (and nothing changes) when the PIN is not acceptable.
    bool setPin(const QString &pin);
    void clear();

    /// True when `pin` is right. A wrong PIN is counted; after
    /// `kFreeTries` each further miss doubles a wait, during which every
    /// PIN is refused — even the right one.
    bool check(const QString &pin, const QDateTime &now);
    /// Seconds until the next try is allowed; 0 when one is allowed now.
    int secondsToWait(const QDateTime &now) const;
    int failedTries() const;

    /// PBKDF2-HMAC-SHA256 (RFC 8018). Public for its test vectors.
    static QByteArray stretch(const QByteArray &password, const QByteArray &salt, int iterations,
                              int length = 32);

private:
    QSettings *m_settings;
};

} // namespace cadence

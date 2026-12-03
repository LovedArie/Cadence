// The app lock (UC-18): what is stored, the wait after wrong tries, and
// when the screen locks again.
#include "catch.hpp"

#include "AppTestSupport.h"
#include "services/AppLock.h"
#include "services/CycleService.h"
#include "vm/LockVM.h"

#include <QSettings>
#include <QTemporaryDir>
#include <QTimeZone>

using namespace cadence;

namespace {

struct Prefs {
    Prefs() : settings(dir.filePath(QStringLiteral("prefs.ini")), QSettings::IniFormat) {}
    QTemporaryDir dir;
    QSettings settings;
};

const QDateTime kNoon = QDateTime(QDate(2026, 12, 3), QTime(12, 0), QTimeZone::UTC);

} // namespace

TEST_CASE("lock: the key stretching matches published PBKDF2-HMAC-SHA256 vectors")
{
    // RFC 7914 §11.
    CHECK(AppLock::stretch("passwd", "salt", 1, 64).toHex()
          == "55ac046e56e3089fec1691c22544b605f94185216dde0465e68b9d57c20dacbc"
             "49ca9cccf179b645991664b39d77ef317c71b845b1e30bd509112041d3a19783");
    // Widely published vector: "password" / "salt", 2 rounds.
    CHECK(AppLock::stretch("password", "salt", 2, 32).toHex()
          == "ae4d0c95af6b46d32d0adff928f06dd02a303f8ef3c251dfd6e2d85a95474c43");
}

TEST_CASE("lock: a PIN is 4 to 8 digits")
{
    CHECK_FALSE(AppLock::isAcceptable(QStringLiteral("123")));
    CHECK(AppLock::isAcceptable(QStringLiteral("1234")));
    CHECK(AppLock::isAcceptable(QStringLiteral("12345678")));
    CHECK_FALSE(AppLock::isAcceptable(QStringLiteral("123456789")));
    CHECK_FALSE(AppLock::isAcceptable(QStringLiteral("12a4")));
    // Digits of another script are refused, not guessed at.
    CHECK_FALSE(AppLock::isAcceptable(QString::fromUtf8("\xd9\xa1\xd9\xa2\xd9\xa3\xd9\xa4")));
}

TEST_CASE("lock: the PIN itself is never stored")
{
    Prefs prefs;
    AppLock lock(&prefs.settings);
    CHECK_FALSE(lock.isEnabled());
    CHECK_FALSE(lock.setPin(QStringLiteral("12")));
    CHECK_FALSE(lock.isEnabled());
    REQUIRE(lock.setPin(QStringLiteral("271828")));
    CHECK(lock.isEnabled());
    prefs.settings.sync();

    QFile file(prefs.settings.fileName());
    REQUIRE(file.open(QIODevice::ReadOnly));
    CHECK_FALSE(file.readAll().contains("271828"));

    // The same PIN set twice gives a different hash: the salt is fresh.
    const QByteArray first = prefs.settings.value(QStringLiteral("lock/hash")).toByteArray();
    REQUIRE(lock.setPin(QStringLiteral("271828")));
    CHECK(first != prefs.settings.value(QStringLiteral("lock/hash")).toByteArray());

    CHECK(lock.check(QStringLiteral("271828"), kNoon));
    lock.clear();
    CHECK_FALSE(lock.isEnabled());
    CHECK_FALSE(lock.check(QStringLiteral("271828"), kNoon));
}

TEST_CASE("lock: wrong tries lead to a wait that doubles, and the right PIN clears it")
{
    Prefs prefs;
    AppLock lock(&prefs.settings);
    REQUIRE(lock.setPin(QStringLiteral("4321")));

    for (int i = 0; i < AppLock::kFreeTries - 1; ++i) {
        CHECK_FALSE(lock.check(QStringLiteral("0000"), kNoon));
        CHECK(lock.secondsToWait(kNoon) == 0);
    }
    CHECK_FALSE(lock.check(QStringLiteral("0000"), kNoon));
    CHECK(lock.secondsToWait(kNoon) == AppLock::kFirstWaitSeconds);

    // During the wait even the right PIN is refused, and does not count.
    CHECK_FALSE(lock.check(QStringLiteral("4321"), kNoon.addSecs(10)));
    CHECK(lock.failedTries() == AppLock::kFreeTries);
    CHECK(lock.secondsToWait(kNoon.addSecs(10)) == AppLock::kFirstWaitSeconds - 10);

    const QDateTime later = kNoon.addSecs(AppLock::kFirstWaitSeconds);
    CHECK(lock.secondsToWait(later) == 0);
    CHECK_FALSE(lock.check(QStringLiteral("1111"), later));
    CHECK(lock.secondsToWait(later) == 2 * AppLock::kFirstWaitSeconds);

    // The wait survives a restart: it is stored, not remembered.
    AppLock reopened(&prefs.settings);
    CHECK(reopened.secondsToWait(later) == 2 * AppLock::kFirstWaitSeconds);
    // A clock set far back cannot stretch the wait past the longest one.
    CHECK(reopened.secondsToWait(later.addYears(-5)) == AppLock::kLongestWaitSeconds);

    const QDateTime free = later.addSecs(2 * AppLock::kFirstWaitSeconds);
    CHECK(reopened.check(QStringLiteral("4321"), free));
    CHECK(reopened.failedTries() == 0);

    // The wait never grows past its ceiling.
    QDateTime t = free;
    for (int i = 0; i < 40; ++i) {
        t = t.addSecs(lock.secondsToWait(t));
        lock.check(QStringLiteral("0000"), t);
    }
    CHECK(lock.secondsToWait(t) == AppLock::kLongestWaitSeconds);
}

TEST_CASE("lock screen: locked at start, after a minute away, and on request")
{
    Prefs prefs;
    AppLock lock(&prefs.settings);
    CycleService service;
    QDateTime now = kNoon;

    {
        LockVM vm(&lock, &service);
        vm.setClock([&now] { return now; });
        CHECK_FALSE(vm.enabled());
        CHECK_FALSE(vm.locked());
        vm.lockNow(); // no PIN: nothing to lock with
        CHECK_FALSE(vm.locked());
        CHECK_FALSE(vm.setPin(QStringLiteral("12")));
        REQUIRE(vm.setPin(QStringLiteral("2468")));
        CHECK(vm.enabled());
        CHECK_FALSE(vm.locked()); // she just typed it

        vm.setActive(false);
        now = now.addSecs(LockVM::kRelockSeconds - 1);
        vm.setActive(true);
        CHECK_FALSE(vm.locked()); // a quick glance elsewhere

        vm.setActive(false);
        now = now.addSecs(LockVM::kRelockSeconds);
        vm.setActive(true);
        CHECK(vm.locked());

        CHECK_FALSE(vm.unlock(QStringLiteral("1357")));
        CHECK(vm.locked());
        CHECK(vm.message().contains(QLatin1String("4 tries left")));
        CHECK(vm.unlock(QStringLiteral("2468")));
        CHECK_FALSE(vm.locked());
        CHECK(vm.message().isEmpty());

        // Removing the lock needs the PIN.
        CHECK_FALSE(vm.removePin(QStringLiteral("0000")));
        CHECK(vm.enabled());
    }

    LockVM restarted(&lock, &service); // a new start of the app
    restarted.setClock([&now] { return now; });
    CHECK(restarted.locked());
    for (int i = 0; i < AppLock::kFreeTries - 1; ++i) // one miss was made above
        CHECK_FALSE(restarted.unlock(QStringLiteral("0000")));
    CHECK(restarted.waitSeconds() > 0);
    CHECK(restarted.message().startsWith(QLatin1String("Too many tries")));
    CHECK_FALSE(restarted.unlock(QStringLiteral("2468"))); // still waiting
    now = now.addSecs(AppLock::kFirstWaitSeconds);
    CHECK(restarted.unlock(QStringLiteral("2468")));
    CHECK(restarted.removePin(QStringLiteral("2468")));
    CHECK_FALSE(restarted.enabled());
}

TEST_CASE("lock screen: a forgotten PIN costs the data, never opens it")
{
    Prefs prefs;
    AppLock lock(&prefs.settings);
    CycleService service;
    REQUIRE(service.loadSample(cadence::test::sourcePath("tests/fixtures/maya.json")));
    REQUIRE(lock.setPin(QStringLiteral("9753")));

    LockVM vm(&lock, &service);
    REQUIRE(vm.locked());
    REQUIRE_FALSE(service.log().days().empty());
    vm.eraseAndUnlock();
    CHECK_FALSE(vm.locked());
    CHECK_FALSE(vm.enabled());
    CHECK(service.log().days().empty());
}

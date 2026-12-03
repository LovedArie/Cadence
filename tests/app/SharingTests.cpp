// The E1 share spike (ADR-005, ADR-006): one snapshot, sealed on her
// device, stored by a server that cannot read it, opened on the Viewer's.
// Includes quality scenario Q3: marker values planted in her log must
// appear nowhere on the network or in the server's folder.
#include "catch.hpp"

#include "AppTestSupport.h"
#include "server/SnapshotServer.h"
#include "services/ShareService.h"
#include "services/SnapshotCodec.h"

#include <QDir>
#include <QEventLoop>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTimer>

using namespace cadence;
using namespace cadence::test;

namespace {

const Date kToday = Date::fromYmd(2026, 12, 3);

struct Answer {
    ShareClient::Outcome outcome = ShareClient::Outcome::Failed;
    QByteArray body;
};

/// Runs one request to its answer (or gives up after ten seconds).
Answer wait(const std::function<void(ShareClient::Reply)> &call)
{
    QEventLoop loop;
    Answer answer;
    QTimer::singleShot(10000, &loop, &QEventLoop::quit);
    call([&](ShareClient::Outcome outcome, const QByteArray &body) {
        answer = {outcome, body};
        loop.quit();
    });
    loop.exec();
    return answer;
}

/// Sends raw bytes to the server and returns everything it answers.
QByteArray rawExchange(quint16 port, const QByteArray &bytes)
{
    QTcpSocket socket;
    QEventLoop loop;
    QByteArray answer;
    QObject::connect(&socket, &QTcpSocket::connected, [&] { socket.write(bytes); });
    QObject::connect(&socket, &QTcpSocket::readyRead, [&] { answer += socket.readAll(); });
    QObject::connect(&socket, &QTcpSocket::disconnected, &loop, &QEventLoop::quit);
    QTimer::singleShot(5000, &loop, &QEventLoop::quit);
    socket.connectToHost(QHostAddress::LocalHost, port);
    loop.exec();
    return answer + socket.readAll();
}

struct Rig {
    Rig() : server(dir.path())
    {
        REQUIRE(Crypto::start());
        server.setTap([this](const QByteArray &bytes) { wire += bytes; });
        REQUIRE(server.listen());
        url = QUrl(QStringLiteral("http://127.0.0.1:%1").arg(server.port()));
    }
    /// Everything the server has on disk, file names included.
    QByteArray stored() const
    {
        QByteArray all;
        const QStringList names = QDir(dir.path()).entryList(QDir::Files);
        for (const QString &name : names) {
            QFile f(QDir(dir.path()).filePath(name));
            if (f.open(QIODevice::ReadOnly))
                all += name.toUtf8() + '\n' + f.readAll() + '\n';
        }
        return all;
    }
    QTemporaryDir dir;
    SnapshotServer server;
    QUrl url;
    QByteArray wire;
};

/// Her log, with twenty values that would be recognised anywhere.
struct Planted {
    CycleLog log;
    QList<QByteArray> shareable; ///< inside the snapshot the Viewer may read
    QList<QByteArray> never;     ///< must not be in any snapshot at all
};

Planted plantedLog()
{
    Planted p;
    p.log = CycleLog{};
    p.log.setup.done = true;
    p.log.setup.periodLength = 5;
    p.log.setup.name = "Zephyrine";
    p.shareable << "Zephyrine";

    const auto set = [&p](Date day, const std::function<void(DayRecord &)> &edit) {
        DayRecord r = p.log.at(day);
        edit(r);
        p.log.upsert(day, r);
    };
    for (int back : {94, 66, 38, 10}) {
        for (int i = 0; i < 5; ++i)
            set(kToday - back + i, [](DayRecord &r) { r.flow = Flow::Medium; });
    }
    for (int i = 0; i < 5; ++i) // the latest period's five dates
        p.shareable << toKey(kToday - 10 + i).toUtf8();

    const double temps[] = {36.41, 36.47, 36.52, 36.87};
    for (int i = 0; i < 4; ++i) {
        set(kToday - 8 + i, [&](DayRecord &r) { r.temp = temps[i]; });
        p.shareable << QByteArray::number(temps[i], 'f', 2);
    }
    set(kToday - 2, [](DayRecord &r) { r.pain = {"cramps"}; r.feel = {"irritable"}; });
    set(kToday - 1, [](DayRecord &r) { r.body = {"bloating"}; });
    p.shareable << "cramps" << "irritable" << "bloating";

    // Never shared, whatever the scope: notes, tags, a private day.
    set(kToday - 2, [](DayRecord &r) { r.note = "MARKER-NOTE-argued-with-K"; r.sex = true; });
    set(kToday - 5, [](DayRecord &r) { r.note = "MARKER-NOTE-took-ibuprofen"; r.tags = {"MARKER-TAG-clinic"}; });
    set(kToday - 6, [](DayRecord &r) { r.note = "MARKER-NOTE-test-negative"; r.tags = {"MARKER-TAG-travel"}; });
    set(kToday - 4, [](DayRecord &r) {
        r.isPrivate = true;
        r.note = "MARKER-PRIVATE-NOTE";
        r.pain = {"MARKER-PRIVATE-SIGN"};
    });
    p.never << "MARKER-NOTE-argued-with-K" << "MARKER-NOTE-took-ibuprofen"
            << "MARKER-NOTE-test-negative" << "MARKER-TAG-clinic" << "MARKER-TAG-travel"
            << "MARKER-PRIVATE-NOTE" << "MARKER-PRIVATE-SIGN";
    REQUIRE(p.shareable.size() + p.never.size() == 20);
    return p;
}

ShareScope everything()
{
    ShareScope scope;
    scope.period = scope.predict = scope.phase = scope.fertile = true;
    scope.body = scope.feel = scope.markers = true;
    return scope;
}

/// A marker in any form a careless encoder might have left it in.
bool holds(const QByteArray &haystack, const QByteArray &marker)
{
    return haystack.contains(marker) || haystack.contains(marker.toHex())
        || haystack.contains(marker.toBase64())
        || haystack.contains(marker.toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals));
}

} // namespace

TEST_CASE("snapshot bytes: every layer survives, and an unshared layer is absent, not empty")
{
    const Planted p = plantedLog();
    const Analysis a = analyze(p.log, kToday);

    const SharedView full = filterForViewer(p.log, a, everything(), kToday);
    const QByteArray bytes = SnapshotCodec::toBytes(full);
    const auto back = SnapshotCodec::fromBytes(bytes);
    REQUIRE(back);
    CHECK(SnapshotCodec::toBytes(*back) == bytes);
    CHECK(back->name == "Zephyrine");
    CHECK(back->updated == kToday);
    REQUIRE(back->periodDays);
    CHECK(back->periodDays->size() == full.periodDays->size());
    REQUIRE(back->markers);
    CHECK(back->markers->size() == 4);
    CHECK(back->next.has_value() == full.next.has_value());
    CHECK(back->phase == full.phase);
    CHECK(back->cycleDay == full.cycleDay);

    // Dates only: nothing in a snapshot says at what time she logged.
    CHECK_FALSE(bytes.contains("T1"));
    CHECK_FALSE(bytes.contains(":0"));

    ShareScope datesOnly;
    datesOnly.period = true;
    const QByteArray small = SnapshotCodec::toBytes(filterForViewer(p.log, a, datesOnly, kToday));
    for (const char *key : {"\"markers\"", "\"body\"", "\"feel\"", "\"fertile\"", "\"phase\"", "\"next\""})
        CHECK_FALSE(small.contains(key));
    const auto smallBack = SnapshotCodec::fromBytes(small);
    REQUIRE(smallBack);
    CHECK_FALSE(smallBack->markers);
    CHECK_FALSE(smallBack->phase);

    CHECK_FALSE(SnapshotCodec::fromBytes("not json"));
    CHECK_FALSE(SnapshotCodec::fromBytes("{\"format\":99,\"updated\":\"2026-12-03\"}"));
    CHECK_FALSE(SnapshotCodec::fromBytes("{\"format\":1,\"updated\":\"yesterday\"}"));
}

TEST_CASE("share spike: sealed on her device, stored unread, opened on the Viewer's (Q3)")
{
    Rig rig;
    const Planted p = plantedLog();
    const Analysis analysis = analyze(p.log, kToday);

    const Crypto::Identity her = Crypto::newIdentity();
    const Crypto::Identity alex = Crypto::newIdentity();
    const Share share = Share::create(alex.boxPublic, everything());

    // --- Her phone ---
    const QByteArray sealed = buildSnapshot(p.log, analysis, share, her, kToday);
    REQUIRE_FALSE(sealed.isEmpty());
    ShareClient herPhone(rig.url);
    CHECK(wait([&](auto reply) { herPhone.publish(share, sealed, reply); }).outcome
          == ShareClient::Outcome::Done);

    // --- The Viewer's phone: a different client, holding only the share
    // id, his own keys and her public signing key ---
    ShareClient alexPhone(rig.url);
    const Answer fetched = wait([&](auto reply) { alexPhone.fetch(share.id, reply); });
    REQUIRE(fetched.outcome == ShareClient::Outcome::Done);
    CHECK(fetched.body == sealed);
    const auto view = readSnapshot(fetched.body, share.id, alex, her.signPublic);
    REQUIRE(view);
    const QByteArray plain = SnapshotCodec::toBytes(*view);
    CHECK(plain == SnapshotCodec::toBytes(filterForViewer(p.log, analysis, share.scope, kToday)));

    // The check below would pass on an empty snapshot too, so first show
    // that the plain view really holds the shareable markers…
    for (const QByteArray &marker : p.shareable) {
        INFO(marker.toStdString());
        CHECK(plain.contains(marker));
    }
    // …and that the never-shared ones are not even in the plain view.
    for (const QByteArray &marker : p.never) {
        INFO(marker.toStdString());
        CHECK_FALSE(plain.contains(marker));
    }

    // Q3: nothing recognisable crossed the network or reached the disk.
    const QByteArray stored = rig.stored();
    REQUIRE(rig.wire.size() > 2 * sealed.size()); // the PUT and the GET were both captured
    REQUIRE(stored.size() > sealed.size());
    for (const QByteArray &marker : p.shareable + p.never) {
        INFO(marker.toStdString());
        CHECK_FALSE(holds(rig.wire, marker));
        CHECK_FALSE(holds(stored, marker));
    }
    // Keys that must stay on a phone did not travel either.
    for (const QByteArray &secret : {her.boxSecret, her.signSecret.left(32), alex.boxSecret}) {
        CHECK_FALSE(holds(rig.wire, secret));
        CHECK_FALSE(holds(stored, secret));
    }
    // The write token is on the wire (it must be) but not on the disk.
    CHECK(rig.wire.contains(share.writeToken.toHex()));
    CHECK_FALSE(holds(stored, share.writeToken));

    // The server cannot open what it stores, even with every public key.
    Crypto::Identity server = Crypto::newIdentity();
    CHECK_FALSE(readSnapshot(sealed, share.id, server, her.signPublic));
}

TEST_CASE("share spike: the requests carry nothing about her or her device")
{
    Rig rig;
    const Crypto::Identity her = Crypto::newIdentity();
    const Crypto::Identity alex = Crypto::newIdentity();
    const Share share = Share::create(alex.boxPublic, everything());
    ShareClient client(rig.url);
    wait([&](auto reply) { client.publish(share, Crypto::seal("{}", share.id, alex.boxPublic, her), reply); });

    const QByteArray head = rig.wire.left(rig.wire.indexOf("\r\n\r\n"));
    const QList<QByteArray> lines = head.split('\n');
    CHECK(lines.first().trimmed() == "PUT /v1/snapshots/" + share.id.toHex() + " HTTP/1.1");
    const QList<QByteArray> expected = {"host", "content-type", "content-length", "connection",
                                        "accept-encoding", "accept-language", "user-agent",
                                        "x-cadence-write-token"};
    for (qsizetype i = 1; i < lines.size(); ++i) {
        const QByteArray name = lines[i].left(lines[i].indexOf(':')).trimmed().toLower();
        const QByteArray value = lines[i].mid(lines[i].indexOf(':') + 1).trimmed();
        INFO(lines[i].toStdString());
        CHECK(expected.contains(name));
        if (name == "accept-language")
            CHECK(value == "*"); // not the phone's language
        if (name == "user-agent")
            CHECK(value == "Cadence"); // not the system or Qt version
    }
    CHECK_FALSE(head.toLower().contains("cookie"));
}

TEST_CASE("share spike: stop deletes the server's copy; all the Viewer learns is 'not shared'")
{
    Rig rig;
    const Crypto::Identity her = Crypto::newIdentity();
    const Crypto::Identity alex = Crypto::newIdentity();
    const Share share = Share::create(alex.boxPublic, everything());
    ShareClient herPhone(rig.url);
    ShareClient alexPhone(rig.url);

    // Never shared and stopped look the same from outside.
    CHECK(wait([&](auto r) { alexPhone.fetch(share.id, r); }).outcome == ShareClient::Outcome::NotShared);

    const QByteArray first = Crypto::seal("{\"n\":1}", share.id, alex.boxPublic, her);
    const QByteArray second = Crypto::seal("{\"n\":2}", share.id, alex.boxPublic, her);
    CHECK(wait([&](auto r) { herPhone.publish(share, first, r); }).outcome == ShareClient::Outcome::Done);
    CHECK(wait([&](auto r) { herPhone.publish(share, second, r); }).outcome == ShareClient::Outcome::Done);
    // Only the latest is kept: there is no history to hand over.
    CHECK(wait([&](auto r) { alexPhone.fetch(share.id, r); }).body == second);
    CHECK_FALSE(rig.stored().contains(first));

    CHECK(wait([&](auto r) { herPhone.stop(share, r); }).outcome == ShareClient::Outcome::Done);
    CHECK(wait([&](auto r) { alexPhone.fetch(share.id, r); }).outcome == ShareClient::Outcome::NotShared);
    CHECK(rig.stored().isEmpty());
}

TEST_CASE("share spike: a Viewer can read a share but not replace or delete it")
{
    Rig rig;
    const Crypto::Identity her = Crypto::newIdentity();
    const Crypto::Identity alex = Crypto::newIdentity();
    const Share share = Share::create(alex.boxPublic, everything());
    const QByteArray real = Crypto::seal("{\"real\":true}", share.id, alex.boxPublic, her);
    ShareClient herPhone(rig.url);
    REQUIRE(wait([&](auto r) { herPhone.publish(share, real, r); }).outcome == ShareClient::Outcome::Done);

    // Alex knows the id and his own keys, and guesses at a token.
    Share guessed = share;
    guessed.writeToken = Crypto::randomBytes(32);
    ShareClient alexPhone(rig.url);
    const QByteArray fake = Crypto::seal("{\"real\":false}", share.id, alex.boxPublic, alex);
    CHECK(wait([&](auto r) { alexPhone.publish(guessed, fake, r); }).outcome == ShareClient::Outcome::Refused);
    CHECK(wait([&](auto r) { alexPhone.stop(guessed, r); }).outcome == ShareClient::Outcome::Refused);
    CHECK(wait([&](auto r) { alexPhone.fetch(share.id, r); }).body == real);

    // Even if a fake did reach him, it would not open as hers.
    CHECK_FALSE(readSnapshot(fake, share.id, alex, her.signPublic));
}

TEST_CASE("server: refuses what it should, and no path leaves its folder")
{
    Rig rig;
    const quint16 port = rig.server.port();
    const auto status = [port](const QByteArray &request) {
        return rawExchange(port, request).left(12);
    };
    const QByteArray id = "0123456789abcdef0123456789abcdef";

    CHECK(status("GET /v1/snapshots/" + id + " HTTP/1.1\r\n\r\n") == "HTTP/1.1 404");
    CHECK(status("GET / HTTP/1.1\r\n\r\n") == "HTTP/1.1 404");
    CHECK(status("GET /v1/snapshots/../../etc/passwd HTTP/1.1\r\n\r\n") == "HTTP/1.1 400");
    CHECK(status("GET /v1/snapshots/" + id.toUpper() + " HTTP/1.1\r\n\r\n") == "HTTP/1.1 400");
    CHECK(status("GET /v1/snapshots/" + id + "0 HTTP/1.1\r\n\r\n") == "HTTP/1.1 400");
    CHECK(status("POST /v1/snapshots/" + id + " HTTP/1.1\r\nContent-Length: 0\r\n\r\n") == "HTTP/1.1 405");
    CHECK(status("nonsense\r\n\r\n") == "HTTP/1.1 400");
    // A write with no token, an empty body, or far too much.
    CHECK(status("PUT /v1/snapshots/" + id + " HTTP/1.1\r\nContent-Length: 1\r\n\r\nx") == "HTTP/1.1 403");
    CHECK(status("PUT /v1/snapshots/" + id + " HTTP/1.1\r\nX-Cadence-Write-Token: t\r\n"
                 "Content-Length: 0\r\n\r\n") == "HTTP/1.1 400");
    CHECK(status("PUT /v1/snapshots/" + id + " HTTP/1.1\r\nX-Cadence-Write-Token: t\r\n"
                 "Content-Length: 99999999\r\n\r\n") == "HTTP/1.1 413");
    CHECK(status("DELETE /v1/snapshots/" + id + " HTTP/1.1\r\nX-Cadence-Write-Token: t\r\n\r\n")
          == "HTTP/1.1 404");
    CHECK(rig.stored().isEmpty()); // none of it left anything behind

    CHECK(status("PUT /v1/snapshots/" + id + " HTTP/1.1\r\nX-Cadence-Write-Token: t\r\n"
                 "Content-Length: 5\r\n\r\nhello") == "HTTP/1.1 204");
    CHECK(rawExchange(port, "GET /v1/snapshots/" + id + " HTTP/1.1\r\n\r\n").endsWith("\r\n\r\nhello"));
    CHECK(QDir(rig.dir.path()).entryList(QDir::Files).size() == 2);
}

TEST_CASE("server: /version, rate limits per client, storage ceilings and the stale sweep")
{
    Rig rig;
    const quint16 port = rig.server.port();
    qint64 clock = 1800000000;
    rig.server.setClock([&clock] { return clock; });
    rig.server.setVersion("9.8.7");
    const auto status = [port](const QByteArray &request) {
        return rawExchange(port, request).left(12);
    };
    const auto put = [&status](int n, const QByteArray &from) {
        const QByteArray id = QByteArray::number(n).rightJustified(32, '0');
        return status("PUT /v1/snapshots/" + id + " HTTP/1.1\r\nX-Cadence-Write-Token: t\r\n"
                      "X-Forwarded-For: " + from + "\r\nContent-Length: 1\r\n\r\nx");
    };

    CHECK(rawExchange(port, "GET /version HTTP/1.1\r\n\r\n").contains("\"version\":\"9.8.7\""));
    CHECK(status("PUT /version HTTP/1.1\r\nContent-Length: 0\r\n\r\n") == "HTTP/1.1 405");

    SnapshotServer::Limits limits;
    limits.requestsPerMinute = 5;
    limits.createsPerHour = 2;
    limits.maxSnapshots = 3;
    rig.server.setLimits(limits);

    // New shares: two an hour per client; another client is not affected.
    CHECK(put(1, "203.0.113.1") == "HTTP/1.1 204");
    CHECK(put(2, "203.0.113.1") == "HTTP/1.1 204");
    CHECK(put(3, "203.0.113.1") == "HTTP/1.1 429");
    CHECK(put(1, "203.0.113.1") == "HTTP/1.1 204"); // updating her own is not "new"
    CHECK(put(3, "203.0.113.2") == "HTTP/1.1 204");
    // The whole server holds three and no more, whoever asks.
    CHECK(put(4, "203.0.113.3") == "HTTP/1.1 507");

    // Any request: five a minute per client, refilled with time.
    const QByteArray get = "GET /v1/snapshots/" + QByteArray(32, '0') + " HTTP/1.1\r\nX-Forwarded-For: 203.0.113.9\r\n\r\n";
    for (int i = 0; i < 5; ++i)
        CHECK(status(get) == "HTTP/1.1 404");
    CHECK(status(get) == "HTTP/1.1 429");
    clock += 60;
    CHECK(status(get) == "HTTP/1.1 404");

    // A snapshot nobody refreshed for 90 days is deleted, with its owner record.
    CHECK(QDir(rig.dir.path()).entryList(QDir::Files).size() == 6);
    rig.server.sweep();
    CHECK(QDir(rig.dir.path()).entryList(QDir::Files).size() == 6);
    clock = QDateTime::currentSecsSinceEpoch() + SnapshotServer::kStaleSnapshotSeconds + 60;
    rig.server.sweep();
    CHECK(rig.stored().isEmpty());
}

TEST_CASE("server: with an access code, new things need it and guesses are counted")
{
    Rig rig;
    const quint16 port = rig.server.port();
    rig.server.setAccessCode("orchard-lantern-42");
    SnapshotServer::Limits limits;
    limits.createsPerHour = 3;
    rig.server.setLimits(limits);
    const QByteArray id = "0123456789abcdef0123456789abcdef";
    const auto put = [port, id](const QByteArray &access, const QByteArray &from) {
        return rawExchange(port, "PUT /v1/snapshots/" + id + " HTTP/1.1\r\nX-Cadence-Write-Token: t\r\n"
                           + (access.isEmpty() ? QByteArray() : "X-Cadence-Access: " + access + "\r\n")
                           + "X-Forwarded-For: " + from + "\r\nContent-Length: 1\r\n\r\nx").left(12);
    };
    CHECK(put("", "203.0.113.1") == "HTTP/1.1 401");
    CHECK(put("orchard-lantern-4", "203.0.113.1") == "HTTP/1.1 401");
    CHECK(put("ORCHARD-LANTERN-42", "203.0.113.1") == "HTTP/1.1 401");
    CHECK(put("orchard-lantern-42", "203.0.113.1") == "HTTP/1.1 429"); // three guesses used the hour up
    CHECK(rig.stored().isEmpty());
    CHECK(put("orchard-lantern-42", "203.0.113.2") == "HTTP/1.1 204");
    // Once it exists, her token is what counts: no code to update, read or stop.
    CHECK(put("", "203.0.113.2") == "HTTP/1.1 204");
    CHECK(rawExchange(port, "GET /v1/snapshots/" + id + " HTTP/1.1\r\n\r\n").left(12) == "HTTP/1.1 200");
    CHECK(rawExchange(port, "DELETE /v1/snapshots/" + id + " HTTP/1.1\r\nX-Cadence-Write-Token: t\r\n\r\n").left(12)
          == "HTTP/1.1 204");
    CHECK(rawExchange(port, "GET /version HTTP/1.1\r\n\r\n").left(12) == "HTTP/1.1 200");
}

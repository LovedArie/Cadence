// UC-11, UC-13, UC-14, UC-15 end to end: two phones (two `Sharing`
// objects, each with its own log and state file) and the server.
#include "catch.hpp"

#include "AppTestSupport.h"
#include "server/SnapshotServer.h"
#include "services/Sharing.h"
#include "services/SnapshotCodec.h"

#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QTemporaryDir>

using namespace cadence;
using namespace cadence::test;

namespace {

const Date kToday = Date::fromYmd(2026, 12, 3);

struct Phone {
    Phone(const WordCode *words, const QString &statePath, const QString &server, bool sample)
    {
        service.setToday(kToday);
        if (sample)
            REQUIRE(service.loadSample(sourcePath("tests/fixtures/maya.json")));
        sharing = std::make_unique<Sharing>(&service, words, statePath);
        sharing->setCheapInviteKeys(true);
        sharing->setServer(server);
    }
    CycleService service;
    std::unique_ptr<Sharing> sharing;
};

struct World {
    World() : words(sourcePath("data/words/bip39-english.txt")), server(serverDir.path())
    {
        server.setTap([this](const QByteArray &bytes) { wire += bytes; });
        server.setClock([this] { return clock; });
        REQUIRE(server.listen());
        url = QStringLiteral("http://127.0.0.1:%1").arg(server.port());
        her = std::make_unique<Phone>(&words, phones.filePath(QStringLiteral("her.json")), url, true);
        alex = std::make_unique<Phone>(&words, phones.filePath(QStringLiteral("alex.json")), url, false);
    }
    /// Lets every request in flight, and the ones they start, finish.
    void settle()
    {
        QElapsedTimer timer;
        timer.start();
        int quiet = 0;
        while (quiet < 3 && timer.elapsed() < 10000) {
            QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
            quiet = her->sharing->busy() || alex->sharing->busy() ? 0 : quiet + 1;
        }
        REQUIRE(quiet == 3);
    }
    QStringList stored() const { return QDir(serverDir.path()).entryList(QDir::Files); }
    /// Create, accept, and let her phone notice: the usual start.
    QByteArray pair(const ShareScope &scope, int days = 0)
    {
        const QByteArray id = her->sharing->createShare(QStringLiteral("Alex"), QStringLiteral("Partner"), scope, days);
        settle();
        bool ok = false;
        alex->sharing->acceptInvite(her->sharing->find(id)->inviteCode, [&ok](bool accepted, const QString &) { ok = accepted; });
        settle();
        REQUIRE(ok);
        her->sharing->sync();
        settle();
        alex->sharing->sync();
        settle();
        return id;
    }

    WordCode words;
    QTemporaryDir serverDir;
    QTemporaryDir phones;
    SnapshotServer server;
    qint64 clock = 1'800'000'000;
    QByteArray wire;
    QString url;
    std::unique_ptr<Phone> her;
    std::unique_ptr<Phone> alex;
};

ShareScope datesAndPredictions()
{
    ShareScope s;
    s.period = s.predict = true;
    return s;
}

} // namespace

TEST_CASE("sharing: invite, accept, and the Viewer sees exactly her scope")
{
    World w;
    Sharing &her = *w.her->sharing;
    Sharing &alex = *w.alex->sharing;

    const QByteArray id = her.createShare(QStringLiteral(" Alex "), QStringLiteral("Partner"), datesAndPredictions(), 0);
    w.settle();
    const ShareRecord *share = her.find(id);
    REQUIRE(share);
    CHECK(share->name == QLatin1String("Alex"));
    CHECK(share->status == ShareStatus::Invited);
    CHECK(share->offerSent);
    const QString code = share->inviteCode;
    CHECK(code.split(QLatin1Char(' ')).size() == 6);
    // Nothing is visible to anyone until the invite is accepted.
    CHECK(w.stored().filter(QStringLiteral(".snapshot")).isEmpty());
    her.sync();
    w.settle();
    CHECK(her.find(id)->status == ShareStatus::Invited);

    // Alex types the code a little carelessly.
    bool ok = false;
    QString said;
    alex.acceptInvite(QStringLiteral("  ") + code.toUpper(), [&](bool accepted, const QString &message) { ok = accepted; said = message; });
    w.settle();
    INFO(said.toStdString());
    REQUIRE(ok);
    REQUIRE(alex.viewing().size() == 1);
    CHECK_FALSE(alex.viewing().first().everShared); // her phone has not answered yet
    CHECK(alex.viewing().first().name == QLatin1String("Maya"));

    her.sync(); // her phone notices, and sends the first snapshot
    w.settle();
    share = her.find(id);
    CHECK(share->status == ShareStatus::Active);
    CHECK(share->inviteCode.isEmpty());
    CHECK(share->lastPublished == kToday);
    CHECK(w.stored().filter(QStringLiteral(".offer")).isEmpty()); // the invite is used up

    alex.sync();
    w.settle();
    const Viewing &seen = alex.viewing().first();
    CHECK(seen.everShared);
    CHECK(seen.fetched == kToday);
    CHECK(seen.view == SnapshotCodec::toBytes(her.preview(datesAndPredictions())));
    const auto view = SnapshotCodec::fromBytes(seen.view);
    REQUIRE(view);
    CHECK(view->periodDays);
    CHECK_FALSE(view->phase);
    CHECK_FALSE(view->markers);

    // The same six words on both phones.
    CHECK(her.fingerprint(*share).size() == 6);
    CHECK(her.fingerprint(*share) == alex.fingerprint(seen));

    // The server and the network never saw a name, the code or the view.
    QByteArray everything = w.wire;
    for (const QString &name : w.stored()) {
        QFile f(QDir(w.serverDir.path()).filePath(name));
        REQUIRE(f.open(QIODevice::ReadOnly));
        everything += name.toUtf8() + f.readAll();
    }
    for (const QByteArray &secret : {QByteArray("Alex"), QByteArray("Maya"), QByteArray("Partner"),
                                     code.toUtf8(), code.split(QLatin1Char(' ')).first().toUtf8(),
                                     QByteArray("periodDays")})
        CHECK_FALSE(everything.contains(secret));

    // Her activity list, for her eyes only.
    REQUIRE(her.activity().size() == 2);
    CHECK(her.activity().first().text == QLatin1String("Invited Alex: period days and predictions."));
    CHECK(her.activity().last().text.startsWith(QLatin1String("Alex accepted")));
    CHECK(alex.activity().isEmpty());
}

TEST_CASE("sharing: a code works once, and a wrong or stolen one gets nowhere")
{
    World w;
    Sharing &her = *w.her->sharing;
    const QByteArray id = her.createShare(QStringLiteral("Alex"), QString(), datesAndPredictions(), 0);
    w.settle();
    const QString code = her.find(id)->inviteCode;

    const auto accept = [&w](Sharing &who, const QString &with) {
        std::pair<bool, QString> result{false, QString()};
        who.acceptInvite(with, [&result](bool ok, const QString &message) { result = {ok, message}; });
        w.settle();
        return result;
    };
    const QString gone = accept(*w.alex->sharing, QStringLiteral("abandon ability able about above absent")).second;
    CHECK(gone.startsWith(QStringLiteral("That code doesn’t work")));
    CHECK(accept(*w.alex->sharing, QString()).second == gone);
    CHECK(w.alex->sharing->viewing().isEmpty());
    // Her own phone refuses her own code.
    CHECK(accept(her, code).second.startsWith(QLatin1String("That is your own invite")));

    CHECK(accept(*w.alex->sharing, code).first);
    // A third phone with the same code, after Alex: the same words as a wrong code.
    Phone third(&w.words, QString(), w.url, false);
    std::pair<bool, QString> late{true, QString()};
    third.sharing->acceptInvite(code, [&late](bool ok, const QString &m) { late = {ok, m}; });
    QElapsedTimer t;
    t.start();
    while (third.sharing->busy() && t.elapsed() < 5000)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    CHECK_FALSE(late.first);
    CHECK(late.second == gone);
    CHECK(third.sharing->viewing().isEmpty());

    // Whoever accepted, only that phone can open what she sends.
    her.sync();
    w.settle();
    w.alex->sharing->sync();
    w.settle();
    CHECK(w.alex->sharing->viewing().first().everShared);
}

TEST_CASE("sharing: an unused invite expires after 48 hours, on the server and on her phone")
{
    World w;
    Sharing &her = *w.her->sharing;
    const QByteArray id = her.createShare(QStringLiteral("Alex"), QString(), datesAndPredictions(), 0);
    w.settle();
    const QString code = her.find(id)->inviteCode;
    CHECK(w.stored().size() == 2); // the offer and its token hash

    w.clock += 47 * 3600;
    w.her->service.setToday(kToday + 1);
    her.sync();
    w.settle();
    CHECK(her.find(id)->status == ShareStatus::Invited);

    w.clock += 3600; // 48 hours: the server forgets it even if her phone stays off
    bool ok = true;
    w.alex->sharing->acceptInvite(code, [&ok](bool accepted, const QString &) { ok = accepted; });
    w.settle();
    CHECK_FALSE(ok);
    CHECK(w.stored().isEmpty());

    w.her->service.setToday(kToday + 2);
    her.sync();
    w.settle();
    CHECK(her.find(id)->status == ShareStatus::Expired);
    CHECK(her.find(id)->inviteCode.isEmpty());
    CHECK(her.activity().last().text == QLatin1String("The invite for Alex expired unused."));

    her.newInvite(id); // she can make a new one
    w.settle();
    CHECK(her.find(id)->status == ShareStatus::Invited);
    CHECK(her.find(id)->inviteCode != code);
    CHECK(her.find(id)->offerSent);
}

TEST_CASE("sharing: a changed scope reaches the Viewer at once; the daily update follows the log")
{
    World w;
    Sharing &her = *w.her->sharing;
    Sharing &alex = *w.alex->sharing;
    const QByteArray id = w.pair(datesAndPredictions());

    ShareScope less;
    less.phase = true;
    her.setScope(id, less);
    w.settle();
    alex.sync();
    w.settle();
    auto view = SnapshotCodec::fromBytes(alex.viewing().first().view);
    REQUIRE(view);
    CHECK_FALSE(view->periodDays);
    CHECK(view->phase);
    CHECK_FALSE(view->cycleDay); // a phase without period days gives no cycle day

    // Same day, nothing new to send: sync publishes at most once a day.
    const qsizetype before = w.wire.size();
    her.sync();
    w.settle();
    CHECK(w.wire.size() == before);

    w.her->service.setToday(kToday + 1);
    w.alex->service.setToday(kToday + 1);
    her.sync();
    w.settle();
    CHECK(her.find(id)->lastPublished == kToday + 1);
    alex.sync();
    w.settle();
    CHECK(alex.viewing().first().fetched == kToday + 1);
    view = SnapshotCodec::fromBytes(alex.viewing().first().view);
    REQUIRE(view);
    CHECK(view->updated == kToday + 1);
}

TEST_CASE("sharing: pause and stop delete the server's copy; the Viewer only learns 'not shared'")
{
    World w;
    Sharing &her = *w.her->sharing;
    Sharing &alex = *w.alex->sharing;
    const QByteArray id = w.pair(datesAndPredictions());
    REQUIRE(w.stored().filter(QStringLiteral(".snapshot")).size() == 1);

    her.pause(id);
    w.settle();
    CHECK(her.find(id)->status == ShareStatus::Paused);
    CHECK(w.stored().isEmpty());
    alex.sync();
    w.settle();
    CHECK(alex.viewing().first().view.isEmpty()); // his copy is gone too
    CHECK(alex.viewing().first().everShared);

    her.resume(id); // no new invite needed
    w.settle();
    alex.sync();
    w.settle();
    CHECK_FALSE(alex.viewing().first().view.isEmpty());

    her.stop(id);
    w.settle();
    CHECK(her.find(id) == nullptr); // his key is forgotten
    CHECK(her.shares().isEmpty());
    CHECK(w.stored().isEmpty());
    alex.sync();
    w.settle();
    CHECK(alex.viewing().first().view.isEmpty());
    CHECK(her.activity().last().text == QLatin1String("Stopped sharing with Alex. Their copy was deleted."));

    alex.forgetViewing(alex.viewing().first().shareId);
    CHECK(alex.viewing().isEmpty());
}

TEST_CASE("sharing: a stop made offline hides the share at once and reaches the server later")
{
    World w;
    Sharing &her = *w.her->sharing;
    const QByteArray id = w.pair(datesAndPredictions());
    const QByteArray other = her.createShare(QStringLiteral("Sam"), QStringLiteral("Friend"), datesAndPredictions(), 0);
    w.settle();

    her.setServer(QStringLiteral("http://127.0.0.1:1")); // nothing listens there
    her.stopAll();
    w.settle();
    CHECK(her.shares().isEmpty()); // hidden on her phone immediately
    CHECK(w.stored().filter(QStringLiteral(".snapshot")).size() == 1); // still sealed on the server
    Q_UNUSED(id);
    Q_UNUSED(other);

    // The queue survives a restart of the app.
    w.her->sharing.reset();
    w.her->sharing = std::make_unique<Sharing>(&w.her->service, &w.words, w.phones.filePath(QStringLiteral("her.json")));
    Sharing &again = *w.her->sharing;
    again.setCheapInviteKeys(true);
    CHECK(again.shares().isEmpty());
    again.setServer(w.url);
    again.sync();
    w.settle();
    CHECK(w.stored().filter(QStringLiteral(".snapshot")).isEmpty());
    CHECK(again.activity().last().text.startsWith(QLatin1String("Stopped sharing with")));
}

TEST_CASE("sharing: an end date stops it; a check-in is due every 30 days")
{
    World w;
    Sharing &her = *w.her->sharing;
    const QByteArray id = w.pair(datesAndPredictions(), 7);
    CHECK(her.find(id)->until == kToday + 7);
    CHECK_FALSE(her.checkInDue(*her.find(id)));

    w.her->service.setToday(kToday + 7); // the last day still counts
    her.sync();
    w.settle();
    CHECK(her.find(id)->status == ShareStatus::Active);
    w.her->service.setToday(kToday + 8);
    her.sync();
    w.settle();
    CHECK(her.find(id)->status == ShareStatus::Expired);
    CHECK(w.stored().isEmpty());
    w.alex->sharing->sync();
    w.settle();
    CHECK(w.alex->sharing->viewing().first().view.isEmpty());

    const QByteArray open = her.createShare(QStringLiteral("Sam"), QString(), datesAndPredictions(), 0);
    CHECK_FALSE(her.checkInDue(*her.find(open))); // an invite is not a share yet
    w.settle();
}

TEST_CASE("sharing: check-in, and state that survives a restart")
{
    World w;
    const QByteArray id = w.pair(datesAndPredictions());
    const QStringList words = w.her->sharing->fingerprint(*w.her->sharing->find(id));

    w.her->service.setToday(kToday + 29);
    CHECK_FALSE(w.her->sharing->checkInDue(*w.her->sharing->find(id)));
    w.her->service.setToday(kToday + 30);
    CHECK(w.her->sharing->checkInDue(*w.her->sharing->find(id)));
    w.her->sharing->keep(id);
    CHECK_FALSE(w.her->sharing->checkInDue(*w.her->sharing->find(id)));

    // Both phones restart: same keys, same shares, same cached view.
    const QByteArray seen = w.alex->sharing->viewing().first().view;
    w.her->sharing = std::make_unique<Sharing>(&w.her->service, &w.words, w.phones.filePath(QStringLiteral("her.json")));
    w.alex->sharing = std::make_unique<Sharing>(&w.alex->service, &w.words, w.phones.filePath(QStringLiteral("alex.json")));
    CHECK(w.her->sharing->server() == w.url);
    REQUIRE(w.her->sharing->find(id));
    CHECK(w.her->sharing->find(id)->status == ShareStatus::Active);
    CHECK(w.her->sharing->find(id)->lastKeep == kToday + 30);
    CHECK(w.her->sharing->fingerprint(*w.her->sharing->find(id)) == words);
    REQUIRE(w.alex->sharing->viewing().size() == 1);
    CHECK(w.alex->sharing->viewing().first().view == seen);
    CHECK(w.alex->sharing->fingerprint(w.alex->sharing->viewing().first()) == words);
    CHECK(w.her->sharing->activity().size() == 2);

    // After the restart her phone can still publish and his can still open.
    w.alex->service.setToday(kToday + 30);
    w.her->sharing->sync();
    w.settle();
    w.alex->sharing->sync();
    w.settle();
    CHECK(w.alex->sharing->viewing().first().fetched == kToday + 30);
}

TEST_CASE("sharing: without a server address nothing is sent and nothing breaks")
{
    WordCode words(sourcePath("data/words/bip39-english.txt"));
    CycleService service;
    service.setToday(kToday);
    Sharing sharing(&service, &words, QString());
    CHECK_FALSE(sharing.available());
    sharing.setServer(QStringLiteral("not an address"));
    CHECK_FALSE(sharing.available());
    sharing.setServer(QStringLiteral("ftp://example.org"));
    CHECK_FALSE(sharing.available());
    sharing.sync();
    CHECK_FALSE(sharing.busy());
    QString said;
    sharing.acceptInvite(QStringLiteral("one two three four five six"), [&said](bool, const QString &m) { said = m; });
    CHECK(said == QLatin1String("Add a Cadence server address first."));
    sharing.setServer(QStringLiteral("https://cadence.example.org/"));
    CHECK(sharing.available());
    CHECK(sharing.server() == QLatin1String("https://cadence.example.org"));

    CHECK(scopeWords(ShareScope{}) == QLatin1String("nothing"));
    ShareScope one;
    one.phase = true;
    CHECK(scopeWords(one) == QStringLiteral("today’s phase"));
}

TEST_CASE("server: invite routes refuse what they should")
{
    QTemporaryDir dir;
    SnapshotServer server(dir.path());
    qint64 clock = 1'800'000'000;
    server.setClock([&clock] { return clock; });
    REQUIRE(server.listen());
    REQUIRE(Crypto::start());
    ShareClient client(QUrl(QStringLiteral("http://127.0.0.1:%1").arg(server.port())));
    const auto call = [&client](const std::function<void(ShareClient::Reply)> &send) {
        ShareClient::Outcome result = ShareClient::Outcome::Failed;
        QByteArray body;
        send([&](ShareClient::Outcome outcome, const QByteArray &b) { result = outcome; body = b; });
        QElapsedTimer t;
        t.start();
        while (client.pending() && t.elapsed() < 5000)
            QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        return std::make_pair(result, body);
    };
    using O = ShareClient::Outcome;
    const Crypto::InviteKeys keys = *Crypto::fromInvite(QStringLiteral("a b c d e f"), true);
    Crypto::InviteKeys guess = keys;
    guess.token = Crypto::randomBytes(32);

    CHECK(call([&](auto r) { client.getInvite(keys, "offer", r); }).first == O::NotShared);
    CHECK(call([&](auto r) { client.putInvite(keys, "answer", "early", r); }).first == O::NotShared);
    CHECK(call([&](auto r) { client.putInvite(keys, "offer", "offer-bytes", r); }).first == O::Done);
    CHECK(call([&](auto r) { client.putInvite(keys, "offer", "again", r); }).first == O::Taken);
    // Knowing where the invite sits is not enough: the token comes from the code.
    CHECK(call([&](auto r) { client.getInvite(guess, "offer", r); }).first == O::Refused);
    CHECK(call([&](auto r) { client.putInvite(guess, "answer", "mine", r); }).first == O::Refused);
    CHECK(call([&](auto r) { client.dropInvite(guess, r); }).first == O::Refused);
    CHECK(call([&](auto r) { client.putInvite(keys, "offer", QByteArray(5000, 'x'), r); }).first != O::Done);

    CHECK(call([&](auto r) { client.getInvite(keys, "offer", r); }).second == "offer-bytes");
    CHECK(call([&](auto r) { client.getInvite(keys, "answer", r); }).first == O::NotShared);
    CHECK(call([&](auto r) { client.putInvite(keys, "answer", "answer-bytes", r); }).first == O::Done);
    CHECK(call([&](auto r) { client.putInvite(keys, "answer", "second", r); }).first == O::Taken);
    CHECK(call([&](auto r) { client.getInvite(keys, "offer", r); }).first == O::NotShared); // used up
    CHECK(call([&](auto r) { client.getInvite(keys, "answer", r); }).second == "answer-bytes");

    clock += SnapshotServer::kInviteSeconds;
    CHECK(call([&](auto r) { client.getInvite(keys, "answer", r); }).first == O::NotShared);
    CHECK(QDir(dir.path()).entryList(QDir::Files).isEmpty());
}

TEST_CASE("sharing: a server with an access code lets only its holder start a share")
{
    World w;
    w.server.setAccessCode("orchard-lantern-42");
    ShareScope scope;
    scope.period = true;

    // Without the code her invite goes nowhere, and she is told why.
    const QByteArray id = w.her->sharing->createShare(QStringLiteral("Alex"), QStringLiteral("Partner"), scope, 0);
    w.settle();
    CHECK(w.stored().isEmpty());
    CHECK(w.her->sharing->needsCode());
    CHECK_FALSE(w.her->sharing->find(id)->offerSent);

    // A wrong code is no better.
    w.her->sharing->setAccessCode(QStringLiteral("orchard-lantern-43"));
    w.her->sharing->sync();
    w.settle();
    CHECK(w.stored().isEmpty());
    CHECK(w.her->sharing->needsCode());

    // With it, the waiting invite goes out; the Viewer never needs the code.
    w.her->sharing->setAccessCode(QStringLiteral(" orchard-lantern-42 "));
    w.her->sharing->sync();
    w.settle();
    CHECK_FALSE(w.her->sharing->needsCode());
    CHECK(w.her->sharing->find(id)->offerSent);
    CHECK(w.alex->sharing->accessCode().isEmpty());
    bool ok = false;
    w.alex->sharing->acceptInvite(w.her->sharing->find(id)->inviteCode, [&ok](bool accepted, const QString &) { ok = accepted; });
    w.settle();
    REQUIRE(ok);
    w.her->sharing->sync();
    w.settle();
    w.alex->sharing->sync();
    w.settle();
    CHECK(w.her->sharing->find(id)->status == ShareStatus::Active);
    CHECK(w.stored().filter(QStringLiteral(".snapshot")).size() == 1);

    // The code travels only with her writes, never with the Viewer's requests
    // or in what the server keeps.
    // (Header names are compared in lower case: Qt versions differ in how they send them.)
    CHECK(w.wire.toLower().count("x-cadence-access: orchard-lantern-42") >= 2);
    const QDir dir(w.serverDir.path());
    for (const QString &name : w.stored()) {
        QFile f(dir.filePath(name));
        if (f.open(QIODevice::ReadOnly))
            CHECK_FALSE(f.readAll().contains("orchard"));
    }

    // Stopping needs no code either: her token is enough.
    w.her->sharing->setAccessCode(QString());
    w.her->sharing->stop(id);
    w.settle();
    CHECK(w.stored().isEmpty());
}

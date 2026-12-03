// ADR-005: the vault, the password and recovery keys, and sealed
// snapshots. The first test checks this build of libsodium against
// published vectors, because Cadence compiles it itself.
#include "catch.hpp"

#include "AppTestSupport.h"
#include "core/ShareFilter.h"
#include "services/Crypto.h"
#include "services/WordCode.h"

#include <sodium.h>

using namespace cadence;
using namespace cadence::test;

namespace {

QByteArray hex(const char *text) { return QByteArray::fromHex(text); }
const unsigned char *raw(const QByteArray &b) { return reinterpret_cast<const unsigned char *>(b.constData()); }
unsigned char *raw(QByteArray &b) { return reinterpret_cast<unsigned char *>(b.data()); }

WordCode words() { return WordCode(sourcePath("data/words/bip39-english.txt")); }

} // namespace

TEST_CASE("crypto: this build of libsodium matches published test vectors")
{
    REQUIRE(Crypto::start());

    // BLAKE2b-256 of "abc" (RFC 7693 appendix, 256-bit output).
    CHECK(Crypto::hash("abc").toHex()
          == "bddd813c634239723171ef3fee98579b94964e3bb1cb3e427262c8c068d52319");

    // X25519, RFC 7748 §5.2.
    QByteArray shared(crypto_scalarmult_BYTES, '\0');
    const QByteArray scalar = hex("a546e36bf0527c9d3b16154b82465edd62144c0ac1fc5a18506a2244ba449ac4");
    const QByteArray point = hex("e6db6867583030db3594c1a424b15f7c726624ec26b3353b10a903a6d0ab1c4c");
    REQUIRE(crypto_scalarmult(raw(shared), raw(scalar), raw(point)) == 0);
    CHECK(shared.toHex() == "c3da55379de9c6908e94ea4df28d084f32eccf03491c71f754b4075577a28552");

    // Ed25519, RFC 8032 §7.1 test 1: the empty message.
    QByteArray publicKey(crypto_sign_PUBLICKEYBYTES, '\0');
    QByteArray secretKey(crypto_sign_SECRETKEYBYTES, '\0');
    const QByteArray seed = hex("9d61b19deffd5a60ba844af492ec2cc44449c5697b326919703bac031cae7f60");
    crypto_sign_seed_keypair(raw(publicKey), raw(secretKey), raw(seed));
    CHECK(publicKey.toHex() == "d75a980182b10ab7d54bfed3c964073a0ee172f3daa62325af021a68f707511a");
    QByteArray signature(crypto_sign_BYTES, '\0');
    crypto_sign_detached(raw(signature), nullptr, nullptr, 0, raw(secretKey));
    CHECK(signature.toHex()
          == "e5564300c360ac729086e2cc806e828a84877f1eb8e5d974d873e06522490155"
             "5fb8821590a33bacc61e39701cf9b46bd25bf5f0595bbe24655141438e7a100b");

    // Argon2id is the algorithm in use, not a fallback.
    CHECK(crypto_pwhash_alg_default() == crypto_pwhash_ALG_ARGON2ID13);
}

TEST_CASE("crypto: random bytes are the asked length and do not repeat")
{
    CHECK(Crypto::randomBytes(0).isEmpty());
    CHECK(Crypto::newKey().size() == Crypto::kKeyBytes);
    CHECK(Crypto::newKey() != Crypto::newKey());
}

TEST_CASE("vault: what is locked opens only with its key, unchanged")
{
    const QByteArray key = Crypto::newKey();
    const QByteArray log = "{\"days\":{\"2026-12-01\":{\"note\":\"cramps, stayed home\"}}}";
    const QByteArray locked = Crypto::lock(key, log);

    CHECK(locked.size() == log.size() + 24 + 16); // nonce and tag
    CHECK_FALSE(locked.contains("cramps"));
    CHECK(Crypto::unlock(key, locked) == log);

    // The same log locked twice looks different: nothing to compare.
    CHECK(Crypto::lock(key, log) != locked);

    CHECK_FALSE(Crypto::unlock(Crypto::newKey(), locked));
    CHECK_FALSE(Crypto::unlock(key, locked.left(locked.size() - 1)));
    CHECK_FALSE(Crypto::unlock(key, QByteArray()));
    CHECK_FALSE(Crypto::unlock(key.left(31), locked));
    for (int at : {0, 23, 24, static_cast<int>(locked.size()) - 1}) { // nonce, text, tag
        QByteArray changed = locked;
        changed[at] = static_cast<char>(changed[at] ^ 1);
        CHECK_FALSE(Crypto::unlock(key, changed));
    }

    // An empty log is still a valid thing to lock.
    CHECK(Crypto::unlock(key, Crypto::lock(key, QByteArray())) == QByteArray());
    CHECK(Crypto::lock(key.left(5), log).isEmpty());
}

TEST_CASE("password: wraps the vault key; the login key cannot unwrap it")
{
    const Crypto::Stretch stretch = Crypto::testStretch();
    const auto keys = Crypto::fromPassword(QStringLiteral("correct horse battery staple"), stretch);
    REQUIRE(keys);
    CHECK(keys->wrapKey.size() == Crypto::kKeyBytes);
    CHECK(keys->loginKey.size() == Crypto::kKeyBytes);
    CHECK(keys->wrapKey != keys->loginKey);

    const QByteArray vaultKey = Crypto::newKey();
    const QByteArray wrapped = Crypto::lock(keys->wrapKey, vaultKey);
    CHECK(Crypto::unlock(keys->wrapKey, wrapped) == vaultKey);
    // What the server is given must not open what the server stores.
    CHECK_FALSE(Crypto::unlock(keys->loginKey, wrapped));

    // Same password and salt on another device: the same keys.
    const auto again = Crypto::fromPassword(QStringLiteral("correct horse battery staple"), stretch);
    REQUIRE(again);
    CHECK(again->wrapKey == keys->wrapKey);
    CHECK(again->loginKey == keys->loginKey);

    const auto wrong = Crypto::fromPassword(QStringLiteral("correct horse battery stapler"), stretch);
    REQUIRE(wrong);
    CHECK_FALSE(Crypto::unlock(wrong->wrapKey, wrapped));

    // A new salt gives unrelated keys, so equal passwords do not show.
    const auto otherSalt = Crypto::fromPassword(QStringLiteral("correct horse battery staple"),
                                                Crypto::testStretch());
    REQUIRE(otherSalt);
    CHECK(otherSalt->wrapKey != keys->wrapKey);

    // One character typed two ways (é composed or e + accent) is one password.
    const auto composed = Crypto::fromPassword(QString::fromUtf8("caf\xc3\xa9"), stretch);
    const auto decomposed = Crypto::fromPassword(QString::fromUtf8("cafe\xcc\x81"), stretch);
    REQUIRE(composed);
    REQUIRE(decomposed);
    CHECK(composed->wrapKey == decomposed->wrapKey);

    CHECK_FALSE(Crypto::fromPassword(QString(), stretch));
    Crypto::Stretch broken = stretch;
    broken.salt.chop(1);
    CHECK_FALSE(Crypto::fromPassword(QStringLiteral("x"), broken));
    broken = stretch;
    broken.memoryBytes = 16; // below what Argon2 accepts: refused, not weakened
    CHECK_FALSE(Crypto::fromPassword(QStringLiteral("x"), broken));
}

TEST_CASE("password: the cost for real accounts runs on this machine")
{
    const Crypto::Stretch stretch = Crypto::newStretch();
    CHECK(stretch.memoryBytes >= 64u * 1024 * 1024);
    CHECK(Crypto::fromPassword(QStringLiteral("a real password"), stretch));
}

TEST_CASE("recovery code: 24 words open the vault when the password is lost")
{
    const WordCode code = words();
    REQUIRE(code.isReady());

    const QByteArray vaultKey = Crypto::newKey();
    const QByteArray secret = Crypto::randomBytes(32);
    const QByteArray wrapped = Crypto::lock(Crypto::recoveryKey(secret), vaultKey);
    CHECK(Crypto::recoveryKey(secret) != secret); // the code itself is never used as a key

    const QStringList written = code.toWords(secret);
    REQUIRE(written.size() == 24);
    // Typed back later, on a new phone, a little carelessly.
    const QString typed = QStringLiteral("  ") + written.join(QStringLiteral("  ")).toUpper();
    const auto recovered = code.fromWords(typed);
    REQUIRE(recovered);
    CHECK(Crypto::unlock(Crypto::recoveryKey(*recovered), wrapped) == vaultKey);

    // One wrong word is caught before any key is tried.
    QStringList slip = written;
    slip[7] = slip[7] == QLatin1String("zoo") ? QStringLiteral("zone") : QStringLiteral("zoo");
    CHECK_FALSE(code.fromWords(slip.join(QLatin1Char(' '))));
    slip = written;
    slip[3] = QStringLiteral("cadence"); // not on the list
    CHECK_FALSE(code.fromWords(slip.join(QLatin1Char(' '))));
    CHECK_FALSE(code.fromWords(written.mid(1).join(QLatin1Char(' '))));
    CHECK(code.toWords(secret.left(16)).isEmpty());
    CHECK(Crypto::recoveryKey(secret.left(16)).isEmpty());
}

TEST_CASE("recovery code: the word coding is BIP-39's")
{
    const WordCode code = words();
    REQUIRE(code.isReady());
    // BIP-39 test vectors for 256 bits of zeros and of ones.
    QStringList zeros;
    for (int i = 0; i < 23; ++i)
        zeros.append(QStringLiteral("abandon"));
    zeros.append(QStringLiteral("art"));
    CHECK(code.toWords(QByteArray(32, '\0')) == zeros);
    QStringList ones;
    for (int i = 0; i < 23; ++i)
        ones.append(QStringLiteral("zoo"));
    ones.append(QStringLiteral("vote"));
    CHECK(code.toWords(QByteArray(32, '\xff')) == ones);
    CHECK(code.fromWords(ones.join(QLatin1Char(' '))) == QByteArray(32, '\xff'));

    CHECK_FALSE(WordCode(QStringLiteral("no-such-file")).isReady());
    CHECK(WordCode(QStringLiteral("no-such-file")).toWords(QByteArray(32, '\0')).isEmpty());
}

TEST_CASE("snapshot: opens for the Viewer it was sealed to, and for no one else")
{
    const Crypto::Identity her = Crypto::newIdentity();
    const Crypto::Identity alex = Crypto::newIdentity();
    const Crypto::Identity stranger = Crypto::newIdentity();
    const QByteArray share = Crypto::randomBytes(16);
    const QByteArray view = "{\"format\":1,\"periodDays\":[\"2026-11-24\"]}";

    const QByteArray sealed = Crypto::seal(view, share, alex.boxPublic, her);
    REQUIRE_FALSE(sealed.isEmpty());
    CHECK_FALSE(sealed.contains("2026-11-24"));
    CHECK(Crypto::open(sealed, share, alex, her.signPublic) == view);

    // Not the Viewer.
    CHECK_FALSE(Crypto::open(sealed, share, stranger, her.signPublic));
    // She cannot open it herself either: only the Viewer's key does.
    CHECK_FALSE(Crypto::open(sealed, share, her, her.signPublic));
    // Sealed by someone else pretending to be her (a server swapping content).
    const QByteArray forged = Crypto::seal(view, share, alex.boxPublic, stranger);
    CHECK_FALSE(Crypto::open(forged, share, alex, her.signPublic));
    // Her real snapshot for another share, replayed into this one.
    CHECK_FALSE(Crypto::open(sealed, Crypto::randomBytes(16), alex, her.signPublic));
    // Any changed byte.
    for (int at : {0, 40, 100, static_cast<int>(sealed.size()) - 1}) {
        QByteArray changed = sealed;
        changed[at] = static_cast<char>(changed[at] ^ 1);
        CHECK_FALSE(Crypto::open(changed, share, alex, her.signPublic));
    }
    CHECK_FALSE(Crypto::open(sealed.left(100), share, alex, her.signPublic));
    CHECK_FALSE(Crypto::open(QByteArray(), share, alex, her.signPublic));
    CHECK(Crypto::seal(view, share, alex.boxPublic.left(8), her).isEmpty());
}

TEST_CASE("snapshot: size moves in 16 KB steps, so it does not tell scope")
{
    const Crypto::Identity her = Crypto::newIdentity();
    const Crypto::Identity alex = Crypto::newIdentity();
    const QByteArray share = Crypto::randomBytes(16);
    const auto sealedSize = [&](int messageBytes) {
        const QByteArray message(messageBytes, 'x');
        const QByteArray sealed = Crypto::seal(message, share, alex.boxPublic, her);
        REQUIRE(Crypto::open(sealed, share, alex, her.signPublic) == message);
        return sealed.size();
    };
    const qsizetype overhead = crypto_box_SEALBYTES + crypto_sign_BYTES;

    // "Period days only" and "everything" land on the same size.
    CHECK(sealedSize(0) == overhead + Crypto::kPadStep);
    CHECK(sealedSize(40) == sealedSize(9000));
    CHECK(sealedSize(Crypto::kPadStep - 1) == overhead + Crypto::kPadStep);
    // A full step needs one more: the padding always adds at least a byte.
    CHECK(sealedSize(Crypto::kPadStep) == overhead + 2 * Crypto::kPadStep);
    CHECK(sealedSize(40000) == overhead + 3 * Crypto::kPadStep);
    // The same rule as core's own arithmetic (§8.13).
    for (int n : {0, 1, 16383, 16384, 16385, 40000})
        CHECK(sealedSize(n) == overhead + paddedSnapshotSize(n));
}

TEST_CASE("fingerprint: six words, the same on both phones, different for a swapped key")
{
    const WordCode code = words();
    const Crypto::Identity her = Crypto::newIdentity();
    const Crypto::Identity alex = Crypto::newIdentity();
    const Crypto::Identity server = Crypto::newIdentity();

    const QStringList onHerPhone = code.fingerprint(her.boxPublic + her.signPublic,
                                                    alex.boxPublic + alex.signPublic);
    const QStringList onAlexPhone = code.fingerprint(alex.boxPublic + alex.signPublic,
                                                     her.boxPublic + her.signPublic);
    CHECK(onHerPhone.size() == 6);
    CHECK(onHerPhone == onAlexPhone);
    // A server that handed Alex its own key in place of hers.
    CHECK(code.fingerprint(alex.boxPublic + alex.signPublic, server.boxPublic + server.signPublic)
          != onHerPhone);
    CHECK(code.fingerprint(QByteArray(), alex.boxPublic).isEmpty());
}

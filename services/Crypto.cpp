#include "Crypto.h"

#include <sodium.h>

namespace cadence {

namespace {

using Bytes = const unsigned char *;

Bytes in(const QByteArray &b) { return reinterpret_cast<Bytes>(b.constData()); }
unsigned char *out(QByteArray &b) { return reinterpret_cast<unsigned char *>(b.data()); }

/// 8-byte labels that keep keys for different jobs apart (crypto_kdf).
const char kPasswordContext[crypto_kdf_CONTEXTBYTES + 1] = "CadPass_";
const char kRecoveryContext[crypto_kdf_CONTEXTBYTES + 1] = "CadRecov";
const char kInviteContext[crypto_kdf_CONTEXTBYTES + 1] = "CadInvit";
constexpr quint64 kWrapKeyId = 1;
constexpr quint64 kLoginKeyId = 2;

/// What a snapshot's signature covers: a label, the share and the Viewer
/// it was made for, then the padded message. A snapshot copied to another
/// share or another Viewer no longer verifies.
QByteArray signedText(const QByteArray &shareId, const QByteArray &viewerBoxPublic,
                      const QByteArray &padded)
{
    QByteArray text("cadence-snapshot-v1");
    text.append(char(shareId.size() >> 8)).append(char(shareId.size() & 0xff));
    text.append(shareId).append(viewerBoxPublic).append(padded);
    return text;
}

} // namespace

bool Crypto::start() { return sodium_init() >= 0; }

QByteArray Crypto::randomBytes(int count)
{
    QByteArray bytes(count, Qt::Uninitialized);
    randombytes_buf(bytes.data(), static_cast<size_t>(count));
    return bytes;
}

Crypto::Identity Crypto::newIdentity()
{
    Identity id;
    id.boxPublic.resize(crypto_box_PUBLICKEYBYTES);
    id.boxSecret.resize(crypto_box_SECRETKEYBYTES);
    id.signPublic.resize(crypto_sign_PUBLICKEYBYTES);
    id.signSecret.resize(crypto_sign_SECRETKEYBYTES);
    crypto_box_keypair(out(id.boxPublic), out(id.boxSecret));
    crypto_sign_keypair(out(id.signPublic), out(id.signSecret));
    return id;
}

QByteArray Crypto::lock(const QByteArray &key, const QByteArray &plain)
{
    if (key.size() != kKeyBytes)
        return {};
    const QByteArray nonce = randomBytes(crypto_aead_xchacha20poly1305_ietf_NPUBBYTES);
    QByteArray cipher(plain.size() + crypto_aead_xchacha20poly1305_ietf_ABYTES, Qt::Uninitialized);
    unsigned long long length = 0;
    crypto_aead_xchacha20poly1305_ietf_encrypt(out(cipher), &length, in(plain),
                                               static_cast<unsigned long long>(plain.size()),
                                               nullptr, 0, nullptr, in(nonce), in(key));
    cipher.truncate(static_cast<qsizetype>(length));
    return nonce + cipher;
}

std::optional<QByteArray> Crypto::unlock(const QByteArray &key, const QByteArray &locked)
{
    const int nonceBytes = crypto_aead_xchacha20poly1305_ietf_NPUBBYTES;
    const int tagBytes = crypto_aead_xchacha20poly1305_ietf_ABYTES;
    if (key.size() != kKeyBytes || locked.size() < nonceBytes + tagBytes)
        return std::nullopt;
    const QByteArray nonce = locked.left(nonceBytes);
    const QByteArray cipher = locked.mid(nonceBytes);
    QByteArray plain(cipher.size() - tagBytes, Qt::Uninitialized);
    unsigned long long length = 0;
    if (crypto_aead_xchacha20poly1305_ietf_decrypt(out(plain), &length, nullptr, in(cipher),
                                                   static_cast<unsigned long long>(cipher.size()),
                                                   nullptr, 0, in(nonce), in(key)) != 0)
        return std::nullopt;
    plain.truncate(static_cast<qsizetype>(length));
    return plain;
}

Crypto::Stretch Crypto::newStretch()
{
    return {randomBytes(crypto_pwhash_SALTBYTES), crypto_pwhash_OPSLIMIT_INTERACTIVE,
            crypto_pwhash_MEMLIMIT_INTERACTIVE};
}

Crypto::Stretch Crypto::testStretch()
{
    return {randomBytes(crypto_pwhash_SALTBYTES), crypto_pwhash_OPSLIMIT_MIN,
            crypto_pwhash_MEMLIMIT_MIN};
}

std::optional<Crypto::PasswordKeys> Crypto::fromPassword(const QString &password,
                                                         const Stretch &stretch)
{
    if (stretch.salt.size() != crypto_pwhash_SALTBYTES || password.isEmpty())
        return std::nullopt;
    QByteArray text = password.normalized(QString::NormalizationForm_C).toUtf8();
    QByteArray master(crypto_kdf_KEYBYTES, Qt::Uninitialized);
    const int failed = crypto_pwhash(out(master), static_cast<unsigned long long>(master.size()),
                                     text.constData(), static_cast<unsigned long long>(text.size()),
                                     in(stretch.salt), stretch.operations,
                                     static_cast<size_t>(stretch.memoryBytes),
                                     crypto_pwhash_ALG_ARGON2ID13);
    wipe(text);
    if (failed != 0) // out of memory, or a cost outside what libsodium allows
        return std::nullopt;
    PasswordKeys keys;
    keys.wrapKey.resize(kKeyBytes);
    keys.loginKey.resize(kKeyBytes);
    crypto_kdf_derive_from_key(out(keys.wrapKey), kKeyBytes, kWrapKeyId, kPasswordContext, in(master));
    crypto_kdf_derive_from_key(out(keys.loginKey), kKeyBytes, kLoginKeyId, kPasswordContext, in(master));
    wipe(master);
    return keys;
}

std::optional<Crypto::InviteKeys> Crypto::fromInvite(const QString &code, bool cheap)
{
    // The salt is fixed: the two phones share nothing but the code.
    Stretch stretch = cheap ? testStretch() : newStretch();
    stretch.salt = hash("cadence-invite-v1").left(crypto_pwhash_SALTBYTES);
    const QString tidy = code.toLower().simplified();
    if (tidy.isEmpty())
        return std::nullopt;
    QByteArray text = tidy.toUtf8();
    QByteArray master(crypto_kdf_KEYBYTES, Qt::Uninitialized);
    if (crypto_pwhash(out(master), static_cast<unsigned long long>(master.size()), text.constData(),
                      static_cast<unsigned long long>(text.size()), in(stretch.salt),
                      stretch.operations, static_cast<size_t>(stretch.memoryBytes),
                      crypto_pwhash_ALG_ARGON2ID13) != 0)
        return std::nullopt;
    InviteKeys keys;
    keys.mailbox.resize(16);
    keys.key.resize(kKeyBytes);
    keys.token.resize(kKeyBytes);
    crypto_kdf_derive_from_key(out(keys.mailbox), 16, 1, kInviteContext, in(master));
    crypto_kdf_derive_from_key(out(keys.key), kKeyBytes, 2, kInviteContext, in(master));
    crypto_kdf_derive_from_key(out(keys.token), kKeyBytes, 3, kInviteContext, in(master));
    wipe(master);
    return keys;
}

QByteArray Crypto::recoveryKey(const QByteArray &recoverySecret)
{
    if (recoverySecret.size() != crypto_kdf_KEYBYTES)
        return {};
    QByteArray key(kKeyBytes, Qt::Uninitialized);
    crypto_kdf_derive_from_key(out(key), kKeyBytes, kWrapKeyId, kRecoveryContext, in(recoverySecret));
    return key;
}

QByteArray Crypto::seal(const QByteArray &message, const QByteArray &shareId,
                        const QByteArray &viewerBoxPublic, const Identity &owner)
{
    if (viewerBoxPublic.size() != crypto_box_PUBLICKEYBYTES
        || owner.signSecret.size() != crypto_sign_SECRETKEYBYTES || shareId.size() > 0xffff)
        return {};
    // Pad first, so the signature and the seal both cover the padding.
    QByteArray padded = message;
    padded.resize(message.size() + kPadStep);
    size_t paddedLength = 0;
    if (sodium_pad(&paddedLength, out(padded), static_cast<size_t>(message.size()), kPadStep,
                   static_cast<size_t>(padded.size())) != 0)
        return {};
    padded.truncate(static_cast<qsizetype>(paddedLength));

    QByteArray signature(crypto_sign_BYTES, Qt::Uninitialized);
    const QByteArray text = signedText(shareId, viewerBoxPublic, padded);
    crypto_sign_detached(out(signature), nullptr, in(text),
                         static_cast<unsigned long long>(text.size()), in(owner.signSecret));

    const QByteArray inner = signature + padded;
    QByteArray sealed(inner.size() + crypto_box_SEALBYTES, Qt::Uninitialized);
    if (crypto_box_seal(out(sealed), in(inner), static_cast<unsigned long long>(inner.size()),
                        in(viewerBoxPublic)) != 0)
        return {};
    return sealed;
}

std::optional<QByteArray> Crypto::open(const QByteArray &sealed, const QByteArray &shareId,
                                       const Identity &viewer, const QByteArray &ownerSignPublic)
{
    if (viewer.boxPublic.size() != crypto_box_PUBLICKEYBYTES
        || viewer.boxSecret.size() != crypto_box_SECRETKEYBYTES
        || ownerSignPublic.size() != crypto_sign_PUBLICKEYBYTES
        || sealed.size() < crypto_box_SEALBYTES + crypto_sign_BYTES + kPadStep)
        return std::nullopt;
    QByteArray inner(sealed.size() - crypto_box_SEALBYTES, Qt::Uninitialized);
    if (crypto_box_seal_open(out(inner), in(sealed), static_cast<unsigned long long>(sealed.size()),
                             in(viewer.boxPublic), in(viewer.boxSecret)) != 0)
        return std::nullopt;
    const QByteArray signature = inner.left(crypto_sign_BYTES);
    const QByteArray padded = inner.mid(crypto_sign_BYTES);
    const QByteArray text = signedText(shareId, viewer.boxPublic, padded);
    if (crypto_sign_verify_detached(in(signature), in(text),
                                    static_cast<unsigned long long>(text.size()),
                                    in(ownerSignPublic)) != 0)
        return std::nullopt;
    size_t length = 0;
    if (sodium_unpad(&length, in(padded), static_cast<size_t>(padded.size()), kPadStep) != 0)
        return std::nullopt;
    return padded.left(static_cast<qsizetype>(length));
}

QByteArray Crypto::hash(const QByteArray &data)
{
    QByteArray digest(crypto_generichash_BYTES, Qt::Uninitialized);
    crypto_generichash(out(digest), static_cast<size_t>(digest.size()), in(data),
                       static_cast<unsigned long long>(data.size()), nullptr, 0);
    return digest;
}

void Crypto::wipe(QByteArray &secret)
{
    if (!secret.isEmpty())
        sodium_memzero(secret.data(), static_cast<size_t>(secret.size()));
    secret.clear();
}

} // namespace cadence

#pragma once

#include <QByteArray>
#include <QString>

#include <optional>

namespace cadence {

/// The only class that calls libsodium (ADR-005, arc42 §5.2). Everything
/// that leaves the device passes through here first.
///
/// Every function that opens something returns `nullopt` on any failure —
/// wrong key, changed byte, short input — and never says which.
class Crypto {
public:
    static constexpr int kKeyBytes = 32;
    /// Snapshots are padded to this step, so size does not tell scope.
    static constexpr int kPadStep = 16384;

    /// Her (or a Viewer's) long-term keys: one pair to receive sealed
    /// snapshots, one to sign her own.
    struct Identity {
        QByteArray boxPublic;
        QByteArray boxSecret;
        QByteArray signPublic;
        QByteArray signSecret;
    };

    /// How a password was stretched. Stored beside the wrapped key so the
    /// cost can be raised later without locking anyone out.
    struct Stretch {
        QByteArray salt;
        quint64 operations = 0;
        quint64 memoryBytes = 0;
    };

    /// Two unrelated keys from one password: one wraps the vault key and
    /// never leaves the device; the other proves who she is to the
    /// server. The server cannot turn the second into the first.
    struct PasswordKeys {
        QByteArray wrapKey;
        QByteArray loginKey;
    };

    /// What both phones derive from an invite code (ADR-006): where the
    /// hand-off sits on the server, the key that locks it, and the token
    /// that lets them (and no one without the code) read and answer it.
    struct InviteKeys {
        QByteArray mailbox; ///< 16 bytes
        QByteArray key;
        QByteArray token;
    };
    /// Argon2id over the code, so a short code is slow to guess. `cheap`
    /// is for tests only; both sides must use the same setting.
    static std::optional<InviteKeys> fromInvite(const QString &code, bool cheap = false);

    /// Must succeed once before anything else is used.
    static bool start();

    static QByteArray randomBytes(int count);
    static QByteArray newKey() { return randomBytes(kKeyBytes); }
    static Identity newIdentity();

    // --- Vault: her log, or a key, under a 32-byte key ---
    /// XChaCha20-Poly1305 with a fresh random nonce: nonce ‖ ciphertext.
    static QByteArray lock(const QByteArray &key, const QByteArray &plain);
    static std::optional<QByteArray> unlock(const QByteArray &key, const QByteArray &locked);

    // --- Password and recovery code ---
    /// A fresh salt with the cost used for new accounts (Argon2id).
    static Stretch newStretch();
    /// The cheapest cost libsodium allows: for tests only.
    static Stretch testStretch();
    static std::optional<PasswordKeys> fromPassword(const QString &password, const Stretch &stretch);
    /// The key behind a recovery secret (32 random bytes, shown to her
    /// once as 24 words — see WordCode).
    static QByteArray recoveryKey(const QByteArray &recoverySecret);

    // --- Shared snapshots (ADR-006) ---
    /// Pads `message` to `kPadStep`, signs it as `owner` for this share
    /// and this Viewer only, and seals the result to the Viewer's key.
    /// The server sees neither who signed nor what is inside.
    static QByteArray seal(const QByteArray &message, const QByteArray &shareId,
                           const QByteArray &viewerBoxPublic, const Identity &owner);
    /// The message, when `sealed` was made for `viewer`, for this share,
    /// and signed by the owner the Viewer expects.
    static std::optional<QByteArray> open(const QByteArray &sealed, const QByteArray &shareId,
                                          const Identity &viewer, const QByteArray &ownerSignPublic);

    /// BLAKE2b, 32 bytes.
    static QByteArray hash(const QByteArray &data);
    /// Overwrites a secret before it is freed.
    static void wipe(QByteArray &secret);
};

} // namespace cadence

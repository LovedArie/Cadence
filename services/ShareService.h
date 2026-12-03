#pragma once

#include "Crypto.h"
#include "core/ShareFilter.h"

#include <QByteArray>
#include <QNetworkAccessManager>
#include <QObject>
#include <QUrl>

#include <functional>
#include <optional>

namespace cadence {

/// One share: one Viewer and one scope (ADR-006).
struct Share {
    QByteArray id;              ///< 16 random bytes; names the snapshot on the server
    QByteArray writeToken;      ///< 32 random bytes; only her phone holds it
    QByteArray viewerBoxPublic; ///< the snapshot is sealed to this key
    ShareScope scope;

    /// A new share for a Viewer's key, with fresh random id and token.
    static Share create(const QByteArray &viewerBoxPublic, const ShareScope &scope);
};

/// Her side: filter → bytes → pad, sign, seal. The result is all that
/// leaves the phone for this Viewer.
QByteArray buildSnapshot(const CycleLog &log, const Analysis &analysis, const Share &share,
                         const Crypto::Identity &owner, Date today);

/// The Viewer's side. Nullopt for anything that is not a snapshot made by
/// the expected owner, for this Viewer and this share.
std::optional<SharedView> readSnapshot(const QByteArray &sealed, const QByteArray &shareId,
                                       const Crypto::Identity &viewer,
                                       const QByteArray &ownerSignPublic);

/// Talks to cadence-server about snapshots. It only ever sends a share
/// id, a write token and sealed bytes — no name, no date, no locale.
class ShareClient : public QObject {
    Q_OBJECT

public:
    enum class Outcome {
        Done,
        NotShared, ///< nothing there: stopped, paused, expired or never shared
        Refused,   ///< the server did not accept this write
        NeedsCode, ///< the server wants its access code for anything new
        Taken,     ///< already there: an invite that was answered or made before
        Failed,    ///< no answer, or one this app does not understand
    };
    using Reply = std::function<void(Outcome, const QByteArray &)>;

    explicit ShareClient(const QUrl &server, QObject *parent = nullptr);
    void setServer(const QUrl &server) { m_server = server; }
    QUrl server() const { return m_server; }
    /// The server's access code, sent only with writes that may start
    /// something new (a snapshot, an invite's offer). Empty = none.
    void setAccessCode(const QString &code) { m_access = code.trimmed().toUtf8(); }
    /// Requests sent and not yet answered.
    int pending() const { return m_pending; }

    void publish(const Share &share, const QByteArray &sealed, Reply reply);
    void fetch(const QByteArray &shareId, Reply reply);
    /// Stop sharing: the server's copy is deleted at once.
    void stop(const Share &share, Reply reply);
    /// The same, when only the id and token are left (a queued stop).
    void stop(const QByteArray &shareId, const QByteArray &writeToken, Reply reply);

    // --- Invite hand-off: `part` is "offer" or "answer" ---
    void putInvite(const Crypto::InviteKeys &invite, const char *part, const QByteArray &locked, Reply reply);
    void getInvite(const Crypto::InviteKeys &invite, const char *part, Reply reply);
    void dropInvite(const Crypto::InviteKeys &invite, Reply reply);

private:
    QNetworkRequest request(const QString &path) const;
    QNetworkRequest inviteRequest(const Crypto::InviteKeys &invite, const char *part) const;
    void finish(QNetworkReply *reply, Reply done);

    QUrl m_server;
    QByteArray m_access;
    QNetworkAccessManager m_network;
    int m_pending = 0;
};

} // namespace cadence

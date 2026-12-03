#pragma once

#include <QByteArray>
#include <QDir>
#include <QHash>
#include <QHostAddress>
#include <QObject>
#include <QTcpServer>
#include <QTimer>

#include <functional>

namespace cadence {

/// The snapshot part of `cadence-server`, small enough to read in one
/// sitting. It stores sealed snapshots and knows
/// nothing else: it cannot open one, and it keeps only the latest per
/// share (ADR-006).
///
///   PUT    /v1/snapshots/{id}   store (X-Cadence-Write-Token decides who may)
///   GET    /v1/snapshots/{id}   fetch, or 404 when nothing is shared
///   DELETE /v1/snapshots/{id}   stop: the snapshot is gone at once
///
///   PUT/GET /v1/invites/{id}/offer    her half of an invite hand-off
///   PUT/GET /v1/invites/{id}/answer   the Viewer's half; accepted once
///   DELETE  /v1/invites/{id}          done, or taken back
///
/// An invite is two small locked messages. Its id and its token both come
/// from the invite code, which the server never sees, so it can neither
/// read the messages nor answer one itself. It is gone after 48 hours,
/// and once answered the offer is no longer handed out.
///
/// `{id}` is 32 hex digits chosen by her phone. The first PUT binds the
/// share to its write token (only the token's hash is kept); a Viewer,
/// who knows the id, can read but not replace or delete.
///
///   GET /version                proves from outside which build is live
///
/// Meant to sit behind Caddy on a loopback port (ADR-002): Caddy adds
/// TLS and is the only thing that talks to it. One request per
/// connection. There are no accounts, so anyone may store a sealed
/// snapshot; the limits below keep that from filling the disk or being
/// used to guess tokens: a request rate and a "new things" rate per
/// client, a ceiling on what is stored, and stale snapshots swept away.
class SnapshotServer : public QObject {
    Q_OBJECT

public:
    /// Larger bodies are refused: a snapshot is a few 16 KB steps.
    static constexpr int kMaxBodyBytes = 8 * 16384 + 1024;
    static constexpr int kMaxHeaderBytes = 8192;
    static constexpr int kMaxInviteBytes = 4096;
    static constexpr qint64 kInviteSeconds = 48 * 3600;
    /// A snapshot her phone has not refreshed for this long is deleted:
    /// she stopped using the app, and nothing stale should linger.
    static constexpr qint64 kStaleSnapshotSeconds = 90 * 24 * 3600;
    static constexpr int kIdleMs = 15000;
    static constexpr int kMaxConnections = 256;

    struct Limits {
        int requestsPerMinute = 120; ///< per client, any request
        int createsPerHour = 20;     ///< per client: new shares and new invites
        int maxSnapshots = 5000;     ///< on the whole server
        int maxInvites = 1000;
    };
    void setLimits(const Limits &limits) { m_limits = limits; }
    void setVersion(const QByteArray &version) { m_version = version; }
    /// With a code set, a NEW share or invite needs it (X-Cadence-Access);
    /// 401 without. Reading, updating, stopping and answering an invite
    /// never do: those already prove themselves with a token. Empty = open.
    void setAccessCode(const QByteArray &code) { m_access = code; }
    /// Deletes expired invites and stale snapshots. Runs at start and
    /// every hour; public for tests.
    void sweep();

    explicit SnapshotServer(const QString &dataDir, QObject *parent = nullptr);

    /// Port 0 picks a free one; see `port()`.
    bool listen(const QHostAddress &address = QHostAddress::LocalHost, quint16 port = 0);
    quint16 port() const { return m_server.serverPort(); }

    /// Test hook: called with every byte received from and sent to the
    /// network, exactly as it crossed it (the Q3 traffic capture).
    void setTap(std::function<void(const QByteArray &)> tap) { m_tap = std::move(tap); }
    /// Test hook: seconds since 1970, in place of the system clock.
    void setClock(std::function<qint64()> clock) { m_clock = std::move(clock); }

private:
    struct Request {
        QByteArray method;
        QByteArray path;
        QByteArray token;
        QByteArray body;
        QByteArray access; ///< the server's access code, when the client sent one
        QByteArray client; ///< who is asking: the address Caddy saw, or the peer
    };
    struct Bucket {
        double tokens = 0;
        qint64 at = 0;
    };
    struct Response {
        int status = 200;
        QByteArray body;
    };

    void accept();
    Response handle(const Request &request);
    Response handleInvite(const Request &request);
    /// True when `client` may spend one token: `perPeriod` tokens refill
    /// over `periodSeconds`.
    bool allowed(QHash<QByteArray, Bucket> &buckets, const QByteArray &client, int perPeriod,
                 qint64 periodSeconds);
    int stored(const char *suffix) const;
    bool mayCreate(const Request &request) const;
    qint64 now() const;
    QString file(const QByteArray &id, const char *suffix) const;

    QTcpServer m_server;
    QDir m_dir;
    std::function<void(const QByteArray &)> m_tap;
    std::function<qint64()> m_clock;
    Limits m_limits;
    QByteArray m_version = "0";
    QByteArray m_access;
    QHash<QByteArray, Bucket> m_requests;
    QHash<QByteArray, Bucket> m_creates;
    QTimer m_sweeper;
    int m_connections = 0;
};

} // namespace cadence

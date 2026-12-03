#pragma once

#include <QByteArray>
#include <QDir>
#include <QHostAddress>
#include <QObject>
#include <QTcpServer>

#include <functional>

namespace cadence {

/// The snapshot part of `cadence-server`, small enough to read in one
/// sitting (iteration E1's stub). It stores sealed snapshots and knows
/// nothing else: it cannot open one, and it keeps only the latest per
/// share (ADR-006).
///
///   PUT    /v1/snapshots/{id}   store (X-Cadence-Write-Token decides who may)
///   GET    /v1/snapshots/{id}   fetch, or 404 when nothing is shared
///   DELETE /v1/snapshots/{id}   stop: the snapshot is gone at once
///
/// `{id}` is 32 hex digits chosen by her phone. The first PUT binds the
/// share to its write token (only the token's hash is kept); a Viewer,
/// who knows the id, can read but not replace or delete.
///
/// A stub: one request per connection, no TLS (Caddy adds it, ADR-002),
/// no accounts, no rate limit. Not for the internet as it stands.
class StubServer : public QObject {
    Q_OBJECT

public:
    /// Larger bodies are refused: a snapshot is a few 16 KB steps.
    static constexpr int kMaxBodyBytes = 8 * 16384 + 1024;
    static constexpr int kMaxHeaderBytes = 8192;

    explicit StubServer(const QString &dataDir, QObject *parent = nullptr);

    /// Port 0 picks a free one; see `port()`.
    bool listen(const QHostAddress &address = QHostAddress::LocalHost, quint16 port = 0);
    quint16 port() const { return m_server.serverPort(); }

    /// Test hook: called with every byte received from and sent to the
    /// network, exactly as it crossed it (the Q3 traffic capture).
    void setTap(std::function<void(const QByteArray &)> tap) { m_tap = std::move(tap); }

private:
    struct Request {
        QByteArray method;
        QByteArray path;
        QByteArray token;
        QByteArray body;
    };
    struct Response {
        int status = 200;
        QByteArray body;
    };

    void accept();
    Response handle(const Request &request);
    QString file(const QByteArray &id, const char *suffix) const;

    QTcpServer m_server;
    QDir m_dir;
    std::function<void(const QByteArray &)> m_tap;
};

} // namespace cadence

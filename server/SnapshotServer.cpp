#include "SnapshotServer.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QTcpSocket>

#include <algorithm>
#include <memory>

namespace cadence {

namespace {

const QByteArray kRoute = "/v1/snapshots/";
const QByteArray kInviteRoute = "/v1/invites/";

QByteArray readAll(const QString &path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

bool writeAll(const QString &path, const QByteArray &bytes)
{
    QSaveFile f(path);
    return f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size() && f.commit();
}

bool isShareId(const QByteArray &id)
{
    return id.size() == 32 && std::all_of(id.begin(), id.end(), [](char c) {
        return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
    });
}

const char *reason(int status)
{
    switch (status) {
    case 200: return "OK";
    case 204: return "No Content";
    case 400: return "Bad Request";
    case 403: return "Forbidden";
    case 404: return "Not Found";
    case 405: return "Method Not Allowed";
    case 409: return "Conflict";
    case 401: return "Unauthorized";
    case 413: return "Payload Too Large";
    case 429: return "Too Many Requests";
    case 507: return "Insufficient Storage";
    case 500: return "Internal Server Error";
    default: return "Error";
    }
}

/// Only the hash of a write token is kept, so the data folder alone does
/// not let anyone replace a snapshot.
QByteArray tokenHash(const QByteArray &token)
{
    return QCryptographicHash::hash(token, QCryptographicHash::Sha256).toHex();
}

} // namespace

SnapshotServer::SnapshotServer(const QString &dataDir, QObject *parent) : QObject(parent), m_dir(dataDir)
{
    m_dir.mkpath(QStringLiteral("."));
    connect(&m_server, &QTcpServer::newConnection, this, &SnapshotServer::accept);
    connect(&m_sweeper, &QTimer::timeout, this, &SnapshotServer::sweep);
    m_sweeper.start(3600 * 1000);
    sweep();
}

bool SnapshotServer::mayCreate(const Request &request) const
{
    // Hashes, so the comparison takes the same time whatever was sent.
    return m_access.isEmpty() || tokenHash(request.access) == tokenHash(m_access);
}

int SnapshotServer::stored(const char *suffix) const
{
    return static_cast<int>(m_dir.entryList({QLatin1Char('*') + QLatin1String(suffix)}, QDir::Files).size());
}

void SnapshotServer::sweep()
{
    const QFileInfoList files = m_dir.entryInfoList(QDir::Files);
    for (const QFileInfo &info : files) {
        const QByteArray id = info.completeBaseName().toLatin1();
        const qint64 age = now() - info.lastModified().toSecsSinceEpoch();
        if (info.suffix() == QLatin1String("snapshot") && age >= kStaleSnapshotSeconds) {
            QFile::remove(info.filePath());
            QFile::remove(file(id, ".owner"));
        } else if (info.suffix() == QLatin1String("invite")) {
            const QList<QByteArray> record = readAll(info.filePath()).split(' ');
            if (record.size() != 2 || now() - record[1].toLongLong() >= kInviteSeconds) {
                QFile::remove(info.filePath());
                QFile::remove(file(id, ".offer"));
                QFile::remove(file(id, ".answer"));
            }
        }
    }
    // The rate tables only matter for the last hour; do not let them grow.
    if (m_requests.size() > 20000)
        m_requests.clear();
    if (m_creates.size() > 20000)
        m_creates.clear();
}

bool SnapshotServer::allowed(QHash<QByteArray, Bucket> &buckets, const QByteArray &client,
                             int perPeriod, qint64 periodSeconds)
{
    Bucket &bucket = buckets[client];
    const qint64 time = now();
    if (bucket.at == 0) {
        bucket.tokens = perPeriod;
    } else {
        const double refill = static_cast<double>(time - bucket.at) * perPeriod / static_cast<double>(periodSeconds);
        bucket.tokens = std::min<double>(perPeriod, bucket.tokens + std::max(0.0, refill));
    }
    bucket.at = time;
    if (bucket.tokens < 1.0)
        return false;
    bucket.tokens -= 1.0;
    return true;
}

bool SnapshotServer::listen(const QHostAddress &address, quint16 port)
{
    return m_server.listen(address, port);
}

QString SnapshotServer::file(const QByteArray &id, const char *suffix) const
{
    return m_dir.filePath(QString::fromLatin1(id) + QLatin1String(suffix));
}

void SnapshotServer::accept()
{
    while (QTcpSocket *socket = m_server.nextPendingConnection()) {
        if (m_connections >= kMaxConnections) {
            socket->abort();
            socket->deleteLater();
            continue;
        }
        ++m_connections;
        auto buffer = std::make_shared<QByteArray>();
        auto answered = std::make_shared<bool>(false);
        connect(socket, &QTcpSocket::disconnected, this, [this, socket] {
            --m_connections;
            socket->deleteLater();
        });
        // A connection that sends nothing, or never finishes, is dropped.
        auto *idle = new QTimer(socket);
        idle->setSingleShot(true);
        connect(idle, &QTimer::timeout, socket, &QTcpSocket::abort);
        idle->start(kIdleMs);
        connect(socket, &QTcpSocket::readyRead, this, [this, socket, buffer, answered] {
            if (*answered) {
                socket->readAll(); // one request per connection
                return;
            }
            const QByteArray chunk = socket->readAll();
            if (m_tap)
                m_tap(chunk);
            buffer->append(chunk);

            const auto reply = [this, socket, answered](const Response &response) {
                *answered = true;
                QByteArray out = "HTTP/1.1 " + QByteArray::number(response.status) + ' '
                    + reason(response.status) + "\r\nContent-Length: "
                    + QByteArray::number(response.body.size())
                    + "\r\nContent-Type: application/octet-stream\r\nCache-Control: no-store"
                      "\r\nConnection: close\r\n\r\n" + response.body;
                if (m_tap)
                    m_tap(out);
                socket->write(out);
                socket->disconnectFromHost();
            };

            const qsizetype headEnd = buffer->indexOf("\r\n\r\n");
            if (headEnd < 0) {
                if (buffer->size() > kMaxHeaderBytes)
                    reply({400, {}});
                return; // wait for the rest
            }
            const QList<QByteArray> lines = buffer->left(headEnd).split('\n');
            const QList<QByteArray> start = lines.first().trimmed().split(' ');
            if (start.size() != 3) {
                reply({400, {}});
                return;
            }
            Request request;
            request.method = start[0];
            request.path = start[1];
            request.client = socket->peerAddress().toString().toLatin1();
            const bool viaProxy = socket->peerAddress().isLoopback();
            qsizetype length = 0;
            for (qsizetype i = 1; i < lines.size(); ++i) {
                const qsizetype colon = lines[i].indexOf(':');
                if (colon < 0)
                    continue;
                const QByteArray name = lines[i].left(colon).trimmed().toLower();
                const QByteArray value = lines[i].mid(colon + 1).trimmed();
                if (name == "content-length")
                    length = value.toLongLong();
                else if (name == "x-cadence-write-token" || name == "x-cadence-invite-token")
                    request.token = value;
                else if (name == "x-cadence-access")
                    request.access = value;
                else if (name == "x-forwarded-for" && viaProxy && !value.isEmpty())
                    request.client = value.split(',').last().trimmed().left(64); // what Caddy saw
            }
            if (length < 0 || length > kMaxBodyBytes) {
                reply({413, {}});
                return;
            }
            if (buffer->size() < headEnd + 4 + length)
                return; // wait for the rest of the body
            request.body = buffer->mid(headEnd + 4, length);
            reply(handle(request));
        });
    }
}

qint64 SnapshotServer::now() const
{
    return m_clock ? m_clock() : QDateTime::currentSecsSinceEpoch();
}

SnapshotServer::Response SnapshotServer::handleInvite(const Request &request)
{
    const QList<QByteArray> parts = request.path.mid(kInviteRoute.size()).split('/');
    const QByteArray id = parts.value(0);
    const QByteArray what = parts.value(1);
    if (!isShareId(id) || parts.size() > 2 || (!what.isEmpty() && what != "offer" && what != "answer"))
        return {400, {}};
    const QString bound = file(id, ".invite"); // token hash, then the time it was made
    const QString offer = file(id, ".offer");
    const QString answer = file(id, ".answer");
    const auto forget = [&] {
        QFile::remove(offer);
        QFile::remove(answer);
        QFile::remove(bound);
    };

    const QList<QByteArray> record = readAll(bound).split(' ');
    const bool exists = record.size() == 2;
    if (exists && now() - record[1].toLongLong() >= kInviteSeconds) {
        forget();
        return {404, {}};
    }
    if (request.token.isEmpty() || (exists && record[0] != tokenHash(request.token)))
        return {403, {}};

    if (what.isEmpty()) {
        if (request.method != "DELETE")
            return {405, {}};
        forget();
        return {204, {}};
    }
    if (request.method == "GET") {
        // Once answered, the offer has done its work.
        if (!exists || (what == "offer" && QFile::exists(answer)))
            return {404, {}};
        const QByteArray body = readAll(what == "offer" ? offer : answer);
        return body.isEmpty() ? Response{404, {}} : Response{200, body};
    }
    if (request.method != "PUT")
        return {405, {}};
    if (request.body.isEmpty())
        return {400, {}};
    if (request.body.size() > kMaxInviteBytes)
        return {413, {}};
    if (what == "offer") {
        if (exists)
            return {409, {}};
        if (!allowed(m_creates, request.client, m_limits.createsPerHour, 3600))
            return {429, {}};
        if (!mayCreate(request))
            return {401, {}}; // and the guess cost one of the hour's tries
        if (stored(".invite") >= m_limits.maxInvites)
            return {507, {}};
        if (!writeAll(bound, tokenHash(request.token) + ' ' + QByteArray::number(now()))
            || !writeAll(offer, request.body))
            return {500, {}};
        return {204, {}};
    }
    if (!exists)
        return {404, {}};
    if (QFile::exists(answer)) // one use
        return {409, {}};
    return writeAll(answer, request.body) ? Response{204, {}} : Response{500, {}};
}

SnapshotServer::Response SnapshotServer::handle(const Request &request)
{
    if (request.path == "/version")
        return request.method == "GET"
            ? Response{200, "{\"name\":\"cadence-server\",\"version\":\"" + m_version + "\"}\n"}
            : Response{405, {}};
    if (!allowed(m_requests, request.client, m_limits.requestsPerMinute, 60))
        return {429, {}};
    if (request.path.startsWith(kInviteRoute))
        return handleInvite(request);
    if (!request.path.startsWith(kRoute))
        return {404, {}};
    const QByteArray id = request.path.mid(kRoute.size());
    if (!isShareId(id))
        return {400, {}};
    const QString snapshot = file(id, ".snapshot");
    const QString owner = file(id, ".owner");

    if (request.method == "GET") {
        QFile f(snapshot);
        if (!f.open(QIODevice::ReadOnly))
            return {404, {}};
        return {200, f.readAll()};
    }
    if (request.method != "PUT" && request.method != "DELETE")
        return {405, {}};

    // Writes: the token must be the one this share was first stored with.
    if (request.token.isEmpty())
        return {403, {}};
    QFile bound(owner);
    if (bound.open(QIODevice::ReadOnly)) {
        const QByteArray boundHash = bound.readAll();
        bound.close(); // Windows will not delete a file that is still open
        if (boundHash != tokenHash(request.token))
            return {403, {}};
    } else if (request.method == "DELETE") {
        return {404, {}};
    }

    if (request.method == "DELETE") {
        // Report success only when the snapshot is really gone.
        if (!QFile::remove(snapshot) && QFile::exists(snapshot))
            return {500, {}};
        QFile::remove(owner);
        return {204, {}};
    }
    if (request.body.isEmpty())
        return {400, {}};
    if (!bound.exists()) {
        if (!allowed(m_creates, request.client, m_limits.createsPerHour, 3600))
            return {429, {}};
        if (!mayCreate(request))
            return {401, {}};
        if (stored(".snapshot") >= m_limits.maxSnapshots)
            return {507, {}};
        QSaveFile claim(owner);
        if (!claim.open(QIODevice::WriteOnly) || claim.write(tokenHash(request.token)) < 0
            || !claim.commit())
            return {500, {}};
    }
    // Replaced in place: there is never an older snapshot to hand over.
    QSaveFile save(snapshot);
    if (!save.open(QIODevice::WriteOnly) || save.write(request.body) != request.body.size()
        || !save.commit())
        return {500, {}};
    return {204, {}};
}

} // namespace cadence

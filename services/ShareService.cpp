#include "ShareService.h"

#include "SnapshotCodec.h"

#include <QNetworkReply>
#include <QNetworkRequest>

namespace cadence {

Share Share::create(const QByteArray &viewerBoxPublic, const ShareScope &scope)
{
    return {Crypto::randomBytes(16), Crypto::randomBytes(32), viewerBoxPublic, scope};
}

QByteArray buildSnapshot(const CycleLog &log, const Analysis &analysis, const Share &share,
                         const Crypto::Identity &owner, Date today)
{
    const SharedView view = filterForViewer(log, analysis, share.scope, today);
    return Crypto::seal(SnapshotCodec::toBytes(view), share.id, share.viewerBoxPublic, owner);
}

std::optional<SharedView> readSnapshot(const QByteArray &sealed, const QByteArray &shareId,
                                       const Crypto::Identity &viewer,
                                       const QByteArray &ownerSignPublic)
{
    const auto bytes = Crypto::open(sealed, shareId, viewer, ownerSignPublic);
    return bytes ? SnapshotCodec::fromBytes(*bytes) : std::nullopt;
}

ShareClient::ShareClient(const QUrl &server, QObject *parent) : QObject(parent), m_server(server)
{
    // A redirect could send a snapshot's id to another host.
    m_network.setRedirectPolicy(QNetworkRequest::ManualRedirectPolicy);
}

namespace {
QString snapshotPath(const QByteArray &shareId)
{
    return QStringLiteral("/v1/snapshots/") + QString::fromLatin1(shareId.toHex());
}
} // namespace

QNetworkRequest ShareClient::inviteRequest(const Crypto::InviteKeys &invite, const char *part) const
{
    QString path = QStringLiteral("/v1/invites/") + QString::fromLatin1(invite.mailbox.toHex());
    if (part)
        path += QLatin1Char('/') + QLatin1String(part);
    QNetworkRequest r = request(path);
    r.setRawHeader("X-Cadence-Invite-Token", invite.token.toHex());
    return r;
}

QNetworkRequest ShareClient::request(const QString &path) const
{
    QUrl url = m_server;
    url.setPath(path);
    QNetworkRequest request(url);
    // Qt would add the system's language and its own version; neither is
    // the server's business (ADR-005: metadata kept to the minimum).
    request.setRawHeader("Accept-Language", "*");
    request.setRawHeader("User-Agent", "Cadence");
    request.setHeader(QNetworkRequest::ContentTypeHeader, QByteArrayLiteral("application/octet-stream"));
    request.setAttribute(QNetworkRequest::CookieSaveControlAttribute, QNetworkRequest::Manual);
    request.setAttribute(QNetworkRequest::CookieLoadControlAttribute, QNetworkRequest::Manual);
    request.setTransferTimeout(20000);
    return request;
}

void ShareClient::finish(QNetworkReply *reply, Reply done)
{
    ++m_pending;
    connect(reply, &QNetworkReply::finished, this, [this, reply, done = std::move(done)] {
        reply->deleteLater();
        --m_pending;
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (status == 200 || status == 204)
            done(Outcome::Done, reply->readAll());
        else if (status == 404)
            done(Outcome::NotShared, {});
        else if (status == 403)
            done(Outcome::Refused, {});
        else if (status == 401)
            done(Outcome::NeedsCode, {});
        else if (status == 409)
            done(Outcome::Taken, {});
        else
            done(Outcome::Failed, {});
    });
}

void ShareClient::publish(const Share &share, const QByteArray &sealed, Reply reply)
{
    QNetworkRequest r = request(snapshotPath(share.id));
    r.setRawHeader("X-Cadence-Write-Token", share.writeToken.toHex());
    if (!m_access.isEmpty())
        r.setRawHeader("X-Cadence-Access", m_access);
    finish(m_network.put(r, sealed), std::move(reply));
}

void ShareClient::fetch(const QByteArray &shareId, Reply reply)
{
    finish(m_network.get(request(snapshotPath(shareId))), std::move(reply));
}

void ShareClient::stop(const Share &share, Reply reply)
{
    stop(share.id, share.writeToken, std::move(reply));
}

void ShareClient::stop(const QByteArray &shareId, const QByteArray &writeToken, Reply reply)
{
    QNetworkRequest r = request(snapshotPath(shareId));
    r.setRawHeader("X-Cadence-Write-Token", writeToken.toHex());
    finish(m_network.deleteResource(r), std::move(reply));
}

void ShareClient::putInvite(const Crypto::InviteKeys &invite, const char *part,
                            const QByteArray &locked, Reply reply)
{
    QNetworkRequest r = inviteRequest(invite, part);
    if (!m_access.isEmpty() && qstrcmp(part, "offer") == 0)
        r.setRawHeader("X-Cadence-Access", m_access);
    finish(m_network.put(r, locked), std::move(reply));
}

void ShareClient::getInvite(const Crypto::InviteKeys &invite, const char *part, Reply reply)
{
    finish(m_network.get(inviteRequest(invite, part)), std::move(reply));
}

void ShareClient::dropInvite(const Crypto::InviteKeys &invite, Reply reply)
{
    finish(m_network.deleteResource(inviteRequest(invite, nullptr)), std::move(reply));
}

} // namespace cadence

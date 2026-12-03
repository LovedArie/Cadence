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

QNetworkRequest ShareClient::request(const QByteArray &shareId) const
{
    QUrl url = m_server;
    url.setPath(QStringLiteral("/v1/snapshots/") + QString::fromLatin1(shareId.toHex()));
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
    connect(reply, &QNetworkReply::finished, this, [reply, done = std::move(done)] {
        reply->deleteLater();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (status == 200 || status == 204)
            done(Outcome::Done, reply->readAll());
        else if (status == 404)
            done(Outcome::NotShared, {});
        else if (status == 403)
            done(Outcome::Refused, {});
        else
            done(Outcome::Failed, {});
    });
}

void ShareClient::publish(const Share &share, const QByteArray &sealed, Reply reply)
{
    QNetworkRequest r = request(share.id);
    r.setRawHeader("X-Cadence-Write-Token", share.writeToken.toHex());
    finish(m_network.put(r, sealed), std::move(reply));
}

void ShareClient::fetch(const QByteArray &shareId, Reply reply)
{
    finish(m_network.get(request(shareId)), std::move(reply));
}

void ShareClient::stop(const Share &share, Reply reply)
{
    QNetworkRequest r = request(share.id);
    r.setRawHeader("X-Cadence-Write-Token", share.writeToken.toHex());
    finish(m_network.deleteResource(r), std::move(reply));
}

} // namespace cadence

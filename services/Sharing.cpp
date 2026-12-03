#include "Sharing.h"

#include "JsonCodec.h"
#include "SnapshotCodec.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QUrl>

namespace cadence {

namespace {

const QString kGone = QStringLiteral("That code doesn’t work. It may be mistyped, already used, or older than 48 hours. Ask for a new one.");

QString b64(const QByteArray &bytes) { return QString::fromLatin1(bytes.toBase64()); }
QByteArray unb64(const QJsonValue &v) { return QByteArray::fromBase64(v.toString().toLatin1()); }

QJsonValue dateOrNull(const std::optional<Date> &d) { return d ? QJsonValue(toKey(*d)) : QJsonValue(); }
std::optional<Date> optionalDate(const QJsonValue &v)
{
    Date d;
    if (v.isString() && Date::fromKey(v.toString().toStdString(), d))
        return d;
    return std::nullopt;
}
Date dateOr(const QJsonValue &v, Date fallback) { return optionalDate(v).value_or(fallback); }

QJsonObject scopeJson(const ShareScope &s)
{
    return {{QStringLiteral("period"), s.period}, {QStringLiteral("predict"), s.predict},
            {QStringLiteral("phase"), s.phase},   {QStringLiteral("fertile"), s.fertile},
            {QStringLiteral("body"), s.body},     {QStringLiteral("feel"), s.feel},
            {QStringLiteral("signals"), s.markers}};
}

ShareScope scopeFrom(const QJsonObject &o)
{
    ShareScope s;
    s.period = o.value(QLatin1String("period")).toBool();
    s.predict = o.value(QLatin1String("predict")).toBool();
    s.phase = o.value(QLatin1String("phase")).toBool();
    s.fertile = o.value(QLatin1String("fertile")).toBool();
    s.body = o.value(QLatin1String("body")).toBool();
    s.feel = o.value(QLatin1String("feel")).toBool();
    s.markers = o.value(QLatin1String("signals")).toBool();
    return s;
}

const char *const kStatus[] = {"invited", "active", "paused", "expired"};

/// A hand-off message: a small JSON object, locked under the invite key.
QByteArray lockJson(const QByteArray &key, const QJsonObject &o)
{
    return Crypto::lock(key, QJsonDocument(o).toJson(QJsonDocument::Compact));
}

std::optional<QJsonObject> unlockJson(const QByteArray &key, const QByteArray &locked)
{
    const auto plain = Crypto::unlock(key, locked);
    if (!plain)
        return std::nullopt;
    const QJsonDocument doc = QJsonDocument::fromJson(*plain);
    if (!doc.isObject() || doc.object().value(QLatin1String("v")).toInt() != 1)
        return std::nullopt;
    return doc.object();
}

} // namespace

QString scopeWords(const ShareScope &s)
{
    QStringList parts;
    if (s.period) parts << QStringLiteral("period days");
    if (s.predict) parts << QStringLiteral("predictions");
    if (s.phase) parts << QStringLiteral("today’s phase");
    if (s.fertile) parts << QStringLiteral("possible fertile days");
    if (s.body) parts << QStringLiteral("body signs");
    if (s.feel) parts << QStringLiteral("feelings");
    if (s.markers) parts << QStringLiteral("temperature and tests");
    if (parts.isEmpty())
        return QStringLiteral("nothing");
    if (parts.size() == 1)
        return parts.first();
    const QString last = parts.takeLast();
    return parts.join(QStringLiteral(", ")) + QStringLiteral(" and ") + last;
}

Sharing::Sharing(CycleService *service, const WordCode *words, const QString &statePath,
                 QObject *parent)
    : QObject(parent), m_service(service), m_words(words), m_path(statePath), m_client(QUrl())
{
    Crypto::start();
    load();
    if (m_me.boxSecret.isEmpty()) // first run: keys are made here and never leave
        m_me = Crypto::newIdentity();
}

bool Sharing::available() const
{
    return !m_server.isEmpty() && m_client.server().isValid() && m_words && m_words->isReady();
}

void Sharing::setServer(const QString &address)
{
    QString tidy = address.trimmed();
    while (tidy.endsWith(QLatin1Char('/')))
        tidy.chop(1);
    if (tidy == m_server)
        return;
    const QUrl url(tidy, QUrl::StrictMode);
    const bool ok = url.isValid() && !url.host().isEmpty()
        && (url.scheme() == QLatin1String("https") || url.scheme() == QLatin1String("http"));
    m_server = ok ? tidy : QString();
    m_client.setServer(ok ? url : QUrl());
    touched();
}

void Sharing::setAccessCode(const QString &code)
{
    const QString tidy = code.trimmed();
    if (tidy == m_access)
        return;
    m_access = tidy;
    m_client.setAccessCode(tidy);
    m_needsCode = false; // until the server says otherwise
    touched();
}

void Sharing::heard(ShareClient::Outcome outcome)
{
    const bool needs = outcome == ShareClient::Outcome::NeedsCode;
    if (needs == m_needsCode || (!needs && outcome != ShareClient::Outcome::Done))
        return;
    m_needsCode = needs;
    emit changed();
}

const ShareRecord *Sharing::find(const QByteArray &id) const
{
    for (const ShareRecord &r : m_shares) {
        if (r.share.id == id)
            return &r;
    }
    return nullptr;
}

ShareRecord *Sharing::record(const QByteArray &id)
{
    return const_cast<ShareRecord *>(std::as_const(*this).find(id));
}

const Viewing *Sharing::findViewing(const QByteArray &shareId) const
{
    for (const Viewing &v : m_viewing) {
        if (v.shareId == shareId)
            return &v;
    }
    return nullptr;
}

Viewing *Sharing::viewingOf(const QByteArray &shareId)
{
    return const_cast<Viewing *>(std::as_const(*this).findViewing(shareId));
}

std::optional<Crypto::InviteKeys> Sharing::inviteKeys(const QString &code)
{
    const QString tidy = code.toLower().simplified();
    const auto known = m_inviteKeys.constFind(tidy);
    if (known != m_inviteKeys.constEnd())
        return *known;
    const auto keys = Crypto::fromInvite(tidy, m_cheap);
    if (keys)
        m_inviteKeys.insert(tidy, *keys);
    return keys;
}

void Sharing::note(const QString &text)
{
    m_activity.append({today(), text});
    while (m_activity.size() > kActivityKept)
        m_activity.removeFirst();
}

void Sharing::touched()
{
    save();
    emit changed();
}

// ---------------------------------------------------------------- her side

QByteArray Sharing::createShare(const QString &name, const QString &relation,
                                const ShareScope &scope, int days)
{
    ShareRecord r;
    r.share = Share::create(QByteArray(), scope);
    r.name = name.trimmed();
    r.relation = relation;
    r.created = r.lastKeep = r.inviteMade = today();
    if (days > 0)
        r.until = today() + days;
    r.inviteCode = m_words->inviteCode();
    m_shares.append(r);
    note(QStringLiteral("Invited %1: %2.").arg(r.name, scopeWords(scope)));
    touched();
    sendOffer(r.share.id);
    return r.share.id;
}

void Sharing::newInvite(const QByteArray &id)
{
    ShareRecord *r = record(id);
    if (!r || (r->status != ShareStatus::Expired && r->status != ShareStatus::Invited))
        return;
    if (const auto old = inviteKeys(r->inviteCode); old && available())
        m_client.dropInvite(*old, [](ShareClient::Outcome, const QByteArray &) {});
    r->status = ShareStatus::Invited;
    r->inviteCode = m_words->inviteCode();
    r->inviteMade = today();
    r->offerSent = false;
    r->share.viewerBoxPublic.clear();
    if (r->until && *r->until <= today())
        r->until.reset();
    note(QStringLiteral("Made a new invite for %1.").arg(r->name));
    touched();
    sendOffer(id);
}

void Sharing::sendOffer(const QByteArray &id)
{
    const ShareRecord *r = find(id);
    if (!r || r->status != ShareStatus::Invited || r->offerSent || !available())
        return;
    const auto keys = inviteKeys(r->inviteCode);
    if (!keys)
        return;
    const QJsonObject offer{{QStringLiteral("v"), 1},
                            {QStringLiteral("share"), b64(id)},
                            {QStringLiteral("sign"), b64(m_me.signPublic)},
                            {QStringLiteral("box"), b64(m_me.boxPublic)},
                            {QStringLiteral("name"), QString::fromStdString(m_service->log().setup.name)}};
    m_client.putInvite(*keys, "offer", lockJson(keys->key, offer),
                       [this, id](ShareClient::Outcome outcome, const QByteArray &) {
        heard(outcome);
        ShareRecord *r = record(id);
        // "Taken" is this same offer, sent before a reply was lost.
        if (r && (outcome == ShareClient::Outcome::Done || outcome == ShareClient::Outcome::Taken)) {
            r->offerSent = true;
            touched();
        }
    });
}

void Sharing::pollAnswer(const QByteArray &id)
{
    const ShareRecord *r = find(id);
    if (!r || r->status != ShareStatus::Invited || !available())
        return;
    const auto keys = inviteKeys(r->inviteCode);
    if (!keys)
        return;
    m_client.getInvite(*keys, "answer", [this, id, keys = *keys](ShareClient::Outcome outcome,
                                                               const QByteArray &body) {
        ShareRecord *r = record(id);
        if (!r || r->status != ShareStatus::Invited || outcome != ShareClient::Outcome::Done)
            return;
        const auto answer = unlockJson(keys.key, body);
        if (!answer)
            return; // not made with the code: ignore it
        const QByteArray box = unb64(answer->value(QLatin1String("box")));
        const QByteArray sign = unb64(answer->value(QLatin1String("sign")));
        if (box.size() != Crypto::kKeyBytes || sign.size() != Crypto::kKeyBytes)
            return;
        r->share.viewerBoxPublic = box;
        r->viewerSignPublic = sign;
        r->status = ShareStatus::Active;
        m_inviteKeys.remove(r->inviteCode);
        r->inviteCode.clear();
        note(QStringLiteral("%1 accepted the invite. First update sent.").arg(r->name));
        touched();
        m_client.dropInvite(keys, [](ShareClient::Outcome, const QByteArray &) {});
        publish(id);
    });
}

void Sharing::publish(const QByteArray &id)
{
    const ShareRecord *r = find(id);
    if (!r || r->status != ShareStatus::Active || !available())
        return;
    const QByteArray sealed = buildSnapshot(m_service->log(), m_service->analysis(), r->share, m_me, today());
    if (sealed.isEmpty())
        return;
    const Date day = today();
    m_client.publish(r->share, sealed, [this, id, day](ShareClient::Outcome outcome, const QByteArray &) {
        heard(outcome);
        ShareRecord *r = record(id);
        if (!r || outcome != ShareClient::Outcome::Done)
            return;
        if (r->status != ShareStatus::Active) { // paused or ended while this was on its way
            removeFromServer(id, r->share.writeToken);
            return;
        }
        r->lastPublished = day;
        touched();
    });
}

void Sharing::removeFromServer(const QByteArray &id, const QByteArray &token)
{
    for (const PendingStop &p : std::as_const(m_stops)) {
        if (p.id == id)
            return flushStops();
    }
    m_stops.append({id, token});
    save();
    flushStops();
}

void Sharing::flushStops()
{
    if (!available())
        return;
    for (const PendingStop &p : std::as_const(m_stops)) {
        const QByteArray id = p.id;
        m_client.stop(id, p.token, [this, id](ShareClient::Outcome outcome, const QByteArray &) {
            if (outcome != ShareClient::Outcome::Done && outcome != ShareClient::Outcome::NotShared)
                return; // still queued; the next sync tries again
            for (qsizetype i = 0; i < m_stops.size(); ++i) {
                if (m_stops[i].id == id) {
                    m_stops.removeAt(i);
                    break;
                }
            }
            save();
            // Resumed while the stop was on its way: put today's copy back.
            const ShareRecord *r = find(id);
            if (r && r->status == ShareStatus::Active)
                publish(id);
        });
    }
}

void Sharing::setScope(const QByteArray &id, const ShareScope &scope)
{
    ShareRecord *r = record(id);
    if (!r)
        return;
    r->share.scope = scope;
    note(QStringLiteral("Changed what %1 sees: %2.").arg(r->name, scopeWords(scope)));
    touched();
    publish(id);
}

void Sharing::publishNow(const QByteArray &id) { publish(id); }

void Sharing::pause(const QByteArray &id)
{
    ShareRecord *r = record(id);
    if (!r || r->status != ShareStatus::Active)
        return;
    r->status = ShareStatus::Paused;
    r->lastPublished.reset();
    note(QStringLiteral("Paused sharing with %1. Their copy was deleted.").arg(r->name));
    touched();
    removeFromServer(id, r->share.writeToken);
}

void Sharing::resume(const QByteArray &id)
{
    ShareRecord *r = record(id);
    if (!r || r->status != ShareStatus::Paused)
        return;
    r->status = ShareStatus::Active;
    r->lastKeep = today();
    note(QStringLiteral("Resumed sharing with %1.").arg(r->name));
    touched();
    publish(id);
}

void Sharing::stop(const QByteArray &id)
{
    const ShareRecord *r = find(id);
    if (!r)
        return;
    const ShareRecord gone = *r;
    for (qsizetype i = 0; i < m_shares.size(); ++i) {
        if (m_shares[i].share.id == id) {
            m_shares.removeAt(i); // the Viewer's key is forgotten with it
            break;
        }
    }
    note(QStringLiteral("Stopped sharing with %1. Their copy was deleted.").arg(gone.name));
    touched();
    if (!gone.inviteCode.isEmpty() && available()) {
        if (const auto keys = inviteKeys(gone.inviteCode))
            m_client.dropInvite(*keys, [](ShareClient::Outcome, const QByteArray &) {});
    }
    removeFromServer(id, gone.share.writeToken);
}

void Sharing::stopAll()
{
    QList<QByteArray> ids;
    for (const ShareRecord &r : std::as_const(m_shares))
        ids.append(r.share.id);
    for (const QByteArray &id : std::as_const(ids))
        stop(id);
}

void Sharing::keep(const QByteArray &id)
{
    if (ShareRecord *r = record(id)) {
        r->lastKeep = today();
        touched();
    }
}

bool Sharing::checkInDue(const ShareRecord &r) const
{
    return (r.status == ShareStatus::Active || r.status == ShareStatus::Paused)
        && today() - r.lastKeep >= kCheckInDays;
}

SharedView Sharing::preview(const ShareScope &scope) const
{
    return filterForViewer(m_service->log(), m_service->analysis(), scope, today());
}

// ------------------------------------------------------------ Viewer's side

void Sharing::acceptInvite(const QString &code, Accepted done)
{
    if (!available())
        return done(false, QStringLiteral("Add a Cadence server address first."));
    const auto keys = inviteKeys(code);
    if (!keys)
        return done(false, kGone);
    m_client.getInvite(*keys, "offer", [this, keys = *keys, done](ShareClient::Outcome outcome,
                                                                const QByteArray &body) {
        if (outcome == ShareClient::Outcome::Failed)
            return done(false, QStringLiteral("Couldn’t reach the server. Try again when you’re online."));
        const auto offer = outcome == ShareClient::Outcome::Done ? unlockJson(keys.key, body) : std::nullopt;
        if (!offer)
            return done(false, kGone);
        Viewing v;
        v.shareId = unb64(offer->value(QLatin1String("share")));
        v.ownerSignPublic = unb64(offer->value(QLatin1String("sign")));
        v.ownerBoxPublic = unb64(offer->value(QLatin1String("box")));
        v.name = offer->value(QLatin1String("name")).toString().left(60);
        if (v.shareId.size() != 16 || v.ownerSignPublic.size() != Crypto::kKeyBytes
            || v.ownerBoxPublic.size() != Crypto::kKeyBytes)
            return done(false, kGone);
        if (find(v.shareId))
            return done(false, QStringLiteral("That is your own invite. Send the code to the person you’re sharing with."));
        if (findViewing(v.shareId))
            return done(true, QStringLiteral("You already accepted this invite."));

        const QJsonObject answer{{QStringLiteral("v"), 1},
                                 {QStringLiteral("box"), b64(m_me.boxPublic)},
                                 {QStringLiteral("sign"), b64(m_me.signPublic)}};
        m_client.putInvite(keys, "answer", lockJson(keys.key, answer),
                           [this, v, done](ShareClient::Outcome outcome, const QByteArray &) {
            if (outcome == ShareClient::Outcome::Failed)
                return done(false, QStringLiteral("Couldn’t reach the server. Try again when you’re online."));
            if (outcome != ShareClient::Outcome::Done)
                return done(false, kGone);
            m_viewing.append(v);
            touched();
            done(true, QStringLiteral("Accepted. The first update arrives when their phone next opens Cadence."));
            fetch(v.shareId);
        });
    });
}

void Sharing::forgetViewing(const QByteArray &shareId)
{
    for (qsizetype i = 0; i < m_viewing.size(); ++i) {
        if (m_viewing[i].shareId == shareId) {
            m_viewing.removeAt(i);
            touched();
            return;
        }
    }
}

void Sharing::fetch(const QByteArray &shareId)
{
    if (!available() || !findViewing(shareId))
        return;
    m_client.fetch(shareId, [this, shareId](ShareClient::Outcome outcome, const QByteArray &body) {
        Viewing *v = viewingOf(shareId);
        if (!v)
            return;
        if (outcome == ShareClient::Outcome::NotShared) {
            if (v->view.isEmpty())
                return;
            v->view.clear(); // stopped, paused or expired: the local copy goes too
            v->fetched.reset();
            return touched();
        }
        if (outcome != ShareClient::Outcome::Done)
            return; // offline: keep what was last seen
        // Anything not sealed for this phone and signed by her is ignored,
        // not shown and not allowed to erase what was there.
        const auto view = readSnapshot(body, shareId, m_me, v->ownerSignPublic);
        if (!view)
            return;
        v->view = SnapshotCodec::toBytes(*view);
        v->fetched = today();
        v->everShared = true;
        if (!view->name.empty())
            v->name = QString::fromStdString(view->name).left(60);
        touched();
    });
}

QStringList Sharing::fingerprint(const ShareRecord &r) const
{
    if (r.share.viewerBoxPublic.isEmpty())
        return {};
    return m_words->fingerprint(m_me.boxPublic + m_me.signPublic,
                                r.share.viewerBoxPublic + r.viewerSignPublic);
}

QStringList Sharing::fingerprint(const Viewing &v) const
{
    return m_words->fingerprint(v.ownerBoxPublic + v.ownerSignPublic,
                                m_me.boxPublic + m_me.signPublic);
}

// --------------------------------------------------------------------- sync

void Sharing::sync()
{
    if (!available())
        return;
    flushStops();
    QList<QByteArray> ids;
    for (const ShareRecord &r : std::as_const(m_shares))
        ids.append(r.share.id);
    for (const QByteArray &id : std::as_const(ids)) {
        ShareRecord *r = record(id);
        if (r->status == ShareStatus::Invited) {
            if (today() - r->inviteMade >= kInviteDays) {
                if (const auto keys = inviteKeys(r->inviteCode))
                    m_client.dropInvite(*keys, [](ShareClient::Outcome, const QByteArray &) {});
                r->status = ShareStatus::Expired;
                r->inviteCode.clear();
                note(QStringLiteral("The invite for %1 expired unused.").arg(r->name));
                touched();
            } else if (!r->offerSent) {
                sendOffer(id);
            } else {
                pollAnswer(id);
            }
        } else if (r->status == ShareStatus::Active) {
            if (r->until && today() > *r->until) {
                r->status = ShareStatus::Expired;
                r->lastPublished.reset();
                note(QStringLiteral("Sharing with %1 reached its end date. Their copy was deleted.").arg(r->name));
                touched();
                removeFromServer(id, r->share.writeToken);
            } else if (r->lastPublished != today()) {
                publish(id); // once a day, so no one can watch when she logs
            }
        }
    }
    for (const Viewing &v : std::as_const(m_viewing))
        fetch(v.shareId);
}

// ------------------------------------------------------------------ storage

void Sharing::save()
{
    if (m_path.isEmpty())
        return;
    QJsonArray shares;
    for (const ShareRecord &r : std::as_const(m_shares)) {
        shares.append(QJsonObject{
            {QStringLiteral("id"), b64(r.share.id)},
            {QStringLiteral("token"), b64(r.share.writeToken)},
            {QStringLiteral("viewerBox"), b64(r.share.viewerBoxPublic)},
            {QStringLiteral("viewerSign"), b64(r.viewerSignPublic)},
            {QStringLiteral("scope"), scopeJson(r.share.scope)},
            {QStringLiteral("name"), r.name},
            {QStringLiteral("relation"), r.relation},
            {QStringLiteral("status"), QLatin1String(kStatus[static_cast<int>(r.status)])},
            {QStringLiteral("created"), toKey(r.created)},
            {QStringLiteral("until"), dateOrNull(r.until)},
            {QStringLiteral("lastKeep"), toKey(r.lastKeep)},
            {QStringLiteral("lastPublished"), dateOrNull(r.lastPublished)},
            {QStringLiteral("inviteCode"), r.inviteCode},
            {QStringLiteral("inviteMade"), toKey(r.inviteMade)},
            {QStringLiteral("offerSent"), r.offerSent}});
    }
    QJsonArray viewing;
    for (const Viewing &v : std::as_const(m_viewing)) {
        viewing.append(QJsonObject{
            {QStringLiteral("share"), b64(v.shareId)},
            {QStringLiteral("ownerSign"), b64(v.ownerSignPublic)},
            {QStringLiteral("ownerBox"), b64(v.ownerBoxPublic)},
            {QStringLiteral("name"), v.name},
            {QStringLiteral("view"), b64(v.view)},
            {QStringLiteral("fetched"), dateOrNull(v.fetched)},
            {QStringLiteral("everShared"), v.everShared}});
    }
    QJsonArray activity;
    for (const ActivityEntry &a : std::as_const(m_activity))
        activity.append(QJsonObject{{QStringLiteral("on"), toKey(a.on)}, {QStringLiteral("text"), a.text}});
    QJsonArray stops;
    for (const PendingStop &p : std::as_const(m_stops))
        stops.append(QJsonObject{{QStringLiteral("id"), b64(p.id)}, {QStringLiteral("token"), b64(p.token)}});

    const QJsonObject root{
        {QStringLiteral("format"), 1},
        {QStringLiteral("server"), m_server},
        {QStringLiteral("access"), m_access},
        {QStringLiteral("keys"), QJsonObject{{QStringLiteral("boxPublic"), b64(m_me.boxPublic)},
                                             {QStringLiteral("boxSecret"), b64(m_me.boxSecret)},
                                             {QStringLiteral("signPublic"), b64(m_me.signPublic)},
                                             {QStringLiteral("signSecret"), b64(m_me.signSecret)}}},
        {QStringLiteral("shares"), shares},
        {QStringLiteral("viewing"), viewing},
        {QStringLiteral("activity"), activity},
        {QStringLiteral("stops"), stops}};
    QSaveFile file(m_path);
    if (!file.open(QIODevice::WriteOnly))
        return;
    file.setPermissions(QFile::ReadOwner | QFile::WriteOwner); // it holds her keys
    file.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
    file.commit();
}

void Sharing::load()
{
    if (m_path.isEmpty())
        return;
    QFile file(m_path);
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
    if (root.value(QLatin1String("format")).toInt() != 1)
        return;
    const QJsonObject keys = root.value(QLatin1String("keys")).toObject();
    m_me.boxPublic = unb64(keys.value(QLatin1String("boxPublic")));
    m_me.boxSecret = unb64(keys.value(QLatin1String("boxSecret")));
    m_me.signPublic = unb64(keys.value(QLatin1String("signPublic")));
    m_me.signSecret = unb64(keys.value(QLatin1String("signSecret")));
    if (m_me.boxPublic.size() != Crypto::kKeyBytes || m_me.boxSecret.size() != Crypto::kKeyBytes
        || m_me.signPublic.size() != Crypto::kKeyBytes || m_me.signSecret.size() != 2 * Crypto::kKeyBytes)
        m_me = {};

    const Date fallback = today();
    for (const QJsonValue &item : root.value(QLatin1String("shares")).toArray()) {
        const QJsonObject o = item.toObject();
        ShareRecord r;
        r.share.id = unb64(o.value(QLatin1String("id")));
        r.share.writeToken = unb64(o.value(QLatin1String("token")));
        r.share.viewerBoxPublic = unb64(o.value(QLatin1String("viewerBox")));
        r.viewerSignPublic = unb64(o.value(QLatin1String("viewerSign")));
        r.share.scope = scopeFrom(o.value(QLatin1String("scope")).toObject());
        r.name = o.value(QLatin1String("name")).toString();
        r.relation = o.value(QLatin1String("relation")).toString();
        const QString status = o.value(QLatin1String("status")).toString();
        for (int i = 0; i < 4; ++i) {
            if (status == QLatin1String(kStatus[i]))
                r.status = static_cast<ShareStatus>(i);
        }
        r.created = dateOr(o.value(QLatin1String("created")), fallback);
        r.until = optionalDate(o.value(QLatin1String("until")));
        r.lastKeep = dateOr(o.value(QLatin1String("lastKeep")), r.created);
        r.lastPublished = optionalDate(o.value(QLatin1String("lastPublished")));
        r.inviteCode = o.value(QLatin1String("inviteCode")).toString();
        r.inviteMade = dateOr(o.value(QLatin1String("inviteMade")), r.created);
        r.offerSent = o.value(QLatin1String("offerSent")).toBool();
        if (r.share.id.size() == 16 && r.share.writeToken.size() == Crypto::kKeyBytes)
            m_shares.append(r);
    }
    for (const QJsonValue &item : root.value(QLatin1String("viewing")).toArray()) {
        const QJsonObject o = item.toObject();
        Viewing v;
        v.shareId = unb64(o.value(QLatin1String("share")));
        v.ownerSignPublic = unb64(o.value(QLatin1String("ownerSign")));
        v.ownerBoxPublic = unb64(o.value(QLatin1String("ownerBox")));
        v.name = o.value(QLatin1String("name")).toString();
        v.view = unb64(o.value(QLatin1String("view")));
        v.fetched = optionalDate(o.value(QLatin1String("fetched")));
        v.everShared = o.value(QLatin1String("everShared")).toBool();
        if (v.shareId.size() == 16)
            m_viewing.append(v);
    }
    for (const QJsonValue &item : root.value(QLatin1String("activity")).toArray()) {
        const QJsonObject o = item.toObject();
        m_activity.append({dateOr(o.value(QLatin1String("on")), fallback), o.value(QLatin1String("text")).toString()});
    }
    for (const QJsonValue &item : root.value(QLatin1String("stops")).toArray()) {
        const QJsonObject o = item.toObject();
        m_stops.append({unb64(o.value(QLatin1String("id"))), unb64(o.value(QLatin1String("token")))});
    }
    m_access = root.value(QLatin1String("access")).toString();
    m_client.setAccessCode(m_access);
    // Set the address last, without the save that setServer() would do.
    const QString server = root.value(QLatin1String("server")).toString();
    const QUrl url(server, QUrl::StrictMode);
    if (url.isValid() && !url.host().isEmpty()) {
        m_server = server;
        m_client.setServer(url);
    }
}

} // namespace cadence

#pragma once

#include "CycleService.h"
#include "ShareService.h"
#include "WordCode.h"

#include <QHash>
#include <QList>
#include <QObject>

#include <functional>
#include <optional>

namespace cadence {

enum class ShareStatus {
    Invited, ///< the code is out; nothing is visible to anyone yet
    Active,
    Paused,  ///< no copy on the server; the Viewer's key is kept
    Expired, ///< the invite ran out unused, or the end date passed
};

/// One person she shares with (UC-11, UC-13).
struct ShareRecord {
    Share share;
    QByteArray viewerSignPublic;
    QString name;
    QString relation;
    ShareStatus status = ShareStatus::Invited;
    Date created;
    std::optional<Date> until;
    Date lastKeep; ///< creation, or her last "keep sharing" (UC-14)
    std::optional<Date> lastPublished;
    QString inviteCode; ///< only while Invited
    Date inviteMade;
    bool offerSent = false;
};

/// Someone whose cycle this phone may view (UC-15).
struct Viewing {
    QByteArray shareId;
    QByteArray ownerSignPublic;
    QByteArray ownerBoxPublic;
    QString name;
    QByteArray view; ///< the opened snapshot; empty when nothing is shared
    std::optional<Date> fetched;
    bool everShared = false; ///< false until the first snapshot arrives
};

struct ActivityEntry {
    Date on;
    QString text;
};

/// Sharing on this device, both roles: the shares she gives and the
/// cycles she may view. Everything sent passes through `Crypto`; the
/// server sees sealed bytes, random ids and tokens (ADR-005, ADR-006).
///
/// No account is involved: two phones are paired by a one-use invite
/// code that she passes on herself. Both derive a key from the code and
/// swap public keys through the server under that key.
///
/// State (her keys included) is one JSON file beside the log. Like the
/// log, it is not encrypted at rest yet.
class Sharing : public QObject {
    Q_OBJECT

public:
    static constexpr int kInviteDays = 2;
    static constexpr int kCheckInDays = 30;
    static constexpr int kActivityKept = 50;

    /// An empty `statePath` keeps everything in memory (sample mode, tests).
    Sharing(CycleService *service, const WordCode *words, const QString &statePath,
            QObject *parent = nullptr);

    QString server() const { return m_server; }
    void setServer(const QString &address);
    /// The server's access code, when it has one (the person who runs
    /// the server hands it out). Only starting a share needs it.
    QString accessCode() const { return m_access; }
    void setAccessCode(const QString &code);
    /// True after the server refused something new for want of the code.
    bool needsCode() const { return m_needsCode; }
    /// False until a server address is set: nothing is sent anywhere.
    bool available() const;
    bool busy() const { return m_client.pending() > 0; }

    const QList<ShareRecord> &shares() const { return m_shares; }
    const QList<Viewing> &viewing() const { return m_viewing; }
    const QList<ActivityEntry> &activity() const { return m_activity; }
    const ShareRecord *find(const QByteArray &id) const;
    const Viewing *findViewing(const QByteArray &shareId) const;

    // --- Her side ---
    /// `days` 0 means "until I stop". Returns the new share's id.
    QByteArray createShare(const QString &name, const QString &relation, const ShareScope &scope,
                           int days);
    /// A fresh code for a share whose invite expired.
    void newInvite(const QByteArray &id);
    /// Applies at once: narrowing what someone sees should not wait a day.
    void setScope(const QByteArray &id, const ShareScope &scope);
    void publishNow(const QByteArray &id);
    void pause(const QByteArray &id);
    void resume(const QByteArray &id);
    void stop(const QByteArray &id);
    void stopAll();
    void keep(const QByteArray &id);
    bool checkInDue(const ShareRecord &record) const;
    /// Exactly what a Viewer with this scope would get today (UC-12).
    SharedView preview(const ShareScope &scope) const;

    // --- The Viewer's side ---
    using Accepted = std::function<void(bool ok, const QString &message)>;
    void acceptInvite(const QString &code, Accepted done);
    void forgetViewing(const QByteArray &shareId);

    /// Six words, the same on both phones when no one swapped a key.
    QStringList fingerprint(const ShareRecord &record) const;
    QStringList fingerprint(const Viewing &viewing) const;

    /// Everything that is due: queued stops, invite answers, expiries,
    /// today's snapshots, and fresh copies of what this phone views.
    void sync();

    /// Tests only: the cheapest key stretching for invite codes.
    void setCheapInviteKeys(bool cheap) { m_cheap = cheap; }

signals:
    void changed();

private:
    struct PendingStop {
        QByteArray id;
        QByteArray token;
    };

    ShareRecord *record(const QByteArray &id);
    Viewing *viewingOf(const QByteArray &shareId);
    std::optional<Crypto::InviteKeys> inviteKeys(const QString &code);
    void sendOffer(const QByteArray &id);
    void pollAnswer(const QByteArray &id);
    void publish(const QByteArray &id);
    void removeFromServer(const QByteArray &id, const QByteArray &token);
    void flushStops();
    void fetch(const QByteArray &shareId);
    void note(const QString &text);
    void load();
    void save();
    void touched(); ///< save + changed()
    Date today() const { return m_service->today(); }

    CycleService *m_service;
    const WordCode *m_words;
    QString m_path;
    QString m_server;
    QString m_access;
    bool m_needsCode = false;
    void heard(ShareClient::Outcome outcome);
    ShareClient m_client;
    Crypto::Identity m_me;
    QList<ShareRecord> m_shares;
    QList<Viewing> m_viewing;
    QList<ActivityEntry> m_activity;
    QList<PendingStop> m_stops;
    QHash<QString, Crypto::InviteKeys> m_inviteKeys; ///< stretched once per code
    bool m_cheap = false;
};

/// "period days, predictions and today's phase".
QString scopeWords(const ShareScope &scope);

} // namespace cadence

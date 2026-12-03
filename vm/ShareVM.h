#pragma once

#include "services/Sharing.h"

#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

namespace cadence {

/// The Share screen, both roles: who she shares with (UC-11 to UC-14) and
/// whose cycle this phone may view (UC-15). The Viewer screen and her
/// preview of it (UC-12) are drawn from the same card, built here.
class ShareVM : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool available READ available NOTIFY changed)
    Q_PROPERTY(QString server READ server WRITE setServer NOTIFY changed)
    Q_PROPERTY(QString accessCode READ accessCode WRITE setAccessCode NOTIFY changed)
    Q_PROPERTY(bool needsCode READ needsCode NOTIFY changed)
    Q_PROPERTY(QVariantList shares READ shares NOTIFY changed)
    Q_PROPERTY(QVariantList viewing READ viewing NOTIFY changed)
    Q_PROPERTY(QVariantList activity READ activity NOTIFY changed)
    Q_PROPERTY(QString myName READ myName NOTIFY changed)
    Q_PROPERTY(QString message READ message NOTIFY messageChanged)
    Q_PROPERTY(bool watching READ watching WRITE setWatching NOTIFY watchingChanged)
    Q_PROPERTY(int revision READ revision NOTIFY changed)

public:
    explicit ShareVM(Sharing *sharing, CycleService *service, QObject *parent = nullptr);

    bool available() const { return m_sharing->available(); }
    QString server() const { return m_sharing->server(); }
    void setServer(const QString &address);
    QString accessCode() const { return m_sharing->accessCode(); }
    void setAccessCode(const QString &code);
    bool needsCode() const { return m_sharing->needsCode(); }
    /// {id, name, relation, status, statusText, sees, detail, code,
    ///  fingerprint, checkIn}
    QVariantList shares() const;
    /// {id, title}
    QVariantList viewing() const;
    /// {dateText, text}: newest first.
    QVariantList activity() const;
    QString myName() const;
    QString message() const { return m_message; }
    /// While the Share screen is open, look for accepted invites and
    /// fresh copies every few seconds.
    bool watching() const { return m_timer.isActive(); }
    void setWatching(bool on);
    /// Changes whenever a card built from `preview` or `view` may differ.
    int revision() const { return m_revision; }

    /// The seven switches: {key, label, help, on}.
    Q_INVOKABLE QVariantList scopeRows(const QVariantMap &scope) const;
    /// "dates", "pred" or "support".
    Q_INVOKABLE QVariantMap preset(const QString &id) const;
    Q_INVOKABLE QString presetOf(const QVariantMap &scope) const;
    Q_INVOKABLE bool scopeEmpty(const QVariantMap &scope) const;
    Q_INVOKABLE QString sees(const QVariantMap &scope) const;
    Q_INVOKABLE QVariantMap scopeOf(const QString &id) const;

    /// Returns the new share's id; its card carries the invite code.
    Q_INVOKABLE QString create(const QString &name, const QString &relation,
                               const QVariantMap &scope, int days);
    Q_INVOKABLE void setScope(const QString &id, const QVariantMap &scope);
    Q_INVOKABLE void updateNow(const QString &id);
    Q_INVOKABLE void pause(const QString &id);
    Q_INVOKABLE void resume(const QString &id);
    Q_INVOKABLE void stop(const QString &id);
    Q_INVOKABLE void stopAll();
    Q_INVOKABLE void keep(const QString &id);
    Q_INVOKABLE void newInvite(const QString &id);

    Q_INVOKABLE void accept(const QString &code);
    Q_INVOKABLE void forget(const QString &id);
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void copy(const QString &text);

    /// The Viewer screen for this scope, as `name` would see it today.
    Q_INVOKABLE QVariantMap preview(const QVariantMap &scope, const QString &name) const;
    /// The Viewer screen for a cycle shared with this phone.
    Q_INVOKABLE QVariantMap view(const QString &id) const;

signals:
    void changed();
    void messageChanged();
    void watchingChanged();

private:
    void say(const QString &message);

    Sharing *m_sharing;
    CycleService *m_service;
    QString m_message;
    QTimer m_timer;
    int m_revision = 0;
};

/// The Viewer screen as data: what is shown and in which words.
/// `view` is unset when nothing is shared right now.
QVariantMap viewerCard(const std::optional<SharedView> &view, const QString &ownerName,
                       Date today, bool waitingForFirst);

} // namespace cadence

#include "ShareVM.h"

#include "Words.h"
#include "services/JsonCodec.h"
#include "services/SnapshotCodec.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QLocale>

#include <set>

namespace cadence {

namespace {

using words::range;
using words::shortDate;

struct ScopeRow {
    const char *key;
    bool ShareScope::*field;
    const char *label;
    const char *help;
};
const ScopeRow kScopeRows[] = {
    {"period", &ShareScope::period, "Period days", "Days you logged bleeding."},
    {"predict", &ShareScope::predict, "Predictions", "Your next period ranges, for the next 3 cycles."},
    {"phase", &ShareScope::phase, "Today’s phase", "The phase name. Without period days, no cycle day is shown."},
    {"fertile", &ShareScope::fertile, "Possible fertile days", "The estimate, labelled “not birth control”."},
    {"body", &ShareScope::body, "Body signs", "Pain and body signs from the last 7 days."},
    {"feel", &ShareScope::feel, "Feelings", "Feelings from the last 7 days."},
    {"signals", &ShareScope::markers, "Temperature & tests", "Waking temperature, ovulation tests and mucus, this cycle."},
};

ShareScope toScope(const QVariantMap &map)
{
    ShareScope s;
    for (const ScopeRow &row : kScopeRows)
        s.*row.field = map.value(QLatin1String(row.key)).toBool();
    return s;
}

QVariantMap toMap(const ShareScope &s)
{
    QVariantMap map;
    for (const ScopeRow &row : kScopeRows)
        map.insert(QLatin1String(row.key), s.*row.field);
    return map;
}

QByteArray idOf(const QString &hex) { return QByteArray::fromHex(hex.toLatin1()); }
QString hexOf(const QByteArray &id) { return QString::fromLatin1(id.toHex()); }

/// What a Viewer reads beside the phase name: what some people feel, and
/// that people differ. Never advice about her in particular.
QString phaseCard(Phase phase)
{
    switch (phase) {
    case Phase::Menstrual:
        return QStringLiteral("Period days. Cramps and tiredness are common now. Ask what would help — a heat pack, space, or company.");
    case Phase::Follicular:
        return QStringLiteral("Hormones are rising. Many people feel most like themselves now, but everyone differs.");
    case Phase::Ovulatory:
        return QStringLiteral("Around ovulation. Some people notice more energy; others notice nothing at all.");
    case Phase::Luteal:
        return QStringLiteral("Before the period. Some people feel tired, bloated or more sensitive; others notice nothing. Ask, don’t assume.");
    case Phase::WithdrawalBleed:
        return QStringLiteral("A bleed on hormonal birth control. Ask what would help.");
    case Phase::OnBirthControl:
        return QStringLiteral("On hormonal birth control, the usual phases mostly don’t apply.");
    }
    return QString();
}

QString mucusWord(Mucus m)
{
    switch (m) {
    case Mucus::Dry: return QStringLiteral("dry");
    case Mucus::Sticky: return QStringLiteral("sticky mucus");
    case Mucus::Creamy: return QStringLiteral("creamy mucus");
    case Mucus::Watery: return QStringLiteral("watery mucus");
    case Mucus::EggWhite: return QStringLiteral("egg-white mucus");
    case Mucus::None: break;
    }
    return QString();
}

QVariantList signRows(const std::vector<SharedSigns> &days)
{
    QVariantList out;
    for (const SharedSigns &d : days) {
        QStringList labels;
        for (const std::string &s : d.signs)
            labels << QString::fromStdString(signLabel(s));
        out.append(QVariantMap{{QStringLiteral("dayText"), shortDate(d.day)},
                               {QStringLiteral("text"), labels.join(QStringLiteral(", "))}});
    }
    return out;
}

QString possessive(const QString &name)
{
    return name.isEmpty() ? QStringLiteral("Their") : name + QStringLiteral("’s");
}

} // namespace

QVariantMap viewerCard(const std::optional<SharedView> &view, const QString &ownerName, Date today,
                       bool waitingForFirst)
{
    const QString who = ownerName.isEmpty() ? QStringLiteral("She") : ownerName;
    QVariantMap card{{QStringLiteral("title"), possessive(ownerName) + QStringLiteral(" cycle")},
                     {QStringLiteral("shared"), view.has_value()},
                     {QStringLiteral("waiting"), waitingForFirst && !view},
                     // The same words for stopped, paused and expired: no reason, no date.
                     {QStringLiteral("offTitle"), waitingForFirst ? QStringLiteral("Nothing to show yet")
                                                                  : QStringLiteral("Not shared right now")},
                     {QStringLiteral("offText"),
                      waitingForFirst ? QStringLiteral("The first update arrives when %1 next opens Cadence.").arg(ownerName.isEmpty() ? QStringLiteral("their phone") : ownerName)
                                      : QStringLiteral("%1 decides what to share and when.").arg(who)}};
    if (!view)
        return card;
    const SharedView &v = *view;

    if (v.phase) {
        card.insert(QStringLiteral("phaseLabel"), words::phaseLabel(*v.phase));
        card.insert(QStringLiteral("phaseText"), phaseCard(*v.phase));
        if (v.cycleDay)
            card.insert(QStringLiteral("cycleDayText"), QStringLiteral("Cycle day %1").arg(*v.cycleDay));
    }
    const bool predictions = v.next.has_value() || v.late || !v.ahead.empty();
    if (predictions) {
        card.insert(QStringLiteral("nextText"), v.late || !v.next ? QStringLiteral("Later than usual")
                                                                  : QStringLiteral("Likely ") + range(v.next->lo, v.next->hi));
        QStringList later;
        for (const SharedRange &r : v.ahead)
            later << range(r.lo, r.hi);
        if (!later.isEmpty())
            card.insert(QStringLiteral("aheadText"), QStringLiteral("After that: ") + later.join(QStringLiteral(" · ")));
    }
    if (v.fertile)
        card.insert(QStringLiteral("fertileText"),
                    QStringLiteral("Possible fertile days: %1. An estimate, not birth control.").arg(range(v.fertile->lo, v.fertile->hi)));
    if (v.body && !v.body->empty())
        card.insert(QStringLiteral("body"), signRows(*v.body));
    if (v.feel && !v.feel->empty())
        card.insert(QStringLiteral("feel"), signRows(*v.feel));
    if (v.markers && !v.markers->empty()) {
        QVariantList rows;
        const std::size_t first = v.markers->size() > 5 ? v.markers->size() - 5 : 0;
        for (std::size_t i = first; i < v.markers->size(); ++i) {
            const SharedSignal &s = (*v.markers)[i];
            QStringList parts;
            if (s.temp)
                parts << QString::number(*s.temp, 'f', 2) + QStringLiteral(" °C");
            if (s.lh != LhTest::None)
                parts << (s.lh == LhTest::Positive ? QStringLiteral("ovulation test positive") : QStringLiteral("ovulation test negative"));
            if (s.mucus != Mucus::None)
                parts << mucusWord(s.mucus);
            rows.append(QVariantMap{{QStringLiteral("dayText"), shortDate(s.day)},
                                    {QStringLiteral("text"), parts.join(QStringLiteral(" · "))}});
        }
        card.insert(QStringLiteral("signals"), rows);
    }

    // This month, read-only: logged period days, the likely next period,
    // possible fertile days. Each has its own mark as well as a colour.
    if (v.periodDays || v.next || v.fertile) {
        std::set<Date> period;
        if (v.periodDays)
            period.insert(v.periodDays->begin(), v.periodDays->end());
        const QDate qToday = toQDate(today);
        const QDate first(qToday.year(), qToday.month(), 1);
        const int firstWeekday = static_cast<int>(QLocale().firstDayOfWeek()) % 7; // 0 = Sunday
        const int lead = (first.dayOfWeek() % 7 - firstWeekday + 7) % 7;
        QStringList weekdays;
        for (int i = 0; i < 7; ++i) {
            const int weekday = (firstWeekday + i) % 7;
            weekdays << QLocale().dayName(weekday == 0 ? 7 : weekday, QLocale::NarrowFormat);
        }
        QVariantList cells;
        for (int i = 0; i < 42; ++i) {
            const QDate q = first.addDays(i - lead);
            const Date d = toDate(q);
            const bool logged = period.count(d) > 0;
            const bool predicted = !logged && v.next && d >= v.next->mostLikely
                && d < v.next->mostLikely + std::max(v.periodLength, 1);
            const bool fertile = v.fertile && d >= v.fertile->lo && d <= v.fertile->hi;
            QStringList spoken{QLocale().toString(q, QStringLiteral("d MMMM"))};
            if (logged) spoken << QStringLiteral("period");
            if (predicted) spoken << QStringLiteral("period likely");
            if (fertile) spoken << QStringLiteral("possible fertile day");
            if (d == today) spoken << QStringLiteral("today");
            cells.append(QVariantMap{{QStringLiteral("n"), q.day()},
                                     {QStringLiteral("inMonth"), q.month() == qToday.month()},
                                     {QStringLiteral("period"), logged},
                                     {QStringLiteral("predicted"), predicted},
                                     {QStringLiteral("fertile"), fertile},
                                     {QStringLiteral("today"), d == today},
                                     {QStringLiteral("spoken"), spoken.join(QStringLiteral(", "))}});
        }
        card.insert(QStringLiteral("monthTitle"), QLocale().toString(first, QStringLiteral("MMMM yyyy")));
        card.insert(QStringLiteral("weekdays"), weekdays);
        card.insert(QStringLiteral("cells"), cells);
        card.insert(QStringLiteral("showPeriod"), v.periodDays.has_value());
        card.insert(QStringLiteral("showPredicted"), v.next.has_value());
        card.insert(QStringLiteral("showFertile"), v.fertile.has_value());
    }

    const int age = today - v.updated;
    card.insert(QStringLiteral("footer"),
                QStringLiteral("%1 chooses what you see. Updated once a day.").arg(who));
    if (age >= 3)
        card.insert(QStringLiteral("staleText"), QStringLiteral("Last updated %1 days ago.").arg(age));
    return card;
}

ShareVM::ShareVM(Sharing *sharing, CycleService *service, QObject *parent)
    : QObject(parent), m_sharing(sharing), m_service(service)
{
    const auto bump = [this] {
        ++m_revision;
        emit changed();
    };
    connect(m_sharing, &Sharing::changed, this, bump);
    connect(m_service, &CycleService::changed, this, bump);
    m_timer.setInterval(5000);
    connect(&m_timer, &QTimer::timeout, m_sharing, &Sharing::sync);
}

void ShareVM::say(const QString &message)
{
    m_message = message;
    emit messageChanged();
}

void ShareVM::setServer(const QString &address)
{
    m_sharing->setServer(address);
    if (address.trimmed().isEmpty())
        say(QStringLiteral("Sharing is off: no server address."));
    else if (!m_sharing->available())
        say(QStringLiteral("That doesn’t look like a server address. It should start with https://"));
    else
        say(address.trimmed().startsWith(QLatin1String("http://"))
                ? QStringLiteral("Saved. This address is not encrypted in transit (http): use it for testing only.")
                : QStringLiteral("Saved."));
    emit changed();
    m_sharing->sync();
}

void ShareVM::setAccessCode(const QString &code)
{
    m_sharing->setAccessCode(code);
    say(code.trimmed().isEmpty() ? QStringLiteral("Access code removed.") : QStringLiteral("Access code saved."));
    emit changed();
    m_sharing->sync(); // an invite that was waiting for the code goes out now
}

void ShareVM::setWatching(bool on)
{
    if (on == m_timer.isActive())
        return;
    if (on) {
        m_sharing->sync();
        m_timer.start();
    } else {
        m_timer.stop();
    }
    emit watchingChanged();
}

QString ShareVM::myName() const { return QString::fromStdString(m_service->log().setup.name); }

QVariantList ShareVM::shares() const
{
    QVariantList out;
    const Date today = m_service->today();
    for (const ShareRecord &r : m_sharing->shares()) {
        QString statusText;
        QString detail;
        switch (r.status) {
        case ShareStatus::Invited:
            statusText = QStringLiteral("Invited");
            detail = r.offerSent
                ? QStringLiteral("Send this code yourself — by text or in person. It works once, for 48 hours. %1 needs the Cadence app.").arg(r.name)
                : QStringLiteral("The invite is saved. The code starts working once this phone reaches the server.");
            break;
        case ShareStatus::Active:
            statusText = QStringLiteral("Active");
            detail = QStringLiteral("Updated once a day · last update %1%2")
                         .arg(r.lastPublished ? shortDate(*r.lastPublished) : QStringLiteral("not sent yet"),
                              r.until ? QStringLiteral(" · ends ") + shortDate(*r.until) : QString());
            break;
        case ShareStatus::Paused:
            statusText = QStringLiteral("Paused");
            detail = QStringLiteral("%1 sees “Not shared right now”.").arg(r.name);
            break;
        case ShareStatus::Expired:
            statusText = QStringLiteral("Ended");
            detail = r.share.viewerBoxPublic.isEmpty()
                ? QStringLiteral("The invite was not used within 48 hours.")
                : QStringLiteral("It reached its end date. %1 sees “Not shared right now”.").arg(r.name);
            break;
        }
        out.append(QVariantMap{
            {QStringLiteral("id"), hexOf(r.share.id)},
            {QStringLiteral("name"), r.name},
            {QStringLiteral("relation"), r.relation},
            {QStringLiteral("status"), QStringList{QStringLiteral("invited"), QStringLiteral("active"), QStringLiteral("paused"), QStringLiteral("expired")}.at(static_cast<int>(r.status))},
            {QStringLiteral("statusText"), statusText},
            {QStringLiteral("sees"), scopeWords(r.share.scope)},
            {QStringLiteral("detail"), detail},
            {QStringLiteral("code"), r.inviteCode},
            {QStringLiteral("fingerprint"), m_sharing->fingerprint(r).join(QLatin1Char(' '))},
            {QStringLiteral("checkIn"), m_sharing->checkInDue(r)},
            {QStringLiteral("days"), today - r.lastKeep}});
    }
    return out;
}

QVariantList ShareVM::viewing() const
{
    QVariantList out;
    for (const Viewing &v : m_sharing->viewing())
        out.append(QVariantMap{{QStringLiteral("id"), hexOf(v.shareId)},
                               {QStringLiteral("title"), possessive(v.name) + QStringLiteral(" cycle")},
                               {QStringLiteral("fingerprint"), m_sharing->fingerprint(v).join(QLatin1Char(' '))}});
    return out;
}

QVariantList ShareVM::activity() const
{
    QVariantList out;
    const QList<ActivityEntry> &all = m_sharing->activity();
    for (qsizetype i = all.size() - 1; i >= 0 && out.size() < 8; --i)
        out.append(QVariantMap{{QStringLiteral("dateText"), shortDate(all[i].on)},
                               {QStringLiteral("text"), all[i].text}});
    return out;
}

QVariantList ShareVM::scopeRows(const QVariantMap &scope) const
{
    QVariantList out;
    for (const ScopeRow &row : kScopeRows)
        out.append(QVariantMap{{QStringLiteral("key"), QLatin1String(row.key)},
                               {QStringLiteral("label"), QString::fromUtf8(row.label)},
                               {QStringLiteral("help"), QString::fromUtf8(row.help)},
                               {QStringLiteral("on"), scope.value(QLatin1String(row.key)).toBool()}});
    return out;
}

QVariantMap ShareVM::preset(const QString &id) const
{
    ShareScope s;
    if (id == QLatin1String("dates")) {
        s.period = true;
    } else if (id == QLatin1String("pred")) {
        s.period = s.predict = true;
    } else if (id == QLatin1String("support")) {
        s.predict = s.phase = true;
    }
    return toMap(s);
}

QString ShareVM::presetOf(const QVariantMap &scope) const
{
    for (const char *id : {"dates", "pred", "support"}) {
        if (toMap(toScope(scope)) == preset(QLatin1String(id)))
            return QLatin1String(id);
    }
    return QString();
}

bool ShareVM::scopeEmpty(const QVariantMap &scope) const { return toMap(toScope(scope)) == toMap(ShareScope{}); }
QString ShareVM::sees(const QVariantMap &scope) const { return scopeWords(toScope(scope)); }

QVariantMap ShareVM::scopeOf(const QString &id) const
{
    const ShareRecord *r = m_sharing->find(idOf(id));
    return toMap(r ? r->share.scope : ShareScope{});
}

QString ShareVM::create(const QString &name, const QString &relation, const QVariantMap &scope, int days)
{
    if (!available() || name.trimmed().isEmpty() || scopeEmpty(scope))
        return QString();
    return hexOf(m_sharing->createShare(name, relation, toScope(scope), days));
}

void ShareVM::setScope(const QString &id, const QVariantMap &scope)
{
    if (scopeEmpty(scope))
        return say(QStringLiteral("Pick at least one thing to share, or stop sharing instead."));
    m_sharing->setScope(idOf(id), toScope(scope));
    say(QStringLiteral("Saved. The new view was sent."));
}

void ShareVM::updateNow(const QString &id)
{
    m_sharing->publishNow(idOf(id));
    say(QStringLiteral("Update sent."));
}

void ShareVM::pause(const QString &id) { m_sharing->pause(idOf(id)); say(QStringLiteral("Paused. Their copy was deleted.")); }
void ShareVM::resume(const QString &id) { m_sharing->resume(idOf(id)); say(QStringLiteral("Resumed.")); }
void ShareVM::stop(const QString &id) { m_sharing->stop(idOf(id)); say(QStringLiteral("Stopped. Their copy was deleted.")); }
void ShareVM::stopAll() { m_sharing->stopAll(); say(QStringLiteral("All sharing stopped.")); }
void ShareVM::keep(const QString &id) { m_sharing->keep(idOf(id)); }
void ShareVM::newInvite(const QString &id) { m_sharing->newInvite(idOf(id)); }

void ShareVM::accept(const QString &code)
{
    say(QStringLiteral("Checking the code…"));
    m_sharing->acceptInvite(code, [this](bool, const QString &message) { say(message); });
}

void ShareVM::forget(const QString &id) { m_sharing->forgetViewing(idOf(id)); }
void ShareVM::refresh() { m_sharing->sync(); }

void ShareVM::copy(const QString &text)
{
    if (QClipboard *clipboard = QGuiApplication::clipboard()) {
        clipboard->setText(text);
        say(QStringLiteral("Copied."));
    }
}

QVariantMap ShareVM::preview(const QVariantMap &scope, const QString &name) const
{
    Q_UNUSED(name);
    return viewerCard(m_sharing->preview(toScope(scope)), myName(), m_service->today(), false);
}

QVariantMap ShareVM::view(const QString &id) const
{
    const Viewing *v = m_sharing->findViewing(idOf(id));
    if (!v)
        return viewerCard(std::nullopt, QString(), m_service->today(), false);
    return viewerCard(v->view.isEmpty() ? std::nullopt : SnapshotCodec::fromBytes(v->view), v->name,
                      m_service->today(), !v->everShared);
}

} // namespace cadence

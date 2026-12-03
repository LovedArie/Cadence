#include "ReminderService.h"

#include "CycleService.h"
#include "JsonCodec.h"

#ifdef Q_OS_ANDROID
#include <QCoreApplication>
#include <QJniObject>
#endif

namespace cadence {

namespace {

#ifdef Q_OS_ANDROID

const char *const kJavaClass = "app/cadence/calendar/Reminders";

class AndroidBackend final : public ReminderBackend {
public:
    bool isAvailable() const override { return true; }

    bool isAllowed() const override
    {
        return QJniObject::callStaticMethod<jboolean>(
            kJavaClass, "allowed", "(Landroid/content/Context;)Z", context().object());
    }

    void ask() override
    {
        QNativeInterface::QAndroidApplication::runOnAndroidMainThread([] {
            QJniObject::callStaticMethod<void>(kJavaClass, "ask", "(Landroid/app/Activity;)V",
                                               context().object());
        });
    }

    void replaceAll(const QList<Notice> &notices) override
    {
        QJniObject::callStaticMethod<void>(kJavaClass, "cancelAll", "(Landroid/content/Context;)V",
                                           context().object());
        int id = 1;
        for (const Notice &n : notices) {
            QJniObject::callStaticMethod<void>(
                kJavaClass, "schedule",
                "(Landroid/content/Context;IJLjava/lang/String;Ljava/lang/String;)V",
                context().object(), jint(id++), jlong(n.when.toMSecsSinceEpoch()),
                QJniObject::fromString(n.title).object<jstring>(),
                QJniObject::fromString(n.text).object<jstring>());
        }
    }

    void showNow(const Notice &notice) override
    {
        QJniObject::callStaticMethod<void>(
            kJavaClass, "show", "(Landroid/content/Context;ILjava/lang/String;Ljava/lang/String;)V",
            context().object(), jint(0), QJniObject::fromString(notice.title).object<jstring>(),
            QJniObject::fromString(notice.text).object<jstring>());
    }

private:
    static QJniObject context() { return QNativeInterface::QAndroidApplication::context(); }
};

#endif

class NoBackend final : public ReminderBackend {
public:
    bool isAvailable() const override { return false; }
    bool isAllowed() const override { return false; }
    void ask() override {}
    void replaceAll(const QList<Notice> &) override {}
    void showNow(const Notice &) override {}
};

} // namespace

ReminderBackend *systemReminderBackend()
{
#ifdef Q_OS_ANDROID
    static AndroidBackend backend;
#else
    static NoBackend backend;
#endif
    return &backend;
}

ReminderService::ReminderService(CycleService *service, ReminderBackend *backend, QObject *parent)
    : QObject(parent), m_service(service), m_backend(backend),
      m_clock([] { return QDateTime::currentDateTime(); })
{
    connect(service, &CycleService::changed, this, &ReminderService::refresh);
}

QString ReminderService::titleFor(ReminderKind, bool) { return QStringLiteral("Cadence"); }

QString ReminderService::textFor(ReminderKind kind, bool discreet)
{
    if (discreet)
        return QStringLiteral("Cadence reminder");
    return kind == ReminderKind::PeriodSoon
        ? QStringLiteral("Your period may start in the next few days. This is an estimate.")
        : QStringLiteral("Nothing logged yet today.");
}

void ReminderService::refresh()
{
    if (!m_backend->isAvailable())
        return;
    const QDateTime now = m_clock();
    const CycleLog &log = m_service->log();
    const int minuteNow = now.time().hour() * 60 + now.time().minute();
    QList<Notice> notices;
    for (const Reminder &r : planReminders(log, m_service->analysis(), toDate(now.date()), minuteNow)) {
        const bool discreet = log.settings.reminders.discreet;
        notices.append({QDateTime(toQDate(r.day), QTime(r.minuteOfDay / 60, r.minuteOfDay % 60)),
                        titleFor(r.kind, discreet), textFor(r.kind, discreet)});
    }
    // Every tap in the log sheet ends here; only talk to the system when
    // the set really changed.
    if (m_started && notices == m_last)
        return;
    m_started = true;
    m_last = notices;
    m_backend->replaceAll(notices);
}

void ReminderService::showTest()
{
    const bool discreet = m_service->log().settings.reminders.discreet;
    m_backend->showNow({m_clock(), titleFor(ReminderKind::PeriodSoon, discreet),
                        textFor(ReminderKind::PeriodSoon, discreet)});
}

} // namespace cadence

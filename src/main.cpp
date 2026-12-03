// Entry point: wires services → view models → QML (arc42 §5.1). No rule
// lives here or in QML; this file only connects the layers.

#include "services/AppLock.h"
#include "services/AtlasLibrary.h"
#include "services/CycleService.h"
#include "services/JsonCodec.h"
#include "services/JsonStore.h"
#include "services/ReminderService.h"
#include "vm/CalendarModel.h"
#include "vm/InsightsVM.h"
#include "vm/LearnVM.h"
#include "vm/LockVM.h"
#include "vm/LogVM.h"
#include "vm/SettingsVM.h"
#include "vm/ShareVM.h"
#include "vm/TodayVM.h"

#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QUrl>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSettings>
#include <QStyleHints>
#include <QTimer>

#include <functional>
#include <memory>
#include <vector>

using namespace cadence;

namespace {

/// Developer aid (`--grab <dir>`): saves a picture of every screen, then
/// quits. Used by the smoke test, to check the UI without clicking through
/// it, and for the README.
void grabScreens(QQuickWindow *window, const QString &dir, LockVM *lock, ShareVM *share,
                 bool throwAwayPreferences)
{
    QDir().mkpath(dir);
    struct Shot {
        const char *name;
        std::function<void()> prepare;
    };
    const auto tab = [window](int index) { return [=] { window->setProperty("currentTab", index); }; };
    const auto child = [window](const char *name) { return window->findChild<QObject *>(QLatin1String(name)); };
    auto shots = std::make_shared<std::vector<Shot>>(std::vector<Shot>{
        {"today", tab(0)},
        {"today-2", [=] { if (auto *p = child("todayPage")) p->setProperty("contentY", 640); }},
        {"today-3", [=] { if (auto *p = child("todayPage")) p->setProperty("contentY", 1280); }},
        {"calendar", tab(1)},
        {"insights", tab(2)},
        {"learn", tab(3)},
        {"learn-topic", [=] {
             if (auto *p = child("learnPage")) {
                 p->setProperty("view", 1);
                 p->setProperty("sectionTitle", QStringLiteral("The pill"));
                 p->setProperty("sectionId", QStringLiteral("pill"));
             }
         }},
        {"settings", tab(4)},
        {"share", [=] { window->setProperty("sharing", true); }},
        {"share-preview", [=] {
             if (auto *p = child("sharePage")) {
                 const QVariantMap scope{{QStringLiteral("period"), true}, {QStringLiteral("predict"), true},
                                         {QStringLiteral("phase"), true}, {QStringLiteral("fertile"), true},
                                         {QStringLiteral("body"), true}};
                 QMetaObject::invokeMethod(p, "showPreview", Q_ARG(QVariant, scope),
                                           Q_ARG(QVariant, QStringLiteral("Alex")), Q_ARG(QVariant, false));
             }
         }},
        {"share-view", [=] { // the first cycle shared with this device, if any
             if (auto *p = child("sharePage")) {
                 p->setProperty("previewScope", QVariant::fromValue(nullptr));
                 const QVariantList viewing = share->viewing();
                 if (!viewing.isEmpty())
                     p->setProperty("viewingId", viewing.first().toMap().value(QStringLiteral("id")));
             }
         }},
        {"log", [=] {
             window->setProperty("sharing", false);
             window->setProperty("currentTab", 0);
             QMetaObject::invokeMethod(window, "openDay",
                                       Q_ARG(QVariant, window->property("todayKey")));
         }},
    });
    // Last: the lock screen. Only in sample mode, where the PIN lives in
    // a throw-away preferences file: this must never set a PIN on the
    // device's real preferences.
    if (throwAwayPreferences) {
        shots->push_back({"lock", [=] {
             lock->setPin(QStringLiteral("1234"));
             lock->lockNow();
         }});
    }
    auto *timer = new QTimer(window);
    auto step = std::make_shared<std::size_t>(0);
    QObject::connect(timer, &QTimer::timeout, window, [=] {
        const std::size_t index = *step / 2;
        if (index >= shots->size()) {
            QCoreApplication::quit();
            return;
        }
        const Shot &shot = (*shots)[index];
        if (*step % 2 == 0)
            shot.prepare();
        else
            window->grabWindow().save(QDir(dir).filePath(QLatin1String(shot.name) + QStringLiteral(".png")));
        ++*step;
    });
    timer->start(450);
}

} // namespace

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("Cadence"));
    QCoreApplication::setOrganizationName(QStringLiteral("Cadence"));
    QCoreApplication::setApplicationVersion(QStringLiteral(CADENCE_VERSION));
    // One look on every platform, drawn by our own QML (ADR-011).
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QCommandLineParser args;
    args.setApplicationDescription(QStringLiteral("Cadence — a cycle calendar"));
    args.addHelpOption();
    args.addVersionOption();
    const QCommandLineOption dataOption(QStringLiteral("data"),
        QStringLiteral("Use this data file instead of the default."), QStringLiteral("file"));
    const QCommandLineOption sampleOption(QStringLiteral("sample"),
        QStringLiteral("Show the sample data. Nothing is read from or written to disk."));
    const QCommandLineOption todayOption(QStringLiteral("today"),
        QStringLiteral("Pretend today is this date (YYYY-MM-DD)."), QStringLiteral("date"));
    const QCommandLineOption grabOption(QStringLiteral("grab"),
        QStringLiteral("Save a picture of every screen into this folder, then quit."),
        QStringLiteral("dir"));
    const QCommandLineOption themeOption(QStringLiteral("theme"),
        QStringLiteral("Force the light or dark look instead of following the system."),
        QStringLiteral("light|dark"));
    const QCommandLineOption sizeOption(QStringLiteral("size"),
        QStringLiteral("Open the window at this size, e.g. 420x1600."), QStringLiteral("WxH"));
    const QCommandLineOption serverOption(QStringLiteral("server"),
        QStringLiteral("Use this Cadence server for sharing, e.g. http://127.0.0.1:8437."),
        QStringLiteral("address"));
    const QCommandLineOption accessOption(QStringLiteral("access"),
        QStringLiteral("The server's access code, if it has one."), QStringLiteral("code"));
    const QCommandLineOption acceptOption(QStringLiteral("accept"),
        QStringLiteral("Developer aid: accept this invite code at start."), QStringLiteral("code"));
    const QCommandLineOption reportOption(QStringLiteral("report"),
        QStringLiteral("Write the page for a clinician to this file, then quit."),
        QStringLiteral("file.html"));
    args.addOptions({dataOption, sampleOption, todayOption, grabOption, themeOption, sizeOption,
                     reportOption, serverOption, accessOption, acceptOption});
    args.process(app);

    if (args.value(themeOption) == QLatin1String("light"))
        QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Light);
    else if (args.value(themeOption) == QLatin1String("dark"))
        QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Dark);

    std::unique_ptr<JsonStore> store;
    if (!args.isSet(sampleOption))
        store = std::make_unique<JsonStore>(args.isSet(dataOption) ? args.value(dataOption)
                                                                   : JsonStore::defaultPath());
    CycleService service(std::move(store));
    Date today;
    if (args.isSet(todayOption) && Date::fromKey(args.value(todayOption).toStdString(), today))
        service.setToday(today);
    service.start();
    if (args.isSet(sampleOption))
        service.loadSample();

    const AtlasLibrary atlas;
    for (const QString &problem : atlas.errors())
        qWarning("atlas: %s", qPrintable(problem));

    TodayVM todayVm(&service, &atlas);
    CalendarModel calendarVm(&service);
    LogVM logVm(&service);
    InsightsVM insightsVm(&service);
    LearnVM learnVm(&service, &atlas);
    SettingsVM settingsVm(&service);
    if (args.isSet(reportOption)) {
        settingsVm.saveReport(QUrl::fromLocalFile(QFileInfo(args.value(reportOption)).absoluteFilePath()), false);
        return settingsVm.message().startsWith(QLatin1String("Saved")) ? 0 : 1;
    }

    // Sharing keeps its own file beside the log; sample mode keeps none.
    const WordCode wordCode;
    QString sharingPath;
    if (args.isSet(dataOption))
        sharingPath = args.value(dataOption) + QStringLiteral(".sharing");
    else if (!args.isSet(sampleOption))
        sharingPath = QFileInfo(JsonStore::defaultPath()).dir().filePath(QStringLiteral("sharing.json"));
    Sharing sharing(&service, &wordCode, sharingPath);
    if (args.isSet(accessOption))
        sharing.setAccessCode(args.value(accessOption));
    if (args.isSet(serverOption))
        sharing.setServer(args.value(serverOption));
    ShareVM shareVm(&sharing, &service);
    if (args.isSet(acceptOption))
        shareVm.accept(args.value(acceptOption));

    // Sample mode sets no reminders: its log is made up.
    ReminderService reminders(&service, systemReminderBackend());
    if (!args.isSet(sampleOption)) {
        settingsVm.setReminders(&reminders);
        reminders.refresh();
    }

    // The lock belongs to this device, not to her log: its PIN hash lives
    // in the device's preferences. Sample mode never locks.
    QSettings preferences;
    QSettings noPreferences(QDir::temp().filePath(QStringLiteral("cadence-sample.ini")),
                            QSettings::IniFormat);
    noPreferences.clear();
    AppLock appLock(args.isSet(sampleOption) ? &noPreferences : &preferences);
    LockVM lockVm(&appLock, &service);
    QObject::connect(&app, &QGuiApplication::applicationStateChanged, &lockVm,
                     [&lockVm, &settingsVm, &sharing](Qt::ApplicationState state) {
                         lockVm.setActive(state == Qt::ApplicationActive);
                         if (state == Qt::ApplicationActive) {
                             settingsVm.recheckPermission();
                             sharing.sync(); // today's snapshots, and fresh copies
                         }
                     });

    const char *const uri = "Cadence.Backend";
    qmlRegisterSingletonInstance(uri, 1, 0, "TodayVM", &todayVm);
    qmlRegisterSingletonInstance(uri, 1, 0, "CalendarVM", &calendarVm);
    qmlRegisterSingletonInstance(uri, 1, 0, "LogVM", &logVm);
    qmlRegisterSingletonInstance(uri, 1, 0, "InsightsVM", &insightsVm);
    qmlRegisterSingletonInstance(uri, 1, 0, "LearnVM", &learnVm);
    qmlRegisterSingletonInstance(uri, 1, 0, "SettingsVM", &settingsVm);
    qmlRegisterSingletonInstance(uri, 1, 0, "LockVM", &lockVm);
    qmlRegisterSingletonInstance(uri, 1, 0, "ShareVM", &shareVm);
    sharing.sync();

    // A phone left open overnight must not keep showing yesterday.
    QTimer midnight;
    QObject::connect(&midnight, &QTimer::timeout, &service, [&] {
        if (!args.isSet(todayOption))
            service.setToday(toDate(QDate::currentDate()));
    });
    midnight.start(60 * 1000);

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Cadence", "Main");
    if (engine.rootObjects().isEmpty())
        return 1;

    if (args.isSet(sizeOption)) {
        const QStringList size = args.value(sizeOption).split(QLatin1Char('x'));
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
        if (window && size.size() == 2 && size[0].toInt() > 0 && size[1].toInt() > 0)
            window->resize(size[0].toInt(), size[1].toInt());
    }
    if (args.isSet(grabOption)) {
        if (auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst()))
            grabScreens(window, args.value(grabOption), &lockVm, &shareVm, args.isSet(sampleOption));
    }
    return app.exec();
}

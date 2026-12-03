#include "SettingsVM.h"

#include "ReportBuilder.h"

#include "Words.h"
#include "core/Rules.h"
#include "services/JsonCodec.h"

#include <QCoreApplication>
#include <QSettings>

#include <algorithm>

namespace cadence {

SettingsVM::SettingsVM(CycleService *service, QObject *parent)
    : QObject(parent), m_service(service)
{
    connect(service, &CycleService::changed, this, &SettingsVM::changed);
    connect(service, &CycleService::saveFailed, this, [this](const QString &why) {
        say(QStringLiteral("Could not save: %1").arg(why));
    });
    m_textScale = std::clamp(QSettings().value(QStringLiteral("textScale"), 1.0).toDouble(),
                             1.0, 2.0);
}

void SettingsVM::setTextScale(qreal scale)
{
    scale = std::clamp(scale, 1.0, 2.0);
    if (qFuzzyCompare(scale, m_textScale))
        return;
    m_textScale = scale;
    QSettings().setValue(QStringLiteral("textScale"), scale);
    emit textScaleChanged();
}

namespace {

/// Android's file picker hands out content:// addresses, which Qt opens by
/// their full text; everywhere else the picker gives a plain file path.
QString pathOf(const QUrl &file)
{
    return file.isLocalFile() ? file.toLocalFile() : file.toString();
}

} // namespace

void SettingsVM::say(const QString &message)
{
    m_message = message;
    emit messageChanged();
}

QString SettingsVM::name() const { return QString::fromStdString(m_service->log().setup.name); }

void SettingsVM::setName(const QString &name)
{
    Setup s = m_service->log().setup;
    if (QString::fromStdString(s.name) == name)
        return;
    s.name = name.toStdString();
    m_service->setSetup(s);
}

bool SettingsVM::birthControl() const { return m_service->log().setup.mode == Mode::Hbc; }

void SettingsVM::setBirthControl(bool on)
{
    Setup s = m_service->log().setup;
    if ((s.mode == Mode::Hbc) == on)
        return;
    s.mode = on ? Mode::Hbc : Mode::Track;
    m_service->setSetup(s);
}

bool SettingsVM::showFertility() const { return m_service->log().settings.showFertility; }

void SettingsVM::setShowFertility(bool on)
{
    Settings s = m_service->log().settings;
    if (s.showFertility == on)
        return;
    s.showFertility = on;
    m_service->setSettings(s);
}

bool SettingsVM::showPredictions() const { return m_service->log().settings.showPredictions; }

void SettingsVM::setShowPredictions(bool on)
{
    Settings s = m_service->log().settings;
    if (s.showPredictions == on)
        return;
    s.showPredictions = on;
    m_service->setSettings(s);
}

bool SettingsVM::headsUps() const { return m_service->log().settings.headsUps; }

void SettingsVM::setHeadsUps(bool on)
{
    Settings s = m_service->log().settings;
    if (s.headsUps == on)
        return;
    s.headsUps = on;
    m_service->setSettings(s);
}

void SettingsVM::editReminders(const std::function<void(ReminderSettings &)> &edit, bool turningOn)
{
    Settings s = m_service->log().settings;
    const ReminderSettings before = s.reminders;
    edit(s.reminders);
    const ReminderSettings &r = s.reminders;
    if (r.periodSoon == before.periodSoon && r.daysBefore == before.daysBefore
        && r.dailyLog == before.dailyLog && r.dailyMinute == before.dailyMinute
        && r.discreet == before.discreet)
        return;
    // Android asks "allow notifications?" once; ask when she first wants one.
    if (turningOn && m_reminders && !m_reminders->isAllowed())
        m_reminders->ask();
    m_service->setSettings(s);
}

bool SettingsVM::periodReminder() const { return m_service->log().settings.reminders.periodSoon; }

void SettingsVM::setPeriodReminder(bool on)
{
    editReminders([on](ReminderSettings &r) { r.periodSoon = on; }, on);
}

int SettingsVM::reminderDaysBefore() const { return m_service->log().settings.reminders.daysBefore; }

void SettingsVM::setReminderDaysBefore(int days)
{
    days = std::clamp(days, rules::kReminderMinDaysBefore, rules::kReminderMaxDaysBefore);
    editReminders([days](ReminderSettings &r) { r.daysBefore = days; });
}

bool SettingsVM::dailyReminder() const { return m_service->log().settings.reminders.dailyLog; }

void SettingsVM::setDailyReminder(bool on)
{
    editReminders([on](ReminderSettings &r) { r.dailyLog = on; }, on);
}

int SettingsVM::dailyReminderMinute() const { return m_service->log().settings.reminders.dailyMinute; }

void SettingsVM::setDailyReminderMinute(int minute)
{
    minute = std::clamp(minute, 0, 24 * 60 - 1);
    editReminders([minute](ReminderSettings &r) { r.dailyMinute = minute; });
}

QString SettingsVM::dailyReminderTime() const
{
    const int minute = dailyReminderMinute();
    return QStringLiteral("%1:%2").arg(minute / 60, 2, 10, QLatin1Char('0'))
        .arg(minute % 60, 2, 10, QLatin1Char('0'));
}

bool SettingsVM::discreetReminders() const { return m_service->log().settings.reminders.discreet; }

void SettingsVM::setDiscreetReminders(bool on)
{
    editReminders([on](ReminderSettings &r) { r.discreet = on; });
}

QString SettingsVM::reminderPreview() const
{
    return ReminderService::textFor(ReminderKind::PeriodSoon, discreetReminders());
}

void SettingsVM::sendTestReminder()
{
    if (!m_reminders)
        return;
    if (!m_reminders->isAllowed()) {
        m_reminders->ask();
        return;
    }
    m_reminders->showTest();
}

QString SettingsVM::diagnostics() const
{
    return QStringLiteral("Cadence %1 · Qt %2 · %3 days logged · %4 cycles · data schema %5")
        .arg(QCoreApplication::applicationVersion(), QString::fromLatin1(qVersion()))
        .arg(m_service->log().days().size())
        .arg(m_service->analysis().cycles.size())
        .arg(JsonCodec::kSchemaVersion);
}

void SettingsVM::completeSetup(const QString &name, const QString &lastStartKey, int cycleLength,
                               int periodLength, bool birthControl)
{
    Setup s = m_service->log().setup;
    s.done = true;
    s.name = name.trimmed().toStdString();
    Date d;
    if (Date::fromKey(lastStartKey.toStdString(), d))
        s.lastStart = d;
    else
        s.lastStart.reset();
    s.cycleLength = cycleLength;
    s.periodLength = periodLength;
    s.mode = birthControl ? Mode::Hbc : Mode::Track;
    m_service->setSetup(s);
}

void SettingsVM::loadSample()
{
    if (!m_service->loadSample())
        say(QStringLiteral("The sample data could not be loaded."));
}

void SettingsVM::saveReport(const QUrl &file, bool withName)
{
    const QString path = pathOf(file);
    const QString shown = file.isLocalFile() ? path : QStringLiteral("the place you chose");
    ReportBuilder::Options options;
    options.withName = withName;
    const QByteArray page = ReportBuilder::html(m_service->log(), m_service->today(), options).toUtf8();
    say(CycleService::writeFile(path, page)
            ? QStringLiteral("Saved to %1. Open it in a browser to print it or save it as a PDF.").arg(shown)
            : QStringLiteral("Could not write to %1").arg(shown));
}

void SettingsVM::exportTo(const QUrl &file)
{
    const QString path = pathOf(file);
    const QString shown = file.isLocalFile() ? path : QStringLiteral("the place you chose");
    say(m_service->exportTo(path) ? QStringLiteral("Saved to %1").arg(shown)
                                  : QStringLiteral("Could not write to %1").arg(shown));
}

void SettingsVM::importFrom(const QUrl &file)
{
    QString error;
    say(m_service->importFrom(pathOf(file), &error)
            ? QStringLiteral("Imported. Your previous log was replaced.")
            : QStringLiteral("Could not import: %1").arg(error));
}

void SettingsVM::eraseEverything()
{
    m_service->eraseEverything();
    say(QStringLiteral("Everything was deleted from this device."));
}

QString SettingsVM::daysAgoKey(int days) const { return toKey(m_service->today() - days); }

QString SettingsVM::daysAgoText(int days) const
{
    return words::weekdayDate(m_service->today() - days);
}

} // namespace cadence

#include "SettingsVM.h"

#include "Words.h"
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

#include "CycleService.h"

#include "JsonCodec.h"
#include "core/Rules.h"

#include <QDate>
#include <QFile>
#include <QJsonDocument>
#include <QSaveFile>

namespace cadence {

CycleService::CycleService(std::unique_ptr<JsonStore> store, QObject *parent)
    : QObject(parent), m_store(std::move(store)), m_today(toDate(QDate::currentDate()))
{
    m_analysis = analyze(m_log, m_today);
}

void CycleService::start()
{
    if (m_store) {
        const JsonStore::LoadResult result = m_store->load(m_log);
        if (result == JsonStore::LoadResult::Corrupt) {
            m_log = CycleLog{};
            m_notice = m_store->movedAside().isEmpty()
                ? QStringLiteral("Your data file could not be read (%1). It was left untouched.")
                      .arg(m_store->errorText())
                : QStringLiteral("Your data file could not be read, so it was kept aside as %1. "
                                 "Nothing was deleted.").arg(m_store->movedAside());
        }
    }
    m_analysis = analyze(m_log, m_today);
    emit changed();
}

void CycleService::setToday(Date today)
{
    if (today == m_today)
        return;
    m_today = today;
    m_analysis = analyze(m_log, m_today);
    emit changed();
}

void CycleService::commit()
{
    if (m_store && !m_store->save(m_log))
        emit saveFailed(m_store->errorText());
    m_analysis = analyze(m_log, m_today);
    emit changed();
}

void CycleService::upsertDay(Date date, const DayRecord &record)
{
    m_log.upsert(date, record);
    commit();
}

void CycleService::setSetup(const Setup &setup)
{
    m_log.setup = setup;
    commit();
}

void CycleService::setSettings(const Settings &settings)
{
    m_log.settings = settings;
    commit();
}

void CycleService::answerGap(Date cycleStart, GapAnswer answer)
{
    if (answer == GapAnswer::None)
        m_log.gapAnswers.erase(cycleStart);
    else
        m_log.gapAnswers[cycleStart] = answer;
    commit();
}

void CycleService::setExcluded(Date cycleStart, bool excluded)
{
    if (excluded)
        m_log.excluded.insert(cycleStart);
    else
        m_log.excluded.erase(cycleStart);
    commit();
}

void CycleService::hideFlag(const QString &id)
{
    m_log.hiddenFlags[id.toStdString()] = m_today + rules::kFlagHideDays;
    commit();
}

bool CycleService::loadSample(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return false;
    const QJsonObject fixture = QJsonDocument::fromJson(file.readAll()).object();
    CycleLog sample;
    Date fixtureToday;
    if (!JsonCodec::fromJson(fixture.value(QLatin1String("state")).toObject(), sample)
        || !Date::fromKey(fixture.value(QLatin1String("today")).toString().toStdString(),
                          fixtureToday))
        return false;
    replaceLog(JsonCodec::shifted(sample, m_today - fixtureToday));
    return true;
}

void CycleService::replaceLog(const CycleLog &log)
{
    m_log = log;
    commit();
}

void CycleService::eraseEverything()
{
    m_log = CycleLog{};
    if (m_store)
        m_store->erase();
    m_analysis = analyze(m_log, m_today);
    emit changed();
}

bool CycleService::exportTo(const QString &path)
{
    return writeFile(path, QJsonDocument(JsonCodec::toJson(m_log)).toJson(QJsonDocument::Indented));
}

bool CycleService::writeFile(const QString &path, const QByteArray &json)
{
    // An Android content:// address cannot be renamed into place, which is
    // how QSaveFile works; write it directly.
    if (path.startsWith(QLatin1String("content:"))) {
        QFile direct(path);
        return direct.open(QIODevice::WriteOnly | QIODevice::Truncate)
            && direct.write(json) == json.size();
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.write(json);
    return file.commit();
}

bool CycleService::importFrom(const QString &path, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = file.errorString();
        return false;
    }
    QJsonParseError parse{};
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parse);
    if (parse.error != QJsonParseError::NoError) {
        if (error)
            *error = parse.errorString();
        return false;
    }
    CycleLog imported;
    if (!JsonCodec::fromJson(doc.object(), imported, error))
        return false;
    imported.setup.done = true;
    replaceLog(imported);
    return true;
}

QString CycleService::storagePath() const
{
    return m_store ? m_store->path() : QString();
}

} // namespace cadence

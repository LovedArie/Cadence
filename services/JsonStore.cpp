#include "JsonStore.h"

#include "JsonCodec.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QSaveFile>
#include <QStandardPaths>

namespace cadence {

JsonStore::JsonStore(QString path) : m_path(std::move(path)) {}

QString JsonStore::defaultPath()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return QDir(dir).filePath(QStringLiteral("cadence.json"));
}

JsonStore::LoadResult JsonStore::load(CycleLog &log)
{
    m_movedAside.clear();
    m_error.clear();
    QFile file(m_path);
    if (!file.exists())
        return LoadResult::NoFile;

    QString error;
    bool ok = false;
    if (file.open(QIODevice::ReadOnly)) {
        QJsonParseError parse{};
        const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parse);
        file.close();
        if (parse.error != QJsonParseError::NoError)
            error = parse.errorString();
        else if (!doc.isObject())
            error = QStringLiteral("The file is not a JSON object.");
        else
            ok = JsonCodec::fromJson(doc.object(), log, &error);
    } else {
        error = file.errorString();
    }
    if (ok)
        return LoadResult::Loaded;

    m_error = error;
    const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss"));
    const QFileInfo info(m_path);
    const QString aside = info.dir().filePath(
        QStringLiteral("%1.corrupt-%2.json").arg(info.completeBaseName(), stamp));
    if (QFile::rename(m_path, aside))
        m_movedAside = aside;
    return LoadResult::Corrupt;
}

bool JsonStore::save(const CycleLog &log)
{
    m_error.clear();
    const QFileInfo info(m_path);
    if (!QDir().mkpath(info.absolutePath())) {
        m_error = QStringLiteral("Could not create %1").arg(info.absolutePath());
        return false;
    }
    QSaveFile file(m_path);
    if (!file.open(QIODevice::WriteOnly)) {
        m_error = file.errorString();
        return false;
    }
    file.write(QJsonDocument(JsonCodec::toJson(log)).toJson(QJsonDocument::Indented));
    if (!file.commit()) {
        m_error = file.errorString();
        return false;
    }
    return true;
}

bool JsonStore::erase()
{
    return !QFile::exists(m_path) || QFile::remove(m_path);
}

} // namespace cadence

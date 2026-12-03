#pragma once

#include "core/Predictor.h"
#include "services/JsonCodec.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>

namespace cadence::test {

inline QString sourcePath(const char *relative)
{
    return QStringLiteral(CADENCE_SOURCE_DIR "/") + QLatin1String(relative);
}

inline QJsonObject readJson(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    return QJsonDocument::fromJson(f.readAll()).object();
}

struct Fixture {
    CycleLog log;
    Date today;
    QJsonObject expected;
};

/// tests/fixtures/maya.json: the prototype's sample data and what its
/// engine computes from it.
inline Fixture loadFixture()
{
    Fixture out;
    const QJsonObject root = readJson(sourcePath("tests/fixtures/maya.json"));
    JsonCodec::fromJson(root.value(QLatin1String("state")).toObject(), out.log);
    Date::fromKey(root.value(QLatin1String("today")).toString().toStdString(), out.today);
    out.expected = root.value(QLatin1String("expected")).toObject();
    return out;
}

} // namespace cadence::test

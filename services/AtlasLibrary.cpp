#include "AtlasLibrary.h"

#include <QFile>
#include <QJsonDocument>
#include <QVariantMap>

#include <algorithm>

namespace cadence {

namespace {

const char *const kFiles[] = {"anatomy", "ancestry", "contraception", "cycle_days", "fertility",
                              "glossary", "hormones", "hormone_series", "life_stages", "phases",
                              "sex_drive"};

/// Fields the atlas uses to say "nobody has measured this". PROVENANCE.md
/// asks for them to be kept, so they are tagged rather than dropped.
bool isGapField(const QString &key)
{
    return key == QLatin1String("status") || key == QLatin1String("caveat")
           || key == QLatin1String("critical_gap") || key == QLatin1String("evidence_gaps");
}

/// "age_at_menarche" → "Age at menarche"
QString humanise(const QString &key)
{
    QString out = key;
    out.replace(QLatin1Char('_'), QLatin1Char(' '));
    if (!out.isEmpty())
        out[0] = out[0].toUpper();
    out.replace(QLatin1String(" pct"), QLatin1String(" %"));
    out.replace(QLatin1String(" mcg"), QLatin1String(" µg"));
    return out;
}

QString scalarText(const QJsonValue &v)
{
    if (v.isString())
        return v.toString();
    if (v.isBool())
        return v.toBool() ? QStringLiteral("Yes") : QStringLiteral("No");
    if (v.isDouble()) {
        const double d = v.toDouble();
        return d == static_cast<double>(static_cast<qint64>(d))
                   ? QString::number(static_cast<qint64>(d)) : QString::number(d);
    }
    if (v.isNull())
        return QStringLiteral("Not published");
    return {};
}

bool isScalar(const QJsonValue &v)
{
    return !v.isObject() && !v.isArray();
}

QVariantMap row(int depth, const QString &kind, const QString &label, const QString &text,
                bool gap = false, const QString &badge = {})
{
    return {{QStringLiteral("depth"), depth}, {QStringLiteral("kind"), kind},
            {QStringLiteral("label"), label}, {QStringLiteral("text"), text},
            {QStringLiteral("gap"), gap},     {QStringLiteral("badge"), badge}};
}

/// The name a record goes by, when it has one.
QString recordTitle(const QJsonObject &o)
{
    for (const char *key : {"name", "title", "term", "label", "mechanism", "generation",
                            "factor", "country", "contents"}) {
        const QJsonValue v = o.value(QLatin1String(key));
        if (v.isString())
            return v.toString();
    }
    return {};
}

void flatten(const QJsonValue &value, const QString &label, int depth, bool gap,
             QVariantList &out)
{
    if (isScalar(value)) {
        out.append(row(depth, label.isEmpty() ? QStringLiteral("text") : QStringLiteral("field"),
                       label, scalarText(value), gap));
        return;
    }
    if (value.isArray()) {
        const QJsonArray array = value.toArray();
        const bool scalars = std::all_of(array.begin(), array.end(),
                                         [](const QJsonValue &v) { return isScalar(v); });
        if (!label.isEmpty())
            out.append(row(depth, QStringLiteral("title"), label, {}, gap));
        for (const QJsonValue &item : array) {
            if (scalars)
                out.append(row(depth + 1, QStringLiteral("text"), {},
                               QStringLiteral("• ") + scalarText(item), gap));
            else
                flatten(item, {}, depth + 1, gap, out);
        }
        return;
    }
    const QJsonObject object = value.toObject();
    const QString title = label.isEmpty() ? recordTitle(object) : label;
    if (!title.isEmpty())
        out.append(row(depth, QStringLiteral("title"), title, {}, gap));
    for (auto it = object.begin(); it != object.end(); ++it) {
        if (label.isEmpty() && it.value().isString() && it.value().toString() == title)
            continue; // already shown as the title
        if (it.key() == QLatin1String("id"))
            continue; // an internal key, not content
        // In the access table "status" is a country's legal status, not a
        // statement that a figure is missing.
        const bool legalStatus = it.key() == QLatin1String("status")
                                 && object.contains(QLatin1String("country"));
        flatten(it.value(), humanise(it.key()), depth + 1,
                gap || (isGapField(it.key()) && !legalStatus), out);
    }
}

} // namespace

QString provenanceLabel(Provenance p)
{
    switch (p) {
    case Provenance::Published: return QStringLiteral("Published");
    case Provenance::Interpolated: return QStringLiteral("Interpolated");
    case Provenance::Schematic: return QStringLiteral("Schematic");
    }
    return {};
}

AtlasLibrary::AtlasLibrary()
{
    load(Paths{});
}

AtlasLibrary::AtlasLibrary(const Paths &paths)
{
    load(paths);
}

void AtlasLibrary::load(const Paths &paths)
{
    const auto readJson = [this](const QString &path) -> QJsonValue {
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly)) {
            m_errors.append(QStringLiteral("%1: %2").arg(path, f.errorString()));
            return {};
        }
        QJsonParseError parse{};
        const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &parse);
        if (parse.error != QJsonParseError::NoError) {
            m_errors.append(QStringLiteral("%1: %2").arg(path, parse.errorString()));
            return {};
        }
        return doc.isArray() ? QJsonValue(doc.array()) : QJsonValue(doc.object());
    };

    for (const char *name : kFiles)
        m_files.insert(QLatin1String(name),
                       readJson(QStringLiteral("%1/%2.json").arg(paths.dataDir, QLatin1String(name))));

    const auto addTerms = [this](const QJsonArray &terms, bool cadence) {
        for (const QJsonValue &v : terms) {
            const QJsonObject o = v.toObject();
            m_glossary.append(QVariantMap{
                {QStringLiteral("term"), o.value(QLatin1String("term")).toString()},
                {QStringLiteral("definition"), o.value(QLatin1String("definition")).toString()},
                {QStringLiteral("cadence"), cadence},
                {QStringLiteral("see"), o.value(QLatin1String("see")).toVariant()}});
        }
    };
    addTerms(readJson(paths.cadenceGlossary).toArray(), true);
    addTerms(file(QStringLiteral("glossary")).toArray(), false);

    QFile sources(paths.sources);
    if (sources.open(QIODevice::ReadOnly))
        m_sources = QString::fromUtf8(sources.readAll());
    else
        m_errors.append(QStringLiteral("%1: %2").arg(paths.sources, sources.errorString()));
}

QJsonValue AtlasLibrary::file(const QString &name) const
{
    return m_files.value(name);
}

QJsonObject AtlasLibrary::day(int atlasDay) const
{
    const QJsonArray days = file(QStringLiteral("cycle_days")).toArray();
    if (days.isEmpty())
        return {};
    const int index = std::clamp(atlasDay, 1, static_cast<int>(days.size())) - 1;
    return days.at(index).toObject();
}

QJsonArray AtlasLibrary::phases() const
{
    return file(QStringLiteral("phases")).toArray();
}

QVariantList AtlasLibrary::series(const QString &name) const
{
    return file(QStringLiteral("hormone_series")).toObject().value(name).toArray().toVariantList();
}

QJsonObject AtlasLibrary::phase(const QString &key) const
{
    const QJsonArray all = phases();
    for (const QJsonValue &v : all) {
        if (v.toObject().value(QLatin1String("key")).toString() == key)
            return v.toObject();
    }
    return {};
}

Provenance AtlasLibrary::dayFieldProvenance(const QString &field)
{
    if (field == QLatin1String("hormones_pct_of_own_peak") || field == QLatin1String("relative_desire")
        || field == QLatin1String("endometrium_mm") || field == QLatin1String("waking_temp_c"))
        return Provenance::Schematic;
    if (field == QLatin1String("conception_pct_if_intercourse")
        || field == QLatin1String("in_fertile_window_pct"))
        return Provenance::Interpolated;
    return Provenance::Published;
}

QVariantList AtlasLibrary::searchGlossary(const QString &query) const
{
    const QString q = query.trimmed();
    if (q.isEmpty())
        return m_glossary;
    QVariantList starts, contains, inDefinition;
    for (const QVariant &entry : m_glossary) {
        const QVariantMap m = entry.toMap();
        const QString term = m.value(QStringLiteral("term")).toString();
        if (term.startsWith(q, Qt::CaseInsensitive))
            starts.append(entry);
        else if (term.contains(q, Qt::CaseInsensitive))
            contains.append(entry);
        else if (m.value(QStringLiteral("definition")).toString().contains(q, Qt::CaseInsensitive))
            inDefinition.append(entry);
    }
    return starts + contains + inDefinition;
}

QString AtlasLibrary::definition(const QString &term) const
{
    for (const QVariant &entry : m_glossary) {
        const QVariantMap m = entry.toMap();
        if (m.value(QStringLiteral("term")).toString().compare(term, Qt::CaseInsensitive) == 0)
            return m.value(QStringLiteral("definition")).toString();
    }
    return {};
}

QVariantList AtlasLibrary::sections()
{
    const auto s = [](const char *id, const char *title) {
        return QVariantMap{{QStringLiteral("id"), QLatin1String(id)},
                           {QStringLiteral("title"), QString::fromUtf8(title)}};
    };
    return {s("anatomy", "Anatomy"),      s("hormones", "Hormones"), s("cycle", "The cycle"),
            s("fertility", "Fertility"),  s("pill", "The pill"),     s("desire", "Sex drive"),
            s("stages", "Life stages"),   s("variation", "Ancestry & data")};
}

QVariantList AtlasLibrary::sectionRows(const QString &id) const
{
    static const QHash<QString, QString> kFileOf = {
        {QStringLiteral("anatomy"), QStringLiteral("anatomy")},
        {QStringLiteral("hormones"), QStringLiteral("hormones")},
        {QStringLiteral("cycle"), QStringLiteral("phases")},
        {QStringLiteral("fertility"), QStringLiteral("fertility")},
        {QStringLiteral("pill"), QStringLiteral("contraception")},
        {QStringLiteral("desire"), QStringLiteral("sex_drive")},
        {QStringLiteral("stages"), QStringLiteral("life_stages")},
        {QStringLiteral("variation"), QStringLiteral("ancestry")}};
    QVariantList out;
    const QJsonValue content = file(kFileOf.value(id));
    if (content.isUndefined() || content.isNull())
        return out;
    if (id == QLatin1String("pill"))
        out.append(row(0, QStringLiteral("text"), {},
                       QStringLiteral("To learn from, not a prescription. Talk to a clinician "
                                      "before starting, stopping or switching.")));
    flatten(content, {}, -1, false, out);
    for (QVariant &v : out) { // top-level records start at depth 0
        QVariantMap m = v.toMap();
        m[QStringLiteral("depth")] = std::max(0, m.value(QStringLiteral("depth")).toInt());
        v = m;
    }
    return out;
}

} // namespace cadence

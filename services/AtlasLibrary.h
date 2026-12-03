#pragma once

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QString>
#include <QVariantList>

namespace cadence {

/// How far a number can be trusted (data/atlas/PROVENANCE.md).
enum class Provenance {
    Published,    ///< appears in the cited study: quote it
    Interpolated, ///< published anchors, gaps filled
    Schematic,    ///< shape only — never a measurement
};

QString provenanceLabel(Provenance p);

/// The Female Cycle Atlas bundle: Cadence's only education source (ADR-009).
class AtlasLibrary {
public:
    /// Where the content lives: the Qt resource by default, a folder in tests.
    struct Paths {
        QString dataDir = QStringLiteral(":/atlas");
        QString cadenceGlossary = QStringLiteral(":/atlas/cadence-glossary.json");
        QString sources = QStringLiteral(":/atlas/SOURCES.md");
    };

    AtlasLibrary();
    explicit AtlasLibrary(const Paths &paths);

    /// False when a file is missing or unreadable; `errors()` says which.
    bool isComplete() const { return m_errors.isEmpty(); }
    QStringList errors() const { return m_errors; }

    /// One of the 28 days of the atlas's idealised cycle (clamped to 1–28).
    QJsonObject day(int atlasDay) const;
    /// menstrual, follicular, ovulatory or luteal.
    QJsonObject phase(const QString &key) const;
    QJsonArray phases() const;

    /// One 28-value curve of `hormone_series.json` (estradiol, lh, fsh,
    /// progesterone…); empty when the name is unknown.
    QVariantList series(const QString &name) const;

    /// Provenance of a field of `cycle_days.json`, by the PROVENANCE.md table.
    static Provenance dayFieldProvenance(const QString &field);

    /// Cadence's own terms first (tagged), then the atlas's.
    /// Each: {term, definition, cadence, see}.
    QVariantList glossary() const { return m_glossary; }
    /// Ranks: name starts with the query → name contains it → definition contains it.
    QVariantList searchGlossary(const QString &query) const;
    /// The definition of `term` (case-insensitive); empty when unknown.
    QString definition(const QString &term) const;

    /// The Learn tabs, in the atlas's own order: {id, title}.
    static QVariantList sections();
    /// One tab as flat rows for a generic renderer, so no field is dropped
    /// (§8.12). Each row: {depth, kind: "title"|"field"|"text", label, text,
    /// gap, badge}. `gap` marks the atlas's stated evidence gaps.
    QVariantList sectionRows(const QString &id) const;

    QString sourcesMarkdown() const { return m_sources; }

private:
    QJsonValue file(const QString &name) const;
    void load(const Paths &paths);

    QHash<QString, QJsonValue> m_files;
    QVariantList m_glossary;
    QString m_sources;
    QStringList m_errors;
};

} // namespace cadence

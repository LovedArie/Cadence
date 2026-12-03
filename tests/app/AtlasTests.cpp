// ADR-009 and quality scenario Q4: every atlas file loads, schematic
// numbers carry a badge, evidence gaps stay visible, and no forbidden
// wording reaches the screen.
#include "catch.hpp"

#include "AppTestSupport.h"
#include "services/AtlasLibrary.h"

#include <QDir>
#include <QRegularExpression>

using namespace cadence;
using namespace cadence::test;

namespace {

AtlasLibrary sourceAtlas()
{
    AtlasLibrary::Paths paths;
    paths.dataDir = sourcePath("data/atlas/data");
    paths.cadenceGlossary = sourcePath("data/cadence-glossary.json");
    paths.sources = sourcePath("data/atlas/SOURCES.md");
    return AtlasLibrary(paths);
}

/// arc42 §8.7 "never say".
const QRegularExpression kForbidden(
    QStringLiteral("\\bsafe\\b|can[’']?t get pregnant|cannot get pregnant|infertile|\\babnormal\\b"),
    QRegularExpression::CaseInsensitiveOption);

} // namespace

TEST_CASE("atlas: every file in the bundle is loaded")
{
    const AtlasLibrary atlas = sourceAtlas();
    INFO(atlas.errors().join(QStringLiteral("; ")).toStdString());
    REQUIRE(atlas.isComplete());
    // A new file in the bundle must be wired in, not silently ignored.
    const QStringList onDisk = QDir(sourcePath("data/atlas/data")).entryList({QStringLiteral("*.json")});
    CHECK(onDisk.size() == 11);
    CHECK(atlas.sourcesMarkdown().startsWith(QStringLiteral("# Sources")));
}

TEST_CASE("atlas: a missing bundle is reported, not hidden")
{
    AtlasLibrary::Paths paths;
    paths.dataDir = sourcePath("data/nowhere");
    const AtlasLibrary atlas(paths);
    CHECK_FALSE(atlas.isComplete());
    CHECK(atlas.day(5).isEmpty());
    CHECK(atlas.sectionRows(QStringLiteral("pill")).isEmpty());
}

TEST_CASE("atlas: 28 days, four phases, days clamp")
{
    const AtlasLibrary atlas = sourceAtlas();
    for (int d = 1; d <= 28; ++d) {
        const QJsonObject day = atlas.day(d);
        CHECK(day.value(QLatin1String("day")).toInt() == d);
        CHECK_FALSE(day.value(QLatin1String("note")).toString().isEmpty());
        CHECK_FALSE(atlas.phase(day.value(QLatin1String("phase")).toString()).isEmpty());
    }
    CHECK(atlas.day(0).value(QLatin1String("day")).toInt() == 1);
    CHECK(atlas.day(99).value(QLatin1String("day")).toInt() == 28);
    CHECK(atlas.phases().size() == 4);
}

TEST_CASE("atlas: provenance follows PROVENANCE.md")
{
    using P = Provenance;
    CHECK(AtlasLibrary::dayFieldProvenance(QStringLiteral("hormones_pct_of_own_peak")) == P::Schematic);
    CHECK(AtlasLibrary::dayFieldProvenance(QStringLiteral("relative_desire")) == P::Schematic);
    CHECK(AtlasLibrary::dayFieldProvenance(QStringLiteral("endometrium_mm")) == P::Schematic);
    CHECK(AtlasLibrary::dayFieldProvenance(QStringLiteral("waking_temp_c")) == P::Schematic);
    CHECK(AtlasLibrary::dayFieldProvenance(QStringLiteral("in_fertile_window_pct")) == P::Interpolated);
    CHECK(AtlasLibrary::dayFieldProvenance(QStringLiteral("conception_pct_if_intercourse")) == P::Interpolated);
    CHECK(provenanceLabel(P::Schematic) == QLatin1String("Schematic"));
}

TEST_CASE("atlas: glossary lists Cadence's terms first and ranks a search")
{
    const AtlasLibrary atlas = sourceAtlas();
    const QVariantList all = atlas.glossary();
    REQUIRE(all.size() == 230); // 23 Cadence terms + 207 atlas terms
    CHECK(all.first().toMap().value(QStringLiteral("cadence")).toBool());
    CHECK_FALSE(all.last().toMap().value(QStringLiteral("cadence")).toBool());

    // Every term the UI underlines must have a definition.
    for (const char *term : {"Fertile day", "Fertile-day chance", "Pregnancy chance", "Ovulation",
                             "Possible fertile days"})
        CHECK_FALSE(atlas.definition(QLatin1String(term)).isEmpty());
    CHECK(atlas.definition(QStringLiteral("no such term")).isEmpty());

    const QVariantList hits = atlas.searchGlossary(QStringLiteral("ovul"));
    REQUIRE(hits.size() >= 3);
    CHECK(hits.first().toMap().value(QStringLiteral("term")).toString()
              .startsWith(QStringLiteral("ovul"), Qt::CaseInsensitive));
    bool pastStarts = false;
    for (const QVariant &h : hits) { // "starts with" entries come before all others
        const bool starts = h.toMap().value(QStringLiteral("term")).toString()
                                .startsWith(QStringLiteral("ovul"), Qt::CaseInsensitive);
        if (!starts)
            pastStarts = true;
        else
            CHECK_FALSE(pastStarts);
    }
    CHECK(atlas.searchGlossary(QStringLiteral("  ")).size() == all.size());
}

TEST_CASE("atlas: every section renders, and evidence gaps stay visible")
{
    const AtlasLibrary atlas = sourceAtlas();
    int gapRows = 0;
    for (const QVariant &s : AtlasLibrary::sections()) {
        const QString id = s.toMap().value(QStringLiteral("id")).toString();
        const QVariantList rows = atlas.sectionRows(id);
        INFO(id.toStdString());
        CHECK(rows.size() >= 8);
        for (const QVariant &r : rows) {
            const QVariantMap row = r.toMap();
            CHECK(row.value(QStringLiteral("depth")).toInt() >= 0);
            gapRows += row.value(QStringLiteral("gap")).toBool() ? 1 : 0;
            // No raw key names or JSON leaking to the screen.
            CHECK_FALSE(row.value(QStringLiteral("label")).toString().contains(QLatin1Char('_')));
        }
    }
    CHECK(gapRows >= 5);

    // The pill tab opens with the "not a prescription" line, and keeps the
    // atlas's most important stated gap.
    const QVariantList pill = atlas.sectionRows(QStringLiteral("pill"));
    CHECK(pill.first().toMap().value(QStringLiteral("text")).toString()
              .startsWith(QStringLiteral("To learn from, not a prescription.")));
    bool gapTitled = false;
    for (const QVariant &r : pill) {
        const QVariantMap row = r.toMap();
        if (row.value(QStringLiteral("label")).toString() == QLatin1String("Evidence gaps"))
            gapTitled = row.value(QStringLiteral("gap")).toBool();
    }
    CHECK(gapTitled);
}

TEST_CASE("atlas: no forbidden wording in any text the app shows (Q4)")
{
    const AtlasLibrary atlas = sourceAtlas();
    for (const QVariant &s : AtlasLibrary::sections()) {
        for (const QVariant &r : atlas.sectionRows(s.toMap().value(QStringLiteral("id")).toString())) {
            const QString text = r.toMap().value(QStringLiteral("text")).toString();
            INFO(text.toStdString());
            CHECK_FALSE(kForbidden.match(text).hasMatch());
        }
    }
    for (int d = 1; d <= 28; ++d)
        CHECK_FALSE(kForbidden.match(atlas.day(d).value(QLatin1String("note")).toString()).hasMatch());
    for (const QVariant &g : atlas.glossary()) {
        if (g.toMap().value(QStringLiteral("cadence")).toBool())
            CHECK_FALSE(kForbidden.match(g.toMap().value(QStringLiteral("definition")).toString()).hasMatch());
    }
}

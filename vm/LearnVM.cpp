#include "LearnVM.h"

#include "Words.h"

namespace cadence {

LearnVM::LearnVM(CycleService *service, const AtlasLibrary *atlas, QObject *parent)
    : QObject(parent), m_service(service), m_atlas(atlas)
{
    connect(service, &CycleService::changed, this, &LearnVM::changed);
}

bool LearnVM::forYouShown() const
{
    const Analysis &a = m_service->analysis();
    return !a.empty && a.phase != Phase::OnBirthControl && a.phase != Phase::WithdrawalBleed;
}

QJsonObject LearnVM::today() const
{
    return forYouShown() ? m_atlas->day(m_service->analysis().atlasDay) : QJsonObject();
}

QString LearnVM::phaseLabel() const
{
    return forYouShown() ? words::phaseLabel(m_service->analysis().phase) : QString();
}

QString LearnVM::dayNote() const { return today().value(QLatin1String("note")).toString(); }

QString LearnVM::phaseBody() const
{
    return m_atlas->phase(today().value(QLatin1String("phase")).toString())
        .value(QLatin1String("body")).toString();
}

QString LearnVM::phaseMind() const
{
    return m_atlas->phase(today().value(QLatin1String("phase")).toString())
        .value(QLatin1String("mind")).toString();
}

QString LearnVM::modelNote() const
{
    if (!forYouShown())
        return {};
    const Analysis &a = m_service->analysis();
    return QStringLiteral("Your cycle day %1 is shown as day %2 of the atlas’s 28-day model. That "
                          "model is a teaching convention: real cycles of 24–38 days are usual, "
                          "and ovulation moves.").arg(a.cycleDay).arg(a.atlasDay);
}

QVariantList LearnVM::dayFacts() const
{
    QVariantList out;
    const QJsonObject d = today();
    if (d.isEmpty())
        return out;
    const auto fact = [&out](const QString &label, const QString &value, const char *field) {
        out.append(QVariantMap{
            {QStringLiteral("label"), label}, {QStringLiteral("value"), value},
            {QStringLiteral("badge"),
             provenanceLabel(AtlasLibrary::dayFieldProvenance(QLatin1String(field)))}});
    };
    fact(QStringLiteral("Cervical mucus"),
         d.value(QLatin1String("cervical_mucus")).toString(), "cervical_mucus");
    fact(QStringLiteral("Uterus lining"),
         QStringLiteral("about %1 mm").arg(d.value(QLatin1String("endometrium_mm")).toDouble()),
         "endometrium_mm");
    fact(QStringLiteral("Waking temperature"),
         QStringLiteral("about %1 °C").arg(d.value(QLatin1String("waking_temp_c")).toDouble(), 0, 'f', 1),
         "waking_temp_c");
    const QJsonObject h = d.value(QLatin1String("hormones_pct_of_own_peak")).toObject();
    fact(QStringLiteral("Hormones, each against its own peak"),
         QStringLiteral("Estradiol %1% · LH %2% · FSH %3% · Progesterone %4%")
             .arg(qRound(h.value(QLatin1String("estradiol")).toDouble()))
             .arg(qRound(h.value(QLatin1String("lh")).toDouble()))
             .arg(qRound(h.value(QLatin1String("fsh")).toDouble()))
             .arg(qRound(h.value(QLatin1String("progesterone")).toDouble())),
         "hormones_pct_of_own_peak");
    return out;
}

QVariantList LearnVM::sections() const { return AtlasLibrary::sections(); }

void LearnVM::setQuery(const QString &query)
{
    if (m_query == query)
        return;
    m_query = query;
    emit queryChanged();
}

QVariantList LearnVM::glossary() const { return m_atlas->searchGlossary(m_query); }
QString LearnVM::sources() const { return m_atlas->sourcesMarkdown(); }
QVariantList LearnVM::sectionRows(const QString &id) const { return m_atlas->sectionRows(id); }
QString LearnVM::define(const QString &term) const { return m_atlas->definition(term); }

} // namespace cadence

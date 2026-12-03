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

int LearnVM::atlasDay() const { return forYouShown() ? m_service->analysis().atlasDay : 0; }

double LearnVM::liningMm() const { return today().value(QLatin1String("endometrium_mm")).toDouble(); }

QString LearnVM::ovaryCaption() const
{
    const int d = atlasDay();
    if (d == 0)
        return {};
    if (d <= 4)
        return QStringLiteral("Ovary: resting follicles. A new group is being recruited.");
    if (d <= 13)
        return QStringLiteral("Ovary: the dominant follicle is growing, about %1 mm.")
            .arg(qRound((9 + (d - 4) * 2.1) * 0.8));
    if (d == 14)
        return QStringLiteral("Ovary: ovulation. The follicle opens and the egg is released.");
    if (d <= 25)
        return d > 22 ? QStringLiteral("Ovary: the corpus luteum makes progesterone and is starting to fade.")
                      : QStringLiteral("Ovary: the corpus luteum makes progesterone.");
    return QStringLiteral("Ovary: the corpus luteum has faded. Hormones fall and the period starts.");
}

QString LearnVM::liningCaption() const
{
    const int d = atlasDay();
    if (d == 0)
        return {};
    const QString mm = QString::number(liningMm(), 'f', 1);
    if (d <= 5)
        return QStringLiteral("Uterus lining: shedding, about %1 mm.").arg(mm);
    if (d <= 15)
        return QStringLiteral("Uterus lining: rebuilding, about %1 mm, with straight glands.").arg(mm);
    return QStringLiteral("Uterus lining: about %1 mm, with coiled glands that secrete.").arg(mm);
}

QString LearnVM::mucusCaption() const
{
    const int d = atlasDay();
    if (d == 0)
        return {};
    return d >= 10 && d <= 15
        ? QStringLiteral("Cervical mucus: open channels that sperm can swim through.")
        : QStringLiteral("Cervical mucus: a dense mesh that sperm cannot get through.");
}

QVariantMap LearnVM::hormoneSeries() const
{
    QVariantMap out;
    for (const char *name : {"estradiol", "lh", "fsh", "progesterone"})
        out.insert(QLatin1String(name), m_atlas->series(QLatin1String(name)));
    return out;
}

QString LearnVM::hormoneCaption() const
{
    const QJsonObject h = today().value(QLatin1String("hormones_pct_of_own_peak")).toObject();
    if (h.isEmpty())
        return {};
    return QStringLiteral("Around day %1 of the model: estradiol %2%, LH %3%, FSH %4%, "
                          "progesterone %5% — each against its own peak. These are shapes, "
                          "not blood levels, and the four are not on one scale.")
        .arg(atlasDay())
        .arg(qRound(h.value(QLatin1String("estradiol")).toDouble()))
        .arg(qRound(h.value(QLatin1String("lh")).toDouble()))
        .arg(qRound(h.value(QLatin1String("fsh")).toDouble()))
        .arg(qRound(h.value(QLatin1String("progesterone")).toDouble()));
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

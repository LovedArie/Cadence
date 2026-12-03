#include "InsightsVM.h"

#include "Words.h"
#include "core/Rules.h"
#include "services/JsonCodec.h"

#include <algorithm>

namespace cadence {

using namespace words;

InsightsVM::InsightsVM(CycleService *service, QObject *parent)
    : QObject(parent), m_service(service)
{
    connect(service, &CycleService::changed, this, &InsightsVM::changed);
}

bool InsightsVM::hasData() const { return !a().empty; }

QString InsightsVM::learningText() const
{
    switch (a().learning) {
    case Learning::Learning:
        return QStringLiteral("Still learning: with fewer than 3 cycles, the range leans on what "
                              "is typical for most people.");
    case Learning::GettingThere:
        return QStringLiteral("Getting there: %1 of your cycles are in. The range tightens as "
                              "you log more.").arg(a().stats.n);
    case Learning::Learned:
        return QStringLiteral("Learned from your last %1 cycles. Recent ones count more.")
            .arg(a().stats.n);
    }
    return {};
}

QVariantList InsightsVM::facts() const
{
    const auto fact = [](const QString &label, const QString &value, const QString &detail) {
        return QVariantMap{{QStringLiteral("label"), label}, {QStringLiteral("value"), value},
                           {QStringLiteral("detail"), detail}};
    };
    QVariantList out;
    out.append(fact(QStringLiteral("Your usual cycle"),
                    QStringLiteral("%1 days").arg(a().stats.mean, 0, 'f', 1),
                    QStringLiteral("Weighted mean; the newest cycle counts most.")));
    out.append(fact(QStringLiteral("How much it moves"),
                    QStringLiteral("± %1 days").arg(a().stats.sd, 0, 'f', 1),
                    QStringLiteral("The shown range covers about 8 in 10 starts.")));
    if (m_service->log().setup.mode != Mode::Hbc) {
        out.append(fact(QStringLiteral("Ovulation to period"),
                        QStringLiteral("%1 days").arg(a().luteal, 0, 'f', 1),
                        a().lutealCount == 0
                            ? QStringLiteral("Typical value (Bull 2019). Temperature or ovulation "
                                             "tests teach Cadence yours.")
                            : QStringLiteral("Learned from %1 with a confirmed ovulation.")
                                  .arg(a().lutealCount == 1 ? QStringLiteral("1 cycle")
                                                            : QStringLiteral("%1 cycles").arg(a().lutealCount))));
    }
    out.append(fact(QStringLiteral("Your usual period"), days(a().periodLength),
                    QStringLiteral("From your last %1 periods.").arg(rules::kPeriodWindow)));
    return out;
}

QVariantList InsightsVM::usedCycles() const
{
    QVariantList out;
    for (const UsedCycle &u : a().used)
        out.append(QVariantMap{{QStringLiteral("startText"), shortDate(u.start)},
                               {QStringLiteral("length"), u.length},
                               {QStringLiteral("weight"), qRound(u.weight * 100)}});
    return out;
}

QString InsightsVM::trackSummary() const
{
    if (a().track.empty())
        return QStringLiteral("Cadence checks its own past predictions once you have 4 completed "
                              "cycles.");
    const auto hits = std::count_if(a().track.begin(), a().track.end(),
                                    [](const TrackRow &r) { return r.hit; });
    return QStringLiteral("%1 of your last %2 periods started inside the range Cadence would "
                          "have shown.").arg(hits).arg(a().track.size());
}

QVariantList InsightsVM::trackRows() const
{
    QVariantList out;
    for (auto it = a().track.rbegin(); it != a().track.rend(); ++it)
        out.append(QVariantMap{
            {QStringLiteral("startText"), shortDate(it->start)},
            {QStringLiteral("length"), it->length},
            {QStringLiteral("rangeText"), QStringLiteral("%1–%2").arg(it->lo).arg(it->hi)},
            {QStringLiteral("hit"), it->hit}});
    return out;
}

QVariantList InsightsVM::patterns() const
{
    QVariantList out;
    for (const Pattern &p : a().patterns.list)
        out.append(QVariantMap{{QStringLiteral("label"), text(p.label)},
                               {QStringLiteral("words"), text(p.words)},
                               {QStringLiteral("cycles"), p.cycles},
                               {QStringLiteral("of"), p.of}});
    return out;
}

QVariantList InsightsVM::cycles() const
{
    QVariantList out;
    const bool hbc = m_service->log().setup.mode == Mode::Hbc;
    for (auto it = a().cycles.rbegin(); it != a().cycles.rend(); ++it) {
        const Cycle &c = *it;
        QString marker;
        if (!hbc && c.ovulation) {
            const QString how = c.ovulation->marker == Marker::Temperature
                                    ? QStringLiteral("temperature shift")
                                    : c.ovulation->marker == Marker::Lh
                                          ? QStringLiteral("ovulation test")
                                          : QStringLiteral("mucus, possible");
            marker = QStringLiteral("Ovulation around day %1 (%2)").arg(c.ovulation->day).arg(how);
        }
        out.append(QVariantMap{
            {QStringLiteral("startKey"), toKey(c.start)},
            {QStringLiteral("startText"), shortDate(c.start)},
            {QStringLiteral("lengthText"), c.length ? days(*c.length)
                                                    : QStringLiteral("In progress")},
            {QStringLiteral("periodText"), c.period.isVirtual
                                               ? QStringLiteral("From your set-up answer")
                                               : QStringLiteral("Period %1").arg(days(c.period.length))},
            {QStringLiteral("markerText"), marker},
            {QStringLiteral("open"), !c.length.has_value()},
            {QStringLiteral("suspect"), c.suspect},
            {QStringLiteral("missed"), c.missed},
            {QStringLiteral("excluded"), m_service->log().excluded.count(c.start) > 0}});
    }
    return out;
}

bool InsightsVM::chanceShown() const { return !a().empty && a().fertility.has_value(); }

void InsightsVM::setNextCycle(bool next)
{
    if (m_nextCycle == next)
        return;
    m_nextCycle = next;
    emit changed();
}

QVariantList InsightsVM::chanceDays() const
{
    QVariantList out;
    const auto series = chanceSeries(m_service->log(), a(),
                                     m_nextCycle ? WhichCycle::Next : WhichCycle::This);
    for (const ChanceDay &d : series)
        out.append(QVariantMap{
            {QStringLiteral("dateText"), weekdayDate(d.date)},
            {QStringLiteral("cycleDay"), d.cycleDay},
            {QStringLiteral("fertileDay"), percent(d.chance.window)},
            {QStringLiteral("pregnancy"), percent(d.chance.pregnancy)},
            {QStringLiteral("bar"), std::clamp(d.chance.pregnancy / rules::kConceptionByDaysBefore[0],
                                               0.0, 1.0)},
            {QStringLiteral("today"), d.date == m_service->today()}});
    return out;
}

void InsightsVM::setExcluded(const QString &startKey, bool excluded)
{
    Date d;
    if (Date::fromKey(startKey.toStdString(), d))
        m_service->setExcluded(d, excluded);
}

void InsightsVM::answerGap(const QString &startKey, const QString &answer)
{
    Date d;
    if (!Date::fromKey(startKey.toStdString(), d))
        return;
    m_service->answerGap(d, answer == QLatin1String("real") ? GapAnswer::Real
                            : answer == QLatin1String("miss") ? GapAnswer::Missed
                                                              : GapAnswer::None);
}

} // namespace cadence

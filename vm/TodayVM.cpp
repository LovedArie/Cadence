#include "TodayVM.h"

#include "Words.h"
#include "core/Rules.h"
#include "services/JsonCodec.h"

#include <algorithm>

namespace cadence {

using namespace words;

TodayVM::TodayVM(CycleService *service, const AtlasLibrary *atlas, QObject *parent)
    : QObject(parent), m_service(service), m_atlas(atlas)
{
    connect(service, &CycleService::changed, this, &TodayVM::changed);
}

bool TodayVM::needsSetup() const
{
    return !m_service->log().setup.done && m_service->log().days().empty();
}

bool TodayVM::empty() const { return a().empty; }
QString TodayVM::dateText() const { return weekdayDate(m_service->today()); }
QString TodayVM::todayKey() const { return toKey(m_service->today()); }
bool TodayVM::birthControl() const { return m_service->log().setup.mode == Mode::Hbc; }
int TodayVM::cycleDay() const { return a().cycleDay; }
QString TodayVM::phaseKey() const { return a().empty ? QString() : words::phaseKey(a().phase); }
QString TodayVM::phaseLabel() const { return a().empty ? QString() : words::phaseLabel(a().phase); }
bool TodayVM::predictionsOn() const { return m_service->log().settings.showPredictions; }
bool TodayVM::late() const { return !a().empty && a().late; }

QString TodayVM::lateText() const
{
    if (!late())
        return {};
    const int over = m_service->today() - a().next.hi;
    return QStringLiteral("Your period is %1 past the range Cadence expected. Stress, illness and "
                          "travel can move ovulation, and that moves the period. If pregnancy is "
                          "possible, a home test can tell you more.").arg(days(over));
}

QString TodayVM::nextTitle() const
{
    if (a().empty)
        return {};
    if (late())
        return QStringLiteral("Period: later than your usual range");
    const QString what = birthControl() ? QStringLiteral("Next bleed") : QStringLiteral("Next period");
    return QStringLiteral("%1 likely %2").arg(what, range(a().next.lo, a().next.hi));
}

QString TodayVM::nextDetail() const
{
    if (a().empty || late())
        return {};
    QString how;
    if (a().method == Method::Temperature) {
        how = QStringLiteral("narrowed by your temperature shift");
    } else if (a().method == Method::Lh) {
        how = QStringLiteral("narrowed by your positive ovulation test");
    } else if (a().stats.n == 0) {
        how = QStringLiteral("still learning — log your periods");
    } else {
        how = QStringLiteral("learned from %1 %2").arg(a().stats.n)
                  .arg(a().stats.n == 1 ? QStringLiteral("cycle") : QStringLiteral("cycles"));
        if (!a().track.empty()) {
            const auto hits = std::count_if(a().track.begin(), a().track.end(),
                                            [](const TrackRow &r) { return r.hit; });
            how += QStringLiteral(" · %1 of last %2 inside the range").arg(hits).arg(a().track.size());
        }
    }
    return QStringLiteral("Most likely %1 · %2").arg(weekdayDate(a().next.mostLikely), how);
}

QVariantList TodayVM::ringDays() const
{
    QVariantList out;
    if (a().empty)
        return out;
    const Date today = m_service->today();
    const Date start = a().currentCycle().start;
    const int span = a().late ? a().cycleDay : a().next.hi - start;
    const int count = std::max({a().cycleDay, span, 21});
    const bool predict = predictionsOn();
    for (int i = 0; i < count; ++i) {
        const Date day = start + i;
        const DayRecord *r = m_service->log().find(day);
        QString kind = QStringLiteral("none");
        if (r && isBleeding(r->flow) && day <= today)
            kind = QStringLiteral("bleed");
        else if (r && r->flow == Flow::Spotting)
            kind = QStringLiteral("spot");
        else if (predict && !a().late && day >= a().next.lo && day <= a().next.hi)
            kind = QStringLiteral("range");
        else if (a().fertility && day >= a().fertileFrom && day <= a().fertileTo)
            kind = QStringLiteral("fertile");
        out.append(QVariantMap{{QStringLiteral("kind"), kind},
                               {QStringLiteral("today"), i == a().cycleDay - 1}});
    }
    return out;
}

int TodayVM::ovulationIndex() const
{
    return (!a().empty && a().fertility) ? a().ovulation.mid - 1 : -1;
}

bool TodayVM::ovulationConfirmed() const
{
    return !a().empty && (a().method == Method::Temperature || a().method == Method::Lh);
}

int TodayVM::todayFlow() const
{
    return static_cast<int>(m_service->log().at(m_service->today()).flow);
}

bool TodayVM::todaySoak() const { return m_service->log().at(m_service->today()).soak; }

bool TodayVM::todayHasMore() const
{
    DayRecord r = m_service->log().at(m_service->today());
    r.flow = Flow::None;
    r.soak = false;
    return !r.isEmpty();
}

void TodayVM::setTodayFlow(int flow)
{
    DayRecord r = m_service->log().at(m_service->today());
    r.flow = static_cast<Flow>(std::clamp(flow, 0, 4));
    if (r.flow != Flow::Heavy)
        r.soak = false;
    if (!isBleeding(r.flow))
        r.startsPeriod = StartAnswer::Unanswered;
    m_service->upsertDay(m_service->today(), r);
}

void TodayVM::setTodaySoak(bool soak)
{
    DayRecord r = m_service->log().at(m_service->today());
    r.soak = soak;
    m_service->upsertDay(m_service->today(), r);
}

bool TodayVM::hasPending() const { return !a().pending.empty(); }

QString TodayVM::pendingText() const
{
    if (!hasPending())
        return {};
    const Date day = a().pending.back();
    Date lastStart = day;
    for (const Cycle &c : a().cycles) {
        if (c.start < day)
            lastStart = c.start;
    }
    return QStringLiteral("You logged bleeding on %1, only %2 after your last period started. "
                          "Cadence won’t guess.").arg(weekdayDate(day), days(day - lastStart));
}

void TodayVM::answerPending(bool newPeriod)
{
    if (!hasPending())
        return;
    const Date day = a().pending.back();
    DayRecord r = m_service->log().at(day);
    r.startsPeriod = newPeriod ? StartAnswer::NewPeriod : StartAnswer::BetweenPeriods;
    m_service->upsertDay(day, r);
}

const Cycle *TodayVM::gapCycle() const
{
    const Cycle *found = nullptr;
    for (const Cycle &c : a().cycles) {
        if (c.suspect && !c.missed)
            found = &c;
    }
    return found;
}

bool TodayVM::hasGapQuestion() const { return gapCycle() != nullptr; }

QString TodayVM::gapText() const
{
    const Cycle *c = gapCycle();
    if (!c)
        return {};
    return QStringLiteral("The cycle that started %1 looks %2 long — much longer than your "
                          "others. Cadence is leaving it out of your predictions for now.")
        .arg(shortDate(c->start), days(*c->length));
}

void TodayVM::answerGap(const QString &answer)
{
    const Cycle *c = gapCycle();
    if (!c)
        return;
    m_service->answerGap(c->start, answer == QLatin1String("real") ? GapAnswer::Real
                                                                   : GapAnswer::Missed);
}

QStringList TodayVM::headsUps() const
{
    QStringList out;
    if (!m_service->log().settings.headsUps)
        return out;
    for (const Pattern &p : a().headsUps)
        out.append(QStringLiteral("%1 — %2 of your last %3 cycles, %4")
                       .arg(text(p.label)).arg(p.cycles).arg(p.of).arg(text(p.words)));
    return out;
}

bool TodayVM::bodyShown() const
{
    return !a().empty && a().phase != Phase::OnBirthControl && a().phase != Phase::WithdrawalBleed;
}

QString TodayVM::atlasNote() const
{
    return bodyShown() ? m_atlas->day(a().atlasDay).value(QLatin1String("note")).toString()
                       : QString();
}

QString TodayVM::bodyText() const
{
    if (!bodyShown())
        return {};
    const QString key = m_atlas->day(a().atlasDay).value(QLatin1String("phase")).toString();
    const QString body = m_atlas->phase(key).value(QLatin1String("body")).toString();
    const int stop = body.indexOf(QLatin1String(". "));
    return stop < 0 ? body : body.left(stop + 1); // the first sentence
}

QString TodayVM::mucusText() const
{
    return bodyShown() ? m_atlas->day(a().atlasDay).value(QLatin1String("cervical_mucus")).toString()
                       : QString();
}

QString TodayVM::becauseText() const
{
    if (!bodyShown())
        return {};
    const Date today = m_service->today();
    const DayRecord now = m_service->log().at(today);
    std::vector<std::string> recent;
    for (Date d = today - 2; d <= today; d += 1) {
        const DayRecord r = m_service->log().at(d);
        recent.insert(recent.end(), r.pain.begin(), r.pain.end());
        recent.insert(recent.end(), r.body.begin(), r.body.end());
    }
    const auto logged = [&recent](const char *sign) {
        return std::find(recent.begin(), recent.end(), sign) != recent.end();
    };
    if (logged("cramps"))
        return QStringLiteral("Because you logged cramps: prostaglandins make the uterus contract "
                              "to shed its lining — that is what cramps are.");
    if (logged("tender") || logged("bloating"))
        return QStringLiteral("Because you logged %1: progesterone is high in the luteal phase, "
                              "and fluid retention and breast tenderness are common.")
            .arg(logged("tender") ? QStringLiteral("tender breasts") : QStringLiteral("bloating"));
    if (now.mucus == Mucus::EggWhite || now.mucus == Mucus::Watery)
        return QStringLiteral("Because you logged %1 mucus: this kind lets sperm through, and it "
                              "shows up before ovulation.")
            .arg(now.mucus == Mucus::EggWhite ? QStringLiteral("egg-white") : QStringLiteral("watery"));
    if (now.temp)
        return QStringLiteral("Because you logged your temperature: it steps up about 0.3 °C after "
                              "ovulation, so it confirms ovulation afterwards.");
    return {};
}

QString TodayVM::atlasDayText() const
{
    if (!bodyShown())
        return {};
    return QStringLiteral("Your day %1 is shown as day %2 of the atlas’s 28-day model (the first "
                          "half stretched, the second half held).").arg(a().cycleDay).arg(a().atlasDay);
}

bool TodayVM::chanceShown() const { return !a().empty && a().fertility.has_value(); }

QString TodayVM::pregnancyText() const
{
    if (!chanceShown())
        return {};
    // After a confirmed ovulation the model says 0; no day has zero chance.
    return a().fertility->level == ChanceLevel::AfterOvulation ? percent(0)
                                                                : percent(a().fertility->pregnancy);
}

QString TodayVM::fertileDayText() const
{
    if (!chanceShown())
        return {};
    return a().fertility->level == ChanceLevel::AfterOvulation ? percent(0)
                                                                : percent(a().fertility->window);
}

QString TodayVM::chanceLevel() const
{
    if (!chanceShown())
        return {};
    switch (a().fertility->level) {
    case ChanceLevel::Lower: return QStringLiteral("Lower chance — not zero");
    case ChanceLevel::Medium: return QStringLiteral("Medium chance");
    case ChanceLevel::Higher: return QStringLiteral("Higher chance");
    case ChanceLevel::AfterOvulation: return QStringLiteral("Lower — after ovulation");
    }
    return {};
}

QString TodayVM::chanceNote() const
{
    if (!chanceShown())
        return {};
    const FertilityToday &f = *a().fertility;
    if (f.level == ChanceLevel::AfterOvulation)
        return QStringLiteral("Your temperature confirmed ovulation, so the chance is lower now — "
                              "not zero.");
    if (f.inWindow)
        return QStringLiteral("Today is inside your possible fertile days (%1).")
            .arg(range(a().fertileFrom, a().fertileTo));
    return QStringLiteral("Your possible fertile days this cycle: %1.")
        .arg(range(a().fertileFrom, a().fertileTo));
}

double TodayVM::chanceBar() const
{
    if (!chanceShown() || a().fertility->level == ChanceLevel::AfterOvulation)
        return 0.02;
    return std::clamp(a().fertility->pregnancy / rules::kConceptionByDaysBefore[0], 0.02, 1.0);
}

QVariantList TodayVM::flags() const
{
    QVariantList out;
    for (const HealthFlag &f : a().flags)
        out.append(QVariantMap{{QStringLiteral("id"), text(f.id)},
                               {QStringLiteral("title"), text(f.title)},
                               {QStringLiteral("saw"), text(f.saw)},
                               {QStringLiteral("why"), text(f.why)},
                               {QStringLiteral("source"), text(f.source)}});
    return out;
}

QString TodayVM::storageNotice() const { return m_service->storageNotice(); }

void TodayVM::hideFlag(const QString &id) { m_service->hideFlag(id); }

} // namespace cadence

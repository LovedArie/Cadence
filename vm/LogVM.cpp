#include "LogVM.h"

#include "Words.h"
#include "core/Rules.h"
#include "services/JsonCodec.h"

#include <QLocale>

#include <algorithm>

namespace cadence {

namespace {

template <std::size_t N>
QVariantList options(const SignInfo (&signs)[N])
{
    QVariantList out;
    for (const SignInfo &s : signs)
        out.append(QVariantMap{{QStringLiteral("id"), QLatin1String(s.id)},
                               {QStringLiteral("label"), QLatin1String(s.label)}});
    return out;
}

void toggle(std::vector<std::string> &list, const std::string &id)
{
    const auto it = std::find(list.begin(), list.end(), id);
    if (it == list.end())
        list.push_back(id);
    else
        list.erase(it);
}

} // namespace

LogVM::LogVM(CycleService *service, QObject *parent)
    : QObject(parent), m_service(service), m_date(service->today())
{
    connect(service, &CycleService::changed, this, &LogVM::changed);
}

DayRecord LogVM::record() const { return m_service->log().at(m_date); }
void LogVM::store(const DayRecord &r) { m_service->upsertDay(m_date, r); }

void LogVM::open(const QString &dateKey)
{
    Date d;
    if (!Date::fromKey(dateKey.toStdString(), d))
        return;
    m_date = d;
    m_tempError.clear();
    emit changed();
}

QString LogVM::dateKey() const { return toKey(m_date); }

QString LogVM::dateText() const
{
    return QLocale().toString(toQDate(m_date), QStringLiteral("dddd, MMMM d"));
}

bool LogVM::isFuture() const { return m_date > m_service->today(); }
int LogVM::flow() const { return static_cast<int>(record().flow); }
bool LogVM::soak() const { return record().soak; }

bool LogVM::askStart() const
{
    if (record().startsPeriod != StartAnswer::Unanswered)
        return true; // keep the answer visible so she can change it
    const auto &pending = m_service->analysis().pending;
    return std::find(pending.begin(), pending.end(), m_date) != pending.end();
}

int LogVM::startAnswer() const { return static_cast<int>(record().startsPeriod); }

QStringList LogVM::signs() const
{
    QStringList out;
    for (const std::string &s : record().signs())
        out << QString::fromStdString(s);
    return out;
}

int LogVM::mucus() const { return static_cast<int>(record().mucus); }

QString LogVM::tempText() const
{
    const DayRecord r = record();
    return r.temp ? QString::number(*r.temp, 'f', 2) : QString();
}

bool LogVM::tempOff() const { return record().tempOff; }
int LogVM::lh() const { return static_cast<int>(record().lh); }
bool LogVM::sex() const { return record().sex; }
QString LogVM::note() const { return QString::fromStdString(record().note); }
bool LogVM::isPrivate() const { return record().isPrivate; }
bool LogVM::markersShown() const { return m_service->log().setup.mode != Mode::Hbc; }

QString LogVM::chanceText() const
{
    const auto c = chanceOnDate(m_service->log(), m_service->analysis(), m_date);
    if (!c)
        return {};
    return QStringLiteral("Fertile-day chance %1 · pregnancy chance %2. Estimate. Not birth control.")
        .arg(words::percent(c->window), words::percent(c->pregnancy));
}

QVariantList LogVM::painOptions() const { return options(kPainSigns); }
QVariantList LogVM::bodyOptions() const { return options(kBodySigns); }
QVariantList LogVM::feelOptions() const { return options(kFeelSigns); }

void LogVM::setFlow(int flow)
{
    DayRecord r = record();
    r.flow = static_cast<Flow>(std::clamp(flow, 0, 4));
    if (r.flow != Flow::Heavy)
        r.soak = false;
    if (!isBleeding(r.flow))
        r.startsPeriod = StartAnswer::Unanswered;
    store(r);
}

void LogVM::setSoak(bool soak)
{
    DayRecord r = record();
    r.soak = soak;
    store(r);
}

void LogVM::setStartAnswer(int answer)
{
    DayRecord r = record();
    r.startsPeriod = static_cast<StartAnswer>(std::clamp(answer, 0, 2));
    store(r);
}

void LogVM::toggleSign(const QString &category, const QString &id)
{
    DayRecord r = record();
    if (category == QLatin1String("pain"))
        toggle(r.pain, id.toStdString());
    else if (category == QLatin1String("body"))
        toggle(r.body, id.toStdString());
    else if (category == QLatin1String("feel"))
        toggle(r.feel, id.toStdString());
    store(r);
}

void LogVM::setMucus(int mucus)
{
    DayRecord r = record();
    r.mucus = static_cast<Mucus>(std::clamp(mucus, 0, 5));
    store(r);
}

bool LogVM::setTemp(const QString &text)
{
    DayRecord r = record();
    QString t = text.trimmed();
    t.replace(QLatin1Char(','), QLatin1Char('.')); // 36,5 is how many people type it
    if (t.isEmpty()) {
        r.temp.reset();
        r.tempOff = false;
        m_tempError.clear();
        store(r);
        return true;
    }
    bool ok = false;
    const double value = t.toDouble(&ok);
    if (!ok || value < rules::kTempMin || value > rules::kTempMax) {
        m_tempError = QStringLiteral("That looks like a typo. Waking temperatures are between "
                                     "35.00 and 38.50 °C.");
        emit changed();
        return false;
    }
    m_tempError.clear();
    r.temp = value;
    store(r);
    return true;
}

void LogVM::setTempOff(bool off)
{
    DayRecord r = record();
    r.tempOff = off;
    store(r);
}

void LogVM::setLh(int lh)
{
    DayRecord r = record();
    r.lh = static_cast<LhTest>(std::clamp(lh, 0, 2));
    store(r);
}

void LogVM::setSex(bool sex)
{
    DayRecord r = record();
    r.sex = sex;
    store(r);
}

void LogVM::setNote(const QString &note)
{
    DayRecord r = record();
    if (QString::fromStdString(r.note) == note)
        return;
    r.note = note.toStdString();
    store(r);
}

void LogVM::setPrivate(bool isPrivate)
{
    DayRecord r = record();
    r.isPrivate = isPrivate;
    store(r);
}

void LogVM::clearDay()
{
    m_tempError.clear();
    store(DayRecord{});
}

} // namespace cadence

#include "JsonCodec.h"

#include <QJsonArray>

namespace cadence {

namespace {

const QDate kEpoch(1970, 1, 1);

QString flowName(Flow f)
{
    switch (f) {
    case Flow::Spotting: return QStringLiteral("spot");
    case Flow::Light: return QStringLiteral("light");
    case Flow::Medium: return QStringLiteral("med");
    case Flow::Heavy: return QStringLiteral("heavy");
    case Flow::None: break;
    }
    return {};
}

Flow flowFrom(const QString &s)
{
    if (s == QLatin1String("spot")) return Flow::Spotting;
    if (s == QLatin1String("light")) return Flow::Light;
    if (s == QLatin1String("med")) return Flow::Medium;
    if (s == QLatin1String("heavy")) return Flow::Heavy;
    return Flow::None;
}

QString mucusName(Mucus m)
{
    switch (m) {
    case Mucus::Dry: return QStringLiteral("dry");
    case Mucus::Sticky: return QStringLiteral("sticky");
    case Mucus::Creamy: return QStringLiteral("creamy");
    case Mucus::Watery: return QStringLiteral("watery");
    case Mucus::EggWhite: return QStringLiteral("eggwhite");
    case Mucus::None: break;
    }
    return {};
}

Mucus mucusFrom(const QString &s)
{
    if (s == QLatin1String("dry")) return Mucus::Dry;
    if (s == QLatin1String("sticky")) return Mucus::Sticky;
    if (s == QLatin1String("creamy")) return Mucus::Creamy;
    if (s == QLatin1String("watery")) return Mucus::Watery;
    if (s == QLatin1String("eggwhite")) return Mucus::EggWhite;
    return Mucus::None;
}

QJsonArray toArray(const std::vector<std::string> &list)
{
    QJsonArray out;
    for (const std::string &s : list)
        out.append(QString::fromStdString(s));
    return out;
}

std::vector<std::string> toList(const QJsonValue &value)
{
    std::vector<std::string> out;
    const QJsonArray array = value.toArray();
    for (const QJsonValue &v : array) {
        if (v.isString())
            out.push_back(v.toString().toStdString());
    }
    return out;
}

bool parseKey(const QString &key, Date &out)
{
    return Date::fromKey(key.toStdString(), out);
}

} // namespace

Date toDate(const QDate &date)
{
    return Date(static_cast<int>(kEpoch.daysTo(date)));
}

QDate toQDate(Date date)
{
    return kEpoch.addDays(date.days());
}

QString toKey(Date date)
{
    return QString::fromStdString(date.key());
}

namespace JsonCodec {

QJsonObject dayToJson(const DayRecord &r)
{
    QJsonObject o;
    if (r.flow != Flow::None) o[QStringLiteral("flow")] = flowName(r.flow);
    if (r.soak) o[QStringLiteral("soak")] = true;
    if (r.startsPeriod != StartAnswer::Unanswered)
        o[QStringLiteral("startsPeriod")] = r.startsPeriod == StartAnswer::NewPeriod;
    if (!r.pain.empty()) o[QStringLiteral("pain")] = toArray(r.pain);
    if (!r.feel.empty()) o[QStringLiteral("feel")] = toArray(r.feel);
    if (!r.body.empty()) o[QStringLiteral("body")] = toArray(r.body);
    if (r.mucus != Mucus::None) o[QStringLiteral("mucus")] = mucusName(r.mucus);
    if (r.temp) o[QStringLiteral("temp")] = *r.temp;
    if (r.tempOff) o[QStringLiteral("tempOff")] = true;
    if (r.lh != LhTest::None)
        o[QStringLiteral("lh")] = r.lh == LhTest::Positive ? QStringLiteral("pos")
                                                          : QStringLiteral("neg");
    if (r.sex) o[QStringLiteral("sex")] = true;
    if (!r.note.empty()) o[QStringLiteral("note")] = QString::fromStdString(r.note);
    if (!r.tags.empty()) o[QStringLiteral("tags")] = toArray(r.tags);
    if (r.isPrivate) o[QStringLiteral("private")] = true;
    return o;
}

DayRecord dayFromJson(const QJsonObject &o)
{
    DayRecord r;
    r.flow = flowFrom(o.value(QLatin1String("flow")).toString());
    r.soak = o.value(QLatin1String("soak")).toBool();
    // `sp` is the prototype's name for the same answer.
    const QJsonValue answer = o.contains(QLatin1String("startsPeriod"))
                                  ? o.value(QLatin1String("startsPeriod"))
                                  : o.value(QLatin1String("sp"));
    if (answer.isBool())
        r.startsPeriod = answer.toBool() ? StartAnswer::NewPeriod : StartAnswer::BetweenPeriods;
    r.pain = toList(o.value(QLatin1String("pain")));
    r.feel = toList(o.value(QLatin1String("feel")));
    r.body = toList(o.value(QLatin1String("body")));
    r.mucus = mucusFrom(o.value(QLatin1String("mucus")).toString());
    if (o.value(QLatin1String("temp")).isDouble())
        r.temp = o.value(QLatin1String("temp")).toDouble();
    r.tempOff = o.value(QLatin1String("tempOff")).toBool();
    const QString lh = o.value(QLatin1String("lh")).toString();
    if (lh == QLatin1String("pos")) r.lh = LhTest::Positive;
    else if (lh == QLatin1String("neg")) r.lh = LhTest::Negative;
    r.sex = o.value(QLatin1String("sex")).toBool();
    r.note = o.value(QLatin1String("note")).toString().toStdString();
    r.tags = toList(o.value(QLatin1String("tags")));
    r.isPrivate = o.value(QLatin1String("private")).toBool();
    return r;
}

QJsonObject toJson(const CycleLog &log)
{
    QJsonObject root;
    root[QStringLiteral("schema")] = kSchemaVersion;

    QJsonObject setup;
    setup[QStringLiteral("done")] = log.setup.done;
    setup[QStringLiteral("name")] = QString::fromStdString(log.setup.name);
    setup[QStringLiteral("lastStart")] = log.setup.lastStart
                                             ? QJsonValue(toKey(*log.setup.lastStart))
                                             : QJsonValue();
    setup[QStringLiteral("periodLen")] = log.setup.periodLength > 0
                                             ? QJsonValue(log.setup.periodLength) : QJsonValue();
    setup[QStringLiteral("cycleLen")] = log.setup.cycleLength > 0
                                            ? QJsonValue(log.setup.cycleLength) : QJsonValue();
    setup[QStringLiteral("mode")] = log.setup.mode == Mode::Hbc ? QStringLiteral("hbc")
                                                                 : QStringLiteral("track");
    root[QStringLiteral("setup")] = setup;

    QJsonObject days;
    for (const auto &[date, record] : log.days())
        days[toKey(date)] = dayToJson(record);
    root[QStringLiteral("days")] = days;

    QJsonArray excluded;
    for (Date d : log.excluded)
        excluded.append(toKey(d));
    root[QStringLiteral("excluded")] = excluded;

    QJsonObject answers;
    for (const auto &[date, answer] : log.gapAnswers) {
        if (answer != GapAnswer::None)
            answers[toKey(date)] = answer == GapAnswer::Real ? QStringLiteral("real")
                                                            : QStringLiteral("miss");
    }
    root[QStringLiteral("answers")] = answers;

    QJsonObject hidden;
    for (const auto &[id, until] : log.hiddenFlags)
        hidden[QString::fromStdString(id)] = toKey(until);
    root[QStringLiteral("hidden")] = hidden;

    QJsonObject settings;
    settings[QStringLiteral("fert")] = log.settings.showFertility;
    settings[QStringLiteral("predict")] = log.settings.showPredictions;
    settings[QStringLiteral("headsups")] = log.settings.headsUps;
    const ReminderSettings &remind = log.settings.reminders;
    settings[QStringLiteral("remind")] = QJsonObject{
        {QStringLiteral("period"), remind.periodSoon},
        {QStringLiteral("before"), remind.daysBefore},
        {QStringLiteral("daily"), remind.dailyLog},
        {QStringLiteral("minute"), remind.dailyMinute},
        {QStringLiteral("discreet"), remind.discreet},
    };
    root[QStringLiteral("settings")] = settings;
    return root;
}

bool fromJson(const QJsonObject &root, CycleLog &log, QString *error)
{
    const auto fail = [error](const QString &why) {
        if (error)
            *error = why;
        return false;
    };
    if (!root.value(QLatin1String("days")).isObject())
        return fail(QStringLiteral("The file has no \"days\" section."));
    // `v` is the prototype's name for the schema version.
    const int schema = root.value(QLatin1String("schema"))
                           .toInt(root.value(QLatin1String("v")).toInt(1));
    if (schema > kSchemaVersion)
        return fail(QStringLiteral("The file was written by a newer Cadence (schema %1).")
                        .arg(schema));

    CycleLog out;
    const QJsonObject setup = root.value(QLatin1String("setup")).toObject();
    out.setup.done = setup.value(QLatin1String("done")).toBool();
    out.setup.name = setup.value(QLatin1String("name")).toString().toStdString();
    Date d;
    if (parseKey(setup.value(QLatin1String("lastStart")).toString(), d))
        out.setup.lastStart = d;
    out.setup.periodLength = setup.value(QLatin1String("periodLen")).toInt(0);
    out.setup.cycleLength = setup.value(QLatin1String("cycleLen")).toInt(0);
    out.setup.mode = setup.value(QLatin1String("mode")).toString() == QLatin1String("hbc")
                         ? Mode::Hbc : Mode::Track;

    const QJsonObject days = root.value(QLatin1String("days")).toObject();
    for (auto it = days.begin(); it != days.end(); ++it) {
        if (!parseKey(it.key(), d))
            return fail(QStringLiteral("\"%1\" is not a date.").arg(it.key()));
        out.upsert(d, dayFromJson(it.value().toObject()));
    }

    const QJsonArray excluded = root.value(QLatin1String("excluded")).toArray();
    for (const QJsonValue &v : excluded) {
        if (parseKey(v.toString(), d))
            out.excluded.insert(d);
    }
    const QJsonObject excl = root.value(QLatin1String("excl")).toObject(); // prototype
    for (auto it = excl.begin(); it != excl.end(); ++it) {
        if (it.value().toBool() && parseKey(it.key(), d))
            out.excluded.insert(d);
    }

    QJsonObject answers = root.value(QLatin1String("answers")).toObject();
    if (answers.isEmpty())
        answers = root.value(QLatin1String("gapAns")).toObject(); // prototype
    for (auto it = answers.begin(); it != answers.end(); ++it) {
        if (!parseKey(it.key(), d))
            continue;
        const QString a = it.value().toString();
        if (a == QLatin1String("real")) out.gapAnswers[d] = GapAnswer::Real;
        else if (a == QLatin1String("miss")) out.gapAnswers[d] = GapAnswer::Missed;
    }

    const QJsonObject hidden = root.value(QLatin1String("hidden")).toObject();
    for (auto it = hidden.begin(); it != hidden.end(); ++it) {
        if (parseKey(it.value().toString(), d))
            out.hiddenFlags[it.key().toStdString()] = d;
    }

    const QJsonObject settings = root.value(QLatin1String("settings")).toObject();
    out.settings.showFertility = settings.value(QLatin1String("fert")).toBool(true);
    out.settings.showPredictions = settings.value(QLatin1String("predict")).toBool(true);
    out.settings.headsUps = settings.value(QLatin1String("headsups")).toBool(true);
    // Absent in older files: every reminder off, discreet on.
    const QJsonObject remind = settings.value(QLatin1String("remind")).toObject();
    out.settings.reminders.periodSoon = remind.value(QLatin1String("period")).toBool(false);
    out.settings.reminders.daysBefore = remind.value(QLatin1String("before")).toInt(2);
    out.settings.reminders.dailyLog = remind.value(QLatin1String("daily")).toBool(false);
    out.settings.reminders.dailyMinute = remind.value(QLatin1String("minute")).toInt(20 * 60);
    out.settings.reminders.discreet = remind.value(QLatin1String("discreet")).toBool(true);

    log = std::move(out);
    return true;
}

CycleLog shifted(const CycleLog &log, int days)
{
    CycleLog out;
    out.setup = log.setup;
    if (out.setup.lastStart)
        out.setup.lastStart = *out.setup.lastStart + days;
    out.settings = log.settings;
    for (const auto &[date, record] : log.days())
        out.upsert(date + days, record);
    for (Date d : log.excluded)
        out.excluded.insert(d + days);
    for (const auto &[date, answer] : log.gapAnswers)
        out.gapAnswers[date + days] = answer;
    for (const auto &[id, until] : log.hiddenFlags)
        out.hiddenFlags[id] = until + days;
    return out;
}

} // namespace JsonCodec
} // namespace cadence

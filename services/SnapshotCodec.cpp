#include "SnapshotCodec.h"

#include "JsonCodec.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace cadence::SnapshotCodec {

namespace {

const char *const kPhases[] = {"menstrual", "follicular", "ovulatory", "luteal",
                               "withdrawal", "birth-control"};
const char *const kLh[] = {"", "negative", "positive"};
const char *const kMucus[] = {"", "dry", "sticky", "creamy", "watery", "egg-white"};

template <std::size_t N>
int indexOf(const char *const (&names)[N], const QString &name)
{
    for (std::size_t i = 0; i < N; ++i) {
        if (name == QLatin1String(names[i]))
            return static_cast<int>(i);
    }
    return -1;
}

bool date(const QJsonValue &v, Date &out)
{
    return v.isString() && Date::fromKey(v.toString().toStdString(), out);
}

QJsonArray range(const SharedRange &r) { return {toKey(r.lo), toKey(r.hi)}; }

bool range(const QJsonValue &v, SharedRange &out)
{
    const QJsonArray a = v.toArray();
    return a.size() == 2 && date(a[0], out.lo) && date(a[1], out.hi);
}

QJsonArray signs(const std::vector<SharedSigns> &days)
{
    QJsonArray out;
    for (const SharedSigns &d : days) {
        QJsonArray list;
        for (const std::string &s : d.signs)
            list.append(QString::fromStdString(s));
        out.append(QJsonObject{{QStringLiteral("day"), toKey(d.day)}, {QStringLiteral("signs"), list}});
    }
    return out;
}

bool signs(const QJsonValue &v, std::vector<SharedSigns> &out)
{
    for (const QJsonValue &item : v.toArray()) {
        SharedSigns d;
        if (!date(item[QLatin1String("day")], d.day))
            return false;
        for (const QJsonValue &s : item[QLatin1String("signs")].toArray())
            d.signs.push_back(s.toString().toStdString());
        out.push_back(std::move(d));
    }
    return true;
}

} // namespace

QByteArray toBytes(const SharedView &view)
{
    QJsonObject root;
    root[QStringLiteral("format")] = kFormat;
    root[QStringLiteral("name")] = QString::fromStdString(view.name);
    root[QStringLiteral("updated")] = toKey(view.updated);
    QJsonArray layers;
    for (const std::string &layer : view.layers)
        layers.append(QString::fromStdString(layer));
    root[QStringLiteral("layers")] = layers;

    if (view.periodDays) {
        QJsonArray days;
        for (Date d : *view.periodDays)
            days.append(toKey(d));
        root[QStringLiteral("periodDays")] = days;
    }
    if (view.late)
        root[QStringLiteral("late")] = true;
    if (view.next) {
        root[QStringLiteral("next")] =
            QJsonArray{toKey(view.next->lo), toKey(view.next->mostLikely), toKey(view.next->hi)};
        root[QStringLiteral("periodLength")] = view.periodLength;
    }
    if (!view.ahead.empty()) {
        QJsonArray ahead;
        for (const SharedRange &r : view.ahead)
            ahead.append(range(r));
        root[QStringLiteral("ahead")] = ahead;
    }
    if (view.phase)
        root[QStringLiteral("phase")] = QLatin1String(kPhases[static_cast<int>(*view.phase)]);
    if (view.cycleDay)
        root[QStringLiteral("cycleDay")] = *view.cycleDay;
    if (view.fertile)
        root[QStringLiteral("fertile")] = range(*view.fertile);
    if (view.body)
        root[QStringLiteral("body")] = signs(*view.body);
    if (view.feel)
        root[QStringLiteral("feel")] = signs(*view.feel);
    if (view.markers) {
        QJsonArray markers;
        for (const SharedSignal &s : *view.markers) {
            QJsonObject m{{QStringLiteral("day"), toKey(s.day)}};
            if (s.temp)
                m[QStringLiteral("temp")] = *s.temp;
            if (s.lh != LhTest::None)
                m[QStringLiteral("lh")] = QLatin1String(kLh[static_cast<int>(s.lh)]);
            if (s.mucus != Mucus::None)
                m[QStringLiteral("mucus")] = QLatin1String(kMucus[static_cast<int>(s.mucus)]);
            markers.append(m);
        }
        root[QStringLiteral("markers")] = markers;
    }
    return QJsonDocument(root).toJson(QJsonDocument::Compact);
}

std::optional<SharedView> fromBytes(const QByteArray &bytes)
{
    QJsonParseError parse{};
    const QJsonDocument doc = QJsonDocument::fromJson(bytes, &parse);
    if (parse.error != QJsonParseError::NoError || !doc.isObject())
        return std::nullopt;
    const QJsonObject root = doc.object();
    if (root.value(QLatin1String("format")).toInt() != kFormat)
        return std::nullopt;

    SharedView view;
    view.name = root.value(QLatin1String("name")).toString().toStdString();
    if (!date(root.value(QLatin1String("updated")), view.updated))
        return std::nullopt;
    for (const QJsonValue &layer : root.value(QLatin1String("layers")).toArray())
        view.layers.push_back(layer.toString().toStdString());

    if (root.contains(QLatin1String("periodDays"))) {
        std::vector<Date> days;
        for (const QJsonValue &v : root.value(QLatin1String("periodDays")).toArray()) {
            Date d;
            if (!date(v, d))
                return std::nullopt;
            days.push_back(d);
        }
        view.periodDays = std::move(days);
    }
    view.late = root.value(QLatin1String("late")).toBool(false);
    if (root.contains(QLatin1String("next"))) {
        const QJsonArray a = root.value(QLatin1String("next")).toArray();
        SharedPrediction p;
        if (a.size() != 3 || !date(a[0], p.lo) || !date(a[1], p.mostLikely) || !date(a[2], p.hi))
            return std::nullopt;
        view.next = p;
        view.periodLength = root.value(QLatin1String("periodLength")).toInt();
    }
    for (const QJsonValue &v : root.value(QLatin1String("ahead")).toArray()) {
        SharedRange r;
        if (!range(v, r))
            return std::nullopt;
        view.ahead.push_back(r);
    }
    if (root.contains(QLatin1String("phase"))) {
        const int index = indexOf(kPhases, root.value(QLatin1String("phase")).toString());
        if (index < 0)
            return std::nullopt;
        view.phase = static_cast<Phase>(index);
    }
    if (root.contains(QLatin1String("cycleDay")))
        view.cycleDay = root.value(QLatin1String("cycleDay")).toInt();
    if (root.contains(QLatin1String("fertile"))) {
        SharedRange r;
        if (!range(root.value(QLatin1String("fertile")), r))
            return std::nullopt;
        view.fertile = r;
    }
    if (root.contains(QLatin1String("body"))) {
        view.body.emplace();
        if (!signs(root.value(QLatin1String("body")), *view.body))
            return std::nullopt;
    }
    if (root.contains(QLatin1String("feel"))) {
        view.feel.emplace();
        if (!signs(root.value(QLatin1String("feel")), *view.feel))
            return std::nullopt;
    }
    if (root.contains(QLatin1String("markers"))) {
        view.markers.emplace();
        for (const QJsonValue &item : root.value(QLatin1String("markers")).toArray()) {
            SharedSignal s;
            if (!date(item[QLatin1String("day")], s.day))
                return std::nullopt;
            if (item[QLatin1String("temp")].isDouble())
                s.temp = item[QLatin1String("temp")].toDouble();
            const int lh = indexOf(kLh, item[QLatin1String("lh")].toString());
            const int mucus = indexOf(kMucus, item[QLatin1String("mucus")].toString());
            if (lh < 0 || mucus < 0)
                return std::nullopt;
            s.lh = static_cast<LhTest>(lh);
            s.mucus = static_cast<Mucus>(mucus);
            view.markers->push_back(s);
        }
    }
    return view;
}

} // namespace cadence::SnapshotCodec

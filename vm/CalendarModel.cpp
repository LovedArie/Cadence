#include "CalendarModel.h"

#include "Words.h"
#include "services/JsonCodec.h"

#include <QLocale>

#include <map>

namespace cadence {

namespace {
const int kCells = 42;
}

CalendarModel::CalendarModel(CycleService *service, QObject *parent)
    : QAbstractListModel(parent), m_service(service)
{
    // Qt::Monday = 1 … Qt::Sunday = 7 → 0 = Sunday … 6 = Saturday.
    m_firstWeekday = static_cast<int>(QLocale().firstDayOfWeek()) % 7;
    int day;
    m_service->today().ymd(m_year, m_month, day);
    rebuild();
    connect(service, &CycleService::changed, this, [this] {
        beginResetModel();
        rebuild();
        endResetModel();
        emit monthChanged();
    });
}

void CalendarModel::rebuild()
{
    const Analysis &a = m_service->analysis();
    const CycleLog &log = m_service->log();
    const Date today = m_service->today();

    struct Layers {
        bool range = false, likely = false, fertile = false;
        int ovulation = 0;
    };
    std::map<Date, Layers> layers;
    if (!a.empty) {
        const bool predict = log.settings.showPredictions;
        const bool fertileOn = log.setup.mode != Mode::Hbc && log.settings.showFertility;
        if (predict && !a.late) {
            const auto addCycle = [&](const PredictedCycle &c, bool futureOnly) {
                for (Date d = c.lo; d <= c.hi; d += 1) {
                    if (!futureOnly || d > today)
                        layers[d].range = true;
                }
                for (Date d = c.mostLikely; d < c.mostLikely + a.periodLength; d += 1) {
                    if (!futureOnly || d > today)
                        layers[d].likely = true;
                }
                if (fertileOn) {
                    for (Date d = c.fertileFrom; d <= c.fertileTo; d += 1)
                        layers[d].fertile = true;
                }
            };
            addCycle(a.next, true);
            for (const PredictedCycle &later : a.ahead)
                addCycle(later, false);
        }
        if (a.fertility) {
            for (Date d = a.fertileFrom; d <= a.fertileTo; d += 1)
                layers[d].fertile = true;
        }
        if (log.setup.mode != Mode::Hbc) {
            for (const Cycle &c : a.cycles) {
                if (c.ovulation && (c.ovulation->marker == Marker::Temperature
                                    || c.ovulation->marker == Marker::Lh))
                    layers[c.start + (c.ovulation->day - 1)].ovulation = 2;
            }
        }
        if (a.fertility && a.method == Method::History)
            layers[a.currentCycle().start + (a.ovulation.mid - 1)].ovulation = 1;
    }

    const Date first = Date::fromYmd(m_year, m_month, 1);
    const int lead = (first.weekday() - m_firstWeekday + 7) % 7;
    m_cells.clear();
    for (int i = 0; i < kCells; ++i) {
        Cell cell;
        cell.date = first + (i - lead);
        int y, m, d;
        cell.date.ymd(y, m, d);
        cell.inMonth = m == m_month && y == m_year;
        const auto it = layers.find(cell.date);
        if (it != layers.end()) {
            cell.range = it->second.range;
            cell.likely = it->second.likely;
            cell.fertile = it->second.fertile;
            cell.ovulation = it->second.ovulation;
        }
        m_cells.push_back(cell);
    }
}

int CalendarModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_cells.size());
}

QString CalendarModel::spoken(const Cell &cell) const
{
    const DayRecord *r = m_service->log().find(cell.date);
    QStringList parts{QLocale().toString(toQDate(cell.date), QStringLiteral("MMMM d"))};
    if (cell.date == m_service->today())
        parts << QStringLiteral("today");
    if (r) {
        switch (r->flow) {
        case Flow::Spotting: parts << QStringLiteral("spotting"); break;
        case Flow::Light: parts << QStringLiteral("period, light flow"); break;
        case Flow::Medium: parts << QStringLiteral("period, medium flow"); break;
        case Flow::Heavy: parts << QStringLiteral("period, heavy flow"); break;
        case Flow::None: break;
        }
    }
    if (cell.likely)
        parts << QStringLiteral("period most likely");
    else if (cell.range)
        parts << QStringLiteral("period may start");
    if (cell.fertile)
        parts << QStringLiteral("possible fertile day");
    if (cell.ovulation == 2)
        parts << QStringLiteral("ovulation, from your signs");
    else if (cell.ovulation == 1)
        parts << QStringLiteral("estimated ovulation");
    if (r && r->isPrivate)
        parts << QStringLiteral("private day");
    return parts.join(QStringLiteral(", "));
}

QVariant CalendarModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= rowCount())
        return {};
    const Cell &cell = m_cells[static_cast<std::size_t>(index.row())];
    const DayRecord *r = m_service->log().find(cell.date);
    switch (role) {
    case DateKeyRole: return toKey(cell.date);
    case DayRole: {
        int y, m, d;
        cell.date.ymd(y, m, d);
        return d;
    }
    case InMonthRole: return cell.inMonth;
    case TodayRole: return cell.date == m_service->today();
    case FutureRole: return cell.date > m_service->today();
    case FlowRole: return r ? static_cast<int>(r->flow) : 0;
    case RangeRole: return cell.range;
    case LikelyRole: return cell.likely;
    case FertileRole: return cell.fertile;
    case OvulationRole: return cell.ovulation;
    case LoggedRole: {
        if (!r)
            return false;
        DayRecord rest = *r;
        rest.flow = Flow::None;
        rest.soak = false;
        rest.isPrivate = false;
        rest.startsPeriod = StartAnswer::Unanswered;
        return !rest.isEmpty();
    }
    case PrivateRole: return r && r->isPrivate;
    case SpokenRole: return spoken(cell);
    default: return {};
    }
}

QHash<int, QByteArray> CalendarModel::roleNames() const
{
    return {{DateKeyRole, "dateKey"},   {DayRole, "day"},         {InMonthRole, "inMonth"},
            {TodayRole, "isToday"},     {FutureRole, "isFuture"}, {FlowRole, "flow"},
            {RangeRole, "inRange"},     {LikelyRole, "likely"},   {FertileRole, "fertile"},
            {OvulationRole, "ovulation"}, {LoggedRole, "logged"}, {PrivateRole, "isPrivate"},
            {SpokenRole, "spoken"}};
}

QString CalendarModel::title() const
{
    return QLocale().toString(QDate(m_year, m_month, 1), QStringLiteral("MMMM yyyy"));
}

QStringList CalendarModel::weekdayNames() const
{
    QStringList out;
    for (int i = 0; i < 7; ++i) {
        const int weekday = (m_firstWeekday + i) % 7; // 0 = Sunday
        out << QLocale().dayName(weekday == 0 ? 7 : weekday, QLocale::NarrowFormat);
    }
    return out;
}

bool CalendarModel::showsToday() const
{
    int y, m, d;
    m_service->today().ymd(y, m, d);
    return y == m_year && m == m_month;
}

void CalendarModel::nextMonth()
{
    beginResetModel();
    if (++m_month > 12) {
        m_month = 1;
        ++m_year;
    }
    rebuild();
    endResetModel();
    emit monthChanged();
}

void CalendarModel::previousMonth()
{
    beginResetModel();
    if (--m_month < 1) {
        m_month = 12;
        --m_year;
    }
    rebuild();
    endResetModel();
    emit monthChanged();
}

void CalendarModel::goToToday()
{
    beginResetModel();
    int day;
    m_service->today().ymd(m_year, m_month, day);
    rebuild();
    endResetModel();
    emit monthChanged();
}

} // namespace cadence

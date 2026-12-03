#pragma once

#include "services/CycleService.h"

#include <QAbstractListModel>
#include <QStringList>

namespace cadence {

/// One month as a 6 × 7 grid of layered day cells (UC-03). Layers follow
/// §8.14: every one has its own shape in the UI, never colour alone.
class CalendarModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(QString title READ title NOTIFY monthChanged)
    Q_PROPERTY(QStringList weekdayNames READ weekdayNames CONSTANT)
    Q_PROPERTY(bool showsToday READ showsToday NOTIFY monthChanged)

public:
    enum Role {
        DateKeyRole = Qt::UserRole + 1,
        DayRole,
        InMonthRole,
        TodayRole,
        FutureRole,
        FlowRole,       ///< 0 none, 1 spotting, 2 light, 3 medium, 4 heavy
        RangeRole,      ///< the next period may start
        LikelyRole,     ///< most likely period days
        FertileRole,    ///< possible fertile days
        OvulationRole,  ///< 0 none, 1 estimated, 2 confirmed by a marker
        LoggedRole,     ///< something other than flow was logged
        PrivateRole,
        SpokenRole,     ///< the day's layers as words, for screen readers
    };

    explicit CalendarModel(CycleService *service, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString title() const;
    QStringList weekdayNames() const;
    bool showsToday() const;

    Q_INVOKABLE void nextMonth();
    Q_INVOKABLE void previousMonth();
    Q_INVOKABLE void goToToday();

signals:
    void monthChanged();

private:
    struct Cell {
        Date date;
        bool inMonth = false;
        bool range = false;
        bool likely = false;
        bool fertile = false;
        int ovulation = 0;
    };
    void rebuild();
    QString spoken(const Cell &cell) const;

    CycleService *m_service;
    int m_year = 0;
    int m_month = 0;
    int m_firstWeekday = 0; ///< 0 = Sunday … 6 = Saturday
    std::vector<Cell> m_cells;
};

} // namespace cadence

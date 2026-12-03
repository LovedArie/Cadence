#include "CycleLog.h"

#include <cstring>

namespace cadence {

std::string signLabel(const std::string &id)
{
    for (const SignInfo &s : kPainSigns) {
        if (id == s.id)
            return s.label;
    }
    for (const SignInfo &s : kBodySigns) {
        if (id == s.id)
            return s.label;
    }
    for (const SignInfo &s : kFeelSigns) {
        if (id == s.id)
            return s.label;
    }
    return id;
}

const DayRecord *CycleLog::find(Date date) const
{
    const auto it = m_days.find(date);
    return it == m_days.end() ? nullptr : &it->second;
}

DayRecord CycleLog::at(Date date) const
{
    const DayRecord *record = find(date);
    return record ? *record : DayRecord{};
}

void CycleLog::upsert(Date date, const DayRecord &record)
{
    if (record.isEmpty())
        m_days.erase(date);
    else
        m_days[date] = record;
}

void CycleLog::remove(Date date)
{
    m_days.erase(date);
}

} // namespace cadence

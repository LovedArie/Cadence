#include "Words.h"

namespace cadence::words {

QString phaseKey(Phase phase)
{
    switch (phase) {
    case Phase::Menstrual: return QStringLiteral("menstrual");
    case Phase::Follicular: return QStringLiteral("follicular");
    case Phase::Ovulatory: return QStringLiteral("ovulatory");
    case Phase::Luteal: return QStringLiteral("luteal");
    case Phase::WithdrawalBleed:
    case Phase::OnBirthControl: break;
    }
    return {};
}

QString phaseLabel(Phase phase)
{
    switch (phase) {
    case Phase::Menstrual: return QStringLiteral("Menstrual phase");
    case Phase::Follicular: return QStringLiteral("Follicular phase");
    case Phase::Ovulatory: return QStringLiteral("Ovulatory phase");
    case Phase::Luteal: return QStringLiteral("Luteal phase");
    case Phase::WithdrawalBleed: return QStringLiteral("Withdrawal bleed");
    case Phase::OnBirthControl: return QStringLiteral("On hormonal birth control");
    }
    return {};
}

} // namespace cadence::words

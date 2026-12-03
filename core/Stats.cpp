#include "Stats.h"

#include "Rules.h"

#include <algorithm>
#include <cmath>

namespace cadence {

int roundHalfUp(double x)
{
    return static_cast<int>(std::floor(x + 0.5));
}

double median(std::vector<int> values)
{
    if (values.empty())
        return 0;
    std::sort(values.begin(), values.end());
    const std::size_t half = values.size() / 2;
    if (values.size() % 2 == 1)
        return values[half];
    return (values[half - 1] + values[half]) / 2.0;
}

double normalCdf(double z)
{
    const double x = std::fabs(z) / std::sqrt(2.0);
    const double t = 1.0 / (1.0 + 0.3275911 * x);
    const double poly = ((((1.061405429 * t - 1.453152027) * t + 1.421413741) * t
                          - 0.284496736) * t + 0.254829592) * t;
    const double erf = 1.0 - poly * std::exp(-x * x);
    return z >= 0 ? (1.0 + erf) / 2.0 : (1.0 - erf) / 2.0;
}

WeightedStats weightedStats(const std::vector<int> &values, double priorMean, double priorSd)
{
    WeightedStats out;
    out.n = static_cast<int>(values.size());
    double sumW = 0, sumX = 0;
    for (std::size_t k = 0; k < values.size(); ++k) {
        const double w = std::pow(rules::kDecay, static_cast<double>(k));
        out.weights.push_back(w);
        sumW += w;
        sumX += w * values[k];
    }
    out.mean = (sumX + rules::kPriorWeight * priorMean) / (sumW + rules::kPriorWeight);
    double sumV = 0;
    for (std::size_t k = 0; k < values.size(); ++k) {
        const double diff = values[k] - out.mean;
        sumV += out.weights[k] * diff * diff;
    }
    out.sd = std::max(rules::kMinSd, std::sqrt((sumV + rules::kPriorWeight * priorSd * priorSd)
                                               / (sumW + rules::kPriorWeight)));
    return out;
}

Chance chanceAt(Date date, Date ovulation, double sd)
{
    Chance out;
    for (int k = 0; k <= 5; ++k) { // ovulation k days after `date`
        const Date day = date + k;
        double p;
        if (sd > 0) {
            const double offset = day - ovulation;
            p = normalCdf((offset + 0.5) / sd) - normalCdf((offset - 0.5) / sd);
        } else {
            p = day == ovulation ? 1.0 : 0.0;
        }
        out.window += p;
        out.pregnancy += p * rules::kConceptionByDaysBefore[k];
    }
    return out;
}

std::string percentText(double fraction)
{
    const double percent = fraction * 100.0;
    if (percent < 1.0)
        return "under 1%";
    return std::to_string(roundHalfUp(percent)) + "%";
}

} // namespace cadence

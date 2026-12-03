#include "ReportBuilder.h"

#include "Words.h"
#include "core/Predictor.h"

#include <QStringList>

#include <algorithm>
#include <cmath>

namespace cadence::ReportBuilder {

namespace {

using words::days;
using words::shortDate;

QString esc(const QString &text) { return text.toHtmlEscaped(); }
QString esc(const std::string &text) { return QString::fromStdString(text).toHtmlEscaped(); }

/// "3 Dec 2026": unambiguous in any country, and with the year.
QString longDate(Date d)
{
    static const char *const months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                         "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    const QString key = QString::fromStdString(d.key()); // 2026-12-03
    const int month = key.mid(5, 2).toInt();
    return QStringLiteral("%1 %2 %3").arg(key.mid(8, 2).toInt())
        .arg(QLatin1String(months[std::clamp(month, 1, 12) - 1]), key.left(4));
}

const char *flowWord(Flow flow)
{
    switch (flow) {
    case Flow::Spotting: return "Spotting";
    case Flow::Light: return "Light";
    case Flow::Medium: return "Medium";
    case Flow::Heavy: return "Heavy";
    case Flow::None: break;
    }
    return "";
}

const char *kStyle =
    "body{font-family:system-ui,-apple-system,'Segoe UI',Roboto,sans-serif;color:#1b1f23;"
    "max-width:760px;margin:24px auto;padding:0 16px;line-height:1.45;font-size:15px}"
    "h1{font-size:24px;margin:0 0 4px}h2{font-size:17px;margin:28px 0 8px;"
    "border-bottom:1px solid #c9d1d6;padding-bottom:4px}"
    "table{border-collapse:collapse;width:100%}th,td{text-align:left;padding:6px 8px;"
    "border-bottom:1px solid #e1e6ea;vertical-align:top}th{font-weight:600;font-size:13px;color:#4a5560}"
    ".muted{color:#4a5560;font-size:13px}.flag{border:1px solid #c9d1d6;border-radius:8px;"
    "padding:10px 12px;margin:8px 0}.flag b{display:block}"
    ".facts{display:flex;flex-wrap:wrap;gap:8px 28px;margin:8px 0}.facts div b{display:block;font-size:19px}"
    "svg{width:100%;height:auto;margin-top:6px}"
    "@media print{body{margin:0;max-width:none}h2{break-after:avoid}.flag,tr{break-inside:avoid}}";

/// The days of one cycle, `today` included for the open one.
Date endOf(const Cycle &c, Date today) { return c.next ? *c.next - 1 : today; }

struct CycleFacts {
    Flow heaviest = Flow::None;
    int soakDays = 0;
    int betweenDays = 0;
    int temps = 0;
};

CycleFacts factsOf(const CycleLog &log, const Analysis &a, const Cycle &c, Date today)
{
    CycleFacts f;
    const Date end = endOf(c, today);
    for (auto it = log.days().lower_bound(c.start); it != log.days().end() && it->first <= end; ++it) {
        const DayRecord &r = it->second;
        f.heaviest = std::max(f.heaviest, r.flow);
        f.soakDays += r.soak ? 1 : 0;
        f.temps += r.temp && !r.tempOff ? 1 : 0;
    }
    for (Date d : a.between)
        f.betweenDays += d >= c.start && d <= end ? 1 : 0;
    return f;
}

QString ovulationText(const Cycle &c)
{
    if (!c.ovulation)
        return QStringLiteral("—");
    const char *how = c.ovulation->marker == Marker::Temperature ? "temperature shift"
                    : c.ovulation->marker == Marker::Lh ? "positive LH test"
                    : "cervical mucus, possible";
    return QStringLiteral("About day %1 (%2)").arg(c.ovulation->day).arg(QLatin1String(how));
}

QString cyclesTable(const CycleLog &log, const Analysis &a, Date today, bool hbc)
{
    QString rows;
    int shown = 0;
    for (auto it = a.cycles.rbegin(); it != a.cycles.rend() && shown < kCycles; ++it, ++shown) {
        const Cycle &c = *it;
        const CycleFacts f = factsOf(log, a, c, today);
        QString length = c.length ? days(*c.length)
                                  : QStringLiteral("In progress, day %1").arg(today - c.start + 1);
        if (c.missed)
            length += QStringLiteral(" (a period was not logged in it)");
        else if (c.suspect)
            length += QStringLiteral(" (may hold a period that was not logged)");
        QString bleeding = c.period.isVirtual
            ? QStringLiteral("Not logged (start date from memory)")
            : days(c.period.length);
        if (!c.period.isVirtual && f.heaviest != Flow::None)
            bleeding += QStringLiteral(", heaviest: %1").arg(QString::fromLatin1(flowWord(f.heaviest)).toLower());
        QStringList notes;
        if (f.soakDays)
            notes << QStringLiteral("Soaked through in under 2 hours on %1").arg(days(f.soakDays));
        if (f.betweenDays)
            notes << QStringLiteral("Bleeding between periods on %1").arg(days(f.betweenDays));
        rows += QStringLiteral("<tr><td>%1</td><td>%2</td><td>%3</td>").arg(longDate(c.start), esc(length), esc(bleeding));
        if (!hbc)
            rows += QStringLiteral("<td>%1</td>").arg(esc(ovulationText(c)));
        rows += QStringLiteral("<td>%1</td></tr>\n").arg(notes.isEmpty() ? QStringLiteral("—") : esc(notes.join(QStringLiteral("; "))));
    }
    return QStringLiteral("<table><tr><th>%1</th><th>%2</th><th>%3</th>%4<th>Also logged</th></tr>\n%5</table>\n")
        .arg(hbc ? QStringLiteral("Bleed started") : QStringLiteral("Period started"),
             hbc ? QStringLiteral("Days to the next bleed") : QStringLiteral("Cycle length"),
             QStringLiteral("Bleeding"),
             hbc ? QString() : QStringLiteral("<th>Ovulation sign</th>"), rows);
}

/// The newest cycle with at least three usable waking temperatures.
const Cycle *chartCycle(const CycleLog &log, const Analysis &a, Date today)
{
    // A completed cycle first: it can show the rise after ovulation; the
    // cycle in progress often cannot yet.
    for (const bool completedOnly : {true, false}) {
        int looked = 0;
        for (auto it = a.cycles.rbegin(); it != a.cycles.rend() && looked < kCycles; ++it, ++looked) {
            if ((it->length || !completedOnly) && factsOf(log, a, *it, today).temps >= 3)
                return &*it;
        }
    }
    return nullptr;
}

QString temperatureChart(const CycleLog &log, const Cycle &c, Date today)
{
    const Date end = endOf(c, today);
    const int span = std::max(end - c.start + 1, 28);
    double lo = 99;
    double hi = 0;
    for (auto it = log.days().lower_bound(c.start); it != log.days().end() && it->first <= end; ++it) {
        if (it->second.temp) {
            lo = std::min(lo, *it->second.temp);
            hi = std::max(hi, *it->second.temp);
        }
    }
    lo = std::floor(lo * 10 - 1) / 10;
    hi = std::ceil(hi * 10 + 1) / 10;
    const double left = 44, top = 12, width = 640, height = 190;
    const auto x = [&](int day) { return left + width * (day - 0.5) / span; };
    const auto y = [&](double t) { return top + height * (hi - t) / (hi - lo); };
    const auto n = [](double v) { return QString::number(v, 'f', 1); };

    QString svg = QStringLiteral("<svg viewBox=\"0 0 700 250\" role=\"img\" aria-label=\"Waking temperature by cycle day\">\n");
    // Period days, shaded.
    for (int day = 1; day <= span; ++day) {
        const DayRecord *r = log.find(c.start + (day - 1));
        if (r && r->flow != Flow::None && c.start + (day - 1) <= c.period.end)
            svg += QStringLiteral("<rect x=\"%1\" y=\"%2\" width=\"%3\" height=\"%4\" fill=\"#f1d5d3\"/>\n")
                       .arg(n(left + width * (day - 1) / span), n(top), n(width / span), n(height));
    }
    // Grid and scale.
    const double step = hi - lo > 1.0 ? 0.2 : 0.1;
    for (double t = lo; t <= hi + 1e-9; t += step) {
        svg += QStringLiteral("<line x1=\"%1\" x2=\"%2\" y1=\"%3\" y2=\"%3\" stroke=\"#e1e6ea\"/>"
                              "<text x=\"%4\" y=\"%5\" font-size=\"11\" text-anchor=\"end\" fill=\"#4a5560\">%6</text>\n")
                   .arg(n(left), n(left + width), n(y(t)), n(left - 6), n(y(t) + 4), QString::number(t, 'f', 1));
    }
    for (int day = 1; day <= span; day += day == 1 ? 6 : 7)
        svg += QStringLiteral("<text x=\"%1\" y=\"%2\" font-size=\"11\" text-anchor=\"middle\" fill=\"#4a5560\">%3</text>\n")
                   .arg(n(x(day)), n(top + height + 16)).arg(day);
    svg += QStringLiteral("<text x=\"%1\" y=\"%2\" font-size=\"11\" text-anchor=\"middle\" fill=\"#4a5560\">Cycle day</text>\n")
               .arg(n(left + width / 2), n(top + height + 34));

    // The line joins usable readings; a disturbed one is drawn hollow, off the line.
    QString line;
    QString dots;
    for (auto it = log.days().lower_bound(c.start); it != log.days().end() && it->first <= end; ++it) {
        const DayRecord &r = it->second;
        const int day = it->first - c.start + 1;
        if (r.temp) {
            const QString px = n(x(day)), py = n(y(*r.temp));
            if (r.tempOff) {
                dots += QStringLiteral("<circle cx=\"%1\" cy=\"%2\" r=\"3.5\" fill=\"#fff\" stroke=\"#4a5560\"/>\n").arg(px, py);
            } else {
                line += px + QLatin1Char(',') + py + QLatin1Char(' ');
                dots += QStringLiteral("<circle cx=\"%1\" cy=\"%2\" r=\"3.5\" fill=\"#1b1f23\"/>\n").arg(px, py);
            }
        }
        if (r.lh == LhTest::Positive)
            dots += QStringLiteral("<path d=\"M%1 %2 l5 9 h-10 z\" fill=\"#2f6f8f\"/>\n").arg(n(x(day)), n(top + height - 12));
    }
    svg += QStringLiteral("<polyline points=\"%1\" fill=\"none\" stroke=\"#1b1f23\" stroke-width=\"1.5\"/>\n").arg(line.trimmed());
    svg += dots;
    if (c.ovulation && c.ovulation->marker == Marker::Temperature)
        svg += QStringLiteral("<line x1=\"%1\" x2=\"%1\" y1=\"%2\" y2=\"%3\" stroke=\"#2f6f8f\" stroke-dasharray=\"4 3\"/>\n")
                   .arg(n(x(c.ovulation->day)), n(top), n(top + height));
    svg += QStringLiteral("</svg>\n");
    return svg;
}

} // namespace

CycleLog reportLog(const CycleLog &log)
{
    CycleLog out = log;
    out.hiddenFlags.clear();
    for (const auto &[date, record] : log.days()) {
        if (!record.isPrivate)
            continue;
        DayRecord kept;
        kept.flow = record.flow;
        kept.soak = record.soak;
        kept.startsPeriod = record.startsPeriod;
        out.upsert(date, kept); // an empty record removes the day
    }
    return out;
}

QString html(const CycleLog &source, Date today, const Options &options)
{
    const CycleLog log = reportLog(source);
    const Analysis a = analyze(log, today);
    const bool hbc = log.setup.mode == Mode::Hbc;

    QString out = QStringLiteral("<!DOCTYPE html>\n<html lang=\"en\"><head><meta charset=\"utf-8\">"
                                 "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
                                 "<title>Cycle summary</title><style>%1</style></head><body>\n")
                      .arg(QLatin1String(kStyle));
    out += QStringLiteral("<h1>Cycle summary</h1>\n<p class=\"muted\">");
    if (options.withName && !log.setup.name.empty())
        out += esc(log.setup.name) + QStringLiteral(" · ");
    out += QStringLiteral("Prepared %1 from a self-kept log in the Cadence app. "
                          "A record of what was logged, not a diagnosis.</p>\n").arg(longDate(today));
    if (hbc)
        out += QStringLiteral("<p>Uses hormonal birth control: the bleeds below are withdrawal bleeds, "
                              "and no ovulation signs are tracked.</p>\n");

    if (a.empty) {
        out += QStringLiteral("<p>No period has been logged yet.</p>\n</body></html>\n");
        return out;
    }

    // --- Summary: plain counts and ranges of completed cycles ---
    std::vector<int> lengths;
    std::vector<int> periods;
    int looked = 0;
    for (auto it = a.cycles.rbegin(); it != a.cycles.rend() && looked < kCycles; ++it, ++looked) {
        if (it->length && !it->suspect && !it->missed)
            lengths.push_back(*it->length);
        if (!it->period.isVirtual)
            periods.push_back(it->period.length);
    }
    const auto spanText = [](const std::vector<int> &v) {
        const auto [lo, hi] = std::minmax_element(v.begin(), v.end());
        return *lo == *hi ? days(*lo) : QStringLiteral("%1–%2 days").arg(*lo).arg(*hi);
    };
    out += QStringLiteral("<div class=\"facts\">");
    out += QStringLiteral("<div><b>%1</b>%2</div>")
               .arg(lengths.empty() ? QStringLiteral("—") : spanText(lengths),
                    hbc ? QStringLiteral("between bleeds") : QStringLiteral("cycle length"));
    out += QStringLiteral("<div><b>%1</b>bleeding</div>").arg(periods.empty() ? QStringLiteral("—") : spanText(periods));
    out += QStringLiteral("<div><b>%1</b>completed cycles counted</div>").arg(lengths.size());
    out += QStringLiteral("<div><b>%1</b>last %2 started</div></div>\n")
               .arg(longDate(a.currentCycle().start), hbc ? QStringLiteral("bleed") : QStringLiteral("period"));

    const int shown = std::min<int>(kCycles, static_cast<int>(a.cycles.size()));
    out += shown == 1 ? QStringLiteral("<h2>This cycle</h2>\n")
                      : QStringLiteral("<h2>Last %1 cycles</h2>\n").arg(shown);
    out += cyclesTable(log, a, today, hbc);

    out += QStringLiteral("<h2>Worth asking about</h2>\n");
    if (a.flags.empty()) {
        out += QStringLiteral("<p>Nothing in the log crosses the published lines the app checks "
                              "(cycle length and regularity, bleeding length, heavy bleeding, "
                              "bleeding between periods, no period for 90 days).</p>\n");
    } else {
        for (const HealthFlag &f : a.flags)
            out += QStringLiteral("<div class=\"flag\"><b>%1</b>%2<br>%3<br><span class=\"muted\">Source: %4</span></div>\n")
                       .arg(esc(f.title), esc(f.saw), esc(f.why), esc(f.source));
    }

    out += QStringLiteral("<h2>Signs that repeat</h2>\n");
    if (a.patterns.list.empty()) {
        out += QStringLiteral("<p>No sign has repeated at the same point in at least 3 cycles.</p>\n");
    } else {
        out += QStringLiteral("<table><tr><th>Sign</th><th>When</th><th>Seen in</th></tr>\n");
        for (const Pattern &p : a.patterns.list)
            out += QStringLiteral("<tr><td>%1</td><td>%2</td><td>%3 of %4 cycles</td></tr>\n")
                       .arg(esc(p.label), esc(p.words)).arg(p.cycles).arg(p.of);
        out += QStringLiteral("</table>\n");
    }

    if (!hbc) {
        out += QStringLiteral("<h2>Waking temperature</h2>\n");
        if (const Cycle *c = chartCycle(log, a, today)) {
            out += QStringLiteral("<p class=\"muted\">Cycle that started %1, in °C. Shaded: period days. "
                                  "Hollow dot: a reading marked as disturbed (illness, alcohol, poor sleep). "
                                  "Triangle: positive LH test.%2</p>\n")
                       .arg(longDate(c->start),
                            c->ovulation && c->ovulation->marker == Marker::Temperature
                                ? QStringLiteral(" Dashed line: ovulation as estimated from the temperature shift.")
                                : QString());
            out += temperatureChart(log, *c, today);
        } else {
            out += QStringLiteral("<p>Fewer than 3 waking temperatures were logged in any of these cycles.</p>\n");
        }
    }

    out += QStringLiteral("<h2>About this page</h2>\n<p class=\"muted\">Lengths are counted from logged days: "
                          "a cycle runs from the first day of one period to the day before the next. "
                          "%1Notes and anything but the "
                          "bleeding of days marked private are left out. Cadence is not a medical device.</p>\n"
                          "</body></html>\n")
               .arg(hbc ? QString() : QStringLiteral("Ovulation signs are home readings, not lab results. "));
    return out;
}

} // namespace cadence::ReportBuilder

#pragma once

/// Every threshold Cadence uses, with its source (arc42 §8.8–§8.13).
/// One fact, one home: no other file may hold a magic number for a rule.
namespace cadence::rules {

// --- Periods and cycles (§8.8.1) ---
/// No bleeding in the 7 days before → a bleeding day starts a new period.
constexpr int kStartDryDays = 7;
/// Under 18 days after the last start → ask her instead of guessing.
constexpr int kMinStartGap = 18;
/// A period keeps going through gaps of at most 1 day (next bleed ≤ 2 days on).
constexpr int kPeriodMaxStep = 2;

// --- Learning set (§8.8.2) ---
/// Suspected missed log: longer than 45 days … (Li et al. 2022 motivates)
constexpr int kGapLength = 45;
/// … and longer than 1.6 × the median of her other cycles.
constexpr double kGapFactor = 1.6;
/// Last 12 completed cycles feed the prediction (same window as Clue).
constexpr int kLearnMax = 12;
/// Last 6 periods feed the period length (same window as Clue).
constexpr int kPeriodWindow = 6;

// --- Next period (§8.8.3) ---
/// Weight per cycle back: the 6th cycle back still counts ~44%.
constexpr double kDecay = 0.85;
/// The prior counts as one cycle.
constexpr double kPriorWeight = 1.0;
/// Bull et al. 2019: mean cycle 29.3 days.
constexpr double kPriorMean = 29.0;
constexpr double kPriorSdKnown = 2.5;   ///< she told us her usual length
constexpr double kPriorSdUnknown = 4.0; ///< she did not
constexpr double kMinSd = 1.0;
/// ~80% of starts fall inside mean ± 1.28 sd.
constexpr double kZ80 = 1.28;
constexpr int kPriorPeriodLength = 5;
/// The next cycle plus two more are shown.
constexpr int kCyclesAhead = 3;

// --- Ovulation and luteal length (§8.8.4) ---
/// Bull et al. 2019: mean luteal phase 12.4 days.
constexpr double kLutealPrior = 12.4;
constexpr double kLutealSdPrior = 1.5;
/// Luteal lengths outside 5–20 days are logging errors, not biology.
constexpr int kLutealMin = 5;
constexpr int kLutealMax = 20;
/// Ovulation is never estimated before cycle day 6.
constexpr int kEarliestOvulationDay = 6;
/// Ovulation 24–36 h after a positive LH test → about ±1 day.
constexpr double kLhSd = 1.0;

// --- Markers (§8.9) ---
/// Outside 35.00–38.50 °C a waking temperature is a typo (§8.3).
constexpr double kTempMin = 35.0;
constexpr double kTempMax = 38.5;
/// Three-over-six: the third high reading is ≥ 0.2 °C above the coverline.
constexpr double kTempShift = 0.2;
/// The six low readings must fit in 10 days.
constexpr int kSixSpanDays = 10;
/// A drier day within 3 days confirms a mucus peak.
constexpr int kMucusLookahead = 3;

// --- Chance (§8.8.8) ---
/// Pregnancy chance from one act of unprotected sex, 0 … 5 days before
/// ovulation. Wilcox, Weinberg & Baird, NEJM 1995: day −5 and day 0 are
/// published; the days between are interpolated (atlas fertility.json).
constexpr double kConceptionByDaysBefore[6] = {0.33, 0.31, 0.27, 0.14, 0.16, 0.10};
constexpr double kChanceLower = 0.05;  ///< under 5% → "lower"
constexpr double kChanceMedium = 0.15; ///< under 15% → "medium", else "higher"

// --- Patterns (§8.10) ---
constexpr int kPatternFrom = -10;
constexpr int kPatternTo = 7;
constexpr int kPatternWindow = 3;
constexpr int kPatternMinCycles = 3;
constexpr double kPatternShare = 0.6;
constexpr int kHeadsUpDays = 3;

// --- Health flags (§8.11) ---
constexpr int kFigoShort = 24;      ///< FIGO 2018: cycles shorter than 24 days
constexpr int kFigoLong = 38;       ///< FIGO 2018: cycles longer than 38 days
constexpr int kFigoRegular = 9;     ///< FIGO 2018: 7–9 days by age; 9 used
constexpr int kFigoPeriod = 8;      ///< FIGO 2018: periods longer than 8 days
constexpr int kFlagCycleWindow = 6;
constexpr int kFlagPeriodWindow = 3;
constexpr int kAbsentFactor = 3;    ///< StatPearls: 3 × her usual cycle (regular)
constexpr int kAbsentMinDays = 90;
constexpr int kAbsentIrregular = 183; ///< StatPearls: 6 months (irregular)
constexpr double kRegularSd = 4.0;
constexpr int kFlagHideDays = 30;

// --- Sharing (§8.13) ---
/// Snapshots are padded to 16 KB steps so size does not leak scope (ADR-005).
constexpr int kSnapshotStep = 16384;
constexpr int kCheckInDays = 30;
constexpr int kSharedHistoryDays = 186;
constexpr int kSharedSignDays = 7;

// --- Reminders (UC-21) ---
constexpr int kReminderMinDaysBefore = 1;
constexpr int kReminderMaxDaysBefore = 5;
constexpr int kPeriodReminderMinute = 9 * 60; ///< 09:00: not a night-time buzz
/// Daily reminders are set this many days ahead; opening the app renews them.
constexpr int kDailyReminderDays = 14;

} // namespace cadence::rules

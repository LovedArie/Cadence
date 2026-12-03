# ADR-007: Predict from her own history — weighted, ranged, luteal-anchored

- **Status:** Proposed
- **Date:** 2026-12-03
- **Deciders:** owner
- **Supersedes:** —
- **Traces to:** QG2 Honesty, Q4, Q9, R-05, R-06, UC-03, UC-04

## Context

Cycles vary, mostly in the follicular phase; only 13% are 28 days
(Bull 2019). Calendar-only ovulation guesses disagree with each other
(Worsfold 2021). Missed logs fake long cycles (Li et al. 2022). Users
trust predictions more when they're explained
([research §3–4](../research/similar-apps.md#3-prediction--what-the-evidence-says)).

"Learns and updates based on her" is the owner's core requirement.

## Decision

A small, explainable statistical model in `core/` (full spec: arc42
§8.8):

1. **Learn cycle length** from her last ≤ 12 completed cycles, newest
   weighted most (0.85 per cycle back), blended with a prior worth one
   cycle (her set-up answer, or 29 ± 4 days).
2. **Show a range**, not a date: most likely day ± 1.28 σ (about 8 in 10
   starts should land inside).
3. **Learn her luteal length** from cycles where a marker confirmed
   ovulation (prior 12.4 days, Bull 2019).
4. **Markers beat the calendar.** Once temperature or an LH test
   confirms ovulation this cycle, predict the next period as ovulation +
   her luteal length — a much narrower range.
5. **Map to the atlas** by stretching the follicular part and holding
   the luteal part (atlas `PROVENANCE.md`).
6. **Keep suspected gaps out** (> 45 days and > 1.6 × median) until she
   answers "did you miss a period here?"; she can also exclude any cycle.
7. **Show the track record**: how many past starts fell inside the range
   it would have shown.

## Consequences

- Every number can be explained on one screen (UC-04).
- Ranges narrow visibly as she logs more — the "learning" is visible.
- Easy to test: pure functions, golden fixtures shared with the
  prototype.
- Simpler than the hierarchical model of Li et al.; it won't learn her
  *probability of skipping* logs, only flag suspicious cycles. Recorded
  as known debt (arc42 §11).

## Alternatives considered

| Option | Why not |
|---|---|
| Plain average of all cycles | Old cycles count as much as new; no uncertainty |
| Fixed 28-day model | False for 87% of cycles |
| Neural network / server ML | Needs data on a server (breaks ADR-004/005); can't explain itself |
| Li et al.'s hierarchical generative model | Better on skipped logging, but heavy for v1; revisit later |

## Assumptions and evidence

- **Assumes:** 80% coverage is a useful width; too narrow breaks trust,
  too wide is useless.
- **Accept when:** a CI backtest on synthetic users with known
  variability gives 75–90% coverage, and the C++ and prototype agree on
  the shared fixture.
- **Revisit if:** real coverage on her own history stays under 70% after
  6 cycles.
- **Evidence so far (2026-12-03):** the C++ core matches the prototype on
  `tests/fixtures/maya.json` to the day (`tests/app/GoldenTests.cpp`).
  The backtest over 300 synthetic users (usual length 25–35 days, spread
  1–4 days) puts 87% of 1,800 starts inside the range
  (`tests/core/BacktestTests.cpp`); over ten irregular years with 6% of
  periods unlogged, every doubled cycle is caught and none is a false
  alarm. Both acceptance conditions hold on synthetic data. Still
  Proposed: decay 0.85 and z = 1.28 are untuned against real histories.

## Sources

- Bull et al., *npj Digital Medicine* 2019;2:83.
- Worsfold et al., *Women's Health* 2021.
- Li, Urteaga et al., *JAMIA* 2022.
- [research/similar-apps.md](../research/similar-apps.md) §3, §4.

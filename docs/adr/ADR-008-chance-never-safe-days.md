# ADR-008: Show fertility as chance, never as safe days; Cadence is not birth control

- **Status:** Proposed
- **Date:** 2026-12-03
- **Deciders:** owner
- **Supersedes:** —
- **Traces to:** QG2 Honesty, Q4, R-02, R-11

## Context

In Wilcox's 221 women, ovulation ranged from day 8 to day 60, and on
every day from 6 to 21 at least 10% were fertile. Calendar methods fail
2–34 times per 100 women per year in typical use (atlas
`fertility.json`). Some app users rely on predictions to avoid
pregnancy (Hohmann-Marriott 2022). Natural Cycles needed FDA clearance
to claim contraception
([research §2](../research/similar-apps.md#2-the-apps-side-by-side)).

## Decision

- Fertility appears as **possible fertile days** and two **personal
  percentages** for any day (arc42 §8.8.8): the chance the day is a
  fertile day, and the chance one act of unprotected sex that day leads
  to pregnancy. A word (lower / medium / higher) follows the number.
  Never a "safe", "green" or "infertile" day.
- No percentage is ever shown as 0%: below 1% reads "under 1%".
  (Owner's request, 2026-12-03: "fertile day should have percentage
  risk".)
- Every view with fertility shows "Estimate. Not birth control."
- Days outside the estimate are **unmarked**, never labelled.
- After a temperature-confirmed ovulation, days read "after confirmed
  ovulation — lower chance, not zero".
- Birth-control mode hides fertility completely.
- Fertility display can be turned off in Settings.
- A string-table test fails the build if a forbidden phrase appears
  (Q4).

## Consequences

- Users who want a contraceptive app won't get one — by design.
- The fertile-day estimate looks "wider" than competitors'. That's the
  honest width.
- The percentages come from a model (her ovulation estimate as a normal
  spread × Wilcox's day-by-day conception chances, which are partly
  interpolated). The screen says so and shows the *Interpolated* badge.
  A real body has heavier tails than the model: ovulation from day 8 to
  day 60 in Wilcox's women — hence "under 1%", never "0%".
- Copy reviews must check every new screen against the forbidden list.

## Alternatives considered

| Option | Why not |
|---|---|
| Red/green days like Natural Cycles | Needs a regulated algorithm and clearance; colour-only too |
| Hide fertility entirely | Many users want to know their fertile time for planning or awareness |
| Show the atlas's population probability for the day | Mixes population data with her cycle; misleading for short or long cycles (the atlas number stays on the Learn screen, labelled "of real women") |
| Words only, no numbers (first draft of this ADR) | Owner asked for a percentage; a number with its basis and badge is more informative than a word |

## Assumptions and evidence

- **Assumes:** "chance" wording is understood (test with the prototype).
- **Accept when:** owner agrees, and the prototype's wording is tested
  with 3 people who explain it back correctly.
- **Revisit if:** Cadence ever pursues a regulated contraceptive claim
  (a different product).

## Sources

- atlas `data/atlas/data/fertility.json`, `README.md` ("Do not present
  predicted fertile days as safe days").
- [research/similar-apps.md](../research/similar-apps.md) L3, §2, §4.

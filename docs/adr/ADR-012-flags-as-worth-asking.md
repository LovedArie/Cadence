# ADR-012: Raise health flags from published thresholds, worded "worth asking a clinician"

- **Status:** Proposed
- **Date:** 2026-12-03
- **Deciders:** owner
- **Supersedes:** —
- **Traces to:** QG2 Honesty, R-08, R-11, UC-07, UC-08

## Context

Her logs can show patterns a clinician would want to know about: cycles
outside 24–38 days, irregularity, long or heavy periods, bleeding
between periods, a stopped period. Apple Health raises "cycle
deviations" from 6 months of logs and switches them off while
contraception, pregnancy or lactation is logged. PMDD needs two cycles
of daily ratings, which a tracker naturally collects
([research §4–5](../research/similar-apps.md#5-when-to-suggest-a-clinician)).

Diagnosing is out of scope and would make Cadence a medical device.

## Decision

- A **rules table** in `core/Rules.h`: each rule has a threshold, a
  minimum amount of data, and its source (FIGO 2018, CDC, StatPearls).
  Full table: arc42 §8.11.
- A flag card says: what Cadence saw (her numbers), why it can matter
  (one line), the source, and "This isn't a diagnosis. It's worth
  mentioning to a clinician." It **never names a condition**.
- She can hide a flag for 30 days, or make a printable report (UC-08).
- Frequency and regularity flags are off in birth-control mode.

## Consequences

- Flags are traceable to a source: easy to review, easy to update.
- Some flags will fire for people who are fine (e.g. one long cycle
  after illness). The wording and the "hide 30 days" button keep this
  calm.
- No flag for mood: Cadence can't judge mental health; the report gives
  her the daily record instead.

## Alternatives considered

| Option | Why not |
|---|---|
| No flags | Misses a real benefit of tracking; Apple and Clue both inform |
| Named conditions ("possible PCOS") | Diagnosis; anxiety; regulatory risk |
| ML anomaly detection | Can't explain itself; no published threshold behind it |

## Assumptions and evidence

- **Assumes:** FIGO's adult thresholds (users are 18+).
- **Accept when:** owner agrees, and each rule has a unit test at its
  boundary (e.g. 38 days no flag, 39 days counts).
- **Revisit if:** a teen or perimenopause mode is added — thresholds
  differ.

## Sources

- Munro et al., FIGO AUB System 1, 2018 revision.
- CDC, *About Heavy Menstrual Bleeding*.
- StatPearls, *Secondary Amenorrhea*.
- Apple, *Track your period with Cycle Tracking* (deviations).

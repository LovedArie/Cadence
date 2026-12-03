# 01 — Vision

> **What this is**: what Cadence is and why it exists, in three minutes.
> Larman, *Applying UML and Patterns*, Ch. 4 §4.3 (Table 4.1); Ch. 7.
>
> **Read it when**: you need the big picture, or you're deciding whether
> a new feature belongs.

---

## In one sentence

**Cadence is a cycle calendar that learns her body, explains what is
happening each day, and shares only what she chooses with the people she
chooses.**

## The problem

People who menstruate want three things from a tracker: *when is my
period coming*, *what is my body doing*, and *who else should know*.
Most apps get all three wrong:

| Problem | Evidence |
|---|---|
| They give one confident date, built on a 28-day myth. Only 13% of real cycles are 28 days. | [research §3](research/similar-apps.md#3-prediction--what-the-evidence-says) |
| They guess ovulation from the calendar, and the guesses disagree. | Worsfold 2021, [research §3](research/similar-apps.md#3-prediction--what-the-evidence-says) |
| They show "safe days". No day is safe. | atlas `fertility.json`, [research L3](research/similar-apps.md#1-the-short-version) |
| They treat intimate data as a product. | Flo/FTC, Mozilla, [research §7](research/similar-apps.md#7-privacy) |
| Sharing is all-or-nothing, or one person only. | Clue, Flo, [research §6](research/similar-apps.md#6-sharing) |

## Who uses it

| Role | Who | Wants |
|---|---|---|
| **Tracker** (the owner) | The woman whose cycle it is | Know what's coming; understand her body; stay in control |
| **Viewer** | Someone she invites: partner, friend, sister, parent, clinician | See what she chose to share; know how to support her |

The Tracker is the only person who can change anything. A Viewer only
reads.

**Persona — Maya, 27.** Cycles between 28 and 33 days. Gets headaches
before her period and wants to know why. Wants her partner Alex to know
when her period is near, and her sister to know only the dates. Has read
about period-app data leaks and does not want an account just to log.

## Features (v1)

| # | Feature | In one line | Use cases |
|---|---|---|---|
| F1 | **Calendar & log** | Log a period day in two taps; log signs, feelings and notes for any day | UC-01, UC-02, UC-03 |
| F2 | **Learns her** | Predicts from her own history as a *range* that narrows as it learns; temperature and LH tests confirm ovulation and teach her luteal length; a personal chance for every day; finds her patterns | UC-04, UC-09, UC-10, UC-22 |
| F3 | **Explains** | "Today in your body" mapped onto *her* cycle day, from the Female Cycle Atlas; the whole atlas in Learn's tabs (anatomy to sources); "because you logged…"; how the fertile window works, next to her own numbers | UC-05, UC-06, UC-22 |
| F4 | **Shares on her terms** | One scope per person, preview, pause, stop; private days; check-ins | UC-11 … UC-15 |
| F5 | **Private by design** | Works with no account; data on the phone; end-to-end encrypted sync; no trackers; app lock; export and delete | UC-16 … UC-19 |
| F6 | **Honest flags** | "Worth asking a clinician" when her logs cross a published line; a printable report | UC-07, UC-08 |

### Modes

| Mode | What changes | v1? |
|---|---|---|
| **Just tracking** (default) | Everything on | ✅ |
| **Hormonal birth control** | No ovulation or fertility display; bleeds called "withdrawal bleeds"; regularity flags off | ✅ |
| Trying to conceive | Fertile-day focus, LH reminders | Later |
| Pregnant / postpartum | Predictions paused | Later |
| Perimenopause | Wider ranges, hot-flush tracking | Later |

## What success looks like

| Goal | Measure |
|---|---|
| Predictions she can trust | From her 6th cycle, ≥ 80% of period starts fall inside the shown range, **measured on her own history** and shown to her |
| Fast logging | A period day: 2 taps, under 5 seconds |
| Easy sharing | First share set up in under 60 seconds |
| Private | 0 readable health data leaves the device (traffic capture test, §10 Q3) |
| She stays in control | "Stop sharing" deletes the server copy within 5 seconds |
| Honest | 0 screens say "safe"; every schematic number shows its badge |

## Out of scope

- **Contraception.** Cadence is not birth control and never shows "safe
  days" ([ADR-008](adr/ADR-008-chance-never-safe-days.md)). Learn → The
  pill teaches how pills work and their published risks; it is
  education, not a prescription, and says so at the top.
- **Diagnosis.** Cadence says "worth asking a clinician", never "you
  have X" ([ADR-012](adr/ADR-012-flags-as-worth-asking.md)).
- Trying-to-conceive, pregnancy and perimenopause modes (later).
- Wearable integration (later).
- Forums, community, chatbots, ads.
- Under-18 users. A teen version needs its own safeguarding review
  (Flo's partner feature is 18+ for the same reason).

## Constraints

| Constraint | Why |
|---|---|
| C++17, Qt 6, CMake | Portfolio stack |
| One developer, part-time | Student schedule |
| No Mac | Phones via APK + web app ([ADR-003](adr/ADR-003-phones-without-stores.md)) |
| One small VPS | Same box as TickTimer and IronLog ([ADR-002](adr/ADR-002-deploy-behind-caddy.md)) |
| libsodium for crypto | Already used in EyesOff and IronLog |
| Atlas content is fixed input | `data/atlas/`, owner's own bundle ([ADR-009](adr/ADR-009-education-as-atlas-data.md)) |

---

## Revision history

| Version | Date | Description |
|---------|------|-------------|
| 1.0 | 2026-12-03 | First full draft, after research and the prototype |

# 02 — Use-Case Model

> **What this is**: what Cadence does, from the user's side. Use cases
> hold the **functional** requirements (Larman, *Applying UML and
> Patterns*, Ch. 5 §5.5, Ch. 6).
>
> **Read it when**: you build or test a feature. Each feature in the
> [Vision](01_Vision.md) points to its use cases here.
>
> **Depth**: all 22 use cases are named; five are written fully dressed
> (⭐). The rest get detail when their iteration starts (Larman Ch. 4
> §4.3).

---

## Actors

| Actor | Kind | Goal |
|---|---|---|
| **Tracker** | Primary, human | Log her cycle, understand it, decide who sees what |
| **Viewer** | Primary, human | See what a Tracker shared with them |
| **Clock** | Supporting, system | Triggers reminders, daily share refresh, check-ins |
| **Cadence server** | Supporting, system | Stores encrypted blobs and relays shared snapshots. Can't read them |

The **Clinician** is not an actor: she prints or sends the report
herself (UC-08). Nothing in Cadence talks to a clinician's system.

---

## Use cases — by name

| ID | Name | Primary actor | Feature | Detailed? |
|----|------|---------------|---------|-----------|
| UC-01 | Log a period day | Tracker | F1 | ⭐ |
| UC-02 | Log signs and feelings for a day | Tracker | F1 | |
| UC-03 | See my calendar | Tracker | F1, F2 | ⭐ |
| UC-04 | Understand a prediction | Tracker | F2 | |
| UC-05 | Learn about today | Tracker | F3 | |
| UC-06 | Explore the Learn tabs | Tracker | F3 | |
| UC-07 | Get a "worth asking a clinician" flag | Tracker | F6 | |
| UC-08 | Make a report for a clinician | Tracker | F6 | |
| UC-09 | Review my cycles | Tracker | F2 | |
| UC-10 | See my patterns | Tracker | F2 | |
| UC-11 | Share with someone | Tracker | F4 | ⭐ |
| UC-12 | Preview what someone sees | Tracker | F4 | |
| UC-13 | Change, pause or stop sharing | Tracker | F4 | ⭐ |
| UC-14 | Answer a sharing check-in | Tracker, Clock | F4 | |
| UC-15 | View a shared cycle | Viewer | F4 | ⭐ |
| UC-16 | Set up Cadence (first run) | Tracker | F1, F5 | |
| UC-17 | Create an account and sync devices | Tracker | F5 | |
| UC-18 | Lock the app and hide notification text | Tracker | F5 | |
| UC-19 | Export or delete my data | Tracker | F5 | |
| UC-20 | Switch mode | Tracker | F1 | |
| UC-21 | Get reminders | Clock | F1 | |
| UC-22 | Check my fertile days, day by day | Tracker | F2, F3 | |

### Short descriptions (the un-starred ones)

- **UC-02** — Pain, feelings, body signs, cervical mucus, waking
  temperature, ovulation (LH) test, sex, notes, custom tags, and a
  "keep this day private" switch. Any day up to today. Predictions are
  **not** shown on this screen (log first, forecast after).
- **UC-04** — "How I worked this out": the cycles used, the weighted
  average, the spread, the luteal length and which marker confirmed it,
  and the track record.
- **UC-05** — The Today card: phase, cycle day, the atlas note for her
  mapped day, one figure, and "because you logged X" when it applies.
- **UC-06** — Learn has eleven tabs. **For you**: where she is today,
  cards picked from her logs, and Cadence's own guides (her fertile
  days, how Cadence predicts, temperature, when to ask a clinician,
  badges). Then the Female Cycle Atlas's ten sections, in the atlas's
  order: Anatomy, Hormones, The cycle, Fertility, The pill, Sex drive,
  Life stages, Ancestry & data, Glossary, Sources. Every number carries
  its provenance badge; the atlas's stated evidence gaps stay visible.
- **UC-07** — A card when her logs cross a FIGO or CDC line (arc42
  §8.11). She can hide it for 30 days.
- **UC-08** — A printable page: last 6 cycles, period lengths, flags,
  patterns, temperature chart. She prints or saves it as PDF.
- **UC-09** — Every cycle with its length and period; stats; "Don't
  learn from this cycle"; answers to "Did you miss logging a period
  here?".
- **UC-10** — A grid of her symptoms around her period start, with
  counts; optional heads-ups ("In past cycles you logged headaches
  around now").
- **UC-12** — Opens the Viewer screen exactly as that person sees it,
  with a "Preview" banner.
- **UC-14** — Every 30 days per share: "Still happy sharing with Alex?"
  Keep, review, or stop.
- **UC-16** — Try sample data, or start fresh: last period start, usual
  period length, usual cycle length (or "not sure"), mode, the three
  promises.
- **UC-17** — Optional. Needed only to share or use a second device.
  Password + recovery code; the server never sees either in plain form.
- **UC-18** — PIN or device unlock; notifications say "Cadence
  reminder" with no period words.
- **UC-19** — Export everything as JSON or CSV. Delete everything: on
  the phone, and on the server if signed in.
- **UC-20** — Just tracking ↔ Hormonal birth control.
- **UC-21** — "Period likely in 2 days", "Log your temperature",
  check-ins. All scheduled on the phone; no push server.
- **UC-22** — The **Fertile days** page (from Today's chance card, the
  Calendar and Learn): a bar for every day of this cycle or the next
  with the pregnancy chance (arc42 §8.8.8), marks for confirmed
  ovulation, LH and fertile-type mucus, a table of every day at 1% or
  more (fertile-day chance and pregnancy chance), and "How the fertile
  window works" — the 6-day window, Wilcox's day-by-day chances with
  their badges, why her days are spread out (her own 8-in-10 ovulation
  range), what makes it sharper, and that no day is zero. Hidden in
  birth-control mode; "Estimate. Not birth control." on every view.
  Added 2026-12-03 at the owner's request.

---

## UC-01: Log a period day ⭐

**Primary actor**: Tracker

**Stakeholders and interests**:
- *Tracker*: wants it fast, even half-asleep; wants predictions to
  update.
- *Viewers she shares period days with*: want to know a period started
  (at the next daily refresh, never instantly).

**Preconditions**: Cadence is set up (UC-16).

**Success guarantee**: the day is saved atomically on the phone;
cycles, predictions, flags and patterns are recomputed; the Today card
shows the new phase; if she shares period days, tomorrow's snapshot
includes it.

**Main success scenario**:
1. Tracker opens Cadence. Today shows "Period today?" with five
   choices: No · Spotting · Light · Medium · Heavy.
2. Tracker taps **Medium**.
3. Cadence saves the day and marks it on the calendar.
4. Cadence sees no bleeding in the previous 7 days, so it starts a new
   cycle on this day ("Day 1").
5. Cadence recomputes the next period range and shows "Cycle day 1 —
   period started" with the updated range.

**Extensions**:
- 2a. Tracker picks **Spotting**: saved, but spotting never starts a
  cycle (atlas: day 1 = first day of full flow).
- 2b. Tracker picks **Heavy**: Cadence also offers "Soaked through a pad
  or tampon in under 2 hours?" (yes/no). Yes may raise the heavy-flow
  flag (UC-07).
- 3a. The save fails (disk full): the old file stays intact
  (`QSaveFile`); Cadence says "Couldn't save — your earlier log is safe"
  and keeps the choice on screen to retry.
- 4a. There *was* bleeding in the last 7 days: the day joins the
  current period; no new cycle.
- 4b. The new cycle makes the previous cycle much longer than usual
  (> 1.6 × her median and > 45 days): Cadence marks it "possible missed
  period" and keeps it out of learning until she answers (UC-09).
- 5a. She is in birth-control mode: the text says "bleed started", and
  no fertility appears.
- *a. Logging a past day: the same flow from the calendar (UC-03,
  tap a day). A future day can't be logged.

**Special requirements**: 2 taps, under 5 s (§10 Q7). Works offline.
Large touch targets (≥ 44 px).

**Frequency**: every day of every period, ~5 times a month.

---

## UC-03: See my calendar ⭐

**Primary actor**: Tracker

**Stakeholders and interests**: *Tracker* wants to plan (trips, exams)
and see the past at a glance, without false certainty.

**Preconditions**: at least a last-period date (from set-up or logs).

**Success guarantee**: nothing changes; she sees the month.

**Main success scenario**:
1. Tracker opens **Calendar**. The current month shows.
2. Each day shows its layers, each with a shape **and** a label in the
   legend (never colour alone):
   - logged period day — filled drop,
   - "period may start" range — light band; most likely start — dashed
     ring; predicted period days — dashed outline,
   - possible fertile days — hatching (hidden in birth-control mode or
     if she turned fertility off),
   - estimated ovulation — small ring; *confirmed* ovulation — filled
     ring with a check,
   - something logged — a dot; private day — a lock.
3. Tracker taps **›** to see next month. Predictions continue up to 3
   cycles ahead, each range wider than the last.
4. Tracker taps a day. A sheet shows what she logged, or for a future
   day, what Cadence expects and how sure it is.
5. Tracker taps **Edit** on a past day → UC-02.

**Extensions**:
- 2a. Fewer than 2 cycles logged: ranges are wide and the legend says
  "Still learning — ranges narrow as you log".
- 2b. She turned predictions off (Settings): only logged data shows.
- 2c. Today is past the end of the range with no period: the range is
  replaced by "Later than your usual range" and a calm explanation card
  (stress, illness and travel can move ovulation; if pregnancy is
  possible, a home test can help — follow its instructions on timing).
- 4a. A day with a flag: the sheet links the flag card (UC-07).

**Special requirements**: month switch < 100 ms; screen-reader labels
read each day's layers in words.

**Frequency**: several times a week.

---

## UC-11: Share with someone ⭐

**Primary actor**: Tracker

**Stakeholders and interests**:
- *Tracker*: wants support without giving up control; wants each
  person to see only what fits them.
- *Viewer*: wants to know when to offer support, without guessing.
- *Owner (developer)*: must never be able to read shared data.

**Preconditions**: signed in (UC-17); Cadence prompts for it at step 1
if not.

**Success guarantee**: a share record exists with a scope and an end
date; an invite code exists, usable once within 48 h; nothing is
visible to anyone until the Viewer accepts.

**Main success scenario**:
1. Tracker opens **Share** and taps **Share with someone**.
2. Tracker types a name ("Alex") and picks a relation (Partner).
3. Cadence shows presets — *Period dates* · *Period + predictions* ·
   *Phase and how to support* · *Custom* — and the scope switches
   behind them:
   period days, predictions, today's phase, fertile-day estimate,
   body signs, feelings, temperature and tests.
   Notes, sex and private days are listed with a lock: **never shared**.
4. Tracker picks *Period + predictions* and adds *today's phase*.
5. Tracker picks how long: until I stop · 1 week · 1 month · 3 months.
6. Cadence shows a summary and **Preview as Alex** (UC-12).
7. Tracker taps **Create invite**. Cadence creates the share and an
   invite code, and shows: "Send this code yourself. It works once, for
   48 hours."
8. Tracker sends the code through her own channel (text, in person).
9. When Alex accepts, the share shows **Active** and the first snapshot
   is published (§6 R2).

**Extensions**:
- 3a. She picks *Custom* with nothing selected: **Create invite** stays
  disabled with the hint "Pick at least one thing to share."
- 7a. Offline: the share is saved as a draft; the invite is created
  when the phone is back online.
- 9a. The code expires unused: status becomes **Expired**; she can make
  a new one.
- 9b. Someone other than Alex uses the code: the Tracker sees "Accepted
  by alex@…" with the Viewer's account name and can stop it at once
  (UC-13).

**Special requirements**: first share in under 60 s (§10 Q6). Plain
words; no colour-only status.

**Frequency**: a few times a year.

---

## UC-13: Change, pause or stop sharing ⭐

**Primary actor**: Tracker

**Stakeholders and interests**:
- *Tracker*: wants changes to work at once and **quietly** — she may be
  stopping because she's unsafe.
- *Viewer*: wants a clear, neutral state, not a mystery.

**Preconditions**: at least one share exists.

**Success guarantee**: the new scope applies to the next snapshot;
pause or stop deletes the server copy immediately; the activity list
records the change (visible to her only).

**Main success scenario** (stop):
1. Tracker opens **Share**, taps **Alex**, then **Stop sharing**.
2. Cadence explains in one line: "Alex will see 'Not shared right now'.
   Anything Alex already saw may still be in their memory or
   screenshots."
3. Tracker confirms.
4. Cadence deletes Alex's snapshot on the server and forgets Alex's
   key on her phone.
5. Next time Alex's app syncs, it deletes its local copy and shows "Not
   shared right now".

**Extensions**:
- 1a. **Change** scope: she toggles switches; the next daily snapshot
  uses the new scope. "Update now" publishes at once.
- 1b. **Pause**: like stop, but her phone keeps Alex's key, so resume
  needs no new invite. Alex sees the same neutral message as stop.
- 1c. **Stop all sharing**: one button on the Share tab, one confirm,
  every share stopped.
- 4a. Offline: the stop is queued and the share is hidden on her phone
  at once; the server copy is deleted on the next connection. The
  snapshot is still unreadable to the server either way.

**Special requirements**: stop never notifies the Viewer by push; the
Viewer finds out only when they open the app (§8.13). Server copy gone
within 5 s when online (§10 Q5).

**Frequency**: rare; must be easy when it happens.

---

## UC-15: View a shared cycle ⭐

**Primary actor**: Viewer

**Stakeholders and interests**:
- *Viewer*: wants a simple answer: is her period near, and how can I
  help?
- *Tracker*: wants the Viewer to see **only** her scope, and to learn
  something useful rather than guess.

**Preconditions**: the Viewer accepted an invite with a Cadence account.

**Success guarantee**: nothing changes on the Tracker's side. The
Viewer's app never asks for more than the scope.

**Main success scenario**:
1. Viewer opens Cadence and taps **Maya's cycle**.
2. Cadence fetches Maya's latest snapshot for this Viewer, decrypts it
   on the Viewer's phone, and shows only the layers in the scope:
   e.g. "Period likely Dec 12–16", today's phase, a read-only calendar.
3. Cadence adds a short Viewer card for the phase ("Luteal: some people
   feel tired or bloated now; others notice nothing. Ask, don't
   assume.").
4. The footer says: "Maya chooses what you see. Updated once a day."

**Extensions**:
- 2a. Share paused or stopped: "Not shared right now." No reason, no
  date.
- 2b. Share expired: the same message.
- 2c. Snapshot older than 3 days: "Last updated 3 days ago."

**Special requirements**: the Viewer cannot see when she logged, what
she didn't share, or that a day is private (§8.13).

**Frequency**: daily or weekly, Viewer's choice.

---

## Sources

- Larman, *Applying UML and Patterns* (3rd ed.), Ch. 4 §4.3, Ch. 5–6.
- Research behind the sharing and flag rules: [research/similar-apps.md](research/similar-apps.md).

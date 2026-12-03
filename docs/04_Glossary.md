# 04 — Glossary

> **What this is**: the words this project uses, each with one agreed
> meaning. It is also the **data dictionary**: formats and validation
> rules (Larman, *Applying UML and Patterns*, Ch. 7 §7.8–7.9).
>
> **Read it when**: a word in a doc, screen or class could mean two
> things. Body terms for users live in the atlas glossary
> (`data/atlas/data/glossary.json`, 207 terms). The **user-facing**
> wording of Cadence's own terms lives in `data/cadence-glossary.json`
> (shown in the app). This file holds the terms the **software** depends
> on, with formats and rules.

---

## The cycle

| Term | Definition / Information | Format | Validation Rules | Aliases |
|------|--------------------------|--------|------------------|---------|
| Day record | Everything logged for one calendar date | JSON object keyed by date | Date ≤ today; at most one per date | Day, log entry |
| Flow | How much she bled that day | `none` · `spot` · `light` · `med` · `heavy` | One per day | Bleeding |
| Spotting | A few drops; needs no pad or tampon | `flow = spot` | **Never starts a period** (atlas: day 1 = first day of full flow) | — |
| Bleeding day | A day with flow `light`, `med` or `heavy` | — | — | Period day |
| Period | A run of bleeding days, gaps of 1 day allowed | Start date + length | Length 1–15 days; > 8 is flagged (FIGO) | Menstruation, bleed |
| Period start | First bleeding day with **no bleeding in the 7 days before**, at least 18 days after the last start — unless she says it is a new period | Date | Under 18 days: Cadence asks "New period, or bleeding between periods?" | Day 1 |
| Bleeding between periods | Bleeding that she says is not a new period | `startsPeriod: false` on the day record | Counts toward the "between periods" flag | Intermenstrual bleeding |
| Cycle | From one period start to the day before the next | Start date + length | Length ≥ 10 days; `open` until the next start | — |
| Cycle day | Days since the period start, counting the start as 1 | Integer ≥ 1 | — | CD |
| Cycle length | Next start − this start | Days | Completed cycles only | — |
| Withdrawal bleed | Bleeding caused by a break in hormonal birth control, not by a cycle | Same as period | Shown with this name in birth-control mode | — |
| Phase | Menstrual · follicular · ovulatory · luteal (atlas `phases.json`) | Enum | Exactly one per day | — |
| Follicular phase | Period start → ovulation. The part that varies most | Days | — | First half |
| Luteal phase | Day after ovulation → day before the next period | Days | Typical 7–17 (Bull 2019) | Second half |
| Luteal length | **Her** luteal phase, learned from confirmed ovulations | Days, 1 decimal | Prior 12.4 until learned | — |
| Ovulation | Release of the egg | Cycle day | — | — |
| Estimated ovulation | Ovulation guessed from predicted cycle length − luteal length | Cycle day | Always labelled "estimate" | — |
| Confirmed ovulation | Ovulation backed by a marker (temperature shift; LH positive) | Cycle day + marker | Screen names the marker | — |
| Marker | An observed sign of ovulation: temperature, LH test, cervical mucus | Enum | — | Signal |
| Waking temperature | Temperature on waking, before getting up | °C, 2 decimals | 35.00–38.50 °C (else rejected as a typo) | BBT |
| Coverline | A line just above the highest of the 6 readings before the rise | °C | Needs 6 readings | — |
| Temperature shift | 3 readings above the previous 6, the 3rd ≥ 0.2 °C above the coverline (else a 4th above it) | Cycle day of first high reading | Readings within 10 days | Three-over-six |
| LH test | Urine ovulation test | `neg` · `pos` | — | OPK |
| Cervical mucus | What she observes | `dry` · `sticky` · `creamy` · `watery` · `eggwhite` | Optional | Discharge |
| Fertile window | The 5 days before ovulation + ovulation day (atlas `fertility.json`) | Date range | — | — |
| Fertile day | A day inside the fertile window: sex that day **could** lead to pregnancy | Date | Not the same as a pregnancy chance — see the next two rows | — |
| Possible fertile days | Cadence's **estimate** of the fertile window, widened by her prediction range | Date range | Never called "safe" outside it | Fertile-day estimate |
| Fertile-day chance | Chance a given day is inside her fertile window (arc42 §8.8.8) | Percent | Never printed as 0%; under 1% → "under 1%" | — |
| Pregnancy chance | Chance one act of unprotected sex on that day leads to pregnancy (her ovulation spread × Wilcox 1995) | Percent, max 33% | Same display rule; always "Estimate. Not birth control." | Risk today |
| *Fertile-day vs pregnancy chance* | The first asks **could** it happen today; the second asks **how likely** it is. A day can be 90% likely fertile and still be a ~30% pregnancy chance | — | Both shown together, with this difference, wherever either appears | — |
| Feeling | One of 9 feelings she can tap for a day: calm, happy, energetic, focused, low mood, anxious, irritable, sensitive, overwhelmed | `feel[]` on the day record | Presence only (no 1–6 severity); any number per day | Mood, emotion |
| Mode | What she's tracking for | `track` · `hbc` (later: `ttc`, `preg`, `peri`) | One at a time | Goal |

## Learning

| Term | Definition / Information | Format | Validation Rules | Aliases |
|------|--------------------------|--------|------------------|---------|
| Learning set | The completed cycles a prediction learns from | ≤ 12 most recent | Excludes excluded and suspected-gap cycles | — |
| Prediction range | Where the next period is likely to start: about 8 in 10 starts should fall inside | Two dates | lo ≤ most likely ≤ hi | Range |
| Most likely day | The single most likely start day inside the range | Date | — | — |
| Prior | What Cadence assumes before it has data: 29 days ± 4 (or her set-up answer), luteal 12.4 | — | Worth 1 cycle of evidence | — |
| Track record | How many past period starts fell inside the range Cadence would have shown | "5 of 6" | Needs ≥ 3 earlier cycles each | Hit rate |
| Suspected gap | A cycle > 45 days and > 1.6 × her median, probably a missed log | Flag on a cycle | Kept out of learning until she answers | Possible missed period |
| Excluded cycle | A cycle she told Cadence not to learn from (illness, travel, a miss) | Flag on a cycle | Still shown in history | Hidden cycle |
| CLD | Cycle length difference: gap between two cycles in a row | Days | — | Variation |
| Atlas day | Her cycle day mapped onto the atlas's 28-day frame | 1–28 | Follicular part stretched, luteal part held | Mapped day |
| Learn tab | One of Learn's 11 sections: *For you* (Cadence) + the atlas's ten, in the atlas page's order | `ltab` id, e.g. `pill` | Deep link `#learn/<id>` | Section |
| Provenance badge | Label on an atlas number: *Published*, *Interpolated* or *Schematic* (atlas `PROVENANCE.md`) | Enum | Every atlas number has one | Badge |
| Evidence gap | An atlas field saying a figure was never measured or isn't reliable | Fields `status`, `caveat`, `critical_gap`, `evidence_gaps` | Always shown, tagged "Evidence gap" | Gap |
| Pattern | A sign that repeats at the same place in her cycle | Sign + window + count | ≥ 3 cycles and ≥ 60% of its logs in one 3-day window | Insight |
| Heads-up | A pattern whose window is in the next 3 days | Card | Can be turned off | — |
| Health flag | Her logs crossed a published threshold | Card + source | Never names a condition | Flag |
| Provenance | Where an atlas number comes from | `published` · `interpolated` · `schematic` | Badge always shown | — |

## Sharing and privacy

| Term | Definition / Information | Format | Validation Rules | Aliases |
|------|--------------------------|--------|------------------|---------|
| Tracker | The person whose cycle it is | Role | Only she can change anything | Owner |
| Viewer | Someone a Tracker shares with | Role | Read-only | Connection |
| Share | One Tracker → one Viewer link with a scope and an end | Record | Status: `invited` · `active` · `paused` · `expired` · `stopped` | — |
| Scope | What one Viewer may see | Set of: `period`, `predict`, `phase`, `fertile`, `body`, `feel`, `signals` | ≥ 1 item; never `notes`, `sex` or private days | — |
| Snapshot | The filtered, encrypted copy for one Viewer | Sealed box, padded to 16 KB steps | Refreshed ≤ 1 / day + "Update now"; server keeps only the latest | — |
| Shared view | What a snapshot contains before encryption: only the scope's layers | JSON | Never contains private days, notes or sex | SharedView |
| Viewer key | The Viewer's public key; snapshots are sealed to it | 32 bytes (X25519) | Forgotten by her phone on stop; kept on pause | — |
| Fingerprint | Six words both phones show, to check no one swapped keys | 6 words | Optional check | Safety words |
| Invite code | How a Viewer accepts a share | `CDN-XXXX-XXXX` | Works once, 48 h | — |
| Private day | A day she marked private | `private: true` on the day record | Never in any snapshot | — |
| Check-in | "Still happy sharing with Alex?" | Card | Every 30 days per share | — |
| Vault | Her encrypted log on the server, for sync | Ciphertext + revision | — | Sync copy |
| Recovery code | Second way to unlock the vault if the password is lost | 24 words | Shown once at sign-up | — |
| Tombstone | A record that a day was deleted, so sync doesn't bring it back | Date + deleted flag | Kept 1 year | — |

## Sources

- Larman, *Applying UML and Patterns* (3rd ed.), Ch. 7 §7.8–7.9.
- Body definitions and the 28-day frame: `data/atlas/` (PROVENANCE.md, fertility.json).
- Bull et al. 2019 (luteal 12.4, range 7–17); FIGO 2018; three-over-six: [research](research/similar-apps.md).

# Cadence — Architecture (arc42)

> **What this is**: the single architecture document for Cadence, in the
> 12 sections of the [arc42](https://arc42.org) template. It is the
> *Software Architecture Document* in [08_DevelopmentCase.md](08_DevelopmentCase.md).
>
> **Read it when**: you need the big picture (§1, §3, §4, §5 — ten
> minutes), the rules behind the features (§8), or the reasons (§9).
>
> **State**: elaboration. §1–§4 and §8 are decided (with Proposed ADRs).
> §5 is **built** for `core/`, `services/`, `vm/` and `ui/` (a local
> tracker on Windows); the sharing services, `server/` and §7 are still a
> sketch. The prototype (`prototypes/cadence-prototype/`) implements
> §8.8–§8.13 in JavaScript and the C++ core matches it on the golden
> fixture.
>
> *Structure and hints adapted from [arc42](https://arc42.org) by Gernot
> Starke and Peter Hruschka, [CC BY-SA 4.0](https://arc42.org/license/).*

**Architecture** (the big structural choices): the parts, how they connect,
and why — the decisions that are expensive to change later.

| # | Section | Answers |
|---|---|---|
| 1 | [Introduction and goals](#1-introduction-and-goals) | What must it do, and which quality matters most? |
| 2 | [Constraints](#2-constraints) | What can't we choose? |
| 3 | [Context and scope](#3-context-and-scope) | Who and what does it talk to? |
| 4 | [Solution strategy](#4-solution-strategy) | The few big ideas |
| 5 | [Building block view](#5-building-block-view) | The parts and their jobs |
| 6 | [Runtime view](#6-runtime-view) | Key scenarios, step by step |
| 7 | [Deployment view](#7-deployment-view) | Where it runs |
| 8 | [Crosscutting concepts](#8-crosscutting-concepts) | Rules that apply everywhere |
| 9 | [Architecture decisions](#9-architecture-decisions) | Index of the ADRs |
| 10 | [Quality requirements](#10-quality-requirements) | Testable quality scenarios |
| 11 | [Risks and technical debt](#11-risks-and-technical-debt) | What could hurt |
| 12 | [Glossary](#12-glossary) | Words |

**One fact, one home.** Where arc42 overlaps the UP documents, this file
links instead of copying:

| arc42 section | Home of the fact | What stays here |
|---|---|---|
| 1.1 Requirements | [01_Vision](01_Vision.md), [02_UseCaseModel](02_UseCaseModel.md) | A one-table summary |
| 2 Constraints | [03 "+"](03_SupplementarySpecification.md) | The constraints that shape the design |
| 10 Quality | [03](03_SupplementarySpecification.md) holds the wish in words | The **testable** scenario (Q-numbers) |
| 11 Risks | [05_RiskList](05_RiskList.md) | Top risks + technical debt |
| 12 Glossary | [04_Glossary](04_Glossary.md) | Nothing |

---

## 1. Introduction and goals

### 1.1 Requirements overview

Cadence is a cycle calendar that **learns** her body, **explains** each
day, and **shares** only what she chooses ([Vision](01_Vision.md)).

| Module | Core capability | Use cases | Status |
|---|---|---|---|
| Log | Period, signs, feelings, markers, notes, private days | UC-01, UC-02 | prototyped |
| Calendar | Month view with logged and predicted layers | UC-03 | prototyped |
| Cycle engine | Derive periods and cycles; detect gaps | UC-01, UC-09 | prototyped |
| Predictor | Ranges from her history; markers; luteal learning; track record; per-day chance | UC-03, UC-04, UC-22 | prototyped |
| Patterns | Signs that repeat around her period; heads-ups | UC-10 | prototyped |
| Flags | Published thresholds → "worth asking a clinician"; report | UC-07, UC-08 | prototyped |
| Learn | "For you" + the atlas's ten sections as tabs, with provenance | UC-05, UC-06 | prototyped |
| Sharing | Scoped, encrypted snapshots; preview; stop; check-ins | UC-11 … UC-15 | prototyped (no server) |
| Account & sync | Optional account; E2E vault | UC-17 | planned |
| Privacy controls | Lock, discreet notifications, export, delete | UC-18, UC-19 | partly prototyped |

### 1.2 Quality goals (most important first)

| # | Quality | Why it matters here | Scenario |
|---|---|---|---|
| QG1 | **Privacy** | Cycle data is intimate; leaks have hurt users ([research §7](research/similar-apps.md#7-privacy)) | Q3, Q10 |
| QG2 | **Honesty** | False certainty causes pregnancies and mistrust ([research L2–L3](research/similar-apps.md#1-the-short-version)) | Q4, Q9 |
| QG3 | **Her control** over sharing | Sharing can turn into control ([research §6](research/similar-apps.md#6-sharing)) | Q5 |
| QG4 | **Low-effort logging** | Predictions only learn from what she logs | Q6, Q7 |
| QG5 | **Reliability** of her record | Years of history must never be lost to a crash | Q2 |

### 1.3 Stakeholders

| Who | Expects from the architecture |
|---|---|
| Tracker (Maya) | Her data stays hers; predictions she can understand; sharing she can stop |
| Viewer (Alex) | A clear, simple view; no surprises |
| Owner (developer) | Code readable in six months; pure `core/` that tests fast; no way to read users' data even if asked |
| Future maintainer | Every big decision explained (§9); every threshold sourced (§8.11) |
| Reviewer / teacher | Patterns and trade-offs named; diagrams that match the code |

---

## 2. Constraints

| Constraint | Type | Why / source |
|---|---|---|
| C++17, CMake, Qt 6 (Quick/QML) | Technical | Portfolio stack; [ADR-011](adr/ADR-011-qml-for-a-phone-first-ui.md) |
| libsodium for all cryptography | Technical | [ADR-005](adr/ADR-005-encrypt-end-to-end.md); known from EyesOff, IronLog |
| No third-party SDKs | Technical | [ADR-010](adr/ADR-010-no-third-party-sdks.md) |
| Android APK + WebAssembly web app + Windows; no app stores, no Mac | Technical | [ADR-003](adr/ADR-003-phones-without-stores.md) |
| One small VPS behind Caddy | Technical | [ADR-002](adr/ADR-002-deploy-behind-caddy.md) |
| Atlas bundle is the education source | Content | [ADR-009](adr/ADR-009-education-as-atlas-data.md) |
| No contraceptive or diagnostic claims | Regulatory | [03 "+"](03_SupplementarySpecification.md), ADR-008, ADR-012 |
| One developer, part-time | Organisational | Student schedule |
| UP docs + arc42 + ADRs + question bank | Convention | Project template |

---

## 3. Context and scope

![Context](../diagrams/rendered/context.png)

Source: [`diagrams/context.puml`](../diagrams/context.puml).

### Business context

| Partner | Gives the system | Gets from the system |
|---|---|---|
| Tracker | Logs, settings, scopes, invite decisions | Calendar, predictions, explanations, flags, report |
| Viewer | Acceptance of an invite | The shared view she chose |
| Clinician *(outside)* | — | A report she prints or sends herself |
| Female Cycle Atlas *(bundled)* | Education content with provenance | — |

### Technical context

| Channel | Protocol / format | Notes |
|---|---|---|
| App ↔ cadence-server | HTTPS + JSON through Caddy | Bodies are ciphertext (vault, snapshots); §7 |
| App ↔ OS notifications | Local notifications | Scheduled on the phone; no push server sees anything |
| App ↔ files | JSON in the app's data folder | `QSaveFile`; web app: IndexedDB mount |
| App ↔ printer / PDF | OS print dialog | Report (UC-08) |

**Not in scope**: wearables, health-record systems, any other server.

---

## 4. Solution strategy

| Goal or problem | Approach | Details |
|---|---|---|
| QG1 Privacy | The phone is the home of the log; the server only stores ciphertext; no SDKs | §8.4, ADR-004, 005, 010 |
| QG2 Honesty | Ranges + track record; markers beat the calendar; chance not safe days; provenance badges | §8.7–8.9, §8.12, ADR-007, 008, 009 |
| QG3 Her control | One scope per Viewer; filter is a pure function on her phone; daily snapshots; quiet stop | §8.13, ADR-006 |
| QG4 Low effort | 2-tap period log on Today; everything else optional | §8.14, UC-01 |
| QG5 Reliability | Atomic saves; per-day merge; schema version | §8.2 |
| Testability | Every rule in pure C++ (`core/`, no Qt); the prototype and the core share golden fixtures | §8.5 |

---

## 5. Building block view

### 5.1 Level 1

![Building blocks](../diagrams/rendered/building_blocks.png)

Source: [`diagrams/building_blocks.puml`](../diagrams/building_blocks.puml).
Built: `core/`, `services/` (local parts, app lock, reminders, `Crypto`
and sharing), `vm/`, `ui/`, and `server/`, which stores sealed
snapshots and invite hand-offs. Planned: accounts, sync and a server
fit for the internet.

| Block | Responsibility | Depends on | Code |
|---|---|---|---|
| `ui/` | QML screens: Today, Calendar, Log sheet, Insights, Learn, Settings, Set-up *(built)*; Share, Viewer *(planned)* | `vm/` | `ui/*.qml` |
| `vm/` | View models: one per screen; thin; Qt properties and invokables; all rule-dependent wording | `services/`, `core/` | `vm/TodayVM`, `vm/CalendarModel`, `vm/LogVM`, `vm/InsightsVM`, `vm/LearnVM`, `vm/SettingsVM` |
| `services/` | Qt Core: files, atlas loading, crypto, network, notifications; the `CycleService` controller | `core/`, Qt, libsodium | `services/` |
| `core/` | Pure C++ rules: cycles, predictions, markers, patterns, flags, sharing filter, atlas mapping | nothing | `core/` |
| `data/atlas/` | Education content (JSON) with provenance | — | `data/atlas/` |
| `server/` | `cadence-server`: accounts, vaults, shares, invites, snapshots — all ciphertext | Qt HTTP Server | `server/` |

Downward dependencies only: `ui → vm → services → core`. `core/` builds
and tests on any machine with no Qt — the same shape as IronLog.

### 5.2 Level 2 — `core/`

![Domain model](../diagrams/rendered/domain_model.png)

Source: [`diagrams/domain_model.puml`](../diagrams/domain_model.puml).

As built, a few jobs share a file: `CycleDeriver.h` holds `deriveCycles`
and `detectGaps` (the `GapDetector`); `OvulationDetector.h` holds the
three strategies and the resolver; `Predictor.h` holds `analyze()` — the
predictor, track record, atlas-day mapping and phase in one pure
function, as in the prototype's `analyze`. `CycleLog` has no tombstones
or merge yet (they arrive with sync).

| Class | Job | GRASP / pattern |
|---|---|---|
| `Date` | Days since epoch; no time zone | Value object |
| `DayRecord` | One date's log (flow, signs, markers, note, private) | Information Expert for "what was logged" |
| `CycleLog` | All day records + tombstones; upsert, remove, merge | Aggregate root; Creator of `DayRecord` |
| `CycleDeriver` | `CycleLog` → periods and `Cycle`s (§8.8.1) | Pure Fabrication |
| `GapDetector` | Marks suspected gaps | Pure Fabrication |
| `OvulationDetector` (interface) | `TemperatureShift`, `LhSurge`, `MucusPeak` | Polymorphism / Strategy |
| `OvulationResolver` | Picks the strongest marker per cycle | Controller of the strategies |
| `Predictor` | Learning set → `Prediction` + `Explanation` (§8.8) | Pure Fabrication |
| `TrackRecord` | Backtests past predictions | Pure Fabrication |
| `PatternFinder` | Signs near period start → `Pattern`s (§8.10) | Pure Fabrication |
| `FlagRules` + `Rules.h` | Thresholds → `HealthFlag`s (§8.11) | Table-driven rules |
| `AtlasDayMapper` | Her cycle day → atlas day 1–28 | Pure function |
| `PhaseOf` | Today's phase | Pure function |
| `ShareScope`, `ShareFilter`, `SharedView` | Her log + prediction + scope → what one Viewer may see (§8.13) | Pure Fabrication; Protected Variations (the only path data takes to a Viewer) |

### 5.3 Level 2 — `services/`

Built: `CycleService`, `JsonStore` (with `JsonCodec`), `AtlasLibrary`,
`AppLock`, `ReminderService`, `Platform`, `Crypto`, `WordCode`,
`SnapshotCodec`, `ShareService` (the network client) and `Sharing`
(shares, invites, daily publish, pause/stop, check-ins, and the
Viewer's side, which the table below calls `ViewerService`).
`VaultSync` is planned.

| Class | Job |
|---|---|
| `CycleService` | Holds the `CycleLog`; every edit goes through it; recomputes and emits `changed()` (Observer via signals, as in IronLog) |
| `JsonStore` | Load/save with `QSaveFile`, schema version, corrupt file moved aside |
| `AtlasLibrary` | Loads `data/atlas/`; returns values with `Provenance` |
| `Crypto` | The only class that calls libsodium: vault lock/unlock, password and recovery keys, seal/open of snapshots |
| `WordCode` | Bytes as words: the 24-word recovery code and the 6-word fingerprint (BIP-39 English list) |
| `SnapshotCodec` | A `SharedView` as bytes; dates only; an unshared layer is absent |
| `AppLock` | PIN check (PBKDF2-HMAC-SHA256, stretched), wait after wrong tries; guards the screen, does not encrypt the file |
| `Platform` | The few calls into the phone's own API (hide the screen from recent apps) |
| `VaultSync` | GET → merge per day → PUT with revision; 409 retry |
| `ShareService` | Invites, daily publish, stop/pause, check-in dates, activity list |
| `ViewerService` | Fetch, verify, open, cache, delete-on-404 |
| `ReminderService` | Local notifications from `core`'s `planReminders`; discreet text; Android only so far |

---

## 6. Runtime view

### R1 — Log a period day and see the new prediction (UC-01)

![R1](../diagrams/rendered/runtime_log_and_predict.png)

Source: [`diagrams/runtime_log_and_predict.puml`](../diagrams/runtime_log_and_predict.puml).

1. Log sheet → `LogVM::setFlow(today, Medium)`.
2. `CycleService::upsertDay` → `CycleLog::upsert`.
3. `JsonStore::save` writes a temp file, then renames (`QSaveFile`).
4. `CycleService::recompute`: `CycleDeriver` → `GapDetector` →
   `OvulationResolver` → `Predictor` → `TrackRecord` → `FlagRules` →
   `PatternFinder`.
5. `changed()` → `TodayVM`, `CalendarModel` refresh. Under 50 ms (Q8).

### R2 — A share's life: publish, view, stop (UC-11, UC-15, UC-13)

![R2](../diagrams/rendered/runtime_share.png)

Source: [`diagrams/runtime_share.puml`](../diagrams/runtime_share.puml).

1. **Publish** (once a day, or "Update now"): `ShareService` asks
   `ShareFilter` for Alex's `SharedView` → JSON → pad to 16 KB →
   `Crypto::seal(alexPublicKey)` + sign → `PUT /v1/snapshots/{shareId}`.
   The server overwrites the previous blob.
2. **View**: Alex's `ViewerService` → `GET /v1/snapshots/{shareId}` →
   verify Maya's signature → open → render only what's there.
3. **Stop**: Maya taps Stop → `DELETE /v1/snapshots/{shareId}` and
   `DELETE /v1/shares/{shareId}` → her phone forgets Alex's key.
   Next time Alex opens: `404` → cache deleted → "Not shared right now".

### R3 — Temperature confirms ovulation and narrows the range (learning)

![R3](../diagrams/rendered/prediction_flow.png)

Source: [`diagrams/prediction_flow.puml`](../diagrams/prediction_flow.puml).

1. She logs waking temperatures each morning.
2. On the third high reading, `TemperatureShift` finds the shift:
   ovulation = the day before the first high reading.
3. `Predictor` switches from "cycle length" to "ovulation + her luteal
   length": the next-period range shrinks (e.g. 7 days → 3 days).
4. When the period comes, the cycle's luteal length joins her luteal
   history; future estimates use it.

---

## 7. Deployment view

![Deployment](../diagrams/rendered/deployment.png)

Source: [`diagrams/deployment.puml`](../diagrams/deployment.puml).
The standard pattern from the template ([ADR-002](adr/ADR-002-deploy-behind-caddy.md),
[ADR-003](adr/ADR-003-phones-without-stores.md)).

### 7.1 Server

| Item | Value |
|---|---|
| Hostname | `cadence.<domain>` (A record → box; DNS on Cloudflare) |
| Caddy | `/etc/caddy/sites/cadence.caddy`: API → `127.0.0.1:8083`; `/app/` → web app; `/download/` → APK |
| Service | `/etc/systemd/system/cadence.service`, user `cadence`, `--bind 127.0.0.1 --port 8083 --data /var/lib/cadence` |
| Data | `/var/lib/cadence/…` — ciphertext only; all writes atomic (`QSaveFile`) |
| Backups | `app-backup@cadence.timer`, nightly 03:00 → `/var/backups/cadence`, 30 days. Backups hold only ciphertext |

Port 8083 is a proposal: on the box TickTimer has 8080, Financio 8081
and IronLog 8082; check `ss -ltnp` first. **Not deployed yet**: the
steps and the deploy log are in [`rollout/`](rollout/README.md). There
is no web build, so no `/app/` yet.

What the server does for itself, since there are no accounts to hold
anyone to: 120 requests a minute and 20 new shares or invites an hour
per client (the address Caddy saw), at most 5000 snapshots and 1000
invites on disk, a snapshot not refreshed for 90 days deleted, an
invite after 48 hours, idle connections dropped after 15 seconds, and
no request ever logged.

### 7.2 Clients

| Platform | Artifact | Distribution |
|---|---|---|
| Android | Signed APK | `https://cadence.<domain>/download/` **and** GitHub release |
| iPhone / browsers | Qt WebAssembly bundle | `https://cadence.<domain>/app/` |
| Windows | Zip | GitHub release |

### 7.3 Which block runs where

| Building block (§5) | Runs in |
|---|---|
| `core/`, `services/`, `vm/`, `ui/`, `data/atlas/` | Android APK, web app, Windows |
| `server/` | Server only |
| `Reminders` (background) | Android and Windows only; the web app has no notifications (ADR-003) |

---

## 8. Crosscutting concepts

### 8.1 Domain model

See §5.2 and [`diagrams/domain_model.puml`](../diagrams/domain_model.puml).
The key relation: **a `Cycle` is derived, never stored.** Only
`DayRecord`s are stored; cycles, periods, predictions, patterns and flags
are recomputed from them. One fact, one home — in the data too.

### 8.2 Persistence

| Rule | Why | Enforced by |
|---|---|---|
| Every save is atomic (`QSaveFile`) | A crash must leave the old file intact | Kill-mid-save test (Q2) |
| File = `{ "schema": 1, "days": {date: DayRecord}, "excluded": [...], "answers": {...}, "settings": {...}, "shares": [...] }` | Derived data is never stored | Load tests |
| Day record fields: `flow`, `soak`, `startsPeriod`, `pain[]`, `feel[]`, `body[]`, `mucus`, `temp`, `tempOff`, `lh`, `sex`, `note`, `tags[]`, `private` | All optional except the date key | Glossary data dictionary |
| Schema version in the file; older files migrate on load | Old files still open after an upgrade | Fixtures per version |
| Corrupt file → moved aside, user told, never overwritten | Don't destroy what might be recovered | IronLog pattern |
| Sync merges per day: newer edit wins; deletes are tombstones (kept 1 year) | Two devices, offline edits | Merge tests (IronLog ADR-015 pattern) |

### 8.3 Error handling

- `core/` never throws for bad user data; it returns empty results
  (no cycles yet → `Prediction` from the prior only, flagged "learning").
- Temperatures outside 35.00–38.50 °C are rejected at the log sheet as
  a typo.
- Network errors are normal: everything queues; the UI says "Will sync
  when you're online", never a modal.
- A snapshot that fails verification on the Viewer's phone is dropped
  and the Viewer sees "Couldn't open Maya's update" — never partial data.

### 8.4 Security and privacy

| Rule | Why | Enforced by |
|---|---|---|
| Vault and snapshots are libsodium ciphertext; keys never leave the phone in plain form | QG1 | ADR-005; Q3 |
| Password → Argon2id; separate login hash; recovery code shown once | Lost password ≠ lost vault | E1 spike |
| Snapshots padded to 16 KB steps; date-only timestamps | Size and time leak meaning | `ShareService` tests |
| No third-party SDKs; app contacts only `cadence.<domain>` | Flo's leak path | ADR-010; Q3 host check |
| App lock: PIN or device unlock; re-lock after 1 min in background | Phone in someone else's hands | UI test |
| Notifications discreet by default | Lock screens are public | Settings default |
| Diagnostics show counts and versions only | Bug reports must not leak | 03 SU5 |
| Export is plain JSON/CSV **she** saves; delete removes phone + server copies | Her data, her choice | UC-19 |
| Server keeps no names; only account ids, share ids, ciphertext, revisions | Less metadata | Server schema review |

### 8.5 Testing

| Level | What | Tool |
|---|---|---|
| Unit (core) | Every rule at its boundary: period start (6 vs 7 days), gap factor, FIGO 38/39, 3-over-6 with 0.19 vs 0.20 | Catch2 |
| Property | Random logs × random scopes: no private day, note or sex ever in a `SharedView` (Q10) | Catch2 generators |
| Golden fixtures | `tests/fixtures/maya.json` (exists: written by the prototype's tests) → expected cycles, ranges, patterns, flags; C++ must match it | Catch2 + `node --test` |
| Backtest | Synthetic users with known variability: coverage 75–90% (Q9) | Catch2 |
| Persistence | Kill mid-save 100× (Q2); migrate every schema version | QtTest |
| Privacy | Traffic capture + grep for 20 planted values; host allow-list (Q3) | mitmproxy + script |
| Content | Every schematic atlas field rendered with a badge; every atlas file loaded and current; every anatomy part and hormone has a drawing; forbidden-words scan of UI text **and** shown atlas text (Q4) | QtTest + script |
| UI | 2-tap log (Q7); screen-reader labels | QtTest + manual |

### 8.6 Logging and diagnostics

No remote logging, ever. Local debug logs (developer builds only) never
contain dates, values or notes — only event names and counts. On the
phone: Settings → About → Diagnostics (versions, counts).

### 8.7 Honesty rules (wording)

| Never say | Say instead |
|---|---|
| "Safe day", "can't get pregnant", "infertile" | Nothing (unmarked), or "lower chance — not zero" |
| "Your period will start on Dec 14" | "Likely Dec 12–16 (most likely Dec 14)" |
| "You ovulated on day 15" (calendar only) | "Estimated ovulation around day 15" |
| "You have PCOS / PMDD / anaemia" | "Worth mentioning to a clinician" + what was seen |
| "Abnormal", "irregular" (as judgement) | "Your cycles moved by 11 days this year" |
| "You'll feel irritable tomorrow" | "In past cycles you logged irritability around now (3 of 6)" |
| A schematic number with no badge | The number + *Schematic* badge |
| "0% chance" | "under 1%" — no day has zero chance |

### 8.8 Prediction model

Spec for `CycleDeriver`, `GapDetector`, `Predictor` and `TrackRecord`
([ADR-007](adr/ADR-007-predict-from-her-own-history.md)). Every constant
lives in `core/Rules.h`.

#### 8.8.1 Periods and cycles

1. A **bleeding day** has flow light, medium or heavy. Spotting never
   counts.
2. A bleeding day **starts a period** when there was no bleeding in the
   7 days before it **and** it is ≥ 18 days after the last start —
   unless she answered "new period" (`startsPeriod: true`) or "between
   periods" (`false`).
3. A period runs through bleeding days with gaps of at most 1 day.
4. Cycle length = next start − this start. The last cycle is open.

#### 8.8.2 Learning set

- Completed cycles, newest first, at most **12**.
- Skip cycles she **excluded**, and **suspected gaps**: length > 45 and
  > 1.6 × the median of her other cycles, unless she answered "it really
  was that long".

#### 8.8.3 Next period

| Step | Formula | Constant |
|---|---|---|
| Prior | μ₀ = set-up answer or 29; σ₀ = 2.5 if she gave a length, else 4 | `kPriorMean`, `kPriorSd` |
| Weights | w_k = 0.85^k, k = 0 for the newest | `kDecay = 0.85` |
| Mean | μ = (Σ w_k x_k + κ μ₀) / (Σ w_k + κ) | `kPriorWeight κ = 1` |
| Spread | σ = √((Σ w_k (x_k − μ)² + κ σ₀²) / (Σ w_k + κ)), at least 1 | `kMinSd = 1` |
| Range | most likely = start + round(μ); lo/hi = start + round(μ ∓ 1.28 σ) | `kZ80 = 1.28` |
| Period length | weighted mean of the last 6 periods (prior: set-up or 5) | `kPeriodWindow = 6` |
| Later cycles | k-th next cycle: start + k·μ, spread σ·√k; show 3 | `kCyclesAhead = 3` |
| Late | today > hi with no period → state "later than your usual range" | — |

#### 8.8.4 Ovulation, luteal length and markers

| Step | Rule |
|---|---|
| Her luteal length L | From cycles with a temperature- or LH-confirmed ovulation: ℓ = cycle length − ovulation day. L = (Σℓ + 12.4) / (n + 1); σ_L likewise with prior 1.5, at least 1 |
| Estimate (no marker) | Ovulation day ≈ round(μ) − L; range round(μ ∓ 1.28σ) − L |
| Marker this cycle | Ovulation day o confirmed → next start = start + o + round(L), range ± 1.28 σ_L |
| Possible fertile days | From (earliest ovulation − 5) to latest ovulation; after a temperature-confirmed ovulation, stops at o |

#### 8.8.5 Track record

For each completed cycle with ≥ 3 earlier usable cycles, re-run §8.8.3
using only the earlier cycles and check whether the real start fell
inside [lo, hi]. Show "N of the last M" (M ≤ 6).

#### 8.8.6 Atlas day

With her expected length C and ovulation day O = C − round(L):
cycle day d ≤ O → atlas 1 + (d − 1)·13/(O − 1); d > O → atlas
14 + (d − O)·14/(C − O); clamp 1–28. The follicular part stretches; the
luteal part holds (atlas `PROVENANCE.md`).

#### 8.8.7 Phase today

Menstrual if bleeding today or cycle day ≤ her period length; else
follicular before O − 1, ovulatory O − 1 … O + 1, luteal after.
Birth-control mode: "On hormonal birth control" instead of phases.

#### 8.8.8 Chance of a fertile day, and of pregnancy (percentages)

Owner's request (2026-12-03). For any date n, with her ovulation estimate
for that cycle at date o and spread s:

| Step | Rule |
|---|---|
| Spread s | No marker: √(σ² + σ_L²). LH positive: 1 day. Temperature-confirmed: 0 (known). Future cycles: also add the spread of that cycle's start |
| Ovulation chance per day | P(ovulation on day j) from a normal curve around o with spread s, one day wide |
| Fertile-day chance | win(n) = Σ P(ovulation on n + k), k = 0 … 5 (the window is the 5 days before ovulation + ovulation day) |
| Pregnancy chance | preg(n) = Σ P(ovulation on n + k) × c(−k), with c = 10, 16, 14, 27, 31, 33% for 5 … 0 days before ovulation (Wilcox 1995; −5 and 0 published, the rest interpolated) |
| Words | preg < 5% lower, < 15% medium, else higher; "lower — after ovulation" once temperature confirmed it |
| Display | Whole percent; under 1% prints "under 1%"; always with "Estimate. Not birth control." and the *Interpolated* badge |

The model's tails are thinner than real life (ovulation from day 8 to
day 60 in Wilcox 2000), which is one more reason never to print 0%.

**Where it shows**: Today ("Your chance today"), the day sheet for any
date, and the **Fertile days** page (UC-22), which lists every day of
this cycle or the next. Each future cycle gets its own estimate: its
ovulation spread adds the spread of its own start
(`chanceSeries`/`chanceOnDate` in the prototype's `engine.js`).

### 8.9 Markers (`OvulationDetector` strategies)

| Strategy | Rule | Confidence label |
|---|---|---|
| `TemperatureShift` | Skip readings marked "disturbed" (illness, alcohol, poor sleep). Three readings each above the previous six, the third ≥ 0.2 °C above the coverline (= max of the six); else four above it. The six must span ≤ 10 days. Ovulation = day before the first high reading | **Confirmed** |
| `LhSurge` | First positive test in the cycle → ovulation the next day (24–36 h) | **Likely** |
| `MucusPeak` | Last egg-white or watery day before a drier day | **Possible** — never overrides the others |

`OvulationResolver` order: temperature > LH > mucus > calendar estimate.

### 8.10 Patterns and heads-ups

| Step | Rule |
|---|---|
| Offsets | Each logged sign gets an offset from the **nearest** period start (−10 … +7 days) |
| Windows | Slide a 3-day window; count **distinct cycles** with the sign inside |
| Pattern | ≥ 3 cycles in the best window **and** ≥ 60% of that sign's logs fall in it |
| Words | "Headache: 4 of your last 6 cycles, 1–3 days before your period" |
| Heads-up | The window overlaps the next 3 days (relative to the most likely start). Off switch in Settings |
| Never | Shown on the log sheet (log first) |

### 8.11 Health flags (rules table)

| Flag | Fires when | Source | Off in birth-control mode |
|---|---|---|---|
| Cycle length | ≥ 2 of the last 6 cycles < 24 or > 38 days | FIGO 2018 | ✓ |
| Regularity | ≥ 4 cycles in 12 months and longest − shortest > 9 days | FIGO 2018 (7–9 by age; 9 used) | ✓ |
| Long period | Any of the last 3 periods > 8 days | FIGO 2018 | |
| Heavy flow | "Soaked through in under 2 h" on ≥ 2 days in one period, or in 2 of the last 3 periods | CDC | |
| Between periods | Bleeding she marked "between periods" in 2 of the last 3 cycles | FIGO 2018 | |
| No period | ≥ 3 × her usual cycle (regular, σ ≤ 4) or ≥ 183 days (irregular) since the last start | StatPearls | ✓ |

Each card: what was seen, why it can matter, the source, "This isn't a
diagnosis", **Make a report**, **Hide for 30 days**.

### 8.12 Education content and provenance

- `AtlasLibrary` returns every number as `{value, provenance}`.
- Badges: **Published** (quote it), **Interpolated** (anchors real,
  gaps filled), **Schematic** (shape only — never a measurement).
- Today card: atlas note for her atlas day, phase body/mind text, one
  day-linked figure, and "because you logged X" (e.g. cramps →
  prostaglandins).
- "Picked for you": unread cards that match the phase and her recent
  logs.
- **Learn tabs** (UC-06): For you · Anatomy · Hormones · The cycle ·
  Fertility · The pill · Sex drive · Life stages · Ancestry & data ·
  Glossary · Sources. The ten atlas tabs follow the order of the atlas's
  own page (`reference/female-cycle-atlas.html`) and read only
  `data/atlas/`. Each anatomy part and hormone has a drawing from
  `figures.js`; the part → drawing table is copied from the atlas page.
- **Show every field, gaps included**: long sections (The pill, Sex
  drive) use a generic renderer over the JSON, so no field is dropped.
  Fields named `status`, `caveat`, `critical_gap`, `evidence_gaps`
  get an **Evidence gap** tag — the atlas's PROVENANCE asks for them to
  be kept.
- **The pill** opens with "To learn from, not a prescription. Talk to a
  clinician before starting, stopping or switching."
- **Phone layout**: wide drawings (over 480 units) keep 85% of their
  size and scroll sideways; tables with long text become stacked rows.
- **Glossary**: the atlas's 207 body terms plus Cadence's own terms
  (`data/cadence-glossary.json`, tagged "Cadence", listed first). Search
  ranks: name starts with the query → name contains it → definition
  contains it.
- **Tappable terms**: app words next to a number (*pregnancy chance*,
  *fertile-day chance*, *cycle day*) are underlined; a tap opens the
  definition in a sheet. A test fails if an underlined word has no
  definition.
- **"What's the difference?"**: a fold-out on the Today chance card and at
  the top of the Fertile days page. It says what each chance asks and
  shows today's two numbers side by side (e.g. 57% likely fertile, 10%
  pregnancy chance).

### 8.13 Sharing model

| Concept | Rule |
|---|---|
| Scope items | `period` (logged + predicted period days), `predict` (next 3 ranges), `phase` (today's phase name), `fertile` (possible fertile days; only in tracking mode with fertility shown), `body` (pain + body signs, last 7 days), `feel` (feelings, last 7 days), `signals` (temperatures, LH, mucus, this cycle) |
| Never | Notes, sex, tags, private days, flags, patterns |
| Private days and predictions | A private day is left out of every shared layer, but predictions still learn from it — so a Viewer may see a range that private days helped shape. Said in the log sheet's help text |
| Phase without period | Phase name only — no cycle day |
| Fertile without period | Allowed; shows the days, not the period dates |
| Publish | When the app opens and today's snapshot is missing; Android also in the background; "Update now" |
| Server | Keeps the latest snapshot per share only |
| Stop / pause / expire | Server copy deleted; Viewer sees "Not shared right now" for all three |
| Check-in | 30 days after creation or the last "keep" |
| Activity | Her phone keeps a list: created, scope changed, paused, stopped — never synced to Viewers |
| Viewer education | One short card per phase for Viewers: what some people feel, and "ask, don't assume" |

### 8.14 Accessibility and language

Never colour alone (every layer has a shape and a legend label); text
scales to 200%; reduce-motion respected; screen readers read day layers
as words; touch targets ≥ 44 px; plain words, short sentences; the UI
says "you".

### 8.15 Modes

| Mode | Changes |
|---|---|
| `track` | All features |
| `hbc` (hormonal birth control) | No ovulation, fertility, phases or markers; bleeds named "withdrawal bleeds"; cycle-length, regularity and no-period flags off; predictions of the next bleed still from history |

---

## 9. Architecture decisions

Each decision has its own record in [`adr/`](adr/README.md). **This
table is only the index**; the reasons live in the ADR files.

| # | Decision | Status | Date |
|---|---|---|---|
| [001](adr/ADR-001-record-architecture-decisions.md) | Record architecture decisions as ADRs | Accepted | 2026-12-03 |
| [002](adr/ADR-002-deploy-behind-caddy.md) | Deploy behind Caddy: subdomain, loopback, systemd | Proposed | 2026-12-03 |
| [003](adr/ADR-003-phones-without-stores.md) | Phones without app stores: APK + web app | Proposed | 2026-12-03 |
| [004](adr/ADR-004-keep-the-log-on-her-device.md) | Keep her cycle log on her device first; the account is optional | Proposed | 2026-12-03 |
| [005](adr/ADR-005-encrypt-end-to-end.md) | Encrypt end to end everything that leaves the device | Proposed | 2026-12-03 |
| [006](adr/ADR-006-share-by-encrypted-snapshots.md) | Share through per-person encrypted snapshots, filtered by scope | Proposed | 2026-12-03 |
| [007](adr/ADR-007-predict-from-her-own-history.md) | Predict from her own history: weighted, ranged, luteal-anchored | Proposed | 2026-12-03 |
| [008](adr/ADR-008-chance-never-safe-days.md) | Show fertility as chance, never safe days; not birth control | Proposed | 2026-12-03 |
| [009](adr/ADR-009-education-as-atlas-data.md) | Ship education as Female Cycle Atlas data, provenance kept | Proposed | 2026-12-03 |
| [010](adr/ADR-010-no-third-party-sdks.md) | No third-party SDKs, analytics, crash reporters or ads | Proposed | 2026-12-03 |
| [011](adr/ADR-011-qml-for-a-phone-first-ui.md) | Qt Quick (QML) for the phone-first UI | Proposed | 2026-12-03 |
| [012](adr/ADR-012-flags-as-worth-asking.md) | Health flags from published thresholds, worded "worth asking" | Proposed | 2026-12-03 |

### Small decisions

| Decision and where | Rationale (include what you didn't choose) |
|---|---|
| Spotting never starts a period (§8.8.1) | Atlas: day 1 = first day of full flow. Not chosen: let spotting start one (splits cycles) |
| 7 dry days before a new start; 18-day minimum unless she says so (§8.8.1) | Stops a stop-start period or mid-cycle bleed from splitting a cycle; she can override. Not chosen: silent heuristics with no override |
| 12 cycles for prediction, 6 for period length (§8.8) | Same windows as Clue; recent enough to follow change |
| Decay 0.85 per cycle back | The 6th cycle back still counts ~44%; tuned in the E1 backtest |
| 80% range (z = 1.28) | Narrow enough to plan with, honest enough to trust; tuned by Q9 |
| Patterns need ≥ 3 cycles and ≥ 60% in one window | Avoids "patterns" from two coincidences |
| Snapshot padding 16 KB | Hides which scope items are on; small enough for phones |
| Daily snapshots, not live | Timing privacy (ADR-006). Not chosen: live sync |
| Learn = For you + the atlas's ten tabs, same order as the atlas page (§8.12) | One mental map across the atlas and the app. Not chosen: open the atlas HTML in a web view (its own styles, no provenance badges in Cadence's look, harder in QML) |
| 9 feelings, good and hard, tap = present (§8.10) | Good poles from Pierson 2021's mood pairs, hard ones from the DRSP diary; sources per item in research §4.1. Not chosen: DRSP 1–6 severity (a clinical form; Cadence doesn't diagnose), a valence slider like Apple's (can't show *which* feeling repeats) |
| Fertile-day estimate unmarked outside (§8.7) | Unmarked ≠ safe. Not chosen: a "low" colour, which reads as "safe" |
| Percentages from a normal spread of her ovulation day (§8.8.8) | Simple, explainable, testable; reuses σ and σ_L the predictor already learns. Not chosen: the atlas's population curve (not hers) |
| `SharedView` is a C++ type with no field for notes, sex, tags, flags or patterns (§8.13) | The compiler enforces the "never" row; the Q10 test covers private days and scope. Not chosen: filtering a generic JSON object (a new field could leak by default) |
| `status` gets the Evidence-gap tag everywhere except the pill's access-by-country table (§8.12) | There it is a country's legal status ("Prescription only"), not a missing figure. Found on the first rendered screen |
| The app's sample data is the golden fixture, replayed to end today | One sample for the prototype, the tests and the app. Not chosen: porting the prototype's random generator to C++ |
| Insights is its own tab (numbers, track record, patterns, day-by-day chance, history) | The prototype reached these through three sub-pages; one tab is fewer taps on a phone |
| Python for development tools only (`tools/`) | The wording scan and synthetic logs are text jobs; nothing of Python ships, so ADR-010 holds |
| Viewer card wording "ask, don't assume" | Partner features can slide into control (research §6) |

---

## 10. Quality requirements

### 10.1 Quality tree

| Quality | Refinement | Scenario | (Value, Risk) |
|---|---|---|---|
| Privacy | Nothing readable leaves the phone | Q3 | (H, H) |
| Privacy | Private days never shared | Q10 | (H, M) |
| Honesty | No false certainty in words | Q4 | (H, L) |
| Honesty | Ranges are calibrated | Q9 | (H, H) |
| Her control | Stop works fast and quietly | Q5 | (H, M) |
| Usability | Fast first share | Q6 | (M, L) |
| Usability | 2-tap period log | Q7 | (H, L) |
| Reliability | Data durability | Q2 | (H, M) |
| Security | Exposure | Q1 | (H, L) |
| Performance | Recompute speed | Q8 | (M, M) |

### 10.2 Scenarios

| # | Source | Stimulus | Artifact | Environment | Response | Measure | Test |
|---|---|---|---|---|---|---|---|
| Q1 | Anyone on the internet | Probes the server's port | Server | Production | Connection never reaches the server | Times out or refused, every time | `curl` from mobile data (rollout 03 §7) |
| Q2 | The OS | Kills the app mid-save | Data file | Normal use | Previous file stays intact | 0 corrupted files in 100 kills | Unit test |
| Q3 | Anyone with the server's disk or the network (incl. the owner) | Captures all traffic and server data during a session of logging, syncing and sharing | Whole system | Release build | No health value or date is readable; app talks only to `cadence.<domain>` | 0 hits for 20 planted values; 0 other hosts | mitmproxy + grep script |
| Q4 | A reviewer | Walks every screen in both modes | UI text + content | Sample data | No forbidden wording (UI and shown atlas text); every fertility view says "not birth control"; every schematic number has a badge; the atlas's evidence gaps stay visible | 0 hits; 0 badge-less fields; 0 dropped gap fields | String scan + content test |
| Q5 | Tracker | Taps Stop sharing while online | Server + Viewer app | Normal | Server copy deleted; Viewer shows "Not shared right now" and keeps no copy | Server `404` within 5 s; Viewer cache absent after next open | Integration test |
| Q6 | First-time Tracker | Shares with one person | Share flow | Prototype or app | Share created with the scope she meant | Median ≤ 60 s over 5 people | Moderated test |
| Q7 | Tracker | Logs a period day | Today screen | App open | Day saved | 2 taps, ≤ 5 s | UI test counts taps |
| Q8 | Tracker | Edits a day | `core/` | 10 years of logs, mid-range Android | Everything recomputed | ≤ 50 ms | Benchmark test |
| Q9 | Her own history | A new period starts | `Predictor` | ≥ 6 completed cycles | Start inside the shown range | ≥ 80% of the last 6 (shown to her); CI backtest coverage 75–90% | Backtest |
| Q10 | Random logs and scopes | Build every `SharedView` | `ShareFilter` | Any | No private day, note or sex appears | 0 in 10,000 generated cases | Property test |

**The six parts** (SAiP Ch. 3 §3.3): source, stimulus, artifact,
environment, response, measure.

---

## 11. Risks and technical debt

Full register: [05_RiskList.md](05_RiskList.md). The top ones:

| Risk | Mitigation |
|---|---|
| R-01 Data leak | Local-first, E2E, no SDKs, Q3 before every release |
| R-02 Prediction used as contraception | ADR-008 wording, Q4 |
| R-03 Sharing used for control | ADR-006 rules, check-ins, quiet stop |
| R-04 E2E and key recovery | E1 spike |

**Technical debt (known)**:

| Debt | Why we took it | When to pay it back |
|---|---|---|
| Gap handling is a rule + question, not a model of skipped logging (Li et al.) | Simple, explainable, testable | If real users' coverage stays < 70% |
| Metadata (who shares with whom, when) visible to the server | E2E protects content, not the graph | If threat model grows: sealed-sender style routing |
| No key-change warning beyond the optional fingerprint | Simpler first version | Before strangers use sharing |
| Web app can't publish snapshots in the background | Browsers have no reliable background tasks | Accept; Android does it |
| Learn has the three day-figures and the hormone chart, but no anatomy drawings yet | Each needs redrawing for Qt | E2 |
| Text scales to 200% from Settings, not from the phone's own setting; no screen-reader pass (§8.14) | First version | E2 accessibility pass |
| App lock is a PIN only (no fingerprint or face), and the data file is not encrypted at rest | Biometrics need per-platform code; file encryption comes with the vault | With `VaultSync` |
| Reminders exist on Android only | Windows needs its own backend | When the Windows app is used daily |
| libsodium is compiled by Cadence's own CMake file, reference code only | Its autotools build does not run under MinGW or the NDK without extra tools | If a release changes its source layout: the vector test fails first |
| The server reads one request per connection and has no accounts; limits are per address, so many people behind one address share them | Small, and enough behind Caddy for a handful of users | If real use hits the limits, or with UC-17 (accounts) |
| Sharing pairs phones by invite code, with no account behind it | Accounts are not built | With UC-17: bind shares to accounts too |
| Her sharing keys and the Viewer's cached view sit in a plain file beside the log | Same as the log itself | With the vault (`VaultSync`) |
| The Android app cannot reach an https server yet | Qt for Android ships without OpenSSL | Before the first real server: bundle OpenSSL, test on the phone |
| Snapshots are published when the app opens, not in the background | Needs an Android worker | If Viewers see stale days in practice |
| No tombstones or per-day merge in `CycleLog` (§8.2) | Nothing syncs yet | With `VaultSync` |
| Smoke test checks that screens load, not how they look | Off-screen rendering has no fonts on Windows | When a UI regression gets through |

---

## 12. Glossary

See [04_Glossary.md](04_Glossary.md).

---

## Document control

| Version | Date | Change |
|---|---|---|
| 0.1 | 2026-12-03 | Template copied |
| 1.0 | 2026-12-03 | Full first draft after research and prototype: §1–§12 |
| 1.1 | 2026-12-03 | First code: §5 marked built/planned, small decisions and debt from the build |

## Sources

- **arc42**, the template for architecture documentation, by Gernot
  Starke and Peter Hruschka: <https://arc42.org>. Licensed
  [CC BY-SA 4.0](https://arc42.org/license/). **Changed here**: shortened
  hints, links to the UP documents, SAiP's scenario and utility-tree
  tables, the template's deployment pattern.
- Bass, Clements, Kazman, *Software Architecture in Practice* (4th ed.):
  Ch. 3 §3.3; Ch. 19 §19.4; Ch. 22 §22.3, §22.5, §22.6, §22.7.
- Larman, *Applying UML and Patterns* (3rd ed.): Ch. 17 (GRASP:
  Information Expert, Creator, Controller); Ch. 25 (Polymorphism, Pure
  Fabrication, Indirection, Protected Variations); Ch. 26 (Strategy);
  Ch. 39 (SAD).
- Domain evidence: [research/similar-apps.md](research/similar-apps.md);
  `data/atlas/SOURCES.md`.

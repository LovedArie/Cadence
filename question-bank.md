# Cadence — Question Bank

Self-review questions about this project, each with an answer. For review
on your own, or to pull from when you *ask* to be quizzed.

**Depth key**: 🟢 recall · 🟡 explain · 🔴 trade-off / spot the issue

**Sections**: [A Architecture docs](#a--architecture-docs-arc42) ·
[R Decision records](#r--decision-records-adrs) ·
[D Deployment](#d--deployment-the-server) · [P Phones](#p--phones) ·
[G Diagrams](#g--diagrams) · [S Spot the issue](#s--spot-the-issue) ·
[X This project](#x--this-project)

Sections A–S come with the template: they are true for every project made
from it. Add this project's own questions under **X** as features land.

---

## A — Architecture docs (arc42)

**A1 🟢 What is arc42, and how many sections does it have?**
> A template for architecture documentation by Gernot Starke and Peter
> Hruschka: 12 sections, from "Introduction and goals" to "Glossary". Here
> it lives in `docs/arc42.md`.

**A2 🟡 Which UP document does arc42 replace in this template?**
> Larman's *Software Architecture Document* (Ch. 39). `08_DevelopmentCase`
> names `arc42.md` as that artifact.

**A3 🟡 arc42 §10 and `03_SupplementarySpecification` both talk about
quality. Which one holds what?**
> 03 holds the wish in words ("must work offline"). §10 turns the
> architecturally important ones into **testable six-part scenarios** with
> a Q-number. One fact, one home: each links to the other.

**A4 🟢 Name the six parts of a quality scenario.**
> Source, stimulus, artifact, environment, response, response measure
> (SAiP Ch. 3 §3.3).

**A5 🟡 Why is "the system must be secure" not a quality requirement?**
> It can't be tested. A scenario says who does what, to which part, in
> which state, what the system does, and **how much** counts as success.
> Example Q1: anyone probes the port → it times out, every time.

**A6 🟡 What is a utility tree, and what do the (H, M) labels mean?**
> A table from "utility" → quality → refinement → scenario (SAiP Ch. 19
> §19.4). Each scenario gets (business value, technical risk). (H, H) rows
> get attention first.

**A7 🟢 Which arc42 section is the *module view*, and which is the
*allocation view*?**
> §5 building blocks = module view (code parts and responsibilities).
> §7 deployment = allocation view (software mapped onto machines).
> SAiP Ch. 22 §22.3.

**A8 🟡 What does §7.3 "Which block runs where" add that §5 and §7 don't?**
> The **mapping between views** (SAiP Ch. 22 §22.6). A block in §5 may run
> in several places (desktop, APK, web) or only on the server. Without the
> table, a reader has to guess.

**A9 🔴 Why start arc42 in elaboration, not inception?**
> Inception decides whether the project is worth doing; it must not define
> the architecture in detail (Larman Ch. 4 §4.4). Filling arc42 early means
> guessing, and a guessed section is worse than an empty one.

---

## R — Decision records (ADRs)

**R1 🟢 What is an ADR?**
> A one-page record of one architecture decision: context, decision,
> consequences, alternatives. Format from Michael Nygard (2011). Larman
> calls the same idea a *technical memo* (Ch. 33 §33.7).

**R2 🟡 When is a decision worth an ADR instead of a row in arc42 §9?**
> When it is expensive to undo, shapes a quality goal, chose between real
> alternatives, or someone will ask "why?" in a year.

**R3 🟡 An accepted ADR turns out wrong. What do you do?**
> Write a **new** ADR that supersedes it. Set the old one to
> `Superseded by ADR-0NN`. Never rewrite an accepted decision: its history
> is the point.

**R4 🟡 Why does each proposed ADR say what evidence would accept it?**
> So "Proposed" doesn't mean "forgotten". The evidence turns it into a
> to-do with a clear finish line (e.g. ADR-002: the port times out from
> mobile data).

**R5 🟢 Why does the template ship ADR-002 and 003 as *Proposed*?**
> Not every project goes online or onto phones. Accept them when it does;
> mark them Rejected ("desktop only") when it won't.

**R6 🔴 Why one file per decision instead of one long design document?**
> Each decision gets its own `git log`. The index stays short. Earlier
> projects' single design-notes files grew hard to read.

---

## D — Deployment (the server)

**D1 🟢 Why does the server bind `127.0.0.1` and not `0.0.0.0`?**
> So nothing outside the box can reach it. Only Caddy faces the internet
> and parses requests first. The firewall is a second layer.

**D2 🟡 Why one subdomain per app, never the bare domain?**
> One Caddy owns port 443 and routes by hostname, so a second app is a new
> file. An app on the bare domain would have to **move** for a second app,
> and moving changes its origin, which loses web-app data.

**D3 🟡 What is an origin, and why must it never change?**
> Scheme + host + port (`https://myapp.example.com`). Browsers keep
> IndexedDB per origin. A new origin means the web app opens empty, with
> the old data stranded on the phone.

**D4 🟡 Why does Caddy, not the app server, serve `/app/` and `/download/`?**
> Serving files means parsing paths; a `../` bug hands out the disk. Caddy
> already does it correctly. The safest code is code you don't write.

**D5 🔴 The Caddyfile says `encode zstd gzip`. Is the `.wasm` compressed?**
> Not on Caddy 2.6 unless `match` lists `application/wasm` (tested for
> this template; TickTimer served 24 MB raw for ten days). Check the
> **response**: `curl -sI -H "Accept-Encoding: zstd,gzip" …` must show
> `Content-Encoding`.

**D6 🔴 Why do the `header` matchers inside `handle /app/*` say `/app/`?**
> Caddy runs directives in a fixed order, and `header` runs **before**
> `uri strip_prefix`. The matcher sees the path with `/app` still on it.
> Matching by file ending (`*.wasm`) works either way.

**D7 🟡 Why `Cache-Control: no-cache` and not `immutable` for the web app?**
> Qt's file names don't change between builds. `immutable` would freeze
> phones on an old build. `no-cache` means "store, but ask first": a 304
> when nothing changed.

**D8 🟢 What does the `@` in `app-backup@.service` do?**
> Makes it a systemd **template unit**. `app-backup@ironlog.service` runs
> it with `%i = ironlog`. One file backs up every app.

**D9 🟡 Why does the backup write `.partial` first and rename at the end?**
> A backup killed halfway must never look finished. Same rule as
> `QSaveFile` in the C++ code. `tar -tzf` reads it back before the rename.

**D10 🟡 Why restore a backup on day one?**
> A backup nobody restored is a hope. The restore is also the migration to
> a new box, so it rehearses the move.

**D11 🔴 Why move data to a new server by copying files, not by
registering again and syncing?**
> TickTimer's client remembered the last revision per *account name*, not
> per server. A fresh server says "revision 0", the client sees "changed"
> and pulls the empty copy over the real one — with a success message.
> Copying files keeps the revision line continuous.

**D12 🟢 What four things does every server made from this template
support?**
> `--bind`, `--port`, `--data`, and `GET /version`.

**D13 🟡 Why systemd and not cron for nightly backups?**
> A failing cron job mails root; with no mail set up, it fails silently.
> systemd writes success and failure to the journal.

---

## P — Phones

**P1 🟢 How does each phone get the app?**
> Android: a signed APK from `/download/` (and the GitHub release).
> iPhone: the WebAssembly web app at `/app/`, added to the Home Screen.
> No app stores (ADR-003).

**P2 🟡 Why no native iPhone app?**
> It needs a Mac + Xcode, and with a free Apple account every installed
> copy must be re-signed every 7 days. TestFlight needs the paid account
> and builds expire after 90 days.

**P3 🔴 What happens if you lose the Android signing key?**
> No update can install over the old app. Everyone must uninstall, which
> deletes the app's data on their phone. There is no recovery.

**P4 🟡 The Android app says "Can't reach the server", but `curl` works.
What's the likely cause?**
> No OpenSSL in the APK: Qt ships the TLS plugin, not the library. Plain
> HTTP works, HTTPS never does. Check the APK lists `libssl_3.so` and
> `libcrypto_3.so`.

**P5 🟡 Why does the APK have "two homes", and why does that matter?**
> `/download/` on the server and the GitHub release. Nothing links them,
> so updating one feels like a release while the other stays stale.

**P6 🟢 Why is there no console on an iPhone, and what follows?**
> Safari's inspector needs a Mac and a cable. So anything the phone must
> report has to be **on the page** (TickTimer's `?probe`, `?nostore`).

**P7 🟡 The web app forgets everything on reload. First suspect?**
> The storage mount: Qt for WebAssembly uses a memory-only filesystem
> unless `index.html` mounts IndexedDB over it.

**P8 🟡 Why does the Home Screen icon show Safari's error page when the
server is down?**
> No service worker caches the app, so every launch downloads it. The
> user's data is still safe on the phone — just unreachable.

---

## G — Diagrams

**G1 🟢 What does `diagrams/deployment.puml` show?**
> The allocation view: phones and PC → Caddy on 443 → the app server on
> loopback; Caddy also serves `/app/` and `/download/`; the backup timer
> writes verified tarballs; you copy them off the box by hand.

**G2 🟡 In `docs_map.puml`, why do most arrows leave `arc42.md`?**
> arc42 links to the UP documents instead of copying them (one fact, one
> home). The arrows mean "links to", not "contains".

**G3 🟢 How do you re-render a diagram after editing it?**
> `plantuml -tpng -o rendered diagrams/<name>.puml` — output goes to
> `diagrams/rendered/`.

---

## S — Spot the issue

**S1 🔴 `ss -ltnp` on the box shows `0.0.0.0:8082`. Problem?**
> The server listens on every interface: reachable from the internet if
> the firewall lets it. `--bind` is wrong. Stop and fix it (rollout 03
> step 5).

**S2 🔴 After a deploy, every app icon returns 403. Cause?**
> `scp -r` copied root-only permissions. Caddy runs as its own user and
> can't read them. Run the two `chmod` lines (rollout 05 A2). 403, not
> 404, is the tell.

**S3 🔴 Qt Creator built `…-release-unsigned.apk`. You signed it last
week. What happened?**
> Re-running CMake cleared the *Sign package* tick. Tick it again; check
> the name says `signed`.

**S4 🔴 `caddy validate` says "Valid configuration". Is the new site file
safe to reload?**
> Not proven. Validate passes even with `MYAPP_PORT` left in it. The
> runbook's `grep` for placeholders must print nothing.

**S5 🔴 The login fails with "the server answered in a way this app
doesn't understand", only on a new device. First check?**
> The server address: was `https://` typed? Without it the app tries
> `http://`, gets Caddy's redirect with an empty body, and can't parse it.

---

## X — This project

*Cadence (2026-12-03). Sub-sections: research · predictions · markers ·
patterns and flags · education · sharing and privacy · architecture and
diagrams · prototype code · the app · spot the issue.*

### Research and vision

**X1 🟢 In one sentence, what is Cadence?**
> A cycle calendar that learns her body, explains what is happening each
> day, and shares only what she chooses with the people she chooses
> (Vision).

**X2 🟢 How many real cycles are exactly 28 days, and where does that number come from?**
> About 13%, in 612,613 cycles from Natural Cycles users (Bull et al.,
> *npj Digital Medicine* 2019). Mean cycle 29.3 days.

**X3 🟡 Which half of the cycle varies more, and how does Cadence use that?**
> The follicular half (period → ovulation): mean 16.9 days, 95% range
> 10–30, versus luteal 12.4 days, range 7–17 (Bull 2019). Cadence holds
> the luteal part and stretches the follicular part when it maps her day
> onto the atlas, and once ovulation is confirmed it predicts from
> "ovulation + her luteal length", which is much tighter.

**X4 🟡 What did Worsfold et al. (2021) find when ten apps got the same data?**
> They disagreed. Ovulation day was exactly right 8% of the time; 67% of
> guesses were 2–9 days early; "fertile windows" ran 6–16 days. The
> authors say apps shouldn't predict ovulation without a marker. Cadence
> labels calendar guesses "estimate".

**X5 🔴 Why is "no account needed" a feature and not a missing feature?**
> Data that never reaches a server can't leak from one. Euki and drip
> earn privacy reviewers' trust exactly this way. Cadence only needs an
> account to share or sync, and even then the server holds ciphertext
> (ADR-004, ADR-005).

**X6 🟢 Name three things Cadence is explicitly not.**
> Birth control, a diagnostic tool, and a community or chatbot (Vision,
> out of scope). Also not for under-18s in v1.

### Predictions (arc42 §8.8, ADR-007)

**X7 🟢 What starts a new period?**
> A bleeding day (light, medium or heavy — never spotting) with no
> bleeding in the 7 days before, at least 18 days after the last start.
> Under 18 days, Cadence asks "new period, or bleeding between periods?".

**X8 🟡 Why ask instead of using a smarter rule for the under-18-days case?**
> A mid-cycle bleed and a short cycle look the same in the data. Guessing
> wrong either splits a cycle (fake short cycle, maybe a false FIGO flag)
> or hides a real one. She knows; one question is cheaper than a wrong
> history.

**X9 🟡 Write the weighted mean Cadence uses. What does κ do?**
> μ = (Σ wₖxₖ + κμ₀) / (Σ wₖ + κ), with wₖ = 0.85ᵏ (k = 0 newest) and
> κ = 1. κ makes the prior (her set-up answer, or 29) count as one cycle:
> strong when she has no data, negligible after six cycles.

**X10 🟡 Why show a range of μ ± 1.28σ?**
> For a normal distribution, ±1.28σ holds about 80% of values, so about 8
> in 10 starts should land inside. Narrow enough to plan with, honest
> enough to trust. Q9 checks the calibration (75–90% coverage).

**X11 🟡 What is a "suspected gap", and why keep it out of learning?**
> A cycle over 45 days and over 1.6 × her median — usually a forgotten
> period log that makes two cycles look like one. Li et al. (JAMIA 2022)
> showed skipped tracking distorts predictions. It stays out until she
> answers "did you miss logging a period here?".

**X12 🟢 What is the track record?**
> For each finished cycle with ≥ 3 earlier ones, Cadence re-predicts it
> from the earlier cycles only and checks whether the real start fell
> inside the range: "4 of the last 5".

**X13 🔴 The sample's track record is 4 of 5, not 5 of 5. Is that a bug?**
> No. With an 80% range, missing 1 in 5 is expected. A perfect record
> would suggest the ranges are too wide to be useful.

**X14 🟡 What happens to the next-period range when temperature confirms ovulation?**
> It switches from "start + μ ± 1.28σ" to "start + ovulation day + L ±
> 1.28σ_L". In the prototype demo it shrinks from 7 days to 3.

### Markers (arc42 §8.9)

**X15 🟢 State the three-over-six rule.**
> Three waking temperatures each above the previous six, the third at
> least 0.2 °C above the coverline (the highest of the six); otherwise a
> fourth above it. Ovulation = the day before the first high reading.

**X16 🟡 Which markers look ahead and which look back?**
> Temperature looks back (confirms ovulation after it happened). LH tests
> and cervical mucus look ahead (ovulation coming). That's why
> temperature gets "confirmed", LH "likely", mucus "possible".

**X17 🟡 Why can she mark a temperature as "disturbed"?**
> Illness, alcohol and poor sleep raise readings and can fake a shift.
> Natural Cycles excludes such readings too. Cadence skips them.

**X18 🔴 A test sets the third high reading to coverline + 0.19 °C. What should happen, and why test it?**
> No temperature confirmation (unless a fourth high reading exists).
> Boundaries are where rules break; testing 0.19 vs 0.20 pins the exact
> threshold (`engine.test.js`, test 5).

### Patterns and flags (§8.10, §8.11, ADR-012)

**X19 🟢 When does a sign become a pattern?**
> When it shows up in the same 3-day window around period start in ≥ 3
> cycles and ≥ 60% of its logs fall in that window.

**X20 🟡 Why are heads-ups worded as past counts?**
> Predictions can prime how people feel (Zhou et al. 2026). "In past
> cycles you logged headaches around now (6 of 10)" reports her own data
> without telling her how she will feel. Heads-ups can be turned off.

**X21 🟢 Name the six health flags and their sources.**
> Cycle length < 24 or > 38 (FIGO), regularity > 9 days apart (FIGO),
> period > 8 days (FIGO), heavy flow — a change in under 2 h (CDC),
> bleeding between periods (FIGO), no period for 3 usual cycles or 6
> months (StatPearls).

**X22 🔴 CDC calls a period over 7 days heavy; FIGO calls over 8 days prolonged. Which does Cadence use, and why write it down?**
> FIGO's 8 for length (the atlas uses it too), CDC's signs for heaviness.
> Writing the choice down (research §5) stops someone "fixing" the number
> later without knowing it was deliberate.

**X23 🟡 Why are some flags off in birth-control mode?**
> Hormonal methods change bleeding timing on purpose. Apple switches its
> deviation alerts off when contraception is logged; Cadence does the
> same for cycle-length, regularity and no-period flags.

**X24 🟡 Why do flags never name a condition?**
> Naming one is a diagnosis: it can frighten, falsely reassure, and
> would make Cadence a regulated medical device. "Worth asking a
> clinician" plus the numbers she logged is useful and honest.

### Fertility chance (arc42 §8.8.8, UC-22, ADR-008)

**X51 🟡 How does Cadence turn her cycle into "10% chance of pregnancy today"?**
> It spreads her estimated ovulation day as a normal curve (spread
> √(σ² + σ_L²) with no marker), and for each possible ovulation day 0–5
> days ahead multiplies its probability by Wilcox's chance for sex that
> many days before ovulation (10% … 33%). Summing gives the pregnancy
> chance; summing the probabilities alone gives the fertile-day chance
> (arc42 §8.8.8).

**X52 🔴 The model says 0.0% two weeks before the period. Why does the screen say "under 1%"?**
> A normal curve has thin tails, but real ovulation ranged from day 8 to
> day 60 (Wilcox 2000). Printing 0% would be the "safe day" ADR-008
> forbids, in number form.

**X53 🟡 Why is 33% the top of the bar?**
> It's the highest single-day chance in Wilcox 1995 (sex on ovulation
> day). Even a certain ovulation can't push one day above it.

**X54 🟢 Where can she see her chance for every day, and what else is on that page?**
> The Fertile days page (UC-22), from Today, the Calendar or Learn: a bar
> per day of this or the next cycle, a table of every day at 1% or more,
> and "How the fertile window works" beside her own numbers.

**X55 🟡 Why does the next cycle's chart look flatter and wider than this one's?**
> Its ovulation spread adds the uncertainty of when that cycle starts,
> on top of her usual cycle-to-cycle spread. More spread means the same
> total chance is shared across more days — honest, not a bug.

### Feelings (research §4.1)

**X59 🟢 Where does Cadence's list of 9 feelings come from?**
> Good poles (calm, happy, energetic, focused) from the mood pairs in
> Pierson 2021's study of 241 million Clue logs. Hard ones (low,
> anxious, irritable, sensitive, overwhelmed) from the DRSP, the
> standard daily diary for premenstrual mood. Research §4.1.

**X60 🟡 Why log good feelings at all, if PMS is about bad ones?**
> Mood shifts both ways: positive mood rises around ovulation
> (Hromatko 2023), and only ~15% of studies found the classic
> premenstrual-only pattern (Romans 2012). Good days show when she
> feels most like herself, and a bad-only list feeds a stereotype.

**X61 🔴 Why not use the DRSP's 1–6 severity scale for every feeling?**
> It is a clinical diagnosis tool and Cadence doesn't diagnose. It also
> turns a two-tap log into a form. A future "worth asking" mood heads-up
> would need it, through a new ADR.

### Education (ADR-009)

**X25 🟢 What do the three provenance badges mean?**
> Published: in the cited study. Interpolated: real anchors, gaps filled.
> Schematic: a drawing of shape and timing, not a measurement.

**X26 🟡 How does Cadence map cycle day 12 of a ~30-day cycle onto the atlas?**
> With C = 30 and L ≈ 13, ovulation O = 17. Day 12 ≤ O, so atlas day =
> 1 + 11 × 13/16 ≈ 10. The follicular part is stretched; after O the
> 13 luteal days spread over atlas days 14–28 (almost one-to-one).

**X27 🔴 Why may the app never show `hormones_pct_of_own_peak` with units?**
> Each hormone is scaled to its own peak; the four aren't on a shared
> scale and aren't concentrations. Units would turn a schematic shape
> into a fake measurement (atlas PROVENANCE).

**X56 🟢 What is the difference between a fertile-day chance and a pregnancy chance?**
> Fertile-day chance: how likely sex today **could** lead to pregnancy
> at all (today is inside the fertile window). Pregnancy chance: how
> likely one act of unprotected sex today **does** lead to pregnancy.
> The second is much smaller — at most about 33% (Wilcox 1995) — so
> Maya's Today screen can show 57% and 10% on the same day.

**X57 🟡 Why do Cadence's terms live in `data/cadence-glossary.json` and not in the atlas's `glossary.json`?**
> The atlas is the owner's unchanged bundle of body facts (ADR-009).
> App words change with the app. Two files keep the bundle untouched;
> the in-app search reads both, Cadence terms first.

**X58 🟡 What stops a screen from underlining a word that has no definition?**
> A test reads `index.html`, collects every `term('…')` call, and fails
> if any is missing from the two glossaries. It also fails if
> `atlas-data.js` is older than `cadence-glossary.json`.

**X62 🟢 What are Learn's tabs, and where does each one's content come from?**
> For you (Cadence: her day, picked cards, guides) + the atlas's ten
> sections in the atlas's order: Anatomy, Hormones, The cycle,
> Fertility, The pill, Sex drive, Life stages, Ancestry & data,
> Glossary, Sources. All ten read `data/atlas/` only (ADR-009).

**X63 🟡 Why does The pill tab use a generic renderer instead of hand-written screens?**
> It has dozens of nested fields. A generic renderer shows every field,
> so nothing is dropped — including `status`, `caveat` and
> `critical_gap`, which the atlas asks apps to keep. Those get an
> "Evidence gap" tag.

**X64 🔴 A designer hides the Evidence-gap lines in The pill to make it "cleaner". Problem?**
> The gaps are the honest part: e.g. no study of the pill and
> bleeding-type stroke, which matters most for East Asian users.
> PROVENANCE says keep them; ADR-009 makes it a rule.

### Sharing and privacy (ADR-005, ADR-006, ADR-010)

**X28 🟢 What can never be shared, whatever the scope?**
> Notes, sex, her own tags, and private days (also flags and patterns).

**X29 🟡 Why do snapshots refresh only once a day?**
> Live updates would let a Viewer watch when she logs — a tool for
> control. Daily, date-only snapshots give support without surveillance.

**X30 🟡 Why does "phase" without "period days" show no cycle day?**
> The cycle day reveals the period start date: day 12 today means the
> period started 11 days ago. That would leak period data she didn't
> share.

**X31 🟡 Why do stop, pause and expiry show the Viewer the same words?**
> So a Viewer can't tell she stopped. She may be stopping because she's
> unsafe; a neutral message protects her.

**X32 🔴 Why pad snapshots to 16 KB steps?**
> Ciphertext length reveals plaintext length. A snapshot with symptoms
> is bigger than one with dates only; padding hides which scope items
> are on.

**X33 🟡 What does the server still learn, even with E2E?**
> Metadata: that an account exists, who shares with whom, when blobs
> change and roughly how big they are (padded). It can't read content.
> Recorded as known debt (arc42 §11).

**X34 🔴 Stardust said "end-to-end encrypted". How does Cadence avoid repeating that mistake?**
> By testing it: Q3 plants 20 marker values, captures all traffic and the
> server's data folder, and fails the release on any hit or any other
> host contacted.

**X35 🟡 How did Flo leak data, and which ADR answers it?**
> Through analytics SDKs: "app events" such as pregnancy went to
> Facebook and Google analytics (FTC 2021). ADR-010: no third-party
> SDKs at all.

**X36 🔴 A private day is left out of every snapshot. Can it still influence what a Viewer sees?**
> Yes: predictions learn from all her days, so a range a Viewer sees may
> be shaped by a private period day. arc42 §8.13 states this, and the log
> sheet says "Predictions still learn from it".

### Architecture and diagrams

**X37 🟢 Name the four planned code layers, top to bottom.**
> `ui/` (QML) → `vm/` (view models) → `services/` (Qt Core: files,
> crypto, network) → `core/` (pure C++ rules). Plus `server/`.

**X38 🟡 Which GRASP pattern is `ShareFilter`, and which principle does being "the only path to a Viewer" serve?**
> Pure Fabrication (an invented class that keeps cohesion high), serving
> Protected Variations: every change to what Viewers can see passes one
> stable point that a property test guards (Larman Ch. 25).

**X39 🟡 Why is `OvulationDetector` an interface with three implementations?**
> Polymorphism / Strategy: temperature, LH and mucus are different
> algorithms with one question ("when did ovulation happen?"). The
> resolver picks the strongest; a fourth marker (wearable) adds a class,
> not an if-chain.

**X40 🟢 In `domain_model.puml`, which class is stored and which are derived?**
> Only `DayRecord` (inside `CycleLog`) is stored. `Cycle`, `Ovulation`,
> `Prediction`, `Pattern`, `HealthFlag` and `SharedView` are recomputed.

**X41 🟡 What does `runtime_share.puml` show happening when Maya stops sharing?**
> Her phone deletes the snapshot and share on the server and forgets
> Alex's key. No push to Alex. Next time Alex opens the app, the server
> answers 404, his app deletes its copy and shows "Not shared right now".

**X42 🔴 arc42 started in inception here, though the template says elaboration. Justify it.**
> The research forced the privacy and sharing decisions early, and they
> shape every layer. §1–§4 and §8 are decided; §5–§7 are marked as a
> sketch for E1 to prove. A section that says it's a sketch is not a
> guessed section (08_DevelopmentCase).

### Prototype code

**X43 🟢 Why is `engine.js` separate from `index.html`?**
> It's the `core/` twin: no DOM, no storage, no clock (today is passed
> in). That lets Node tests run it, and lets the C++ core be checked
> against the same golden fixture.

**X44 🟡 How do clicks reach their handlers in the prototype?**
> Event delegation: one `click` listener finds the nearest `[data-a]`,
> reads `data-v`, and calls `ACT[action](value, element)`. No wiring per
> button; new buttons just need the attributes.

**X45 🟡 What is the draft pattern in the log sheet?**
> Edits go to `U.draft`; only Save copies them into `S`. Closing the
> sheet discards them, so a half-edited day never half-saves.

**X46 🔴 A toast's timer used to call `render()` after 3.4 s. What went wrong?**
> A full re-render replaces every button. A tap landing during it can hit
> a node that's just been removed, so the tap is lost (the click-through
> tour caught it as a flaky timeout). Fix: the timer removes only the
> toast element.

**X47 🟡 What does `tests/fixtures/maya.json` hold, and who must match it?**
> The sample state for 2026-12-03 plus what the engine computes: cycles,
> mean, spread, luteal length, range, fertile days, track record,
> patterns, flags. The C++ core must produce the same values — and
> does (`tests/app/GoldenTests.cpp`).

### The app (C++ core, Qt layers, CI)

**X51 🟢 Which way do dependencies point in the app, and why does it matter?**
> Down only: `ui → vm → services → core`. `core/` has no Qt, so it
> builds and tests with just a compiler, and CI builds it that way
> (`-DCADENCE_BUILD_APP=OFF`) to keep it true.

**X52 🟡 The core uses `floor(x + 0.5)` instead of `std::round`. Why?**
> The prototype rounds with JavaScript's `Math.round`, which sends
> halves up (−2.5 → −2). `std::round` sends them away from zero
> (−2.5 → −3). One differing half moves a range by a day and breaks the
> golden fixture.

**X53 🟡 How do we know the C++ core and the prototype agree?**
> Both read `tests/fixtures/maya.json`. The prototype's test writes the
> expected values; `tests/app/GoldenTests.cpp` checks the C++ result
> against them: cycles, mean, spread, luteal length, the range to the
> day, fertile days, track record, patterns, flags, today's chance.

**X54 🔴 A `core/` header compiled alone but failed with `expected unqualified-id before 'public'` once a Qt file included it. Cause?**
> A member was named `signals`. Qt defines `signals`, `slots` and `emit`
> as macros. `core/` never uses those names now (Development Case,
> TROUBLESHOOTING).

**X55 🟡 `SharedView` is a struct, not a JSON object. What does that buy?**
> It has no field for notes, sex, tags, flags or patterns, so the
> "never shared" row of §8.13 is enforced by the compiler. The next
> period is a `SharedPrediction` (three dates), not the predictor's own
> type, which also carries the fertile estimate — that has its own scope.

**X56 🟡 What happens when the data file is cut off mid-write or damaged?**
> Saves go through `QSaveFile` (temp file, then rename), so a crash
> leaves the old file. A file that can't be read is renamed
> `cadence.corrupt-<time>.json`, she is told, and the app starts empty.
> It is never overwritten (`tests/app/StoreTests.cpp`).

**X57 🟢 Why does rule-dependent wording live in `vm/` and not in QML?**
> So the honesty rules can be tested: a test walks 45 days in both modes
> and reads every string the view models produce. QML only lays text out;
> `tools/check_wording.py` scans its fixed strings.

**X58 🟡 What does CI run, and what does a version tag do?**
> Four jobs on every push: `core/` without Qt (Linux, Windows; warnings
> are errors), the app with Qt plus its tests and a start-up smoke test,
> the prototype's Node tests, and the Python wording check. A tag like
> `v0.1.0` builds the Windows zip and attaches it to a GitHub release.

**X59 🔴 The backtest gives 87% coverage for an "80%" range. Is that a bug?**
> No. The range is rounded outward to whole days and the prior widens it
> for short histories, so it covers a little more than 80%. The accepted
> band is 75–90% (ADR-007). Above 90% the range would be too wide to
> plan with.

**X60 🟡 The pill tab tags `status` as an evidence gap, except in one table. Why?**
> In most records `status` says a figure doesn't exist. In
> access-by-country it is the legal status ("Prescription only"), so
> tagging it would be wrong. `AtlasLibrary` checks for a `country` key.

### Spot the issue

**X48 🔴 A new screen says "Low chance today — a safe day to skip protection". Problems?**
> "Safe" is forbidden (ADR-008); it gives permission instead of chance;
> it omits "not birth control". The Q4 wording scan fails the build.

**X49 🔴 A Viewer's app shows "Last log: 08:42". Problem?**
> Time of day leaks when she logs — the exact thing daily, date-only
> snapshots prevent (ADR-006). Snapshots carry the date only.

**X50 🔴 Someone adds a crash-reporting SDK "just for stack traces". Problem?**
> ADR-010: no third-party code that sends data. Stack traces can hold
> values; Q3's host check would also fail. Needs a new ADR, and the
> answer is likely no.


# 03 — Supplementary Specification

> **What this is**: everything the use cases don't hold — mostly
> qualities (privacy, honesty, speed) and constraints. Larman, *Applying
> UML and Patterns*, Ch. 5 §5.5, Ch. 7.
>
> **One fact, one home**: this file says the wish in words. The ones
> that shape the architecture become **testable scenarios** in
> [arc42 §10](arc42.md#10-quality-requirements) (Q-numbers).

---

## FURPS+ categories

### Functionality (cross-cutting)

**Privacy** — the top quality ([research §7](research/similar-apps.md#7-privacy)).
- S1. Cadence works fully with **no account**. An account is needed
  only to share or to use a second device ([ADR-004](adr/ADR-004-keep-the-log-on-her-device.md)).
- S2. Anything that leaves the phone is **end-to-end encrypted** with
  libsodium. The server stores ciphertext only and never sees her
  password or keys ([ADR-005](adr/ADR-005-encrypt-end-to-end.md)). → Q3
- S3. **No third-party code** that can see app data: no analytics, ads,
  crash reporters or social SDKs ([ADR-010](adr/ADR-010-no-third-party-sdks.md)).
- S4. Notifications are **discreet** by default: "Cadence reminder", no
  period words on the lock screen.
- S5. App lock (PIN or device unlock), on by her choice.
- S6. **Export** everything (JSON, CSV) and **delete** everything (phone
  and server) at any time.
- S7. Diagnostics never include health data (§ Supportability).

**Honesty** — no false certainty ([ADR-007](adr/ADR-007-predict-from-her-own-history.md), [008](adr/ADR-008-chance-never-safe-days.md), [012](adr/ADR-012-flags-as-worth-asking.md)).
- H1. Predictions are **ranges** with a most-likely day, never a bare
  date. → Q4
- H2. No screen uses the words "safe", "can't get pregnant" or "infertile
  day". Fertility is shown as a personal percentage (fertile-day chance
  and pregnancy chance, arc42 §8.8.8), never 0%, always labelled "not
  birth control". → Q4
- H3. Ovulation is "estimated" unless a marker confirmed it; the screen
  names the marker.
- H4. Every atlas number shows its provenance badge: *Published*,
  *Interpolated*, *Schematic* ([ADR-009](adr/ADR-009-education-as-atlas-data.md)).
  Where the atlas says a figure doesn't exist (`status`, `caveat`,
  `critical_gap`, `evidence_gaps`), Learn shows that too, tagged
  "Evidence gap". The pill tab opens with "To learn from, not a
  prescription."
- H5. Health flags say "worth asking a clinician" and name their
  source; they never name a condition.
- H6. Cadence shows its own **track record** on her data.

**Her control over sharing** ([ADR-006](adr/ADR-006-share-by-encrypted-snapshots.md)).
- C1. Nothing is shared by default. Each Viewer has their own scope.
- C2. Notes, sex and private days can never be shared.
- C3. Stop and pause delete the server copy at once. → Q5
- C4. Snapshots refresh at most once a day (plus "Update now").
- C5. A sharing check-in every 30 days per share.
- C6. A share-activity list, visible only to her.

### Usability

- U1. Log a period day in **2 taps** from opening the app. → Q7
- U2. One idea per screen; plain words; sentences under ~20 words.
- U3. **Never colour alone**: every calendar layer has a shape and a
  legend label; phases have an icon and a name.
- U4. Dark mode; respects "reduce motion"; text scales to 200%.
- U5. Screen readers read each calendar day's layers as words.
- U6. Touch targets ≥ 44 × 44 px.
- U7. The UI says "you". Docs use "she" for the persona.
- U8. Log screens never show predictions (log first, forecast after —
  [research §4](research/similar-apps.md#4-learning-and-insight)).
- U9. Predictions, fertility display and heads-ups can each be turned
  off.

### Reliability

- R1. Every save is atomic (`QSaveFile`). → Q2
- R2. Works offline. Sync and sharing catch up later.
- R3. Sync merges day by day; the newer edit of a day wins; a deleted
  day stays deleted (tombstone).
- R4. A stopped share never shows again on the Viewer's phone, even
  after the Viewer restores a backup. → Q5
- R5. Losing the password **and** the recovery code loses the server
  copy. The phone copy is unaffected. This is stated at sign-up.

### Performance

- P1. Cold start to Today in ≤ 1.5 s on a mid-range Android phone.
- P2. Recomputing cycles, predictions, patterns and flags for 10 years
  of logs takes ≤ 50 ms. → Q8
- P3. Month switch in the calendar ≤ 100 ms.

### Supportability

- SU1. Education content is data (`data/atlas/`), versioned, with its
  provenance file. Content updates need no code change.
- SU2. Every threshold (FIGO, CDC, 3-over-6, gap factor) lives in one
  rules table in `core/` with its source in a comment (arc42 §8.11).
- SU3. Localisation-ready: English first, French next (Canada).
- SU4. °C and °F.
- SU5. Diagnostics: an on-screen "About → Diagnostics" page shows app
  version, data-file version, counts (cycles, days) — **no dates, no
  values** — so a bug report never leaks health data.

### "+" — Additional

- **Implementation**: C++17, Qt 6 (Quick/QML, [ADR-011](adr/ADR-011-qml-for-a-phone-first-ui.md)),
  CMake, libsodium, Catch2.
- **Platforms**: Android APK, web app (WebAssembly) for iPhone, Windows
  desktop ([ADR-003](adr/ADR-003-phones-without-stores.md)).
- **Server**: `cadence-server` behind Caddy on the existing VPS
  ([ADR-002](adr/ADR-002-deploy-behind-caddy.md)).
- **Regulatory**: Cadence is a general-wellness and education app. It
  makes **no contraceptive and no diagnostic claims**. (Natural Cycles
  needed FDA clearance to claim contraception; Apple says its Cycle
  Tracking is not for birth control or diagnosis —
  [research §2](research/similar-apps.md#2-the-apps-side-by-side).)
- **Privacy law**: Canada's PIPEDA applies to a commercial release.
  The design (local-first + E2E) does not depend on any law.
- **Content licence**: the Female Cycle Atlas is the owner's bundle;
  its studies are cited in `data/atlas/SOURCES.md`. Caveats travel with
  the data.
- **Age**: 18+ for v1 (Vision, out of scope).

---

## Sources

- Larman, *Applying UML and Patterns* (3rd ed.), Ch. 4 §4.3, Ch. 5 §5.5, Ch. 7.
- [research/similar-apps.md](research/similar-apps.md) for every outside fact above.

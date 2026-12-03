# 06 — Iteration Plan

> **What this is**: what the **next** iteration does — not the whole
> project. Larman, *Applying UML and Patterns*, Ch. 4 §4.3 (Table 4.1).
>
> **Ranking** (Ch. 8 §8.3): risk first, then coverage, then business
> value. The riskiest, most architecturally significant work goes first.

---

## Iteration E1 — 2026-12-07 → 2027-01-17 (elaboration 1)

**Goal in one sentence**: prove the three riskiest ideas — the
prediction engine on realistic data, end-to-end-encrypted sharing, and a
QML calendar on a real phone — with production-quality core code and
throwaway UI.

**Use cases / scenarios in scope**:
- UC-01: Log a period day — core only (cycles derived, period start
  rule), no UI polish — **partial**
- UC-03: See my calendar — QML spike: month grid with all layers on
  Android and in Safari — **partial**
- UC-04: Understand a prediction — the numbers behind it, in a test
  report — **partial**
- UC-11 / UC-15: Share / view — spike: one snapshot sealed for one
  Viewer, relayed through a stub server, opened on another device —
  **partial**

**Other work in scope**:
- `core/` target with Catch2: `CycleDeriver`, `Predictor`,
  `TemperatureShift`, `GapDetector`, `AtlasDayMapper` (arc42 §5.2).
- Golden tests from the prototype's sample data: the same input must
  give the same ranges in C++ and in the prototype (one shared JSON
  fixture).
- Backtest: track record over the sample data and over a long synthetic
  set (10 years, irregular).
- libsodium spike: Argon2id key from password; `crypto_secretbox` vault;
  `crypto_box_seal` for one snapshot; recovery-code unwrap.
- QML spike: calendar month grid, 6 rows × 7, layered day cell, on the
  Android APK and the WebAssembly build.

**Definition of done**:
- All `core/` tests pass on Linux and Windows CI; zero warnings with
  `-Wall -Wextra -Wpedantic`.
- C++ predictions match the prototype on the shared fixture (to the
  day).
- Traffic capture of the share spike shows no readable health data
  (§10 Q3, first run).
- QML spike: month switch ≤ 100 ms on the test phone, or a written
  reason why not.
- Findings recorded: ADR-004/005/006/007/011 updated (Accepted,
  Rejected or still Proposed with the evidence so far).
- Question bank updated.

**Estimated duration**: 6 weeks (exams and holidays inside).

**Risks attacked this iteration**:
- R-01, R-04 (E2E spike)
- R-05 (gap detection on synthetic data)
- R-10 (QML spike)

**Progress (2026-12-03)** — done ahead of the planned start, with part of
E2 pulled forward (the local tracker), because the core ported cleanly:

| Definition of done | State | Evidence |
|---|---|---|
| `core/` tests pass on Linux and Windows CI, zero warnings | Done locally (MinGW, `-Werror`); CI set up | `tests/core/`, `.github/workflows/ci.yml` |
| C++ matches the prototype on the shared fixture | **Done, to the day** | `tests/app/GoldenTests.cpp` |
| Backtest on a long synthetic set | Done: 87% of 1,800 predictions inside the range (target 75–90%); every unlogged period caught, no false alarm | `tests/core/BacktestTests.cpp` |
| Recompute ≤ 50 ms over 10 years | ~2 ms on a desktop; **not yet measured on a phone** | same file |
| Share spike + traffic capture | **Done**: sealed snapshot through a stub server, opened by a second identity; 0 of 20 planted values on the wire or on the server's disk. Tried across two real devices (phone → desktop) with the full invite flow | `tests/app/SharingTests.cpp`, `tests/app/CryptoTests.cpp` |
| QML month grid on Android and in Safari | **Windows and Android** (signed APK on a Galaxy S21 Ultra, Android 15). Safari / WebAssembly not tried | `ui/CalendarPage.qml`, `tools/package_android.py` |
| ADRs updated | ADR-007 and ADR-011 carry the evidence so far; all stay Proposed | `docs/adr/` |
| Question bank updated | Done (section X, "The app") | `question-bank.md` |

Still open in E1: the WebAssembly build (app and libsodium), the share
spike across two real devices, and timing on a phone (recompute and
Argon2id).

---

## Next (E2, sketch only)

Already built during E1: JSON store with `QSaveFile`, Today + Calendar +
Log in QML, atlas content loader with provenance badges, flags, patterns.

Also built ahead of plan: the day-figures and hormone chart in Learn,
app lock with a PIN, discreet reminders on Android, text size up to
200%, safe-area layout, the Android back key, the page for a
clinician (UC-08) as one self-contained HTML file, and sharing
(UC-11 to UC-15) with invite codes, tried between a phone and the
desktop app through the server on a PC. The server now follows the
box's contract (`--bind`, `--port`, `--data`, `/version`), limits what
one client can do, and builds alone with `-DSERVER_ONLY=ON`; the APK
carries OpenSSL. Putting it on the box is `docs/rollout/03`.

Left for E2: the anatomy drawings, a server fit for the internet (TLS,
limits, deployment), OpenSSL in the Android build, accounts and sync merge with
tombstones (§8.2), biometric unlock, reminders on Windows, and a
screen-reader pass (§8.14).
Iteration plan written at the end of E1.

---

## Sources

- Larman, *Applying UML and Patterns* (3rd ed.), Ch. 2, Ch. 4 §4.3, Ch. 8 §8.3.

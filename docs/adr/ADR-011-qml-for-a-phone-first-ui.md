# ADR-011: Qt Quick (QML) for the phone-first UI

- **Status:** Proposed *(until the E1 calendar spike)*
- **Date:** 2026-12-03
- **Deciders:** owner
- **Supersedes:** —
- **Traces to:** QG4 Low-effort logging, Q7, R-10, ADR-003

## Context

Cadence lives on phones (Android APK, iPhone web app) with a desktop
build. The core screen is a touch calendar with layered day cells,
bottom sheets and quick-tap logging. Qt Widgets are desktop-shaped;
TickTimer made them responsive with effort. IronLog chose QML for the
same reasons and also kept it Proposed until a spike (IronLog ADR-012).

## Decision

Build the UI in **Qt Quick (QML)** with C++ view models (`vm/`)
exposing `core/` and `services/`. Keep all logic out of QML: QML only
binds to properties and calls `Q_INVOKABLE` methods.

## Consequences

- Touch, animation, sheets and swipes are native to QML.
- The same QML runs on Android, WebAssembly and Windows.
- Two languages in the UI layer (QML + C++); view models must be kept
  thin.
- QML on WebAssembly draws its own controls (template ADR-003 notes
  typing is roughest); logging is mostly taps, which helps.

## Alternatives considered

| Option | Why not |
|---|---|
| Qt Widgets | Desktop-shaped; touch calendar is hard |
| A web front end (JS) with a C++ core via WASM | Not the portfolio stack; two codebases |

## Assumptions and evidence

- **Accept when:** the E1 spike shows a month grid with all layers
  switching in ≤ 100 ms on the test Android phone and in iPhone Safari,
  and a 2-tap period log works on both.
- **Revisit if:** the WASM build is too slow or too big to be usable on
  an iPhone.
- **Evidence so far (2026-12-03):** the month grid with every layer, the
  log sheet and the 2-tap period log work on Windows (Qt 6.11, Basic
  style, our own controls), with all rule-dependent wording in C++ view
  models. **Not yet shown:** Android, WebAssembly in Safari, and the
  100 ms month switch on a phone — so this stays Proposed.

## Sources

- IronLog ADR-012 (QML, proposed until spike I4).
- Template ADR-003 (phones without stores).

# tests/

Unit and integration tests live here.

## Choosing a framework

Your books don't cover C++ test frameworks (they're tooling, not language).
The three commonly used options today are:

- **doctest** — single header file, easiest for beginners. Recommended start.
- **Catch2** — also single header, slightly more features.
- **GoogleTest** — Google's framework, used in many large codebases.

Pick one when you're ready. Add it via CMake's `FetchContent` (search
"CMake FetchContent doctest").

## Cadence

- **Framework**: Catch2 v2 (`include/catch.hpp`) for everything.
- **`core/`** — rule tests with no Qt: dates, cycle derivation, markers,
  predictor, flags, patterns, the sharing filter (10,000 random cases,
  Q10) and the synthetic backtest (Q9, R-05, Q8).
- **`app/`** — tests that need Qt Core: the golden fixture, the JSON
  codec and store, the atlas library, the view models' state and wording,
  the app lock, the reminder service, the page for a clinician, the crypto layer (with published
  test vectors, because Cadence compiles libsodium itself) and the share
  spike: a real client and the stub server over loopback, with every
  byte on the wire captured and searched for planted values (Q3);
  and the whole sharing flow with two phones in one process (invite,
  accept, change, pause, stop, expiry, restart).
- **`app_smoke`** (declared in `app/CMakeLists.txt`) — starts the real
  app off-screen on the sample data and fails on any QML warning.
- **`fixtures/maya.json`** — the golden fixture: the prototype's sample
  data and what its engine computes from it. Written by
  `prototypes/cadence-prototype/tests/engine.test.js`; the C++ core must
  produce the same values (`app/GoldenTests.cpp`). The app also ships it
  as its sample data, replayed to end today.

Run: `ctest --test-dir build --output-on-failure`. One suite, one case:
`./build/core_tests "FIGO*"`.

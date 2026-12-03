# Cadence

**A cycle calendar that learns her body, explains what is happening each
day, and shares only what she chooses with the people she chooses.**

C++17 · Qt 6 (QML) · CMake · Python (tooling). Phone-first: Windows today;
Android APK and iPhone web app planned.

> **State (2026-12-03): first working app.** The rule engine (`core/`), a
> local tracker in Qt Quick (Today, Calendar, log sheet, Insights, Learn,
> Settings) and CI exist. The C++ core matches the prototype on the golden
> fixture **to the day**. App lock, reminders, the clinician page and a
> signed Android build exist too, and so do sharing and its server.
> The server is live at `https://cadence.perryouy.com`
> ([runbook and deploy log](docs/rollout/README.md)).
> **Not built yet:** the
> account and encrypted sync, and the web build
> ([06_IterationPlan](docs/06_IterationPlan.md)).

| Today | Calendar | Log sheet | Insights |
|---|---|---|---|
| ![Today](docs/screens/today.png) | ![Calendar](docs/screens/calendar.png) | ![Log sheet](docs/screens/log.png) | ![Insights](docs/screens/insights.png) |

---

## What it does

| Feature | In one line |
|---|---|
| Calendar & log | A period day in two taps; signs, feelings, temperature, tests, notes for any day |
| Learns her | Predictions as a **range** from her own cycles, narrowing as she logs; temperature and LH tests confirm ovulation and teach her luteal length; a personal chance for every day (fertile day and pregnancy, never shown as 0%); patterns from her logs |
| Explains | "Today in your body" from the Female Cycle Atlas, mapped onto **her** cycle day; the whole atlas in Learn's tabs (anatomy, hormones, the cycle, fertility, the pill, sex drive, life stages, ancestry, glossary, sources), with provenance badges |
| Shares on her terms | One scope per person, preview, pause, stop; private days; check-ins every 30 days. Two phones pair with a one-use six-word code; no account |
| Private by design | No account needed; data on the phone; end-to-end encrypted sync and sharing; no trackers |
| On her phone | App lock with a PIN (hidden from the recent-apps view); discreet reminders before a period and for daily logging; text size up to 200% |
| Honest flags | "Worth asking a clinician" when her logs cross a published line; a printable page for a clinician (one HTML file, saved from Settings) |

**Built so far, and not yet.** The tracker, Learn, app lock, reminders,
the clinician page and sharing work in the app. Sharing is off until a
server address is typed on the Share screen; until then nothing is sent.
The server (`cadence-server`, built with the app) stores only sealed
copies; it runs behind Caddy, which adds TLS
([`docs/rollout/`](docs/rollout/README.md)); the one to type is
`https://cadence.perryouy.com`. Starting a share there needs its access
code (a new share is refused without it); seeing what someone shares
with you does not. Sync
between her own devices is not built.

**Try sharing on one PC:** start `build/cadence-server.exe`, then two
copies of the app with different `--data` files and
`--server http://127.0.0.1:8437`. Create a share in one, type its code
in the other. For a phone, `adb reverse tcp:8437 tcp:8437` lets the
phone reach the same server at the same address.

What it will **not** do: act as birth control, show "safe days", or
diagnose anything ([Vision → Out of scope](docs/01_Vision.md#out-of-scope)).

## Build and run

Needs CMake 3.21+, a C++17 compiler and **Qt 6.9 or newer** (Quick,
Quick Controls 2). Windows with the Qt online installer's MinGW kit:

```bash
# Git Bash; adjust the two Qt paths to your install
export PATH="/c/Qt/Tools/mingw1310_64/bin:/c/Qt/6.11.1/mingw_64/bin:$PATH"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:/Qt/6.11.1/mingw_64
cmake --build build
./build/Cadence.exe --sample        # sample data; nothing is read or written
./build/Cadence.exe                 # your own log
```

Linux: the same three `cmake` lines with `-DCMAKE_PREFIX_PATH=~/Qt/6.9.3/gcc_64`;
the app is then `./build/ui/Cadence`.

| Option | What it does |
|---|---|
| `--sample` | Shows the made-up sample log. Touches no file |
| `--data <file>` | Uses this data file instead of the default one |
| `--today YYYY-MM-DD` | Pretends today is that date |
| `--theme light\|dark` | Forces the look instead of following the system |
| `--size WxH` | Opens the window at this size, e.g. `420x1600` |
| `--grab <dir>` | Saves a picture of every screen, then quits |
| `--report <file.html>` | Writes the page for a clinician, then quits |
| `--server <address>` | Uses this Cadence server for sharing |
| `--access <code>` | The server's access code, if it has one |
| `--accept "<six words>"` | Developer aid: accepts an invite code at start |

Your log is one JSON file in the app's data folder
(`%APPDATA%/Cadence/Cadence/cadence.json` on Windows). Settings → *Save a
copy* exports it; *Delete everything* removes it.

## Test

```bash
ctest --test-dir build --output-on-failure      # C++: core, app, smoke
node --test prototypes/cadence-prototype/tests/engine.test.js   # prototype rules + golden fixture
python tools/check_wording.py                   # the never-say list (arc42 §8.7)
python -m unittest discover -s tools            # the Python tools
```

| Suite | Needs | What it proves |
|---|---|---|
| `core_tests` | a compiler | Every rule at its boundary; 10,000-case sharing privacy test (Q10); backtest coverage 87% on 1,800 synthetic predictions (Q9); gap detection; recompute ~2 ms over ten years (Q8) |
| `app_tests` | Qt Core | Golden fixture = prototype, to the day; atomic saves and corrupt-file handling (Q2); every atlas file loaded, badges and evidence gaps kept; view-model wording (Q4) |
| `app_smoke` | Qt Quick | The real app starts and draws every screen with no QML warning |

Core only, no Qt needed: `cmake -S . -B build-core -DCADENCE_BUILD_APP=OFF`.

**CI** (`.github/workflows/ci.yml`) runs all of this on Linux and Windows
for every push and pull request, with warnings as errors.
**CD** (`.github/workflows/release.yml`): push a tag like `v0.1.0` and a
Windows zip is attached to the GitHub release.

## Python tools

| Tool | Use |
|---|---|
| `tools/check_wording.py` | Fails if any text the app can show uses "safe", "infertile", "abnormal", a diagnosis, or a bare "0%" |
| `tools/package_android.py` | Builds the Android APK and signs it with your release key. Copy `.env.example` to `.env` and fill in the keystore path, alias and password first; `--install` puts it on the phone connected over USB |
| `tools/synth_log.py` | Writes a made-up log (any length, spread, skipped periods, temperatures) in the app's format — open it with Settings → *Open a saved copy* |

## Try the prototype

Open `prototypes/cadence-prototype/index.html` in a browser and pick
**Try with sample data**. What to try, and what's fake:
[prototype README](prototypes/cadence-prototype/README.md). The prototype
still shows the parts the app lacks (sharing, the report, the drawings).

---

## Read the docs in this order

| # | Doc | Ten-second summary |
|---|---|---|
| 1 | [research/similar-apps.md](docs/research/similar-apps.md) | What Clue, Flo, Natural Cycles, Apple, drip, Euki and Stardust do; what the studies say; 8 lessons |
| 2 | [01_Vision](docs/01_Vision.md) | Problem, users, features, success measures, out of scope |
| 3 | [02_UseCaseModel](docs/02_UseCaseModel.md) | 22 use cases; 5 fully dressed |
| 4 | [arc42](docs/arc42.md) | The architecture: §8 holds the prediction, sharing and flag rules |
| 5 | [adr/](docs/adr/README.md) | 12 decisions, one file each |
| 6 | [03](docs/03_SupplementarySpecification.md) · [04](docs/04_Glossary.md) · [05](docs/05_RiskList.md) | Qualities, words, risks |
| 7 | [06](docs/06_IterationPlan.md) · [07](docs/07_PhasePlan.md) · [08](docs/08_DevelopmentCase.md) | What's next, roughly how long, how we work |
| 8 | [question-bank.md](question-bank.md) | Review questions with answers (section X is Cadence) |

![How the docs fit together](diagrams/rendered/docs_map.png)

## Key design choices

| Choice | Why | Record |
|---|---|---|
| The phone is the home of the log; the account is optional | Most leaks happen on servers | [ADR-004](docs/adr/ADR-004-keep-the-log-on-her-device.md) |
| Everything leaving the phone is end-to-end encrypted | The owner must not be able to read it, even if asked | [ADR-005](docs/adr/ADR-005-encrypt-end-to-end.md) |
| Sharing = one encrypted, filtered snapshot per person, refreshed daily | Different people need different things; no live watching | [ADR-006](docs/adr/ADR-006-share-by-encrypted-snapshots.md) |
| Predictions are ranges from her own weighted history; markers beat the calendar | Only 13% of cycles are 28 days | [ADR-007](docs/adr/ADR-007-predict-from-her-own-history.md) |
| Chance, never safe days | No day has zero chance | [ADR-008](docs/adr/ADR-008-chance-never-safe-days.md) |
| Education comes from the atlas, provenance kept | Schematic curves must never pass as data | [ADR-009](docs/adr/ADR-009-education-as-atlas-data.md) |
| No third-party SDKs | Flo leaked through analytics SDKs | [ADR-010](docs/adr/ADR-010-no-third-party-sdks.md) |

All twelve ADRs are **Proposed**. Each says what evidence or review
would accept it.

## Folder layout

```
Cadence/
├── README.md                 ← this file
├── CMakeLists.txt            ← options: CADENCE_BUILD_APP, CADENCE_BUILD_TESTS, CADENCE_WERROR
├── core/                     ← every rule, pure C++17, no Qt (arc42 §5.2)
├── services/                 ← Qt Core: JSON store, atlas library, CycleService, app lock, reminders, Crypto, snapshots
├── server/                   ← cadence-server: stores sealed snapshots and invites it cannot read
├── cmake/Libsodium.cmake     ← builds libsodium from its pinned release archive
├── android/                  ← Android manifest and the reminder classes (Java)
├── vm/                       ← view models: one per screen, thin
├── ui/                       ← QML screens and components
├── src/main.cpp              ← wires the layers together
├── tests/core/               ← Catch2, no Qt
├── tests/app/                ← Catch2 + Qt Core: golden fixture, storage, atlas, wording, lock, crypto, share spike
├── tests/fixtures/maya.json  ← golden fixture shared with the prototype; also the app's sample data
├── tools/                    ← Python: wording check, synthetic logs
├── .github/workflows/        ← CI (ci.yml) and the release build (release.yml)
├── data/atlas/               ← Female Cycle Atlas bundle (education content + PROVENANCE)
├── data/cadence-glossary.json ← Cadence's own words for the in-app glossary
├── data/words/               ← the 2048-word list for recovery codes and fingerprints (BIP-39 English)
├── docs/                     ← research, UP documents, arc42, ADRs, screens
├── diagrams/                 ← 8 PlantUML sources + rendered PNGs
├── prototypes/cadence-prototype/   ← clickable HTML prototype + rule tests
├── deploy/                   ← server config templates, used by docs/rollout/
├── include/catch.hpp         ← Catch2 v2, bundled
└── question-bank.md          ← A–S from the template, X = Cadence
```

**Shipping it**: [`docs/rollout/`](docs/rollout/README.md) is the runbook
(server, Android, every release), with this project's values filled in
and a deploy log.

## Dependencies

Qt 6.9 or newer (Core, Gui, Network, Qml, Quick, Quick Controls 2),
Catch2 (bundled) and libsodium 1.0.20. CMake downloads libsodium's
release archive on the first configure, checks its SHA-256 and builds it
as a static library (`cmake/Libsodium.cmake`), so the first configure
needs a network connection.
Nothing else, by [ADR-010](docs/adr/ADR-010-no-third-party-sdks.md).
Python and Node are development tools only; nothing of them ships.

## License

Not chosen yet. The atlas bundle in `data/atlas/` is the owner's; its
studies are cited in `data/atlas/SOURCES.md`.

## Sources

- Research: [docs/research/similar-apps.md](docs/research/similar-apps.md).
- Larman, *Applying UML and Patterns* (3rd ed.) — UP artifacts, GRASP.
- Bass, Clements, Kazman, *Software Architecture in Practice* (4th ed.) —
  quality scenarios, views.
- arc42 by Starke and Hruschka (CC BY-SA 4.0).

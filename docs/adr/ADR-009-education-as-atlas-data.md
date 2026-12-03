# ADR-009: Ship education as data from the Female Cycle Atlas, provenance kept

- **Status:** Proposed
- **Date:** 2026-12-03
- **Deciders:** owner
- **Supersedes:** —
- **Traces to:** QG2 Honesty, Q4, R-09, UC-05, UC-06

## Context

The owner built the **Female Cycle Atlas** bundle: 11 JSON files, 32
SVG figures, a PDF, and a `PROVENANCE.md` that labels each value
*published*, *interpolated* or *schematic*. Its README warns that
building on a schematic curve as if it were data is "the one mistake
that matters". IronLog already ships training content as `data/` JSON
(IronLog ADR-030).

## Decision

- Copy the bundle unchanged into `data/atlas/`. It is the **single
  source** of education content.
- Load it at runtime through `AtlasLibrary` (`services/`), which attaches
  a `Provenance` to every number it returns.
- Every screen that shows an atlas number shows its badge. A content
  test renders every field and fails if a *schematic* field has no
  badge.
- Map atlas days onto her cycle with `AtlasDayMapper` (ADR-007 step 5).
- Never show `hormones_pct_of_own_peak` with units or on a shared axis.
- Keep the bundle's caveats and `evidence_gaps` fields when surfacing
  data.
- **Cadence's own words get their own file** (amendment, 2026-12-03):
  `data/cadence-glossary.json` holds the app's terms — *fertile day*,
  *fertile-day chance*, *pregnancy chance*, *ovulation*, *track record*
  and so on — each with a plain definition and optional `see` links.
  The in-app glossary searches both files, Cadence terms first. The
  atlas bundle stays unchanged.
- **Every term the UI underlines must exist** in one of the two files. A
  test reads the UI and fails on an underlined word with no definition.
- **The two chances are explained where they appear** (Today card,
  Fertile days page, day sheet), with today's real numbers, not only in
  the glossary.

- **All eleven atlas files are shown** (amendment, 2026-12-03): Learn
  gets the atlas's ten sections as tabs, beside a "For you" tab. The
  four files not used before (`anatomy`, `ancestry`, `contraception`,
  `sex_drive`) and `SOURCES.md` join the generated `atlas-data.js`. A
  test fails if any atlas JSON file is missing or stale there, if an
  anatomy part or hormone has no drawing, or if atlas text uses a word
  Cadence avoids (Q4). (Owner's request: tabs like the atlas's own
  page — Anatomy, Hormones, The cycle, Fertility, The pill, Sex drive,
  Life stages, Ancestry & data, Glossary, Sources.)

  (Owner's report, 2026-12-03: "I was confused the difference between
  pregnancy and fertile days, so I tried looking for the word in the
  glossary, to find it absent.")

## Consequences

- Content changes need no code change, just a new bundle version.
- The same JSON feeds the prototype (as `atlas-data.js`) and the app.
- Updating the atlas means re-running the content test.
- Two glossary files to keep apart: body words in the atlas, app words in
  Cadence's file. A term in both would show twice; the test can grow a
  duplicate check if this happens.
- `figures.js` is JavaScript; the Qt app needs its own drawings (QML
  Shapes) for the few figures it uses. The prototype reuses `figures.js`
  directly.

## Alternatives considered

| Option | Why not |
|---|---|
| Write articles inside the app code | Content and code tangled; no provenance |
| Fetch articles from a server | Reading history would leave the phone; breaks offline |
| Link to outside websites | In-app browsers leak (Mozilla's note on Euki); quality varies |
| Add Cadence's terms into the atlas's `glossary.json` | Edits the owner's bundle; mixes body facts with app wording that changes with the app |
| Show the atlas's own HTML page inside the app | Its own look and badges; a 180 KB page in a web view; QML can't reuse it |
| Pick only the "safe-to-show" tabs (skip The pill, Ancestry) | The owner asked for all; the atlas already states its gaps. A "not a prescription" note goes on top instead |
| Explain the two chances only in the glossary | She was looking at the number when confused; the answer belongs beside it |

## Assumptions and evidence

- **Assumes:** the atlas stays the owner's to ship.
- **Accept when:** owner agrees, and the content test exists (E2).
- **Revisit if:** a second language needs translated content.

## Sources

- `data/atlas/README.md`, `PROVENANCE.md`, `SOURCES.md`.
- IronLog ADR-030 (content as data).

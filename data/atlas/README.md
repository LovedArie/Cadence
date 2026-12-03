# Female Cycle Atlas — data bundle

Everything from the atlas, as structured JSON you can build on, plus the
original page and printable booklet.

Built 3 December 2026.

```
female-cycle-atlas/
├── README.md               you are here
├── PROVENANCE.md           READ FIRST: what is measured vs drawn
├── SOURCES.md              every study, with links
├── data/                   10 JSON files
├── reference/              the interactive page and the PDF booklet
└── figures/figures.js      the SVG drawing library (32 diagrams)
```

## Start here

1. **`PROVENANCE.md`** — some numbers are published findings, some are schematic
   curves drawn to teach a shape. The file says which is which. Building on a
   schematic curve as though it were data is the one mistake that matters.
2. **`data/cycle_days.json`** — the file a calendar app actually wants.
3. **`SOURCES.md`** — every figure traced to its study.

## The data files

| File | Entries | What it holds |
|---|---|---|
| `cycle_days.json` | 28 | **The core file.** One record per cycle day: phase, lining thickness, cervical mucus, waking temperature, fertile-window probability, conception probability, a plain-English note, four hormone values, relative desire. |
| `phases.json` | 4 | The four phases with day ranges, plus body and mind effects. |
| `hormone_series.json` | 8 | The same series as flat arrays, if you prefer them that way. |
| `fertility.json` | — | The six-day window, day-specific conception probability, ovulation-timing variability, method effectiveness, FIGO cycle definitions. |
| `contraception.json` | — | Pill types and progestogen generations, brand names by region, clot and stroke risk, ancestry-specific risk, cancer effects, eligibility criteria, evidence gaps. |
| `sex_drive.json` | — | The two desire patterns, cycle effect, predictor strength, what actually moves it, SSRIs, contraception, menopause, HSDD. |
| `ancestry.json` | — | Menarche, menopause and PCOS by population, with the caveats attached. |
| `anatomy.json` | 15 | Each structure: size, description, key points, defined terms. |
| `hormones.json` | 6 | Each hormone: source, timing, what it does, defined terms. |
| `life_stages.json` | 10 | Fetal life through postmenopause. |
| `glossary.json` | 207 | Every term, defined in plain English. |

## Building a calendar app

`cycle_days.json` is shaped for this. Each record is one day, keyed by `day`
1–28. A minimal read:

```js
const days = await fetch('data/cycle_days.json').then(r => r.json());
const today = days[(dayOfCycle - 1) % 28];

today.phase                      // "follicular"
today.in_fertile_window_pct      // 48
today.cervical_mucus             // "Wet, slippery"
today.note                       // "Estradiol rising steeply..."
today.hormones_pct_of_own_peak   // { estradiol: 55, lh: 14, ... }
```

Three things worth getting right, because most cycle apps get them wrong:

**Do not hard-code a 28-day cycle.** FIGO calls 24–38 days normal. The data is
supplied on a 28-day frame because that is the teaching convention, but real
cycles vary, and the follicular phase is what varies most. If you scale to a
user's own cycle length, stretch the follicular phase and hold the luteal phase
roughly fixed — that is closer to the biology than scaling everything evenly.

**Do not present predicted fertile days as safe days.** This is the single
clearest finding in the bundle. In Wilcox's 221 women, ovulation ranged from
cycle day 8 to day 60, and only about 30% had their fertile window inside days
10–17. On every day from 6 to 21, at least 10% of women were fertile. Even on
the day the next period was due, women with regular cycles had a 1–6% chance.
Calendar timing is the weakest contraceptive method there is: 2–34 pregnancies
per 100 women per year in typical use. An app that shows "safe" days is making
a promise the data does not support. Showing *probability* is honest; showing
*permission* is not.

**Prefer observed signals over predicted dates.** Cervical mucus and waking
temperature are in the data for a reason. Mucus changes *before* ovulation, so
it can anticipate. Temperature steps up *after*, so it can only confirm. An app
that logs what the user observes will beat one that extrapolates from a
calendar.

### Other things this data supports

- A symptom tracker, using `phases.json` body and mind effects.
- A learning or explainer mode, from `anatomy.json` and `hormones.json`, with
  `glossary.json` behind a long-press or tooltip.
- A life-stage view from `life_stages.json`.
- A medication reference from `contraception.json` — the eligibility arrays
  (`us_mec_category_4_do_not_use`) are a sensible basis for a "worth asking a
  clinician about" flag, never an automated verdict.

## Reference files

- `reference/female-cycle-atlas.html` — the full interactive page. Open it in
  any browser; everything is self-contained, with no network calls. Useful as a
  behaviour reference for how the data was presented.
- `reference/Female-Cycle-Atlas.pdf` — 36-page printable booklet, same content.
- `figures/figures.js` — the SVG drawing library behind all 32 diagrams. Each
  `FIG.*` function returns an SVG string and takes no dependencies. They read
  CSS custom properties (`--accent`, `--ink`, and so on) for colour, so they
  adapt to a light or dark theme if you define those tokens.

## Scope and limits

This is general biology education, not medical advice, and it cannot account
for an individual's situation.

Nearly every risk figure in `contraception.json` comes from European and North
American cohorts. Where a figure is specific to an Asian population, it is a
usage or baseline statistic rather than a risk estimate, and the file says so.
The clinical shorthand — *same relative risk, lower baseline* — is a reasonable
default, but it is an assumption that has not been tested.

If you ship any of this, carry the caveats with it. They are in the data for
that purpose.

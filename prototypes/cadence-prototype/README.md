# Cadence — clickable prototype

A working HTML prototype of Cadence: log, calendar, predictions that
learn, education from the Female Cycle Atlas, and scoped sharing with a
Viewer preview. It answers UX questions **before** any C++ exists
(Larman Ch. 4 §4.3: prototypes clarify the vision).

**Open it**: double-click `index.html` (works from disk, no server). Pick **Try with sample data** to load ten months
of logs for "Maya".

> Throwaway code by design (see `../README.md`). The **rules** in
> `engine.js` are the spec for `core/`; the UI code is not.

---

## Files

| File | What it is | Twin in the real app |
|---|---|---|
| `index.html` | Screens, styles, actions (one state object → views → `render()`) | `ui/` (QML) + `vm/` |
| `engine.js` | Pure rules: periods, cycles, gaps, markers, predictions, track record, patterns, flags, share filter, sample data | `core/` (arc42 §5.2) |
| `atlas-data.js` | **Generated** from all 11 `data/atlas/data/*.json`, `data/atlas/SOURCES.md` and `data/cadence-glossary.json` | `AtlasLibrary` loading `data/atlas/` and Cadence's glossary |
| `figures.js` | Copy of the atlas's SVG drawings | QML Shapes (E2) |
| `tests/engine.test.js` | 22 Node tests of the rules at their boundaries; writes/checks the golden fixture | Catch2 tests |

Why `engine.js` is separate: it has **no DOM, no storage and no clock**
(today is passed in). That's the `core/` rule, and it's what lets the
tests run in Node and the C++ code be checked against the same numbers.

## Screens → use cases

| Screen | Use cases | Notes |
|---|---|---|
| First run | UC-16 | Sample data or start fresh; answers live in a draft until **Start** |
| Today | UC-01, UC-05, UC-07, UC-14 | Cycle ring, 2-tap period log, heads-ups, Today in your body, chance of a fertile day, flags, check-ins |
| Log sheet | UC-02 | No predictions on this screen (log first) |
| How I worked this out | UC-04 | Weights, spread, luteal length, marker, track record |
| Fertile days | UC-22 | Bar per day (this or next cycle), table of every day ≥ 1%, how the window works |
| Calendar + day sheet | UC-03 | Every layer has a shape and a legend label |
| My cycles & patterns | UC-09, UC-10 | Missed-period question, "learn from this cycle", heat grid |
| Report | UC-08 | Print / copy as text |
| Learn | UC-05, UC-06 | 11 tabs: For you (where you are, picked for you, Cadence guides) + the atlas's Anatomy (tap a part → drawing), Hormones, The cycle (day slider over the hormone plate, phases body and mind), Fertility, The pill, Sex drive, Life stages, Ancestry & data, Glossary, Sources. Deep link: `#learn/pill` |
| Share | UC-11 … UC-14 | Wizard, preview, change, pause, stop, stop all, activity |
| Viewer preview | UC-12, UC-15 | Exactly the filtered view, plus "what was sent (before encryption)" |
| Settings | UC-18 … UC-20 | Mode, predictions, privacy, data, prototype tools |

## Things to try

1. Tap **Medium** under "Bleeding today?" — then answer the "new period
   or between periods?" question it raises (it's only day 12).
2. **How I worked this out** — see which cycles count and how much.
3. Today → **Your chance today**: the pregnancy chance from unprotected
   sex (about 10% on the sample's day 12) and the chance it's a fertile
   day. Tap **See every day and how it works** for the Fertile days
   page, or tap any calendar day for its own percentages.
4. Settings → **Demo: confirm ovulation with temperature** — the range
   shrinks from 7 days to 3, and the chance drops to "under 1%".
5. Settings → **2 days before period** — heads-ups appear.
6. Calendar → **My cycles & patterns** — answer the 58-day question.
7. Share → **Preview** Alex, then **Pause** and preview again.

## What is fake

| Real app | Prototype |
|---|---|
| Encrypted vault and snapshots (ADR-005) | Nothing leaves the browser; "KB of ciphertext" is the padded size the real snapshot would have |
| Account with password + recovery code | One button |
| Viewer accepts an invite on their phone | "Prototype: Sam accepts" button |
| Notifications | Settings only |
| App lock | Any 4 digits |
| Time | Settings → Prototype → time travel |
| Storage | `localStorage` in this browser (wrapped in try/catch) |

## Patterns worth noticing

- **State → view → render.** `S` (saved) and `U` (screen state) hold
  everything; each view is a function returning HTML; `render()` redraws.
  Same idea as a QML view bound to a view model.
- **Event delegation.** One click listener reads `data-a` (action) and
  `data-v` (value) and calls `ACT[action]`. No per-button wiring.
- **Draft pattern.** The log sheet edits `U.draft`; only **Save** writes
  to `S`. Cancel leaves the log untouched. (IronLog's first-run draft.)
- **The only path to a Viewer** is `CORE.shareView()`. The property test
  throws 400 random logs and scopes at it and checks nothing private
  comes out (arc42 §10 Q10).

## Commands

```bash
# Run the rule tests (Node 18+). Also checks tests/fixtures/maya.json.
node --test prototypes/cadence-prototype/tests/engine.test.js

# Rebuild the fixture after an intended rule change
UPDATE_FIXTURE=1 node --test prototypes/cadence-prototype/tests/engine.test.js

# Regenerate atlas-data.js after the atlas changes (from the repo root)
python3 -c "import json,os;n=sorted(f[:-5] for f in os.listdir('data/atlas/data') if f.endswith('.json'));o={k:json.load(open('data/atlas/data/'+k+'.json')) for k in n};o['sources_md']=open('data/atlas/SOURCES.md').read();o['cadence_glossary']=json.load(open('data/cadence-glossary.json'));open('prototypes/cadence-prototype/atlas-data.js','w').write('/* GENERATED from data/atlas/data/*.json, data/atlas/SOURCES.md and data/cadence-glossary.json - do not edit by hand.\n   Regenerate: see prototypes/cadence-prototype/README.md */\nwindow.ATLAS='+json.dumps(o,ensure_ascii=False,separators=(',',':'))+';\n')"
```

## Known limits

- One cycle ring per screen size; very long cycles (> 60 days) make thin
  segments.
- No undo for "Clear day" beyond the confirm dialog.
- The hormone chart is the atlas's **schematic** curves — badge shown.

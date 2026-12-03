# Research — similar cycle-tracking apps

> **What this is**: what the leading period and cycle apps do, what the
> studies say about them, and what Cadence takes or avoids.
>
> **Read it when**: you ask "why is Cadence built this way?" Most ADRs
> point back here.
>
> **Method**: web research on 2026-12-03 — app stores, help centres,
> regulators, and peer-reviewed studies. Every claim links its source.
> Facts about apps change; re-check before quoting one.

---

## 1. The short version

| # | Finding | Evidence | What Cadence does |
|---|---|---|---|
| L1 | Real cycles are not 28 days. The first half varies most. | 612,613 cycles: mean 29.3 days, follicular 16.9 days (95% range 10–30), luteal 12.4 days (7–17); only 13% were 28 days ([Bull 2019](https://pmc.ncbi.nlm.nih.gov/articles/PMC6710244), [UCL](https://www.ucl.ac.uk/news/2019/aug/individualised-approach-fertile-windows-could-benefit-many-women)) | Predicts from **her** history. Holds the luteal phase, stretches the follicular phase. ([ADR-007](../adr/ADR-007-predict-from-her-own-history.md)) |
| L2 | Calendar-only ovulation guesses are mostly wrong. | 10 apps, same data: ovulation day exactly right 8% of the time; 67% were 2–9 days early; "fertile windows" ran 6–16 days ([Worsfold 2021](https://pmc.ncbi.nlm.nih.gov/articles/PMC8504278)) | Calls a calendar guess an **estimate**. Uses temperature, LH tests and mucus to **confirm**. |
| L3 | No day is "safe". | Wilcox: ovulation from day 8 to day 60; ≥ 10% of women fertile on every day 6–21 (atlas `fertility.json`) | Shows **chance**, never permission. Not a contraceptive. ([ADR-008](../adr/ADR-008-chance-never-safe-days.md)) |
| L4 | Forgotten logs fake long cycles. | A model that allows for skipped tracking predicts better (186,000 users, 2M+ cycles) ([Li et al., JAMIA 2022](https://pmc.ncbi.nlm.nih.gov/articles/PMC8714275)) | Spots "did you miss a period here?" cycles and keeps them out of learning until she answers. |
| L5 | Predictions can shape how people feel. | Users read their days through the app's forecasts; some felt symptoms after seeing a prediction ([Zhou et al. 2026](https://arxiv.org/abs/2605.13261)) | Log first, forecast after. Patterns shown as **past counts**. Heads-ups can be turned off. |
| L6 | Health apps leaked intimate data. | Flo shared pregnancy and cycle events with Facebook and Google analytics ([FTC 2021](https://www.ftc.gov/news-events/news/press-releases/2021/01/developer-popular-womens-fertility-tracking-app-settles-ftc-allegations-it-misled-consumers-about)); settlements in 2025 ([Malwarebytes](https://www.malwarebytes.com/blog/news/2025/09/google-and-flo-to-pay-56-million-after-misusing-users-health-data)) | Local-first. End-to-end encrypted. **No third-party SDKs.** ([ADR-004](../adr/ADR-004-keep-the-log-on-her-device.md), [005](../adr/ADR-005-encrypt-end-to-end.md), [010](../adr/ADR-010-no-third-party-sdks.md)) |
| L7 | "Encrypted" claims need proof. | Stardust claimed end-to-end encryption; TechCrunch's traffic check found it wasn't ([Mozilla review](https://www.mozillafoundation.org/en/nothing-personal/stardust-privacy-review/)) | Encryption is proved by a **traffic capture test** before release (§10 Q3). |
| L9 | Mood does change with the cycle, but by a little, and very differently per person. | 241 million logs from Clue: the cycle was the biggest rhythm for 7 of 9 mood pairs; the share of "sad" logs moved by about a fifth, lowest mood just before a period ([Pierson 2021](https://par.nsf.gov/servlets/purl/10219235)). Yet only 15% of careful studies found the "classic PMS" pattern ([Romans 2012](https://pubmed.ncbi.nlm.nih.gov/23036262/), [CIHR](https://cihr-irsc.gc.ca/e/48939.html)) | Lets her log good **and** hard feelings, and shows **her** pattern, never a stereotype. List sourced in §4.1. |
| L8 | Sharing helps, and can be used to control. | Tech can be a tool of reproductive coercion ([NNEDV Safety Net](https://techsafety.org/reprocoercion)); partner "care" can slide into control ([Massey study](https://mro.massey.ac.nz/bitstreams/5649a024-aa0e-4e59-9927-7a81eeb34c09/download)) | Per-person scopes, preview, stop any time, private days, monthly check-ins, daily refresh only. ([ADR-006](../adr/ADR-006-share-by-encrypted-snapshots.md)) |

---

## 2. The apps, side by side

| App | Learns from | Education | Sharing | Where data lives | Notes |
|---|---|---|---|---|---|
| **Clue** (BioWink, Berlin) | Last 12 cycles for predictions, last 6 for averages ([help](https://support.helloclue.com/hc/en-us/articles/214434406-How-are-my-predictions-and-averages-calculated)). A cycle can be hidden from predictions ([App Store review](https://apps.apple.com/app/clue/id657189652)). | "Learn more" next to each tracking option: what's typical, why track it, when to get advice ([help](https://support.helloclue.com/hc/en-us/articles/15007279508637-What-s-included-in-Clue-Plus)) | **Clue Connect**: one person at a time; they see phases (period, fertile days, PMS) on a calendar, **not** mood or pain; both need accounts; paid ([help](https://support.helloclue.com/hc/en-us/articles/29049992708509-How-to-share-cycle-data-with-a-partner-friend-or-family-member)) | Cloud, under GDPR | Modes: period, conceive, pregnancy, perimenopause. |
| **Flo** | Logged cycles, symptoms; AI assistant ([Mozilla](https://www.mozillafoundation.org/en/nothing-personal/flo-app-privacy-review/)) | Articles, videos, daily insights | **Flo for Partners**: view-only calendar + daily insights at key phases; 18+; stop sharing revokes access ([help](https://help.flo.health/hc/en-us/articles/19872048333972-What-data-will-be-shared-with-my-partner), [age](https://help.flo.health/hc/en-us/articles/19871976024596-How-do-I-set-up-Flo-for-Partners)) | Cloud; optional Anonymous Mode | FTC order 2021; 2025 settlements; Mozilla's latest test saw no health data sent to partners. |
| **Natural Cycles** | Temperature (thermometer or wearable) + cycle data; FDA-cleared as contraception since 2018 ([site](https://www.naturalcycles.com)) | Tailored content | **Partner View**: several people; she decides what kind of data and when ([help](https://help.naturalcycles.com/hc/en-us/articles/5692805583645/)) | Cloud | Excludes unreliable temperatures (illness, poor sleep) ([how it works](https://www.naturalcycles.com/ca/how-does-natural-cycles-work)). |
| **Apple Health** Cycle Tracking | Logged periods; heart rate; wrist temperature → ovulation estimated **after** it happens (needs ~2 cycles of nights) ([Apple](https://support.apple.com/120357)) | Cycle deviation alerts: irregular, infrequent, prolonged, persistent spotting, from 6 months of logs; turned off while pregnancy, lactation or contraception is logged ([Apple](https://support.apple.com/en-us/HT210407)) | Up to 5 people; choose topics; preview; stop → their device deletes the history; Apple can't read it ([Apple](https://support.apple.com/HT212629), [privacy](https://www.apple.com/uk/legal/privacy/data/en/health-app/)) | On device, iCloud | Predictions computed on the device ([overview](https://apple.com.cn/health/pdf/Health_Privacy_Overview_May_2023.pdf)). Not for birth control or diagnosis. |
| **drip.** (open source) | Sympto-thermal method; shows its calculations ([App Store](https://apps.apple.com/app/id1584564949)) | Light | None | **Phone only**; GPL-3 ([F-Droid](https://apt.izzysoft.de/ftp/repo/fdroid/index/apk/com.drip?repo=main)) | Categories, fertility and predictions can each be switched off. |
| **Euki** (non-profit) | Logged periods | Non-judgemental sexual-health library | None | **Phone only**, no account; PIN; decoy screen; scheduled wipe ([Mozilla](https://www.mozillafoundation.org/en/nothing-personal/euki-privacy-review/)) | Only "Best Of" in Mozilla's 2022 review. Trade-off: lose the phone, lose the data. |
| **Stardust** | Logs + astrology | Moon phases, horoscopes | Friend comparison and "compatibility" | Cloud | E2EE claim proved false (2022); health data sent to an analytics firm ([TechCrunch](https://techcrunch.com/?p=3143294)). |

---

## 3. Prediction — what the evidence says

**Cycles vary, and mostly in the first half.** In 612,613 cycles, the
follicular phase (period → ovulation) averaged 16.9 days and the luteal
phase (ovulation → next period) 12.4 days. With age, the follicular phase
got shorter; the luteal phase barely changed
([Bull 2019](https://link.springer.com/10.1038/s41746-019-0152-7)).
→ Cadence learns cycle length from her history and her own luteal length
from confirmed ovulations.

**Clue's own data agrees.** 378,000 users and 4.9M cycles: average cycle
29.73 days, average period 4.08 days. The authors propose **cycle length
difference** (CLD: the gap between two cycles in a row) as a robust
measure of variability ([Li et al., npj Digital Medicine 2020](https://link.springer.com/10.1038/s41746-020-0269-8)).
→ Cadence shows her typical CLD as "how much your cycles move".

**Apps disagree with each other.** Given the same six simulated cycles,
ten apps gave different period dates, ovulation days and window lengths.
The authors say apps should stop giving ovulation predictions unless a
marker (temperature, mucus, LH) is tracked
([Worsfold 2021](https://pmc.ncbi.nlm.nih.gov/articles/PMC8504278)).
→ Without a marker, Cadence labels ovulation "estimate"; with one, it
says which marker confirmed it.

**Users notice misses.** Of 330 surveyed users, 54.9% said a period had
come earlier than predicted and 72.1% later; the authors ask apps to be
clear about reliability ([Broad 2022](https://discovery.ucl.ac.uk/10147959/1/17455057221095246.pdf)).
→ Cadence shows a **track record**: "5 of your last 6 periods started
inside the range I showed."

**Markers, and what each can tell you:**

| Marker | What it tells you | Timing | Source |
|---|---|---|---|
| Waking temperature | Ovulation **has happened** (looks back) | 3 readings above the previous 6, the 3rd ≥ 0.2 °C above the coverline ("three over six") | [three-over-six rule](https://scienceinsights.org/how-to-take-bbt-method-charts-and-pitfalls/), [Mayo Clinic](https://www.mayoclinic.org/tests-procedures/basal-body-temperature/about/pac-20393026) |
| LH test (urine) | Ovulation is **coming** (looks ahead) | Usually 24–36 h after a positive test | [UCSF Health](https://www.ucsfhealth.org/medical-tests/007062), [Arch Gynecol Obstet 2015](https://link.springer.com/doi/10.1007/s00404-015-3732-z) |
| Cervical mucus | Fertile days **are near** (looks ahead) | Wetter, slippery mucus before ovulation | atlas `cycle_days.json` |

**Skipped logging.** A missed period looks like one very long cycle. A
model that accounts for skipped tracking beat summary-statistic and
neural-network baselines ([Li, Urteaga et al.](https://arxiv.org/abs/2102.12439v1)).
→ Cadence flags suspect cycles and asks.

---

## 4. Learning and insight

**Predictions are not neutral.** In 14 interviews plus an
autoethnography, people read their bodies through the app's forecasts;
three of four authors noticed symptoms after seeing a related
prediction. Users with PCOS, perimenopause or menopause felt left out by
apps that assume regular cycles. Suggested design: log before showing
predictions, allow custom labels, state uncertainty, and let people turn
predictions off ([Zhou et al. 2026](https://arxiv.org/abs/2605.13261)).

**People want to know how the app decided.** In a simulated fertility
app, people trusted predictions more when they came with an explanation
([NSF-funded study](https://par.nsf.gov/servlets/purl/10540814)).
Interviewed users were unsure how predictions were made and some relied
on them to avoid pregnancy ([Hohmann-Marriott 2022](https://doi.org/10.1016/j.ssmqr.2022.100057)).

**Daily logs are the clinical tool for PMDD.** A PMDD diagnosis needs
**prospective** daily ratings over at least two symptomatic cycles;
remembered symptoms predict the diagnosis poorly
([C-PASS, Eisenlohr-Moul](https://pmc.ncbi.nlm.nih.gov/articles/PMC5205545), [DSM criteria table](https://www.ncbi.nlm.nih.gov/books/NBK279045/table/premenstrual-syndrom.table1diag/)).
→ Cadence's pattern view and printable report give her a two-cycle
record to bring to a clinician. Cadence never names the condition.

### 4.1 Feelings across the cycle

**What the atlas already says** (`data/atlas/data/phases.json`, "mind"):
the follicular phase is the one most people describe as feeling most
like themselves; the luteal phase varies most between people; day 25
is when mood and sleep changes peak for many. These are **averages**.

**What large studies add**

| Study | What it found | What Cadence takes |
|---|---|---|
| [Pierson et al. 2021](https://par.nsf.gov/servlets/purl/10219235), *Nature Human Behaviour* — 241 M logs, 3.3 M Clue users | Nine mood pairs (happy–sad, happy–sensitive, energized–exhausted, motivated–unmotivated, supportive–conflict, productive–unproductive, calm–stressed, focused–distracted, sociable–withdrawn). The cycle was the biggest rhythm for 7 of 9; calm–stressed and productive–unproductive followed the **week** more. Negative mood peaked before the period, in every one of 87 countries. Size: about 25% of happy–sad logs are "sad"; across the cycle that share moves by about a fifth (5.5 points, ~22% relative) | Offer **both poles**: calm, happy, energetic, focused next to the hard feelings |
| [Romans et al. 2012](https://pubmed.ncbi.nlm.nih.gov/23036262/), review of prospective studies | Only ~15% of studies found the classic premenstrual-only pattern; ~38% found no link to any phase ([summary](https://cihr-irsc.gc.ca/e/48939.html)) | Never predict a feeling. Show past counts of **her** logs only (already §8.10) |
| [MiDL study, CIHR](https://cihr-irsc.gc.ca/e/48939.html) — 100+ Canadian women, 6 months | Physical health, stress and social support predicted mood more than cycle phase | A feeling can come from her week, not her cycle. Notes and tags let her say why |
| [Hromatko & Mikac 2023](https://pmc.ncbi.nlm.nih.gov/articles/PMC9856962), *Brain Sciences* — 60 women | Positive mood (cheerful, focused, active) **rose** around ovulation; premenstrual mood no worse than early follicular | Good days are data too; patterns can show when she feels her best |

**The clinical list: DRSP.** The Daily Record of Severity of Problems
([form](https://anzctr.org.au/AnzctrAttachments/367407-DRSP.pdf),
[Endicott 2006](https://link.springer.com/doi/10.1007/s00737-005-0103-y))
is the standard daily diary for premenstrual mood. Its emotional items:
1 depressed/sad/hopeless, 2 anxious/tense, 3 mood swings or easily hurt,
4 angry/irritable, 5 less interest, 6 hard to concentrate, 10
overwhelmed/out of control. Each is rated 1 (not at all) to 6 (extreme)
every evening for at least two cycles. [C-PASS](https://pmc.ncbi.nlm.nih.gov/articles/PMC5205545)
scores it: a symptom counts if it reaches 4 on 2+ premenstrual days and
falls clearly after the period starts.

**What other apps offer**

- **Clue**: emotions happy, sad, sensitive, PMS in the core screen
  ([Android Authority](https://androidauthority.com/clue-app-3046459));
  a longer list in newer versions, with mood swings the most tracked
  ([Clue](https://helloclue.com/articles/emotions/how-to-track-your-feelings-in-clue)).
- **Apple Health, State of Mind**: one slider from very unpleasant to
  very pleasant, then optional words, then what's affecting you
  ([MacRumors](https://www.macrumors.com/how-to/track-mood-with-apple-health/)).

**Cadence's list** (9 feelings, tap = "I felt this today"):

| Feeling | Source |
|---|---|
| Calm | Pierson calm–stressed |
| Happy | Pierson happy–sad |
| Energetic | Pierson energized–exhausted |
| Focused | Pierson focused–distracted; Hromatko "focused" |
| Low mood | DRSP 1; Pierson sad |
| Anxious | DRSP 2; Pierson stressed |
| Irritable | DRSP 4 |
| Sensitive | DRSP 3; Pierson happy–sensitive |
| Overwhelmed | DRSP 10 |

Tired, cravings and poor sleep (DRSP 7–9) are already **body** signs.

**Not chosen (for now)**: DRSP's 1–6 severity on every item. It is a
clinical tool, Cadence does not diagnose (Vision, out of scope), and it
turns a two-tap log into a form. If Cadence later offers a "worth asking
a clinician" heads-up for mood, it needs a severity scale and the DRSP
items. That would be a new ADR.

---

## 5. When to suggest a clinician

Cadence never diagnoses. It says "worth asking a clinician" when her
logs cross a published line.

| Flag | Threshold | Source |
|---|---|---|
| Cycle too short or long | < 24 or > 38 days | FIGO 2018 ([Munro et al.](https://pubmed.ncbi.nlm.nih.gov/30198563/), [MSD table](https://www.msdmanuals.com/professional/multimedia/table/normal-menstrual-parameters)) |
| Cycles irregular | Shortest-to-longest gap > 7–9 days (depends on age) | FIGO 2018 |
| Period long | > 8 days of bleeding | FIGO 2018 |
| Heavy flow | Changing a pad or tampon in < 2 h; soaking through every hour for several hours; clots quarter-sized or larger | [CDC](https://www.cdc.gov/ncbddd/blooddisorders/women/menorrhagia.html) |
| Period stopped | None for 3 cycle-lengths (regular cycles) or 6 months (irregular) | [StatPearls](https://pubmed.ncbi.nlm.nih.gov/28613709/) |

Note: the CDC calls a period over **7** days heavy; FIGO calls over **8**
days prolonged. Cadence uses FIGO's 8 for length (the atlas does too)
and the CDC's signs for heaviness.

Apple runs similar checks over 6 months and switches them off while
pregnancy, breastfeeding or contraception is logged
([Apple](https://support.apple.com/en-us/HT210407)). Cadence does the
same in birth-control mode.

---

## 6. Sharing

| | Clue Connect | Flo for Partners | NC Partner View | Apple Health | **Cadence** |
|---|---|---|---|---|---|
| How many people | 1 | 1 partner | Several | Up to 5 | Several |
| Who | Anyone | Partner | Partner(s) | Contacts | Anyone she picks, with a relation |
| What they see | Phases only | Calendar + insights | Fertility status + optional | Chosen topics | **Chosen per person** |
| Preview what they see | — | — | — | Yes | Yes |
| Stop any time | Yes | Yes | Yes | Yes, history deleted on their device | Yes, server copy deleted at once |
| Never shareable | Mood, pain | Not checked | — | — | Notes, sex, private days |

Sources: [Clue](https://support.helloclue.com/hc/en-us/articles/14582034397597), [Flo](https://help.flo.health/hc/en-us/articles/19872048333972-What-data-will-be-shared-with-my-partner), [Natural Cycles](https://help.naturalcycles.com/hc/en-us/articles/5692805583645/), [Apple](https://support.apple.com/HT212629).

**Why sharing needs guard rails.**
- Reproductive coercion: an abusive person takes away choices about
  reproductive health; period apps can feed it
  ([NNEDV Safety Net](https://techsafety.org/reprocoercion)).
- Leaked reproductive data can lead to intimate-partner violence,
  workplace and insurance discrimination, and blackmail
  ([UCL/King's 2024](https://www.ucl.ac.uk/news/2024/may/female-health-apps-misuse-highly-sensitive-data)).
- Men using a partner-share feature: the hoped-for care was limited, and
  caring could become controlling in practice
  ([Massey University](https://mro.massey.ac.nz/bitstreams/5649a024-aa0e-4e59-9927-7a81eeb34c09/download)).
- Survey: most participants saw menstrual tracking as a shared
  responsibility; privacy was the main barrier
  ([Martijn et al.](https://ceur-ws.org/Vol-4266/paper10.pdf)).
- Mozilla's advice for Stardust: skip social features, because each
  connection is another tracked data point
  ([Mozilla](https://www.mozillafoundation.org/fy-NL/nothing-personal/stardust-privacy-review/)).

**What Cadence does about it** (details: arc42 §8.13):
1. One scope per person. Nothing is shared by default.
2. "Preview as Alex" shows exactly their screen.
3. Stop, pause or change any time. Stop deletes the server copy at once.
4. A day can be marked **private** — no one sees it.
5. Notes, sex and private days can **never** be shared.
6. Shared copies refresh **once a day**, so nobody can watch when she logs.
7. Every 30 days: "You're sharing with Alex and Sam. Still OK?"
8. "Stop all sharing" is one tap from the Share tab.

---

## 7. Privacy

- **Flo, 2021.** The FTC found Flo passed health data (such as a
  pregnancy) to marketing and analytics firms as "app events", despite
  promising not to. The order requires consent before sharing health data
  ([FTC](https://www.ftc.gov/news-events/news/press-releases/2021/01/developer-popular-womens-fertility-tracking-app-settles-ftc-allegations-it-misled-consumers-about),
  [order](https://data.aclum.org/wp-content/uploads/2025/01/FTC_www_ftc_gov_news-events_news_press-releases_2021_06_ftc-finalizes-order-flo-health-fertility-tracking-app-shared-sensitive-health-data-facebook-google.pdf)).
- **Flo, 2025.** Google ($48M) and Flo ($8M) settled a class action; a
  jury found Meta liable under California law. Class actions were filed
  in the US **and Canada**
  ([Malwarebytes](https://www.malwarebytes.com/blog/news/2025/09/google-and-flo-to-pay-56-million-after-misusing-users-health-data)).
- **Mozilla, 2022.** 18 of 25 reproductive-health apps and devices got a
  *Privacy Not Included* warning; 8 failed minimum security; Euki was the
  only "Best Of"
  ([Mozilla](https://www.mozillafoundation.org/en/blog/in-post-roe-v-wade-era-mozilla-labels-18-of-25-popular-period-and-pregnancy-tracking-tech-with-privacy-not-included-warning/)).
- **Privacy International, 2025.** Re-tested apps five years on; calls
  for protection by design and by default
  ([PI](https://privacyinternational.org/long-read/5593/all-eyes-my-period-period-tracking-apps-and-future-privacy-post-roe-world)).
- **Canada.** PIPEDA is the federal private-sector privacy law
  ([OPC guide](https://priv.gc.ca:443/media/2038/guide_org_e.pdf)).
  Cadence's design does not rely on any law: the server cannot read what
  it stores.

**What the best apps share**: no account needed (Euki, drip), data on
the phone, app PIN, discreet notifications (Flo offers private
notification text — [Flo blog](https://flo.health/blog/privacy-settings-what-you-should-check-in-your-period-tracker)),
wipe on demand.

---

## 8. Education

- Clue explains each thing you can log; Flo for Partners explains the
  cycle to the partner; Apple explains deviations.
- The **Female Cycle Atlas** (`data/atlas/`) already holds the content:
  28 day records, 4 phases, 6 hormones, 207 glossary terms, fertility
  data — each value labelled *published*, *interpolated* or *schematic*
  (`data/atlas/PROVENANCE.md`).
- Cadence maps the atlas's 28-day frame onto **her** cycle (stretch the
  follicular part, hold the luteal part), shows "why you're seeing this"
  ("because you logged cramps"), and carries the provenance badge onto
  every number.
- Learn shows **all eleven** atlas files as tabs in the atlas page's
  order (Anatomy … Sources), beside a "For you" tab of Cadence's own
  guides ([arc42 §8.12](../arc42.md#812-education-content-and-provenance)).

---

## 9. Where Cadence fits

| Gap in the market | Cadence |
|---|---|
| Confident dates that are often wrong | Ranges + a track record + "how I worked this out" |
| Sharing is one-person or all-or-nothing | Several people, one scope each, preview, private days |
| Privacy promises without proof | Local-first, E2E, no SDKs, traffic test in CI |
| Education is generic | Atlas content mapped onto her own cycle day |
| Irregular cycles feel like failure | Wide ranges said plainly; predictions can be turned off |
| Mood logs list mostly bad feelings, and copy feeds the PMS stereotype | Good and hard feelings side by side; only **her** past counts, never "you'll feel…" |

---

## Sources

All links are inline above. Book sources for the method: Larman,
*Applying UML and Patterns* (3rd ed.) Ch. 4 (inception research is
short and aims at the vision). Atlas data: `data/atlas/SOURCES.md`.

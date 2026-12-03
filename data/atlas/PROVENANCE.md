# Provenance: what is measured, what is drawn

Read this before you build anything on the numbers. Some values in this bundle
are published findings. Others are schematic shapes drawn to teach a concept.
Mixing them up would put false precision into your app.

Three labels are used below.

- **PUBLISHED** — the number appears in the cited study or guideline.
- **INTERPOLATED** — published anchor points, with the values between them
  filled in to match the reported shape.
- **SCHEMATIC** — a curve drawn to show shape and timing only. Not measured
  data. Never display these as if they were a real measurement.

---

## SCHEMATIC — do not treat as data

| Field | File | Why |
|---|---|---|
| `hormones_pct_of_own_peak` (estradiol, LH, FSH, progesterone) | `cycle_days.json`, `hormone_series.json` | Each hormone is scaled 0–100 against **its own peak**. These are not blood concentrations, and the four are not on a shared scale. Real hormones are measured in different units entirely (pg/mL, mIU/mL, ng/mL). The shape and the timing are right. The numbers are not quantities. |
| `relative_desire` | `cycle_days.json`, `sex_drive.json` | An average pattern drawn from the direction of the findings, not a measured series. Individual variation is very large. |
| `endometrium_mm` | `cycle_days.json` | Typical textbook progression (2–3 mm after a period to ~13 mm). Real measurements vary between people and between cycles. |
| `waking_temp_c` | `cycle_days.json` | A typical biphasic chart: low baseline, a step of about 0.3 °C after ovulation. Absolute values differ by person and thermometer. The **step** is the real finding, not the specific readings. |

## INTERPOLATED — anchors are real, the gaps are filled

| Field | File | Anchors |
|---|---|---|
| `conception_pct_if_intercourse` | `cycle_days.json`, `fertility.json` | Only **~10%** at five days before ovulation and **~33%** on ovulation day are published (Wilcox 1995). The values between reproduce the reported shape. |
| `in_fertile_window_pct` | `cycle_days.json`, `fertility.json` | Published anchors at cycle days 4, 7, 12–13, 21 and 28 (Wilcox 2000). Days between are interpolated. |

## PUBLISHED — quote these

Everything in these files is sourced, with the study named in the record:

- `fertility.json` — ovulation ranged day 8 to day 60; only ~30% of women had
  their whole fertile window inside days 10–17; method effectiveness tables.
- `contraception.json` — all VTE, stroke, MI, cancer and eligibility figures.
- `ancestry.json` — menarche, menopause and PCOS figures.
- `sex_drive.json` — prevalence, SSRI and GSM figures.
- `life_stages.json`, `anatomy.json`, `hormones.json` — descriptive reference.

## The 28-day frame is itself a simplification

`cycle_days.json` runs day 1 to 28 with ovulation on day 14. That is a teaching
convention, **not** how cycles behave:

- FIGO calls 24–38 days normal.
- In Wilcox's 221 women, ovulation happened as early as **day 8** and as late as
  **day 60**.
- Only about **30%** had their entire fertile window inside days 10–17.
- The luteal phase is **not** reliably 14 days (Henry et al., *Human
  Reproduction* 2024).

So a day number from this file maps onto a real person only loosely. If your app
shows a cycle day, it is showing a position in an idealised model.

## Gaps that are stated as gaps

`contraception.json` has an `evidence_gaps` array, and several records carry a
`critical_gap` or `status` field saying a figure does not exist. Those are
deliberate. Where the honest answer was "nobody has measured this", the file
says so rather than estimating. Please keep those fields if you surface the data
— they are the part most often lost when research gets turned into a product.

Most notable: there is **no** risk estimate for the pill and haemorrhagic
stroke, and that is the gap that matters most for East Asian users, who start
with roughly double the baseline rate.

## Where this came from

Everything in `data/` was extracted programmatically from
`reference/female-cycle-atlas.html` by running the page and reading its own data
structures, so the JSON and the page cannot disagree. The tabular data
(`fertility.json`, `contraception.json`, `sex_drive.json`, `ancestry.json`) was
transcribed from the same page's tables and prose.

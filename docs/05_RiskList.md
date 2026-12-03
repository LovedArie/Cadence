# 05 — Risk List

> **What this is**: what could go wrong, ranked, with what we do about
> it. Work is **risk-driven**: early iterations attack the top rows
> (Larman, *Applying UML and Patterns*, Ch. 4 §4.3; Ch. 8 §8.3).
>
> **Re-rank every iteration.** Last ranked: 2026-12-03 (inception).

---

## Risks

| ID | Description | Type | Likelihood | Impact | Mitigation |
|----|-------------|------|------------|--------|------------|
| R-01 | Her health data leaks: a breach, a subpoena, or a library that phones home | Business | M | H | Local-first; E2E so the server holds only ciphertext; no third-party SDKs; traffic-capture test before each release ([ADR-004](adr/ADR-004-keep-the-log-on-her-device.md), [005](adr/ADR-005-encrypt-end-to-end.md), [010](adr/ADR-010-no-third-party-sdks.md); §10 Q3) |
| R-02 | Someone uses a prediction to avoid pregnancy and gets pregnant | Business | M | H | No "safe days" anywhere; chance wording; "not birth control" on every fertility view; birth-control mode hides fertility ([ADR-008](adr/ADR-008-chance-never-safe-days.md); §10 Q4) |
| R-03 | Sharing is used to monitor or control her | Business | M | H | Per-person scope; private days; daily refresh (no live view of when she logs); quiet stop; 30-day check-ins; "Stop all" ([ADR-006](adr/ADR-006-share-by-encrypted-snapshots.md)) |
| R-04 | E2E encryption and key recovery are hard to get right (lost password = lost vault) | Technical | M | H | Spike in E1 with libsodium (reuses EyesOff/IronLog experience); recovery code; phone copy never depends on the server |
| R-05 | Missed logs create fake long cycles and drift the predictions | Technical | H | M | Suspected-gap rule (> 45 days and > 1.6 × median) keeps them out until she answers; test with sample data ([research L4](research/similar-apps.md#1-the-short-version)) |
| R-06 | Predictions feel wrong for irregular cycles (PCOS, perimenopause, after pregnancy) and she feels the app is judging her body | Business | H | M | Ranges widen and say so plainly; predictions can be turned off; exclude a cycle; no "abnormal" wording |
| R-07 | Predicted moods and symptoms become self-fulfilling | Business | M | M | Patterns shown as past counts; heads-ups optional; log screens show no predictions ([research §4](research/similar-apps.md#4-learning-and-insight)) |
| R-08 | Health flags scare her, or falsely reassure her | Business | M | M | Published thresholds only; "worth asking", never a diagnosis; source shown; hide for 30 days ([ADR-012](adr/ADR-012-flags-as-worth-asking.md)) |
| R-09 | A schematic atlas value is shown as a measurement | Technical | M | M | Provenance badge on every number; a content test fails the build if a schematic field is rendered without its badge ([ADR-009](adr/ADR-009-education-as-atlas-data.md)) |
| R-10 | Qt Quick on Android and WebAssembly: calendar too slow, or touch typing too rough | Technical | M | M | QML calendar spike in E1 on a real phone and in Safari ([ADR-011](adr/ADR-011-qml-for-a-phone-first-ui.md) stays Proposed until then) |
| R-11 | Wording or claims make Cadence a regulated medical device | Business | L | H | No contraceptive or diagnostic claims (03 "+"); wording rules in arc42 §8.7 |
| R-12 | Scope creep: conceive mode, pregnancy, wearables, AI chat | Schedule | H | M | Vision "out of scope" list; new modes only after v1 |
| R-13 | One part-time developer; exams | Resource | H | M | Small iterations; risk-first order; prototype already answers UX questions |
| R-14 | A Viewer keeps what they saw (screenshots, memory) after a stop | Business | H | L | Can't be prevented; said plainly in the stop dialog (UC-13 step 2) |

| R-15 | Learn's pill, clot-risk and ancestry pages are read as personal medical advice, or ancestry figures as "my body is different" | Business | M | M | "To learn from, not a prescription" at the top of The pill; every figure badged *Published* with its study; the atlas's evidence gaps stay visible; Ancestry opens with the atlas's own headline (same anatomy, overlapping ranges) ([ADR-009](adr/ADR-009-education-as-atlas-data.md)) |

**Likelihood / Impact scale**: H = High, M = Medium, L = Low.

**Risk types**:
- **Business** — value proposition, harm to users, regulation.
- **Technical** — unknown technology, integration, performance.
- **Resource** — people, tools, environment.
- **Schedule** — deadlines, dependencies, estimation.

## Retired risks

| ID | Description | Retired | How |
|----|-------------|---------|-----|
| — | "We don't know what a good cycle app looks like" | 2026-12-03 | Research ([similar-apps.md](research/similar-apps.md)) + clickable prototype |

---

## Sources

- Larman, *Applying UML and Patterns* (3rd ed.), Ch. 4 §4.3 (Table 4.1);
  Ch. 8 §8.3 (risk-driven iteration ranking).

# 07 — Phase Plan & Software Development Plan

> **What this is**: a **low-precision** estimate of the phases, plus
> tools and resources. Larman, *Applying UML and Patterns*, Ch. 4 §4.1,
> §4.3.
>
> **Warning** (Ch. 4 §4.1): these numbers are order-of-magnitude only.
> Reliable estimates come after E1's real code.

---

## Rough phase estimates

| Phase | Estimated duration | Notes |
|-------|--------------------|-------|
| Inception | Done 2026-12-03 | Research, Vision, use cases, risks, ADRs proposed, clickable prototype |
| Elaboration | ~12 weeks (E1, E2) | Core engine + E2E spike + QML spike, then the local tracker |
| Construction | ~4 months | v0.1 → v0.3 below |
| Transition | ~2 weeks per release | Rollout runbook, real phones, friends as testers |

---

## Major milestones

| Milestone | Contents | Feature |
|---|---|---|
| **v0.1 "Private tracker"** | Log, calendar, predictions with ranges, Today card, Learn tabs (For you + the atlas's ten sections), settings, export/delete. No account. | F1, F2 (calendar part), F3, F5 (local) |
| **v0.2 "Knows me"** | Temperature/LH/mucus markers, learned luteal length, patterns, heads-ups, flags, clinician report | F2, F6 |
| **v0.3 "Together"** | Account, E2E vault sync, sharing with scopes, Viewer screen, check-ins, server online | F4, F5 |
| **v1.0** | All v1 features; French; accessibility pass; first outside testers | — |

---

## Resources

**People**: the owner (developer, part-time student). Testers from v0.3: a few friends who agree to try
it — never real health data before v0.3's traffic test passes.

**Tools**:
- Compiler / build: CMake + MinGW (Windows), GCC (Linux CI)
- Editor / IDE: Qt Creator, VS Code
- Version control: git, GitHub
- Diagramming: PlantUML (`diagrams/`)
- Test framework: Catch2 (`include/catch.hpp`), QtTest for view models
- CI: GitHub Actions, same shape as IronLog (core-only Linux, Linux +
  Qt, Windows + Qt)
- Crypto: libsodium
- Prototype: plain HTML/JS (`prototypes/cadence-prototype/`)

**Environment / infrastructure**: development on the owner's Windows
PC; CI on GitHub; production on the existing VPS behind Caddy
(`cadence.<domain>`, [ADR-002](adr/ADR-002-deploy-behind-caddy.md)).

---

## Sources

- Larman, *Applying UML and Patterns* (3rd ed.), Ch. 4 §4.1, §4.3.

# 08 — Development Case

> **What this is**: which UP artifacts **this** project keeps, when, and
> which practices it follows. Larman, *Applying UML and Patterns*, Ch. 2
> §2.12 — pick the medicines that match the ailment.
>
> **This file decides what the rest of `docs/` looks like.**

---

## Artifacts in scope for this project

`s` = start in this phase, `r` = refine.

| Discipline | Artifact | Inception | Elaboration | Construction | Transition |
|------------|----------|-----------|-------------|--------------|------------|
| Business modeling | Domain Model (arc42 §8.1 + `diagrams/domain_model.puml`) | s | r | | |
| Requirements | Research (`research/similar-apps.md`) | s | r | | |
| Requirements | Use-Case Model | s | r | | |
| Requirements | Vision | s | r | | |
| Requirements | Supplementary Specification | s | r | | |
| Requirements | Glossary | s | r | r | |
| Requirements | Prototype (`prototypes/cadence-prototype/`) | s | r | | |
| Design | Design Model | | s | r | |
| Design | SW Architecture Document (`arc42.md`) | s | r | r | r |
| Design | Architecture Decision Records (`adr/`) | s | r | r | r |
| Design | Data Model (arc42 §8.2) | s | r | r | |
| Project management | Risk List | s | r | r | r |
| Project management | Iteration Plan | s | r | r | r |
| Project management | Phase Plan | s | r | | |
| Environment | Development Case (this file) | s | r | | |
| Environment | Question bank (`question-bank.md`) | s | r | r | r |
| Deployment | Rollout runbook (`rollout/`) + `deploy/` files | | s | r | r |

**Why arc42 started in inception here** (the template says
elaboration): the research forced the big privacy and sharing decisions
early, and they shape everything. §1–§4 and §8 are real; §5–§7 are a
first sketch to be proved by E1's spikes. Guessed parts say so.

**Not used**: Business Object Model, SW Development Plan as a separate
file (it's 07), Test Plan as a separate file (§8.5 holds the test
strategy).

---

## Practices for this project

- [x] Iterative development (6-week iterations, risk-first)
- [x] Test-driven development for `core/` (predictions, flags, patterns
      are pure functions — easy to test first)
- [ ] Pair programming *(solo project)*
- [x] Continuous integration (from E1): GitHub Actions builds and tests
      `core/` without Qt and the app with Qt, on Linux and Windows, with
      warnings as errors; plus the prototype's tests and the wording
      check. A version tag builds the Windows zip (`release.yml`)
- [ ] Daily standup / scrum *(solo project)*
- [x] Review of every change before it is committed
- [x] Coding standards documented (below)
- [x] Golden fixtures shared by the prototype and C++ core
- [x] A traffic-capture privacy test before every release (§10 Q3)
- [x] Docs and question bank updated in the same commit as the change

---

## Coding standards

- C++ standard: **C++17** (matches the template and Qt 6 minimum).
- Naming: `PascalCase` types; `camelCase` functions and variables;
  `m_` prefix for members of Qt classes; `kConstant` for constants;
  files named after their main class.
- Headers: `#pragma once`.
- Braces: opening brace on the same line, except function bodies
  (Qt style).
- Documentation: `///` comments on public API, saying **why**, not what.
- `core/` has **no Qt** dependency (builds and tests anywhere).
- Every threshold is a named constant in `core/Rules.h` with its source
  in a comment.
- Dates in `core/` are a plain `Date` value type (days since epoch);
  conversion to `QDate` happens in `services/`.
- `core/` never uses the names `signals`, `slots` or `emit`: Qt defines
  them as macros (see TROUBLESHOOTING).
- Wording that depends on a rule is built in `vm/` (C++), not in QML, so
  the honesty rules (arc42 §8.7) can be tested.
- **Python** is for development tools only (`tools/`): standard library,
  no packages, tests beside the tools. Nothing of it ships in the app.

---

## Sources

- Larman, *Applying UML and Patterns* (3rd ed.), Ch. 2 §2.12 (Table 2.1).
- The SW Architecture Document is Larman Ch. 39; here it is arc42.
  ADRs are Larman's technical memos (Ch. 33 §33.7).

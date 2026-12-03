# Architecture Decision Records (ADRs)

> **What this is**: one short file per architecture decision — the context,
> what was decided, what it costs, and what else was considered.
>
> **Read it when**: you're about to make a decision that will be hard to
> undo, or you're asking "why is it like this?".

**ADR** (architecture decision record): a one-page note of one decision.

[arc42 §9](../arc42.md#9-architecture-decisions) holds the index table. The
**reasoning lives here**.

> **Why separate files?** A decision is a moment in time. In its own file,
> its history (`git log docs/adr/ADR-002-*.md`) is the history of that
> decision alone, and arc42 stays readable.
>
> **Where this comes from**: Larman calls these *technical memos* (Ch. 33
> §33.7); SAiP calls the same thing *documenting the rationale* (Ch. 22
> §22.7). The one-file-per-decision format is Michael Nygard's (2011).

---

## When to write one

Write an ADR when **any** of these is true:

- It would be **expensive to undo** (data format, framework, where it
  runs, how it syncs).
- It shapes a **quality goal** (security, durability, speed…).
- You chose between **real alternatives**, and the loser was reasonable.
- Someone will ask **"why?"** in a year — probably you.

Smaller than that? One row in arc42 §9 "Small decisions" is enough.

## Rules

1. **Never rewrite an accepted ADR's decision.** If it changes, write a new
   ADR that *supersedes* it, and set the old one's status to
   `Superseded by ADR-0NN`. Typos and links can be fixed freely.
2. **Numbers are permanent** and never reused.
3. **Proposed → Accepted when the evidence arrives.** Each proposed ADR
   says what evidence would accept it. Write what happened in its
   Consequences.
4. **New ADR**: copy [template.md](template.md) to `ADR-0NN-short-slug.md`,
   add a row below and in arc42 §9, **in the same commit** as the change it
   records.
5. **Record it when you decide it.** Later, you won't remember why (SAiP
   Ch. 22 §22.7).

## Status values

```
Proposed ──evidence──► Accepted ──a newer ADR──► Superseded by ADR-0NN
    │                      │
    └──► Rejected          └──► Deprecated (no longer applies, nothing replaced it)
```

An ADR is **either** Rejected **or** Superseded, never both.

## Index

| # | Decision | Status | Date |
|---|---|---|---|
| [001](ADR-001-record-architecture-decisions.md) | Record architecture decisions as ADRs | Accepted | 2026-12-03 |
| [002](ADR-002-deploy-behind-caddy.md) | Deploy behind Caddy: subdomain, loopback, systemd | Proposed | 2026-12-03 |
| [003](ADR-003-phones-without-stores.md) | Phones without app stores: APK + web app | Proposed | 2026-12-03 |
| [004](ADR-004-keep-the-log-on-her-device.md) | Keep her cycle log on her device first; the account is optional | Proposed | 2026-12-03 |
| [005](ADR-005-encrypt-end-to-end.md) | Encrypt end to end everything that leaves the device | Proposed | 2026-12-03 |
| [006](ADR-006-share-by-encrypted-snapshots.md) | Share through per-person encrypted snapshots, filtered by scope | Proposed | 2026-12-03 |
| [007](ADR-007-predict-from-her-own-history.md) | Predict from her own history: weighted, ranged, luteal-anchored | Proposed | 2026-12-03 |
| [008](ADR-008-chance-never-safe-days.md) | Show fertility as chance, never safe days; not birth control | Proposed | 2026-12-03 |
| [009](ADR-009-education-as-atlas-data.md) | Ship education as Female Cycle Atlas data, provenance kept | Proposed | 2026-12-03 |
| [010](ADR-010-no-third-party-sdks.md) | No third-party SDKs, analytics, crash reporters or ads | Proposed | 2026-12-03 |
| [011](ADR-011-qml-for-a-phone-first-ui.md) | Qt Quick (QML) for the phone-first UI | Proposed | 2026-12-03 |
| [012](ADR-012-flags-as-worth-asking.md) | Health flags from published thresholds, worded "worth asking" | Proposed | 2026-12-03 |

ADR-002 and 003 come with the template; Cadence goes online and onto
phones, so both apply and wait for their rollout evidence. ADR-004…012
were proposed after the research on 2026-12-03. Each says what would
accept it: a spike result (004, 005, 006, 007, 011) or the owner's
review (008, 009, 010, 012).

## Sources

- Michael Nygard, "Documenting Architecture Decisions" (2011):
  <https://cognitect.com/blog/2011/11/15/documenting-architecture-decisions>
- Larman, *Applying UML and Patterns* (3rd ed.), Ch. 33 §33.7 (technical
  memos: issue, solution, factors, motivation, alternatives).
- Bass, Clements, Kazman, *Software Architecture in Practice* (4th ed.),
  Ch. 22 §22.7 (rationale; evidence, tradeoffs, assumptions).
- Your IronLog repo: `docs/adr/README.md` (rules 1–4 come from there).

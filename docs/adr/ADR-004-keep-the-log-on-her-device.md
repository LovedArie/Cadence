# ADR-004: Keep her cycle log on her device first; the account is optional

- **Status:** Proposed
- **Date:** 2026-12-03
- **Deciders:** owner
- **Supersedes:** —
- **Traces to:** QG1 Privacy, Q2, Q3 (§10), R-01, UC-16, UC-17

## Context

Cycle logs are among the most sensitive data a person has. Leaks have
led to regulator action (Flo, FTC 2021) and court cases (2025). The apps
privacy reviewers trust most (Euki, drip) keep data on the phone and
need no account ([research §7](../research/similar-apps.md#7-privacy)).

But Cadence must also **share** and **sync**, which need a server.

## Decision

Make the phone the **home** of the log. The app works fully — log,
predict, learn, flags, export — with no account and no network. An
account is created only when she chooses to share or add a second
device; then the server holds an **encrypted copy** (the vault,
ADR-005), never the original.

## Consequences

- Most users never touch the server; nothing to leak for them.
- Offline is the normal case, not an error path.
- Sync becomes "merge two copies of the same log" (per-day records,
  newer edit wins, tombstones) — same pattern as IronLog ADR-015.
- A lost phone with no account and no export loses the log. Cadence
  says so in Settings and offers a reminder to export.
- Predictions and flags run on the phone (like Apple Health), so the
  server can't compute anything for her — fine, it shouldn't.

## Alternatives considered

| Option | Why not |
|---|---|
| Cloud-first (account required, server is the source of truth) | Every user's data on a server; the Flo failure mode |
| Phone-only forever, no server | No sharing, no second device: fails F4 |
| Anonymous accounts (Flo's Anonymous Mode) | Still server-side plaintext; anonymity is weaker than encryption |

## Assumptions and evidence

- **Assumes:** Qt's local storage is reliable on Android and in the web
  app (IndexedDB mount, template rollout 05).
- **Accept when:** E1 shows the JSON store with `QSaveFile` survives 100
  kills mid-save (Q2) on Android, and the web app keeps data across
  reloads.
- **Revisit if:** users routinely lose data from lost phones — then make
  the encrypted backup more prominent, not mandatory.

## Sources

- [research/similar-apps.md](../research/similar-apps.md) §2, §7.
- IronLog ADR-015 (record-level merge).

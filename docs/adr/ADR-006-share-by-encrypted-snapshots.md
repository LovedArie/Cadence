# ADR-006: Share through per-person encrypted snapshots, filtered by scope

- **Status:** Proposed
- **Date:** 2026-12-03
- **Deciders:** owner
- **Supersedes:** —
- **Traces to:** QG3 Her control, Q5, Q10, R-03, UC-11 … UC-15

## Context

She wants several people to see different things: dates for her sister,
dates + phase for her partner. Existing apps share with one person
(Clue, Flo), or share a fixed view
([research §6](../research/similar-apps.md#6-sharing)). Sharing can also
be used to watch and control someone (reproductive coercion). And the
server must not read anything (ADR-005).

## Decision

Each share is **one Viewer + one scope**. Her phone builds a
**shared view** for each Viewer — only the layers in that scope — and
publishes it as a **snapshot** sealed to that Viewer's key.

| Rule | Why |
|---|---|
| Scope items: period days, predictions, today's phase, fertile-day estimate, body signs, feelings, temperature & tests | Granular enough for real relations, few enough to understand |
| **Never** shareable: notes, sex, private days | Most sensitive; no scope switch exists for them |
| Phase without period scope shows the phase **name only**, not the cycle day | A cycle day would reveal the period start |
| Snapshots refresh at most **once a day** (+ "Update now") and carry the date only | A Viewer can't watch when she logs |
| Server keeps only the **latest** snapshot per share | No history to subpoena |
| Stop or pause deletes the server snapshot at once; the Viewer's app deletes its copy on next open and shows "Not shared right now" — the same words for stop, pause and expiry | Quiet, neutral; she may be stopping because she's unsafe |
| Check-in every 30 days per share; "Stop all sharing" one tap away | Sharing stays a current choice, not a forgotten setting |
| Invite code: one use, 48 h; she sees which account accepted | A leaked code can be caught and stopped |
| Optional fingerprint (6 words) on both phones | Detects a server that swapped keys |

The filter is a **pure function** in `core/` (`ShareFilter`), so "a
private day never appears in any shared view" is a property test over
random logs (Q10).

## Consequences

- Each Viewer costs one encryption per day — trivial.
- Viewers need a Cadence account (to hold a key pair).
- Viewers can't get live updates. A period that starts at 9:00 shows
  the next day. Accepted: timing privacy matters more.
- Her phone must publish; if she doesn't open Cadence for days, the
  snapshot goes stale and the Viewer sees "Last updated 3 days ago".
  Android can publish in the background; the web app can't.
- Nothing can make a Viewer forget what they already saw. The stop
  dialog says so.

## Alternatives considered

| Option | Why not |
|---|---|
| Give the Viewer the vault key (read-only vault access) | They'd see everything; no scope; can't revoke without re-keying the vault |
| One scope for everyone | Fails the persona (partner vs sister) |
| Server-side filtering | The server would need to read the data (breaks ADR-005) |
| Live sync of shared data | Lets a Viewer watch when she logs — a control tool |
| Push notification to the Viewer on stop | Draws attention to the stop; she may need it quiet |

## Assumptions and evidence

- **Assumes:** Viewers accept daily freshness (Clue/Flo show plans, not
  live states, too).
- **Accept when:** E1 share spike works across two devices, Q10's
  property test passes, and two people try the prototype's share flow
  without confusion.
- **Evidence (2026-12-03, E1 spike):** her side filters, pads to 16 KB
  steps, signs and seals; a stub server (`server/SnapshotServer`) stores
  the bytes; the Viewer's side fetches, verifies and opens
  (`services/ShareService`, `tests/app/SharingTests.cpp`). Shown by
  test: a third identity, a forged signer, a snapshot replayed into
  another share and any changed byte all fail to open; the server keeps
  only the latest snapshot; stop deletes it and the Viewer gets the same
  "not shared" answer as for a share that never existed; a Viewer can
  read but not replace or delete. The signature covers the share id and
  the Viewer's key, not only the content. **Not built:** invites, the
  once-a-day schedule, check-ins, the Viewer's cache and every screen.
  The two "devices" were two identities in one test process.
- **Built (2026-12-03), with three changes from the table above:**
  1. *No account yet.* Two phones pair with a one-use six-word invite
     code (66 random bits). Both stretch it with Argon2id into a mailbox
     id, a key and a token; her phone leaves her public keys and the
     share id on the server locked under that key, the Viewer's phone
     answers with its own. The server never sees the code, so it can
     neither read nor answer an invite; it drops it after 48 hours and
     accepts one answer only. "She sees which account accepted" becomes
     the six-word fingerprint, shown on both phones. When accounts
     exist (UC-17), bind a share to the accepting account as well.
  2. *A scope change is sent at once*, not with the next daily
     snapshot: when she removes a layer, the Viewer should lose it now.
     Daily publishing still hides *when she logs*.
  3. *The Viewer's phone keeps the opened view* (not the sealed bytes)
     until the server says "not shared", then deletes it.
  Shown by `tests/app/SharingFlowTests.cpp` (two phones in one process)
  and by hand between a Galaxy S21 Ultra and the desktop app through
  the stub server: invite, accept, matching fingerprints, the chosen
  layers only, stop → empty server folder → "Not shared right now".
  **Not built:** background publishing on Android (it publishes when
  the app opens). **Deployed 2026-12-03** (`docs/rollout/README.md`,
  deploy log): the same flow, phone → desktop, over https through the
  server on the box.
- **Access code (2026-12-03).** With no accounts, anyone with the
  address could have started shares on the server. `cadence-server
  --invite <code>` now refuses a *new* snapshot or invite without the
  code (401), and each wrong guess counts against the client's hourly
  allowance. Nothing else needs it: an update or a stop proves itself
  with the share's write token, an answer with the invite's token, and
  reading was never restricted (a share id is 128 random bits and the
  bytes are sealed). So the Viewer types an address and six words, and
  never the code. The code is shared by everyone the operator gives it
  to; it identifies no one. Accounts (UC-17) replace it.
- **Revisit if:** testers need same-day period notices — then add an
  opt-in "tell Alex when my period starts" event, still sealed.

## Sources

- [research/similar-apps.md](../research/similar-apps.md) §6 (Clue, Flo,
  Natural Cycles, Apple; NNEDV; Massey; Mozilla).
- Prototype: `prototypes/cadence-prototype/` → Share tab.

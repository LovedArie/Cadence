# ADR-005: Encrypt end to end everything that leaves the device

- **Status:** Proposed
- **Date:** 2026-12-03
- **Deciders:** owner
- **Supersedes:** —
- **Traces to:** QG1 Privacy, Q3, R-01, R-04, UC-17

## Context

When she syncs or shares (ADR-004), data must cross the network and sit
on a server. A subpoena, a breach, or the owner himself must not be
able to read it. Stardust claimed end-to-end encryption in 2022 and a
traffic check showed it wasn't true
([research L7](../research/similar-apps.md#1-the-short-version)): the
claim must be **provable**.

## Decision

Use **libsodium** on the phone for everything that leaves it:

| Data | How |
|---|---|
| Her log (vault) | Random 32-byte vault key; XChaCha20-Poly1305 (`crypto_secretbox`) |
| Vault key | Wrapped twice: by a key from her password (**Argon2id**, `crypto_pwhash`) and by a key from a 24-word **recovery code** |
| Login | The server stores a separate hash for login, never the password or the key (IronLog's login-key pattern) |
| Shared snapshots | Sealed to the Viewer's public key (`crypto_box_seal`) and signed by hers (`crypto_sign`) — ADR-006 |
| Size | Ciphertexts padded to 16 KB steps so size doesn't reveal what was shared |

The server stores ciphertext, revisions and account metadata. It never
receives a password, a key, a name or a date in plain form.

## Consequences

- The owner can't read users' data — by construction, not by promise.
- Forgetting the password **and** losing the recovery code loses the
  vault (the phone copy is fine). Said plainly at sign-up (03 R5).
- The server can't compute anything (no server-side predictions,
  search, or analytics) — consistent with ADR-004 and ADR-010.
- Metadata remains visible: account exists, who shares with whom, when
  blobs change. Mitigations: daily refresh (ADR-006), no names stored.
- A **traffic-capture test** (Q3) runs before every release: plant 20
  marker values, capture all traffic and the server's data folder,
  grep for them; any hit fails the release.

## Alternatives considered

| Option | Why not |
|---|---|
| TLS + server-side encryption at rest | The server holds the keys; a subpoena or breach still reads it (Stardust's actual setup) |
| OpenSSL / Qt's crypto | Lower-level, easy to misuse; libsodium is already known from EyesOff and IronLog |
| Password-only key, no recovery code | One forgotten password = permanent loss with no way back |

## Assumptions and evidence

- **Assumes:** libsodium builds for Android and WebAssembly (it ships a
  WASM build; to be confirmed in the E1 spike).
- **Accept when:** E1 spike passes: vault round-trip, recovery-code
  unwrap, sealed snapshot opened on a second device, and Q3's grep finds
  0 hits.
- **Revisit if:** the WASM build of libsodium is too slow for Argon2id
  on an iPhone (then tune memory cost, not drop the KDF).

## Sources

- libsodium docs: <https://doc.libsodium.org/>
- [research/similar-apps.md](../research/similar-apps.md) L6, L7, §7.
- EyesOff (Argon2id + authenticated encryption), IronLog ADR-020.

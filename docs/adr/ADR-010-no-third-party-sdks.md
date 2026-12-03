# ADR-010: No third-party SDKs, analytics, crash reporters or ads

- **Status:** Proposed
- **Date:** 2026-12-03
- **Deciders:** owner
- **Supersedes:** —
- **Traces to:** QG1 Privacy, Q3, R-01

## Context

Flo's leak happened through ordinary analytics SDKs: in-app "app
events" with names like pregnancy went to Facebook's and Google's
analytics ([FTC 2021](https://www.ftc.gov/news-events/news/press-releases/2021/01/developer-popular-womens-fertility-tracking-app-settles-ftc-allegations-it-misled-consumers-about)).
Stardust sent health data to an analytics firm
([research §2](../research/similar-apps.md#2-the-apps-side-by-side)).
An SDK runs inside the app with the app's access.

## Decision

Cadence links **no** code that sends data to a third party: no
analytics, ads, attribution, crash reporting, A/B testing, social login
or remote config. Allowed dependencies: Qt, libsodium, Catch2 — each
reviewed and pinned.

How we learn about bugs instead: the on-screen Diagnostics page (counts
and versions, never dates or values — 03 SU5), and testers telling us.

## Consequences

- No usage numbers. Product decisions come from testers and the owner.
- Crashes on users' phones are invisible unless reported.
- The traffic-capture test (Q3) also checks that the app contacts **only**
  `cadence.<domain>`.
- A dependency list in the README; any new dependency needs an ADR.

## Alternatives considered

| Option | Why not |
|---|---|
| "Privacy-friendly" analytics with no health events | One mistaken event name repeats Flo; the risk isn't worth the numbers |
| Self-hosted crash reporting | Stack traces can contain values; extra server to protect |

## Assumptions and evidence

- **Assumes:** the audience is small enough to learn from directly.
- **Accept when:** owner agrees, and Q3's host check passes in E1.
- **Revisit if:** never for health data; maybe opt-in, health-free crash
  reports after v1, with a new ADR.

## Sources

- FTC Flo complaint and order (2021); Mozilla Stardust review.
- [research/similar-apps.md](../research/similar-apps.md) L6, §7.

# ADR-003: Phones without app stores — APK for Android, web app for iPhone

- **Status:** Proposed *(comes with the template. Cadence is phone-first,
  so this applies; accept after rollout 04 and 05 pass on real phones.)*
- **Date:** 2026-12-03
- **Deciders:** owner
- **Supersedes:** —
- **Traces to:** ADR-011 (QML), UC-21 (reminders need the APK)

## Context

The audience is a handful of people the owner can hand a URL to. The owner
has a Windows PC and no Mac. Qt builds the same C++ app for Android and for
WebAssembly (a browser).

Every app store is a review process, a fee, an account and a policy that can
change under an app nobody is selling.

## Decision

- **Android**: a signed release APK, sideloaded from
  `https://cadence.<domain>/download/` (and attached to the GitHub release).
- **iPhone** (and any browser): the Qt for WebAssembly build at
  `https://cadence.<domain>/app/`, same origin as the API, installed with
  *Add to Home Screen*.
- **Windows**: zip or installer from GitHub releases.

How: [rollout 04](../rollout/04_android.md) and
[05](../rollout/05_iphone_web.md).

## Consequences

- No fees, no reviews, no Mac.
- One signing key per app must be kept forever. Losing it forces every
  Android user to uninstall, losing local data.
- Nothing auto-updates; every channel ends with a person choosing to
  install. A release must update **every** home ([rollout 06](../rollout/06_every_release.md)).
- The web app needs the server to start (no service worker yet), and its
  data is tied to the origin.
- Qt draws its own controls in a canvas: nothing looks native on iOS, and
  typing on a touchscreen is the roughest part.

## Alternatives considered

| Option | Why not |
|---|---|
| Native iOS app | Needs a Mac + Xcode; with a free Apple ID every installed copy must be re-signed every 7 days |
| TestFlight | Still needs the paid developer account and review; builds expire after 90 days |
| Google Play (or internal testing) | Account, review, target-SDK upkeep; gives iPhone users nothing |
| Web app only, also on Android | Gives up the installed app's offline start and notifications on Android |

## Assumptions and evidence

- **Assumes:** the audience is small and known; no discovery needed.
- **Accept when:** rollout 04 and 05 first runs pass on real phones.
- **Revisit if:** strangers need to find the app, or the web app's
  limits (no offline start, no notifications) block real use.

## Sources

- Your TickTimer repo: `docs/design-addendum-deployment.md` §A (the
  7-day re-sign, TestFlight's 90 days, F-Droid / Play considered).
- Apple, *Choosing a membership*: with a free account, provisioning
  profiles "expire 7 days from issuance":
  <https://developer.apple.com/support/compare-memberships/>
- Apple, *TestFlight overview*: a build becomes unavailable to testers
  after 90 days:
  <https://developer.apple.com/help/app-store-connect/test-a-beta-version/overview-of-testflight/>

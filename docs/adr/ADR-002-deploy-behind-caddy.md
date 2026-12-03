# ADR-002: Deploy behind Caddy — subdomain, loopback, systemd

- **Status:** Proposed *(comes with the template. Cadence **will** go
  online — sharing and sync need it (ADR-004, ADR-006). Accept when the
  evidence below arrives.)*
- **Date:** 2026-12-03
- **Deciders:** owner
- **Supersedes:** —
- **Traces to:** Q1 (port probed from outside), Q5 (revocation), UC-11, UC-17

## Context

The app needs a server that phones can reach from anywhere. The owner
already runs a small VPS (Caddy + systemd) for TickTimer. The server is
small hand-written C++, not hardened for direct exposure to the internet.
Qt's own HTTP Server module says not to expose it directly either.

The box will host **several** apps over time, and may move to a Raspberry
Pi behind a Cloudflare Tunnel later.

## Decision

- Put the app on its **own subdomain** (`cadence.<domain>`, server on `127.0.0.1:8083` — check `ss -ltnp` on the box first), never the bare
  domain.
- The server binds **`127.0.0.1:<its port>`**. **Caddy** is the only
  process on ports 80/443. It handles TLS, serves static files (`/app/`,
  `/download/`), and proxies everything else to the server.
- Run the server as a **systemd** service under its own user, with its data
  in `/var/lib/cadence` only. No Docker.
- Each app is one file in `/etc/caddy/sites/`; nightly backups with the
  shared `app-backup@cadence.timer`.

How: [rollout 03](../rollout/03_add_app_to_server.md). Files: `deploy/`.

## Consequences

- Our code never parses a raw request from the internet; Caddy does.
- HTTPS certificates are automatic.
- Same origin for API + web app → no CORS, and the origin phones know
  never changes.
- Adding an app = a subdomain, a port, a unit file, a Caddy file.
- Moving to a Pi changes the site address, TLS source and DNS — not the
  origin, the unit or the app blocks.
- Costs: ~$5/month + domain; manual deploys (two `scp` and a restart).
- No container isolation beyond systemd's sandboxing.

## Alternatives considered

| Option | Why not |
|---|---|
| Expose the server directly on a public port | Our parser would face the internet; no automatic TLS |
| App on the bare domain | A second app would force moving this one — a new origin, and web-app data is lost |
| Docker / Docker Compose | Another layer to learn and patch; systemd already does restarts, users, sandboxing |
| Serve files from our own server | Path parsing is the riskiest code to write; Caddy already does it right |
| A hosted backend (Firebase etc.) | Not C++, not learning the stack, monthly lock-in |

## Assumptions and evidence

- **Assumes:** every server follows the template contract — `--bind`,
  `--port`, `--data`, `GET /version`.
- **Accept when:** rollout 03 step 7 passes (`/version` answers over HTTPS;
  the port times out from mobile data).
- **Revisit if:** traffic outgrows one small box, or an app needs
  something systemd can't isolate.

## Sources

- Your TickTimer repo: `docs/design-addendum-deployment.md` §E, §F;
  `docs/ROLLOUT.md` §2, §2i; `deploy/`.
- Your IronLog repo: ADR-016 (QHttpServer behind Caddy), ADR-017
  (systemd, no Docker).
- Qt HTTP Server, limitations and security:
  <https://doc.qt.io/qt-6/qthttpserver-index.html>
- Bass, Clements, Kazman, *Software Architecture in Practice* (4th ed.),
  Ch. 5 §5.4 (deployability tactics: script deployment commands, roll
  back, package dependencies).

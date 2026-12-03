# Rollout — from "it builds" to "it's on the server and on phones"

> **What this is**: the runbook for shipping this app. It covers your server,
> Android phones and iPhones. Each file is one job you can finish in one
> sitting.
>
> **Read it when**: the app works on your PC and someone else should use it,
> and again on every release ([06](06_every_release.md)).
>
> **Why it looks like this**: [ADR-002](../adr/ADR-002-deploy-behind-caddy.md)
> (server) and [ADR-003](../adr/ADR-003-phones-without-stores.md) (phones).

---

## Where Cadence stands

| Part | State |
|---|---|
| Server (`cadence-server`) | **Live** at `https://cadence.perryouy.com` since 2026-12-03: sealed snapshots and invite hand-offs, no accounts. Follows the contract (rule 5) |
| Android | Signed APK with OpenSSL inside, at `https://cadence.perryouy.com/download/cadence.apk`. No GitHub release yet, so it has one home, not two |
| Windows | Zip in `dist/` |
| iPhone / web | **No web build yet**: [05](05_iphone_web.md) does not apply |
| Accounts, sync between her own devices | Not built, so no "log in" checks. The server's `--invite` is an **access code** for starting shares, not a sign-up code |

The app shares nothing until a server address is typed on its Share
screen (Settings → Open sharing). The address for everyone is
`https://cadence.perryouy.com`. Starting a share also needs the server's
access code, which is on the box only
([03 step 5](03_add_app_to_server.md#5-the-service)).

## The picture

![Deployment](../../diagrams/rendered/deployment.png)

Source: [`diagrams/deployment.puml`](../../diagrams/deployment.puml). Your
real version of this picture belongs in [arc42 §7](../arc42.md#7-deployment-view).

## The order

| # | File | When | Time | Costs |
|---|---|---|---|---|
| 1 | [Prove it locally](01_prove_it_locally.md) | Before anything else | ~30 min | Free |
| 2 | [New server](02_new_server.md) | Once per **box**. Skip if your box exists. | ~1 h | Domain ~$12/yr, VPS ~$5/mo |
| 3 | [Add the app to the server](03_add_app_to_server.md) | Once per **app** | ~1 h | Free |
| 4 | [Android](04_android.md) | Once per app, then each release | An evening the first time | Free |
| 5 | [iPhone (web app)](05_iphone_web.md) | Once per app, then each release | ~1 h + 20 min with the phone | Free |
| 6 | [Every release](06_every_release.md) | Every release | ~20 min | Free |

Every file ends steps with **STOP IF**: a result that means *don't continue,
write down what you saw*. A problem is cheaper on your desk than on
someone else's phone.

---

## Your values

Fill this table once per project. Every command in the runbooks uses these
names, so the commands work as you paste them.

| Variable | Meaning | Example | This project |
|---|---|---|---|
| `APP` | Short name: lowercase, no spaces. Names the service, its user, its folders and its subdomain. | `myapp` | `cadence` (the server is `cadence-server`) |
| `PORT` | Loopback port. **Unique on the box.** [03 step 1](03_add_app_to_server.md#1-pick-the-name-and-the-port) finds a free one. | `8082` | `8083` (on the box: `8080` TickTimer, `8081` Financio, `8082` IronLog) |
| `DOMAIN` | Your domain | `example.com` | `perryouy.com` → `https://cadence.perryouy.com` |
| `SERVER` | The box's IP address | `203.0.113.10` | the box TickTimer and IronLog run on (`nslookup ironlog.perryouy.com`) |
| `PKG` | Android package id. | `org.myapp.app` | `app.cadence.calendar` (`ui/CMakeLists.txt`) |

**Loopback port** (address only the box sees): `127.0.0.1:<port>`.

Paste the matching block at the start of every terminal session, with
**your** values:

**On the box (bash)**

```sh
APP=cadence
PORT=8083
DOMAIN=perryouy.com
```

**On your PC (PowerShell)**

```powershell
$APP = "cadence"
$PORT = "8083"
$DOMAIN = "perryouy.com"
$SERVER = "203.0.113.10"      # the box's real address
$PKG = "app.cadence.calendar"
```

> **Why the PowerShell commands quote everything and use `${…}`**: in
> PowerShell, `$SERVER:` is read as a drive-style name and breaks `scp`.
> `"root@${SERVER}:…"` works in both shells.

---

## Rules that never change

| # | Rule | Why (one line) |
|---|---|---|
| 1 | **One subdomain per app**: `myapp.example.com`, never the bare domain. | A second app later is a new file, not a move. ADR-002. |
| 2 | **The origin never changes.** | Browsers keep the web app's data under its origin. Move it and the user's data "vanishes". |
| 3 | **Your server binds `127.0.0.1`.** Only Caddy faces the internet. | Caddy parses every request before your code sees it. |
| 4 | **Caddy serves the files** (APK, web app). Your server never does. | Serving files means parsing paths; a `../` bug hands out the disk. |
| 5 | **Every server takes `--bind`, `--port`, `--data` and answers `GET /version`.** | Same unit file for every app; `/version` proves which build is live. |
| 6 | **Verify on the wire, not in the config.** A deploy is done when the response is measured. | TickTimer's config said "compress"; the wire said 24 MB for ten days. |
| 7 | **Every copy of an artifact gets updated.** The APK has two homes. | One stale home looks exactly like a finished release. |
| 8 | **A backup counts only after you've restored it.** | The restore is also how you move to a new box. |

**Origin** (where a page comes from): scheme + host + port, e.g.
`https://cadence.perryouy.com`.
**Artifact** (a built thing you ship): the APK, the `.wasm` folder, the
server binary.

---

## Deploy log

One row per deploy. This is how you'll know, months later, what is live.

| Date | Version | What went where | Proof (what you measured) | Notes |
|---|---|---|---|---|
| 2026-12-03 | 0.1.0 | Nothing on the box yet. Local proof only ([01](01_prove_it_locally.md) §1–2): server alone under `curl`; phone ↔ desktop through the server on the PC | `/version` → `0.1.0`; every code as expected; stop → empty data folder; APK holds `libssl_3.so` + `libcrypto_3.so` | Next: 03 |
| 2026-12-03 | 0.1.0 (`94a0ca5`) | First deploy. Server built on the box with `-DSERVER_ONLY=ON` (its Qt: 6.10.2) → `/usr/local/bin/cadence-server`; `cadence.service` on `127.0.0.1:8083`; `/etc/caddy/sites/cadence.caddy`; `app-backup@cadence.timer`; APK → `/var/www/cadence/cadence.apk` | `https://cadence.perryouy.com/version` → `0.1.0`; port 8083 from outside: refused; `ss` shows `127.0.0.1:8083`; certificate obtained; backup written and restored to a scratch folder; served APK hash = built APK hash (`df749b3f…`); the whole path ([03 §9b](03_add_app_to_server.md#9b-cadence-only-the-whole-path-once)): Galaxy S21 Ultra → desktop app over https, same six check words on both, snapshot on the box unreadable, stop → data folder empty → "Not shared right now"; the journal holds the start-up line and no request | Tried with sample data, not a real log. TickTimer and IronLog answered `/version` before and after. Financio answers 404 on `/version`, on loopback too: it was so before this deploy. The Caddyfile from before is kept on the box as `/root/Caddyfile.before-cadence` |
| 2026-12-03 | 0.1.1 (`d6d35e4`) | Server rebuilt on the box, now with an access code (`--invite`, in the unit file only, mode 600); previous binary kept as `cadence-server.previous`. APK → `/var/www/cadence/cadence.apk`, previous kept as `cadence-previous.apk` | `/version` → `0.1.1`; journal: `(access code set)`; new share without the code or with a wrong one: `401`; with it: `204`; delete with the token alone: `204`; data folder empty after; served APK hash = built (`fb54a2f3…`), version code 101; TickTimer and IronLog still answer | Then from the phone (0.1.1 over USB): an invite made without the code stayed on the phone and the screen asked for the code; with it the invite went out; the desktop accepted with no code; same check words; stop → data folder empty. Sample data, not a real log |

---

## Sources

- Your TickTimer repo: `docs/ROLLOUT.md` (Stages 0–5, the field runs of
  Aug–Sep 2026), `docs/design-addendum-deployment.md` §A–§H,
  `docs/ANDROID.md`, `docs/WEB.md`, `deploy/`.
- Your IronLog repo: ADR-016, ADR-017, `docs/arc42.md` §7.
- Bass, Clements, Kazman, *Software Architecture in Practice* (4th ed.),
  Ch. 5 §5.4 — deployability tactics. This runbook uses three of them:
  *script deployment commands* (the paste-ready commands), *roll back*
  (keep the previous APK; keep `Caddyfile.before-sites`), and
  *package dependencies* (OpenSSL inside the APK).

# deploy/

> **What this is**: the config files that put this app on your server.
> They are copied onto the box by the rollout runbooks.
>
> **Read it when**: you follow [`docs/rollout/`](../docs/rollout/README.md).
> You don't need to edit these files to start a project.

---

## What each file is

| File | Goes to (on the box) | How often | Job |
|---|---|---|---|
| `myapp.service.example` | `/etc/systemd/system/<app>.service` | once per app | Runs the server as its own user, on loopback |
| `myapp.caddy.example` | `/etc/caddy/sites/<app>.caddy` | once per app | Routes `<app>.<domain>`: API, `/app/`, `/download/` |
| `Caddyfile.main.example` | `/etc/caddy/Caddyfile` | once per **box** | Imports every app's site file |
| `app-backup.sh` | `/usr/local/bin/app-backup` | once per **box** | One verified tarball of `/var/lib/<app>` |
| `app-backup@.service.example` | `/etc/systemd/system/app-backup@.service` | once per **box** | Runs the backup for one app, sandboxed |
| `app-backup@.timer.example` | `/etc/systemd/system/app-backup@.timer` | once per **box** | Runs it nightly at 03:00 |

**systemd template unit** (one file, many apps): the `@` in
`app-backup@.service` makes it a template. `app-backup@ironlog.timer`
backs up `/var/lib/ironlog`. Adding an app to the backups is one command.

## Placeholders

The per-app files use three placeholders. The runbook replaces them with
`sed` while copying, so **the files in this folder stay generic**.

| Placeholder | Replaced by | Where it's set |
|---|---|---|
| `myapp` | the app's short name (`$APP`) | [rollout README](../docs/rollout/README.md#your-values) |
| `MYAPP_PORT` | its loopback port (`$PORT`) | same |
| `example.com` | your domain (`$DOMAIN`) | same |
| `CHANGE-ME` | the invite code | typed **on the box** only, never in the repo |

**The repo holds the app's shape; the box holds its secrets.** That is why
the domain and invite code are filled in on the box, not committed.

## Changing a file for this app

Edit it here, commit it, and copy it again. Examples:

- No accounts? Delete the `--invite` line from `myapp.service.example`.
- No web app or APK? Delete that block from `myapp.caddy.example`.

## Tested

Checked on 2026-12-03 for this template:

- `caddy validate` and a live run of Caddy **2.6.2**, measured with `curl`:
  `.wasm` sent zstd-compressed with `Cache-Control: no-cache`; icons cached
  for 30 days; `/app` redirects to `/app/`; the APK is sent uncompressed with
  type `application/vnd.android.package-archive`; other paths reach the API.
- Same Caddy **without** the `match` block: the `.wasm` went out raw. The
  comment in the site file is true.
- `shellcheck` and a run of `app-backup.sh`: archive, restore, name checks,
  pruning of old and `.partial` files.
- `systemd-analyze verify` on the units: no errors (only "binary not found",
  because the binaries don't exist on the test machine).

## Sources

- Your TickTimer repo: `deploy/` (the field-tested originals these are
  generalised from), `docs/design-addendum-deployment.md` §D–§G.
- Caddy docs: <https://caddyserver.com/docs/caddyfile/directives/encode>,
  <https://caddyserver.com/docs/caddyfile/directives#directive-order>,
  <https://caddyserver.com/docs/caddyfile/directives/import>
- systemd template units: `man systemd.unit` ("Templates").

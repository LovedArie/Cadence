# 02 — New server (once per box)

> **What this is**: setting up a box that can hold many apps: domain,
> VPS, firewall, Caddy, and the shared backup tool.
>
> **Read it when**: you have no server yet, you're moving to a new one, or
> your box still has one big Caddyfile (§E2).
>
> **Time**: ~1 hour. **Costs**: domain ~$12/year, VPS ~$5/month.

**Box**: the server machine (a rented VPS, later maybe a Raspberry Pi).
**VPS** (virtual private server): a rented slice of a server.

---

## A. The name first, then the box

The name outlives the hosting. Decide it once.

- [ ] Register a domain at an at-cost registrar.
- [ ] Put it on **Cloudflare's nameservers** now. Cloudflare DNS is free and
      works as plain DNS. Later, moving to a Raspberry Pi behind a
      Cloudflare Tunnel becomes a record edit instead of a registrar move.
- [ ] Never put an app on the bare domain. Each app gets a subdomain
      (rule 1 in the [README](README.md#rules-that-never-change)).

## B. Rent the box

- [ ] The smallest VPS from a reputable host. 1 vCPU / 1 GB is plenty for
      JSON files and password hashing. Pick an Ubuntu LTS image.
- [ ] Log in with an SSH key, not a password.
- [ ] Update it:

**On the box**

```sh
apt update && apt upgrade -y
```

CPU type (x86_64 or ARM64) doesn't matter: the servers are compiled **on
the box** from source, so a new CPU type costs a rebuild, not a redesign.

## C. Firewall: 22, 80 and 443 only

Your servers already bind `127.0.0.1`, which is the real protection. The
firewall is a second layer, for the day something starts without that
flag.

**On the box** — allow SSH **first**, or `enable` locks you out:

```sh
ufw allow 22/tcp
ufw allow 80/tcp
ufw allow 443/tcp
ufw allow 443/udp
ufw enable
ufw status verbose
```

`443/udp` is HTTP/3, which Caddy offers by default. Without it, browsers
quietly fall back to TCP; nothing breaks.

- [ ] `ufw status` lists exactly 22, 80, 443 (and 443/udp).

**STOP IF** your SSH session drops after `ufw enable`. Use the host's web
console to run `ufw allow 22/tcp`, then reconnect.

## D. Install Caddy

**Caddy** (web server): gets HTTPS certificates by itself and routes each
hostname to the right app.

**On the box**

```sh
apt install -y caddy
caddy version
```

Ubuntu's package can be older than Caddy's latest. That is fine: this
template's site file was tested on **2.6.2**. For the newest version,
use Caddy's own package repository: <https://caddyserver.com/docs/install>.

## E. The main Caddyfile: one file per app

The main file holds no app. It imports every file in `/etc/caddy/sites/`.
Adding an app = adding one file; removing it = deleting one.

You need any repo made from this template on the box (for `deploy/`):

**On the box**

```sh
git clone https://github.com/LovedArie/Cadence.git ~/deploy-source    # any repo made from this template
cd ~/deploy-source
```

### E1. Fresh box

```sh
mkdir -p /etc/caddy/sites
cp deploy/Caddyfile.main.example /etc/caddy/Caddyfile
caddy validate --config /etc/caddy/Caddyfile
systemctl reload caddy
```

- [ ] `caddy validate` prints `Valid configuration`.

### E2. Box that already has one big Caddyfile (e.g. TickTimer's)

The old file becomes the first site file. One time only.

```sh
cp /etc/caddy/Caddyfile /etc/caddy/Caddyfile.before-sites
mkdir -p /etc/caddy/sites
cp /etc/caddy/Caddyfile /etc/caddy/sites/ticktimer.caddy
cp deploy/Caddyfile.main.example /etc/caddy/Caddyfile
caddy validate --config /etc/caddy/Caddyfile && systemctl reload caddy
```

If the old file started with a global options block (a `{ … }` with no
name before it), move that block into the new main file. Global options
are only allowed at the top of the main file.

- [ ] The old app still answers: `curl -sI https://ticktimer.$DOMAIN/version`

**STOP IF** the old app stops answering. Undo:
`cp /etc/caddy/Caddyfile.before-sites /etc/caddy/Caddyfile && systemctl reload caddy`

## F. Install the shared backup tool

One script and one pair of template units serve every app.

**On the box**

```sh
install -m 755 deploy/app-backup.sh /usr/local/bin/app-backup
cp deploy/app-backup@.service.example /etc/systemd/system/app-backup@.service
cp deploy/app-backup@.timer.example   /etc/systemd/system/app-backup@.timer
systemctl daemon-reload
```

Each app then turns its own backups on in [03 step 9](03_add_app_to_server.md#9-backups-on-day-one).
An app that already has its own backup units (TickTimer) can keep them.

## G. A folder for off-box copies

Backups on the box don't survive losing the box. Make the folder the
copies go to:

**On your PC (PowerShell)**

```powershell
mkdir "$HOME\Backups" -Force
```

---

## H. Moving to a new box (e.g. a Raspberry Pi)

The backup **is** the migration: restore last night's tarballs on the new
box. What changes:

| Piece | Changes on the new box? |
|---|---|
| Server binaries | Rebuilt on the box (same source) |
| `<app>.service` files | No — copy as they are |
| `/download/*` and `/app/*` Caddy blocks | No — identical |
| Caddy site address | With a Cloudflare Tunnel: `myapp.example.com {` becomes `http://myapp.example.com {` |
| Where TLS comes from | Caddy + Let's Encrypt → Cloudflare's edge |
| DNS | A record → tunnel CNAME |
| `/var/lib/<app>/` | Restored from backup |
| **The origin phones know** | **Never** |

TickTimer's runbook said `:80 {`. That works for one app. With several,
keep each hostname (`http://<app>.<domain> {`) so Caddy can still route.

**The one line a tunnel needs** that the VPS does not. Inside each
`reverse_proxy` block:

```
reverse_proxy 127.0.0.1:8082 {
	header_up X-Forwarded-For {http.request.header.CF-Connecting-IP}
}
```

Why: a server that trusts `X-Forwarded-For` from loopback takes its first
entry as the client. Cloudflare **appends** to a header the client sent,
so a caller could put their own value first and get a fresh identity per
login try. Pinning the header to the one Cloudflare controls stops that.
Check Cloudflare's current behaviour when you get there; pin it anyway.

---

## Sources

- Your TickTimer repo: `docs/ROLLOUT.md` §2a–2c, §2g, §2h, §2i (written
  2026-08-21 on a Hetzner CX23 running Ubuntu 26.04); `deploy/Caddyfile.example`.
- Caddy: install <https://caddyserver.com/docs/install>; `import` with a
  glob <https://caddyserver.com/docs/caddyfile/directives/import>; global
  options <https://caddyserver.com/docs/caddyfile/options>.
- `man ufw`.

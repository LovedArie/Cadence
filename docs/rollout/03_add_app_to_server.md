# 03 — Add the app to the server (once per app)

> **What this is**: the recipe that puts one more app on a box that already
> runs Caddy: a subdomain, a loopback port, a service, a Caddy file, data,
> backups.
>
> **Read it when**: the box is set up ([02](02_new_server.md)) and this app
> passed [01](01_prove_it_locally.md).
>
> **Time**: ~1 hour.

Paste your values first ([README](README.md#your-values)).
Commands marked **On the box** are bash, as root.

---

## 1. Pick the name and the port

The port must be free **on the box**. Ask the box, not a document:

**On the box**

```sh
ss -ltn | grep '127.0.0.1:'
grep -h reverse_proxy /etc/caddy/sites/*.caddy
```

- [ ] Pick a port neither command shows. Cadence took `8083`
      (TickTimer `8080`, Financio `8081`, IronLog `8082`).
- [ ] Write `APP` and `PORT` into the [values table](README.md#your-values).

## 2. Point the subdomain at the box

In Cloudflare → your domain → **DNS** → **Add record**:

| Type | Name | Content | Proxy status |
|---|---|---|---|
| A | `cadence` (your `APP`) | the box's IP | **DNS only** (grey cloud) |

Why grey: Caddy gets its own certificate from Let's Encrypt, and that
needs the name to point straight at the box.

**On the box** — wait until the name resolves to the box:

```sh
getent hosts $APP.$DOMAIN
```

- [ ] It prints the box's IP.

## 3. Put the code on the box and build the server

The server is compiled **on the box**, so the CPU type never matters.

**On the box** — first time:

```sh
apt install -y build-essential cmake git qt6-base-dev   # Qt Core + Network: all the server needs
git clone https://github.com/LovedArie/Cadence.git ~/$APP
```

The repository is public, so the box reads it without a key. Should it
ever be private again: a read-only **deploy key**, or skip `git` and
copy the source up from your PC:

```powershell
git archive --format=tar.gz -o cadence-src.tar.gz HEAD
scp cadence-src.tar.gz "root@${SERVER}:/tmp/"
```

```sh
mkdir -p ~/$APP && tar -xzf /tmp/cadence-src.tar.gz -C ~/$APP
```

Every time:

```sh
cd ~/$APP && git pull
cmake -S . -B build-server -DSERVER_ONLY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-server -j
install -m 755 "$(find build-server -name "$APP-server" -type f | head -1)" /usr/local/bin/$APP-server
/usr/local/bin/$APP-server --help
```

`-DSERVER_ONLY=ON` builds only the server: no windows, so the box needs
nothing but `qt6-base-dev` (Qt 6.2 or newer; the server uses Core and
Network only, and no libsodium: it never opens what it stores).

- [ ] `--help` (or `--version`) runs and lists `--bind`, `--port`, `--data`.

## 4. A user and folders of its own

**On the box**

```sh
useradd -r -s /usr/sbin/nologin $APP
mkdir -p /var/lib/$APP /var/www/$APP /var/www/$APP-app /var/backups/$APP
chown $APP:$APP /var/lib/$APP
```

| Folder | Holds | Owned by |
|---|---|---|
| `/var/lib/$APP` | The server's data: everyone's accounts and files | the app's user |
| `/var/www/$APP` | The APK, served at `/download/` | root (Caddy only reads) |
| `/var/www/$APP-app` | The web app, served at `/app/` | root (Caddy only reads) |
| `/var/backups/$APP` | Nightly tarballs | root |

## 5. The service

**On the box** — copy, filling the placeholders:

```sh
cd ~/$APP
sed -e "s/myapp/$APP/g" -e "s/MYAPP_PORT/$PORT/g" \
    deploy/myapp.service.example > /etc/systemd/system/$APP.service
nano /etc/systemd/system/$APP.service
```

In `nano`: replace `CHANGE-ME` with the server's **access code** (at
least 8 characters; `openssl rand -base64 12` makes a good one). The code
lives **only here**, never in the repo. Cadence has no accounts: this
code is what keeps strangers from starting shares on your box. Whoever
starts a share types it once on the Share screen; someone who only
accepts an invite never needs it.

```sh
chmod 600 /etc/systemd/system/$APP.service     # the code is in it
```

To read it back later: `grep invite /etc/systemd/system/$APP.service`.
To change it: edit, `systemctl daemon-reload && systemctl restart $APP`.
Shares that exist keep working; only new ones need the new code.

```sh
systemctl daemon-reload
systemctl enable --now $APP
systemctl status $APP --no-pager
ss -ltnp | grep ":$PORT"
```

- [ ] `status` says `active (running)`, and `journalctl -u $APP -n 3`
      ends with `(access code set)`, not `(OPEN: no access code)`.
- [ ] `ss` shows **`127.0.0.1:$PORT`**.

**STOP IF** `ss` shows `0.0.0.0:` or `*:`. The server is listening to the
whole internet. Fix `--bind` before going further.

## 6. The Caddy site

**On the box**

```sh
cd ~/$APP
sed -e "s/myapp/$APP/g" -e "s/MYAPP_PORT/$PORT/g" -e "s/example\.com/$DOMAIN/g" \
    deploy/myapp.caddy.example > /etc/caddy/sites/$APP.caddy
grep -n 'myapp\|MYAPP_PORT\|example\.com\|CHANGE-ME' \
    /etc/caddy/sites/$APP.caddy /etc/systemd/system/$APP.service
caddy validate --config /etc/caddy/Caddyfile && systemctl reload caddy
journalctl -u caddy -n 20 --no-pager | grep -i "$APP\|certificate"
```

- [ ] `grep` prints **nothing** (no placeholder left).
      `caddy validate` does not catch a forgotten port: tested.
- [ ] Caddy's log says the certificate for `$APP.$DOMAIN` was obtained.

Cadence has no web app yet, so `deploy/myapp.caddy.example` in this
repo has no `/app/` block. Put it back (from the project template) with
the first web build.

## 7. Prove the hardening, from outside

Use your phone **on mobile data, not Wi-Fi** (Wi-Fi may be "inside").
Or, from your PC:

**On your PC (PowerShell)**

```powershell
curl.exe -s "https://$APP.$DOMAIN/version"
curl.exe -s -m 10 "http://${APP}.${DOMAIN}:${PORT}/version"
```

- [ ] The first answers with JSON (the server is alive behind Caddy).
- [ ] The second **fails**: it times out or is refused.

**STOP IF** the port answers from outside. That is the one thing this file
exists to prevent.

## 8. Move existing data (only if the app ran somewhere else)

> **Cadence: skip.** Nothing ran anywhere else, and what the server holds
> is rebuilt by her phone on its next daily update anyway.

**Carry the data files across. Don't "register again and sync".**

Why (TickTimer, §2f): a client can remember the last revision it synced
*per account name, not per server*. A fresh server answers "revision 0"
for an unknown user. The client sees "the server changed", pulls the empty
copy over yours, and reports *"Updated from the server"*. A cheerful
message over a destructive action. Copying the files keeps the revision
line continuous.

1. Stop the old server (on your PC).
2. Copy its whole data folder up:

**On your PC (PowerShell)**

```powershell
scp -r "<your PC's server data folder>" "root@${SERVER}:/tmp/$APP-import"
```

**On the box**

```sh
systemctl stop $APP
cp -a /tmp/$APP-import/. /var/lib/$APP/
chown -R $APP:$APP /var/lib/$APP
systemctl start $APP
rm -rf /tmp/$APP-import
```

3. In the desktop app, set **Server** to `https://cadence.perryouy.com`.
   **Type the `https://`.** Without it, the app may try `http://`, get
   Caddy's redirect with an empty body, and report "the server answered
   in a way this app doesn't understand" (TickTimer, Android first run).
4. Sign in with your existing password, then sync.

- [ ] Sync says it is **already in sync** (both sides agree on the
      revision). That sentence proves the move worked.
- [ ] **Check from the server's side, not the dialog:**
      `ls -l --time-style=long-iso /var/lib/$APP/` shows your files, real
      sizes, recent times. (A dialog once said "synced" for two days while
      the server held nothing.)

## 9. Backups on day one

The shared tool is installed once per box ([02 §F](02_new_server.md#f-install-the-shared-backup-tool)).
Turn it on for this app, then run it now instead of waiting for 03:00:

**On the box**

```sh
systemctl enable --now app-backup@$APP.timer
systemctl start app-backup@$APP.service
journalctl -u app-backup@$APP -n 5 --no-pager
ls -lh /var/backups/$APP/
```

- [ ] One `$APP-<date>.tar.gz`, no `.partial`.

**Restore it NOW, before you trust it** — into a scratch folder, so
nothing live is touched:

```sh
mkdir -p /tmp/restore-test
tar -xzf "$(ls -1t /var/backups/$APP/$APP-*.tar.gz | head -1)" -C /tmp/restore-test
ls -lR /tmp/restore-test/$APP | head -30
rm -rf /tmp/restore-test
```

- [ ] Your files are there at their real sizes, not zero.

**Off the box** — the tarballs above don't survive losing the box:

**On your PC (PowerShell)**

```powershell
mkdir "$HOME\Backups\$APP" -Force
scp "root@${SERVER}:/var/backups/$APP/*.tar.gz" "$HOME\Backups\$APP\"
```

- [ ] The files arrived. Repeat whenever you think of it. A month of
      dailies is small, so copying all of them each time is fine.

## 9b. Cadence only: the whole path, once

With the server live, prove the thing it exists for, from two devices
that are **not** on the box:

- [ ] From anywhere: a new share without the access code is refused.

      ```powershell
      curl.exe -s -o NUL -w "%{http_code}`n" -X PUT -H "X-Cadence-Write-Token: t" -d x "https://$APP.$DOMAIN/v1/snapshots/0123456789abcdef0123456789abcdef"
      ```

      It must print `401`.
- [ ] On the phone: Settings → Open sharing → server
      `https://cadence.perryouy.com` (**type the `https://`**) and the
      access code → share with someone → note the six-word code.
- [ ] On the desktop app (or a second phone): same server, **no access
      code**, type the six words.
- [ ] The six check words match on both.
- [ ] **On the box**: `ls -l /var/lib/$APP/` shows one `.snapshot` and one
      `.owner`. `strings /var/lib/$APP/*.snapshot | head` shows nothing
      readable.
- [ ] Stop sharing on the phone. On the box the folder is empty; the
      other device says "Not shared right now".
- [ ] `journalctl -u $APP -n 20` holds the start-up line and **no
      request lines** (who asks for which share is not logged).

**STOP IF** the folder still holds the share after "Stop sharing".

## 10. Write it down

- [ ] A row in the [deploy log](README.md#deploy-log).
- [ ] [arc42 §7](../arc42.md#7-deployment-view): subdomain, port, folders.

---

## Removing an app

**On the box**

```sh
systemctl disable --now $APP app-backup@$APP.timer
rm /etc/caddy/sites/$APP.caddy && systemctl reload caddy
rm /etc/systemd/system/$APP.service && systemctl daemon-reload
```

Keep `/var/lib/$APP` and `/var/backups/$APP` until you are sure. Delete the
DNS record last. Warning: removing the subdomain removes the **origin**, so
web-app users can no longer reach the data their browser kept for it.

---

## Sources

- Your TickTimer repo: `docs/ROLLOUT.md` §2b–2g, Stage 3 lesson 2 (the
  missing `https://`); `deploy/`.
- Your IronLog repo: `docs/arc42.md` §7.1 (the same pattern on port 8081).
- Cloudflare proxy status:
  <https://developers.cloudflare.com/dns/proxy-status/>

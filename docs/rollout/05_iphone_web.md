# 05 — iPhone (the web app)

> **What this is**: putting the Qt for WebAssembly build on the server, and
> the first run on an iPhone. iPhones get the app through Safari, not an
> app store.
>
> **Read it when**: the app is on the server ([03](03_add_app_to_server.md)),
> and again on every release ([06](06_every_release.md)).
>
> **Time**: ~1 hour at your desk, then ~20 minutes with the phone.

> **Cadence has no web build yet** (iteration plan: after E2). Nothing on
> this page applies until it does; it is kept so the day it does, the
> steps are here. `deploy/myapp.caddy.example` has no `/app/` block
> either: restore it from the project template first.

**WebAssembly / wasm** (code browsers run): how Qt runs your C++ app in a
browser. Why not a native iPhone app: it needs a Mac, and a free Apple ID
must re-sign every copy every 7 days
([ADR-003](../adr/ADR-003-phones-without-stores.md)).

**If the phone is borrowed, treat its time as expensive.** Part A finds
everything a desktop browser can find, so Part B only asks what needs the
real phone.

---

## A. Before the phone — at your desk

### A1. Build

Build the WebAssembly version: `tools\build-wasm.bat`
(not written for Cadence yet). The
output folder (`build-wasm\serve\`) holds `index.html`, the `.js`, the
`.wasm`, `qtloader.js` and `icons\`.

- [ ] It passed [01 §3](01_prove_it_locally.md#3-the-web-build-runs-and-remembers-if-the-app-has-one):
      it loads and **remembers** after a reload.

### A2. Copy it up, then FIX THE MODES

**On your PC (PowerShell)** — the folder goes to a scratch place first, so
no wildcard is needed on Windows:

```powershell
scp -r build-wasm\serve "root@${SERVER}:/tmp/$APP-web"
```

**On the box** — copy it in, then fix the modes. Every time, no exceptions:

```sh
cp -r /tmp/$APP-web/. /var/www/$APP-app/
rm -rf /tmp/$APP-web
find /var/www/$APP-app -type d -exec chmod 755 {} +
find /var/www/$APP-app -type f -exec chmod 644 {} +
```

> **Why**: `scp -r` copies your PC's permissions. TickTimer's `icons/`
> arrived readable by root only. Caddy runs as its own user, so every icon
> returned **403 for ten days**. On a phone that looks like "Add to Home
> Screen gives a blank icon" — an iPhone-shaped symptom with no iPhone in
> it. A 403 (not 404) is the tell.

### A3. Check what is on disk

**On the box**

```sh
ls -l --time-style=long-iso /var/www/$APP-app/
sha256sum /var/www/$APP-app/*.wasm
```

**On your PC (PowerShell)**

```powershell
Get-FileHash build-wasm\serve\*.wasm
```

- [ ] Written just now, and the two hashes match (upper/lower case
      doesn't matter). Same size is weaker evidence than the same hash,
      and costs the same.

### A4. Check what the wire carries

What is on disk and what the browser receives are **different questions**.

**On your PC (PowerShell)**

```powershell
curl.exe -sI -H "Accept-Encoding: zstd,gzip" "https://$APP.$DOMAIN/app/$APP.wasm"
curl.exe -s -o NUL -w "%{http_code}`n" "https://$APP.$DOMAIN/app/icons/$APP-192.png"
```

Use your real `.wasm` and icon names if they differ.

- [ ] `Content-Encoding: zstd` (or `gzip`).
- [ ] `Cache-Control: no-cache`.
- [ ] The icon answers `200`.

A Caddyfile that says `encode` is **not** evidence that anything was
encoded. TickTimer's sent 24 MB raw for ten days until this check ran.

### A5. The whole first run, in a desktop browser

Open `https://cadence.perryouy.com/app/` in Chrome or Edge. Everything found
here is something the phone doesn't have to pay for.

- [ ] Loads; log in works (this time against the real server).
- [ ] **Remembers** after a reload.
- [ ] Sync: change something on the desktop app, sync, reload the web app.
      The change arrives.
- [ ] Narrow the window to about 360×800. Does the phone layout appear?
      If your app has a layout probe, note what it says. That is the
      known-good reading to compare the phone against.
- [ ] Have the **invite code** ready. Each person makes **their own**
      account. Sharing a login means sharing all the data.

---

## B. With the phone — in this order

Open the link in **Safari** itself. A link tapped inside another app (chat,
email) opens that app's own browser. It can't *Add to Home Screen*, and it
keeps saved data apart from Safari. Tell-tale: an × at the top left. Tap
the compass icon to move to Safari.

- [ ] **1. Probe first, before logging in** (if your app has one).
      Screenshot it. Ten seconds, and it is the only chance to read the
      layout inputs while someone holds the phone.
      - TickTimer (2026-09-15): 390×661 at 3×, small-screen layout = yes.
- [ ] **2. The layout looks right.** Big enough touch targets, nothing
      clipped on the right, navigation reachable. **Screenshot anything
      wrong**: a screenshot is evidence; a description is not.
- [ ] **3. Log in and type something real.** Does the keyboard appear,
      leave the field visible, and go away? Typing into a canvas is Qt for
      WebAssembly's roughest edge, and the thing most likely to decide if
      people use it.
- [ ] **4. IT REMEMBERS.** Change something, reload. Still there?
- [ ] **5. Sync arrives.** Change something on the desktop, sync, reload
      on the phone.
- [ ] **6. Add to Home Screen** (Share → Add to Home Screen). Open it from
      the icon: no Safari bars, the app's own icon. Repeat step 1 here:
      this mode can report a different height.
- [ ] **7. Background and back.** Switch apps for a minute, lock the
      screen, come back. Still there?
- [ ] **8. Write down the iOS version** (Settings → General → About). Web
      Push needs **iOS 16.4 or newer**, and only for Home Screen web apps.

**STOP IF** it forgets between sessions:
- Forgets **at once** → the storage mount is broken (the [01 §3](01_prove_it_locally.md#3-the-web-build-runs-and-remembers-if-the-app-has-one) bug).
- Forgets **after a week unused** → iOS can clear browser storage of
  sites you don't visit. Not your bug, but tell the user.

> **There is no console on an iPhone.** Seeing one needs a Mac and a cable.
> So anything the phone must report has to be **on the page**. Design
> rule: give the app URL switches that show what's wrong. TickTimer has
> `?probe` (layout numbers drawn over the app) and `?nostore` (skip
> storage: if both forget the same way, the mount never happened).

---

## C. Tell the user before they rely on it

These will otherwise look like the app breaking:

- **The icon needs the server.** Without a *service worker* (a script
  that caches the app offline), tapping the icon downloads the app every
  time. Server unreachable → Safari's error page, not your app. Their
  data is safe on the phone the whole time — intact but unreachable.
- **No notifications** while the app is closed (until Web Push exists).
- **Anything your Qt WebAssembly build lacks.** TickTimer's had no sound:
  Qt Multimedia was not in its WebAssembly kit.

---

## Sources

- Your TickTimer repo: `docs/ROLLOUT.md` Stage 4; `docs/WEB.md` "Installing
  it on an iPhone", "There is no console on an iPhone", "What an iPhone
  still has to tell us", "The first-run checklist";
  `docs/design-addendum-deployment.md` §A, §D.
- Web Push for Home Screen web apps, iOS 16.4: WebKit blog,
  <https://webkit.org/blog/13878/web-push-for-web-apps-on-ios-and-ipados/>
- Qt for WebAssembly: <https://doc.qt.io/qt-6/wasm.html>

# 04 — Android (signed APK, no Play Store)

> **What this is**: building a signed Android app, installing it on your
> phone, and publishing it so other people can install it from a link.
>
> **Read it when**: the app is on the server ([03](03_add_app_to_server.md)),
> and again on every release ([06](06_every_release.md)).
>
> **Time**: the first time took TickTimer **an evening**, not the "40
> minutes" its doc promised. After that, ~15 minutes per release.

**APK** (Android app file): the installable app, a zip inside.
**Sideload**: install an APK from a file or link, not from a store.
Why no store: [ADR-003](../adr/ADR-003-phones-without-stores.md).

---

## A. Once per PC

- [ ] **Qt for Android**: Qt Maintenance Tool → add the Android component
      for your Qt version.
- [ ] **SDK, NDK, JDK**: Qt Creator → *Preferences → Devices → Android* →
      let it download and set up everything. All rows green.
- [ ] **OpenSSL** — same page → **Download OpenSSL** (it lands in
      `<Android SDK>\android_openssl`, where the build looks for it).
- [ ] **The phone**: Settings → About phone → tap *Build number* 7 times →
      Developer options → **USB debugging** on.

> **Why OpenSSL matters so much**: Qt for Android ships the TLS *plugin*
> but not OpenSSL itself. Without it the APK builds, installs, runs, does
> plain HTTP — and every `https://` request fails before any status code.
> The app can only say *"Can't reach the server"*. True, and not the
> problem. The template's `CMakeLists.txt` **refuses to configure**
> without OpenSSL (TickTimer's idea). Point it at the folder with
> `-DANDROID_OPENSSL_DIR=<path>` if it isn't found.

## B. Once per app: the signing key

Android knows "the same app" by **package name + signing key**. A
different key cannot update the app. The only way is to uninstall, which
**deletes the app's data on the phone**. A lost key has no recovery.

> **Cadence already has its key.** Its path, alias and passwords are in
> `.env` (git-ignored; see `.env.example`). Do not make a second one:
> every phone that has the app would have to uninstall it.

**On your PC (PowerShell)** — only for a new app:

```powershell
keytool -genkey -v -keystore "$APP-release-key.jks" -keyalg RSA -keysize 2048 -validity 10000 -alias "$APP"
```

`keytool` comes with the JDK. 10 000 days ≈ 27 years.

- [ ] Keep the `.jks` **outside the repo**. (`.gitignore` refuses `*.jks`
      and `*.keystore` anyway.)
- [ ] **Back it up somewhere private**, with its passwords.

## C. Version numbers

Android needs two: `versionName` (shown to people, e.g. `1.4.2`) and
`versionCode` (a number that must **never go down**).

- [ ] Nothing to type: the template derives both from
      `project(... VERSION x.y.z)` in `CMakeLists.txt`, with
      `versionCode = major*10000 + minor*100 + patch` (1.4.2 → 10402).
      Bump the version there, and only there.

Hand-typed version fields drift. TickTimer's said `14` while the app said
`30.2.1`. The fix was removing the second place, not adding a check.

## D. Build a signed release APK

Cadence does this with one script instead of Qt Creator's signing tick
(which re-configuring CMake silently clears):

```powershell
python tools/package_android.py            # add --install to put it on the phone over USB
```

It builds a release, aligns it, signs it with the key from `.env`
(passwords go to `apksigner` through the environment, never the command
line) and verifies it.

- [ ] It ends with `Signed: …\dist\Cadence-<version>-android-arm64.apk`.
      Keep the path for the commands below:

```powershell
$APK = "dist\Cadence-<version>-android-arm64.apk"
```

- [ ] `apksigner verify --verbose $APK` says `Verified using v3 scheme:
      true`. (`apksigner` is in your Android SDK's `build-tools\<version>\`.)
- [ ] The APK contains OpenSSL:

```powershell
tar -tf $APK | Select-String "libssl|libcrypto"
```

Both `libssl_3.so` and `libcrypto_3.so` must be listed. Only
`libplugins_tls_qopensslbackend_*.so` = plugin without library = no HTTPS.

## E. Your own phone first: over USB

Faster than the browser, and it upgrades in place (keeps the app's data):

```powershell
adb install -r $APK
```

TickTimer's first run: the phone's browser download stuck at 100% and never
finished, while the server sent the file perfectly. USB is how you iterate
on the phone in your hand. The browser route is how **everyone else**
installs it, so it still has to work (§G).

Useful when something looks wrong:

```powershell
adb devices -l                                   # is the phone there?
adb shell pidof $PKG                             # is the app running?
adb logcat --pid="$(adb shell pidof $PKG)"       # only the app's log
adb shell am force-stop $PKG                     # way out of a frozen screen
adb shell screencap -p /sdcard/s.png; adb pull /sdcard/s.png
```

A screenshot pulled off the phone settled in one look what rounds of
description couldn't (TickTimer's frozen-dialog bug).

**Checks on the phone:**

- [ ] Settings → Open sharing → server `https://cadence.perryouy.com`.
      **Type the `https://`.** The screen says sharing is on, not "can't
      reach the server".
- [ ] A share made here is accepted on another device
      ([03 §9b](03_add_app_to_server.md#9b-cadence-only-the-whole-path-once)).
- [ ] Close and reopen: her log, her shares and the server address are
      still there.
- [ ] The layout fits the screen: nothing clipped off the right edge,
      nothing under the system's buttons.

**STOP IF** "can't reach the server" appears while `curl` from the PC
works: look for `libssl_3.so` in the APK (§D) before anything else.

> **Layout lesson** (TickTimer): `availableGeometry()` reported **physical**
> pixels on a 1080×2400 phone, so "is this a small screen?" said no and the
> app opened in its desktop layout. Build a small on-screen **probe** that
> prints screen size, pixel ratio and the layout decision. Then a
> screenshot answers the question.

## F. Publish: BOTH homes

An APK has **two homes**: the server's `/download/` and the GitHub
release. Nothing links them. On 2026-08-31 TickTimer's GitHub release had
the right APK while `/download/` had served an older one for five days.
Publishing to one home *feels* like publishing.

**On the box** — keep the previous one, so a rollback is one `mv`:

```sh
cd /var/www/$APP
[ -f $APP.apk ] && mv -f $APP.apk $APP-previous.apk
```

**On your PC (PowerShell)**

```powershell
scp $APK "root@${SERVER}:/var/www/$APP/$APP.apk"
```

**On the box**

```sh
chmod 644 /var/www/$APP/$APP.apk
```

- [ ] Upload the same file to the GitHub release.
- [ ] **The key matches what people already have.** Run
      `apksigner verify --print-certs` on the new APK and on the previous
      one. The SHA-256 digests must be identical.
- [ ] **What the wire serves is what you built:**

```powershell
curl.exe -sL -o served.apk "https://$APP.$DOMAIN/download/$APP.apk"
Get-FileHash served.apk, $APK
```

The two hashes must match.

## G. Someone else's phone

Send them:

> Open **https://cadence.perryouy.com/download/cadence.apk** on your phone.
> Tap the file when it finishes. When Android asks, allow "install unknown
> apps" for your browser. To share: Settings → Open sharing, type
> `https://cadence.perryouy.com` as the server, and the access code I
> gave you. (To see what someone shares with you, the address and their
> six words are enough.)

The "unknown apps" prompt is Android's normal gate for anything outside
the Play Store. It is not a warning about this app.

**Updates**: same link, new file. Same key + higher `versionCode` = it
upgrades in place and keeps their data.

---

## What the first real run cost (TickTimer, 2026-08-22)

Each problem looked like a different one. None was a mistake by the person
following the runbook; only a real device could show them.

| # | Looked like | Was |
|---|---|---|
| 1 | "It doesn't compile" | `namespace sync` clashed with POSIX `sync()` from Android's C library. Renamed. |
| 2 | "The server answered in a way this app doesn't understand" | No `https://` typed → `http://` → Caddy's 308 redirect with an empty body |
| 3 | "Can't reach the server" | No OpenSSL in the APK: plain HTTP worked, HTTPS never did |
| 4 | "It works!" — but the layout was wrong | Screen size reported in physical pixels |

## Sources

- Your TickTimer repo: `docs/ANDROID.md` §2b, Option B, "The signing
  rule", "Giving it to someone else"; `docs/ROLLOUT.md` Stage 3;
  `docs/design-addendum-deployment.md` §B.2.
- Android app signing: <https://developer.android.com/studio/publish/app-signing>
- `apksigner`: <https://developer.android.com/tools/apksigner>
- KDAB OpenSSL builds for Android: <https://github.com/KDAB/android_openssl>

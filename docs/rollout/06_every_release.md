# 06 — Every release

> **What this is**: the short routine that updates **every** copy of the
> app, with a proof for each.
>
> **Read it when**: you tag a new version.
>
> **Time**: ~20 minutes.

---

## Why a routine at all

An artifact with two homes has two chances to be stale. On 2026-08-31
TickTimer was serving, at the same time:

| Home | Was serving | Should have been |
|---|---|---|
| `/app/` (web app) | v30.4.2 | v30.8.1 |
| `/download/` (APK) | v30.7.0 | v30.8.1 |
| GitHub release | v30.8.1 ✅ | v30.8.1 |

Each copy was "published". Nothing links them, so only a checklist does.

The web app even showed an **update banner it couldn't act on**: it asked
`/version`, saw a newer number, and offered a link to Windows and Android
files.

---

## The routine

Tick every row that applies to this app. The **Proof** column is not
optional: a step is done when its proof is.

| # | Copy | Do | Proof |
|---|---|---|---|
| 1 | Version | Bump it in **one** place: `project(... VERSION x.y.z)` in `CMakeLists.txt`. Everything else derives from it. | Settings (last card) on a fresh build shows it; `cadence-server --version` too |
| 2 | Tests | Run them. | All green |
| 3 | Server | [03 step 3](03_add_app_to_server.md#3-put-the-code-on-the-box-and-build-the-server): pull, build, install, then `systemctl restart $APP` | `curl.exe -s "https://$APP.$DOMAIN/version"` shows the **new** version |
| 4 | Web app (not yet: no web build) | [05 A1–A2](05_iphone_web.md#a2-copy-it-up-then-fix-the-modes): build, copy, **chmod** | [05 A3–A4](05_iphone_web.md#a3-check-what-is-on-disk): hash on the box = hash on your PC; `zstd`/`gzip` + `no-cache` on the wire |
| 5 | APK on the server | [04 §F](04_android.md#f-publish-both-homes): rotate, copy, `chmod 644` | Hash of the **served** file = your build; same signing key |
| 6 | APK on GitHub | Upload the **same** file to the release | It's in the release's assets |
| 7 | Windows | Rebuild the zip (README, "Package"), then put it on the GitHub release | Download it, unzip, run, Settings shows the version |
| 8 | Update notice | Not built in Cadence: the app never asks the server for news. Tell people yourself | — |
| 9 | Record | A row in the [deploy log](README.md#deploy-log) | — |

**STOP IF** any proof fails. Don't announce the release until every row
that applies has its proof.

## Rolling back

| Copy | Undo |
|---|---|
| APK | **On the box:** `mv -f /var/www/$APP/$APP-previous.apk /var/www/$APP/$APP.apk` |
| Server | Check out the previous tag, rebuild, install, restart (03 step 3) |
| Web app | Rebuild the previous tag, copy it up (05 A2) |
| Data | Restore last night's tarball ([03 step 9](03_add_app_to_server.md#9-backups-on-day-one)) — **stop the service first** |

## Sources

- Your TickTimer repo: `docs/design-addendum-deployment.md` §B.2 and §C,
  `docs/GITHUB.md` "The release routine" (step 7 names both APK homes),
  `docs/WEB.md` "Redeploy on every release".
- Your IronLog repo: `docs/arc42.md` §7.3 — the planned CD job checks
  `/version` after deploying, the same proof as row 3.

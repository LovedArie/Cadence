# Troubleshooting Log

A symptom-indexed log of build/run problems and their fixes. When you hit an
error, **search this file for the error text** — entries are keyed on the
symptom you actually see, not on the order they happened.

> **Using this as a template for a new project?**
> Keep everything from here down to the `── LOGGED ISSUES ──` divider — that part
> is reusable. Delete the project-specific entries *below* the divider and start
> a fresh log for the new project.

---

## How to debug a build/run failure (general method)

Before reaching for a specific fix, find out **which stage failed**. A C++
program passes through three stages, each with its own failure mode and its own
class of fix. Reading the stage first stops you from fixing the wrong thing.

```
compile  →  is this one .cpp valid?        (compiler)   → "error:", "not declared"
link     →  do all the pieces connect?     (linker)     → "undefined reference"
load/run →  can it find its DLLs at start? (OS loader)  → exit 0xC0000135, no window
```

Three habits that resolved every issue in this log:

1. **Read which stage failed.** The error text tells you: a compiler `error:`, a
   linker `undefined reference`, or a launch failure with an exit code. Fix at
   the stage that actually broke.
2. **Verify with artifacts, not theories.** When unsure, look at the real files
   the build produced (generated sources, object files, the exit code) instead
   of guessing. The evidence beats confident reasoning every time.
3. **When targeted fixes keep missing, stop and research.** If two or three
   aimed fixes don't move the error, you have the cause wrong. Search the exact
   error text; read official/community sources; *then* act. One evidence-based
   fix beats six guesses.

---

## Entry format

Every logged issue uses the same four-part shape, because a stuck reader wants
the same things in the same order:

- **SYMPTOM** — the exact error or behavior, copy-pasteable (what you search for).
- **CAUSE** — why it happens (so you understand it, not just paste a fix).
- **FIX** — the precise steps that resolved it.
- **PREVENT** — how to stop it recurring (the part that makes this log compound).

### Blank template (copy this for a new entry)

```markdown
### <short symptom title>

**SYMPTOM**
<exact error text or observed behavior>

**CAUSE**
<why it happens>

**FIX**
<the steps that resolved it>

**PREVENT**
<the habit / setting / check that stops it recurring>
```

---

## ── LOGGED ISSUES (Cadence) ──

Issues from the C++ app and the prototype that are worth remembering. (The template's entries from earlier projects were removed, as its
note says; they're still in the project template.)

### Prototype: an atlas figure throws "E2 is not defined"

**SYMPTOM**
Opening Learn → Sex drive: `Uncaught ReferenceError: E2 is not defined
at FIG.desireCycle (figures.js)`.

**CAUSE**
`figures.js` is copied from the atlas, and `FIG.desireCycle` reads two
globals, `E2` and `P4`, that only the atlas's own HTML page defines. The
prototype's script runs in its own scope, so a top-level `const E2`
there is not global either.

**FIX**
In `index.html`: `window.E2 = AT.hormone_series.estradiol;
window.P4 = AT.hormone_series.progesterone;` — the same numbers the atlas
page uses.

**PREVENT**
When copying a figure library, grep it for names it reads but never
defines. The Learn screenshot tour fails on any page error.

## Sources

List the documentation or thread behind each fix here, next to its entry's
title, as you add entries.

### `expected unqualified-id before 'public'` in a `core/` header

**SYMPTOM**
A header that compiles on its own fails as soon as a Qt file includes it:
`core/ShareFilter.h: error: expected unqualified-id before 'public'`,
pointing at a member named `signals`.

**CAUSE**
Qt defines `signals`, `slots` and `emit` as macros (`signals` becomes
`public`). `core/` has no Qt, so its own tests compile; the name only
breaks where `services/` or the tests include both.

**FIX**
Don't name anything `signals`, `slots` or `emit` in `core/`. The field is
now `markers`. (Not chosen: `QT_NO_KEYWORDS` — it would force
`Q_SIGNALS`/`Q_EMIT` everywhere in the Qt layers for one field name.)

### Smoke-test pictures show boxes instead of letters on Windows

**SYMPTOM**
`build/smoke/*.png` from `ctest` show every character as an empty box.

**CAUSE**
The smoke test runs with `QT_QPA_PLATFORM=offscreen`, which has no system
fonts on Windows. The test only checks that every screen loads without a
QML warning; the layout is still right.

**FIX**
Nothing to fix. For real pictures run the app normally:
`./build/Cadence.exe --sample --grab shots`.

### Tests pass, but `./build/tests/core_tests.exe` does not exist

**SYMPTOM**
`No such file or directory` when running a test by hand.

**CAUSE**
On Windows with the app enabled, `qt_standard_project_setup()` puts every
executable in the top of the build folder (so they find the Qt DLLs). A
core-only build (`-DCADENCE_BUILD_APP=OFF`), and every Linux build, keeps
CMake's default: `build/tests/`, `build/ui/`.

**FIX**
Use `ctest --test-dir build`, which knows both layouts.

### Linux only: `cannot open output file Cadence: Is a directory`

**SYMPTOM**
The app links on Windows but not on Linux:
`ld: cannot open output file Cadence: Is a directory`.

**CAUSE**
`qt_add_qml_module(... URI Cadence)` creates a folder named after the
URI beside the executable. On Windows the executable is `Cadence.exe`,
so nothing clashes; on Linux it is `Cadence`, the same name as the folder.

**FIX**
`OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/qml/Cadence` in
`ui/CMakeLists.txt`. (Qt Creator's template avoids the same clash by
naming the target `appName`.)

**PREVENT**
CI builds the app on Linux as well as Windows.

### Android: the package suddenly asks for internet access

**SYMPTOM**
`aapt2 dump permissions` on the APK lists `INTERNET`,
`ACCESS_NETWORK_STATE` and `WRITE_EXTERNAL_STORAGE`, though the manifest
names none of them.

**CAUSE**
The `<!-- %%INSERT_PERMISSIONS -->` marker in `AndroidManifest.xml` lets
Qt add the permissions of every linked Qt module. Linking Qt Network
(for the share spike) was enough.

**FIX**
The marker is removed; permissions are listed by hand in
`android/AndroidManifest.xml`.

**PREVENT**
Check the permission list after adding a Qt module. When sharing gets a
screen, add `INTERNET` by hand, on purpose.

### Android: the tab bar sits under the system navigation bar

**SYMPTOM**
On a phone the bottom tabs are half hidden and taps land on the content
above them.

**CAUSE**
Qt draws edge to edge on Android 15; the window includes the area under
the system bars.

**FIX**
`SafeArea.margins` in `ui/Main.qml` (needs Qt 6.9, hence the minimum).

**PREVENT**
Look at a real phone, not only the desktop window.

### `adb shell am start -e applicationArguments "--data file"` opens nothing

**SYMPTOM**
The app does not start, and any `adb shell input` that follows lands in
whatever app was already open.

**CAUSE**
The phone's shell splits the argument at the space again.

**FIX**
Quote for the remote shell:
`adb shell "am start -n app.cadence.calendar/org.qtproject.qt.android.bindings.QtActivity -e applicationArguments '--data file'"`.

**PREVENT**
Before sending input, check the foreground app:
`adb shell "dumpsys activity activities | grep topResumedActivity"`.

### Windows only: a file the server just read cannot be deleted

**SYMPTOM**
"Stop sharing" answered 204 but the snapshot's `.owner` file stayed.

**CAUSE**
Windows refuses to delete a file that is still open; the `QFile` used to
read it was still in scope.

**FIX**
Close the file before removing it (`server/SnapshotServer.cpp`).

**PREVENT**
The stop test checks that the server's folder is empty afterwards.

### `sodium/version.h: export.h: No such file or directory`

**SYMPTOM**
Anything including `<sodium.h>` fails on `version.h`.

**CAUSE**
`version.h` is written by libsodium's configure step, which Cadence does
not run, and it includes its neighbours by bare name.

**FIX**
`cmake/Libsodium.cmake` copies the archive's ready-made `version.h`
beside the other headers, not into a separate folder.

**PREVENT**
When changing the libsodium version, update the URL and the hash
together and run the crypto tests.

### The screenshot tour locked the desktop app with PIN 1234

**SYMPTOM**
After `Cadence --data some.json --grab dir`, the desktop app opens on
"Cadence is locked".

**CAUSE**
The tour's last picture is the lock screen, for which it sets a PIN.
Only `--sample` uses throw-away preferences; with `--data` the PIN went
into the device's real preferences.

**FIX**
The tour sets a PIN only in sample mode. To clear one set this way:
unlock with 1234, then Settings → App lock → remove the PIN.

**PREVENT**
Developer aids that write settings must check they are in sample mode.

### Android: the app cannot reach a test server over http

**SYMPTOM**
Sharing works between two desktop copies but the phone never reaches
`http://192.168.x.x:8437`.

**CAUSE**
`android/res/xml/network_security_config.xml` allows unencrypted
connections to this device only (127.0.0.1), on purpose.

**FIX**
`adb reverse tcp:8437 tcp:8437`, then use `http://127.0.0.1:8437` on
the phone.

**PREVENT**
A real server is https; do not widen the cleartext rule.

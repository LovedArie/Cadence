#!/usr/bin/env python3
"""Build the Android APK and sign it with the release key named in .env.

    python tools/package_android.py [--install]

Reads ANDROID_KEYSTORE_PATH, ANDROID_KEY_ALIAS, ANDROID_KEYSTORE_PASSWORD and
ANDROID_KEY_PASSWORD from .env (or the environment, which wins). Passwords
reach apksigner through the environment, never the command line, so they do
not show in process lists or logs. Tool locations can be overridden with
QT_ANDROID_KIT, QT_HOST_PATH, ANDROID_SDK_ROOT, ANDROID_NDK_ROOT, JAVA_HOME.
"""
from __future__ import annotations

import argparse
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
REQUIRED = ("ANDROID_KEYSTORE_PATH", "ANDROID_KEY_ALIAS", "ANDROID_KEYSTORE_PASSWORD")


def read_env_file(path: Path) -> dict[str, str]:
    """KEY=value lines; '#' comments; optional quotes around the value."""
    values: dict[str, str] = {}
    if not path.is_file():
        return values
    for line in path.read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if not line or line.startswith("#") or "=" not in line:
            continue
        key, value = line.split("=", 1)
        value = value.strip()
        if len(value) >= 2 and value[0] == value[-1] and value[0] in "\"'":
            value = value[1:-1]
        values[key.strip()] = value
    return values


def settings() -> dict[str, str]:
    merged = read_env_file(ROOT / ".env")
    merged.update({k: v for k, v in os.environ.items() if v})
    return merged


def missing(env: dict[str, str]) -> list[str]:
    return [name for name in REQUIRED if not env.get(name)]


def newest(folder: Path) -> Path:
    def key(p: Path):
        return [int(n) for n in re.findall(r"\d+", p.name)]
    found = sorted((p for p in folder.iterdir() if p.is_dir()), key=key)
    if not found:
        sys.exit(f"Nothing installed in {folder}")
    return found[-1]


def project_version() -> str:
    text = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    return re.search(r"VERSION\s+(\d+\.\d+\.\d+)", text).group(1)


def run(cmd: list[str], env: dict[str, str]) -> None:
    subprocess.run(cmd, check=True, env=env, cwd=ROOT)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--install", action="store_true",
                        help="install on the phone connected over USB")
    args = parser.parse_args()

    env = settings()
    absent = missing(env)
    if absent:
        sys.exit("Fill these in .env (see .env.example): " + ", ".join(absent))
    keystore = Path(env["ANDROID_KEYSTORE_PATH"]).expanduser()
    if not keystore.is_file():
        sys.exit(f"Keystore not found: {keystore}")

    windows = os.name == "nt"
    bat = ".bat" if windows else ""
    exe = ".exe" if windows else ""
    sdk = Path(env.get("ANDROID_SDK_ROOT") or env.get("ANDROID_HOME")
               or Path.home() / "AppData/Local/Android/Sdk")
    ndk = Path(env.get("ANDROID_NDK_ROOT") or newest(sdk / "ndk"))
    tools = newest(sdk / "build-tools")
    kit = Path(env.get("QT_ANDROID_KIT") or "C:/Qt/6.11.1/android_arm64_v8a")
    host = Path(env.get("QT_HOST_PATH") or kit.parent / "mingw_64")

    build = ROOT / "build" / "android"
    run_env = dict(os.environ)
    if env.get("JAVA_HOME"):
        run_env["JAVA_HOME"] = env["JAVA_HOME"]
        run_env["PATH"] = str(Path(env["JAVA_HOME"]) / "bin") + os.pathsep + run_env["PATH"]

    run([str(kit / "bin" / f"qt-cmake{bat}"), "-S", ".", "-B", str(build), "-G", "Ninja",
         "-DCMAKE_BUILD_TYPE=Release", "-DCADENCE_BUILD_TESTS=OFF",
         f"-DANDROID_SDK_ROOT={sdk.as_posix()}", f"-DANDROID_NDK_ROOT={ndk.as_posix()}",
         f"-DQT_HOST_PATH={host.as_posix()}"], run_env)
    run(["cmake", "--build", str(build), "--target", "apk"], run_env)

    unsigned = (build / "ui/android-build/build/outputs/apk/release"
                / "android-build-release-unsigned.apk")
    out = ROOT / "dist" / f"Cadence-{project_version()}-android-arm64.apk"
    out.parent.mkdir(exist_ok=True)
    run([str(tools / f"zipalign{exe}"), "-f", "-p", "4", str(unsigned), str(out)], run_env)

    sign_env = dict(run_env)
    sign_env["CADENCE_KS_PASS"] = env["ANDROID_KEYSTORE_PASSWORD"]
    sign_env["CADENCE_KEY_PASS"] = env.get("ANDROID_KEY_PASSWORD") or env["ANDROID_KEYSTORE_PASSWORD"]
    apksigner = str(tools / f"apksigner{bat}")
    run([apksigner, "sign", "--ks", str(keystore), "--ks-key-alias", env["ANDROID_KEY_ALIAS"],
         "--ks-pass", "env:CADENCE_KS_PASS", "--key-pass", "env:CADENCE_KEY_PASS", str(out)],
        sign_env)
    run([apksigner, "verify", "--print-certs", str(out)], run_env)
    print(f"Signed: {out}")

    if args.install:
        run([str(sdk / "platform-tools" / f"adb{exe}"), "install", "-r", str(out)], run_env)
    return 0


if __name__ == "__main__":
    sys.exit(main())

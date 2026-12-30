#!/usr/bin/env python3
"""Build the Quest hello VR shell APK without Gradle.

Steps: CMake/NDK native build (libmain.so and libopenxr_loader.so for arm64-v8a),
aapt2 link against AndroidManifest.xml, add the native libraries, zipalign, and
sign with apksigner. Without --keystore, a disposable debug keystore is generated
under .tools/android/ (gitignored).
"""

from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

APP_DIR = Path(__file__).resolve().parent.parent
REPO_ROOT = APP_DIR.parent
ABI = "arm64-v8a"
ANDROID_PLATFORM = "android-29"


def run(cmd: list[object]) -> None:
    argv = [str(part) for part in cmd]
    print("+ " + " ".join(argv), flush=True)
    if argv and argv[0].lower().endswith(".bat"):
        argv = [os.environ.get("COMSPEC", "cmd.exe"), "/c", *argv]
    subprocess.run(argv, check=True)


def latest_dir(parent: Path, prefix: str = "") -> Path:
    if not parent.is_dir():
        raise SystemExit(f"missing directory: {parent}")
    names = sorted(p for p in parent.iterdir() if p.is_dir() and p.name.startswith(prefix))
    if not names:
        raise SystemExit(f"no {prefix}* directory under {parent}")
    return names[-1]


def tool_in(directory: Path, name: str) -> Path:
    for suffix in (".exe", ".bat", ""):
        candidate = directory / (name + suffix)
        if candidate.is_file():
            return candidate
    raise SystemExit(f"{name} not found in {directory}")


def find_keytool() -> str | None:
    found = shutil.which("keytool")
    if found:
        return found
    candidates: list[Path] = []
    java_home = os.environ.get("JAVA_HOME")
    if java_home:
        candidates.append(Path(java_home) / "bin" / "keytool.exe")
    for base in (Path("C:/Program Files/Java"), Path("C:/Program Files/Eclipse Adoptium"),
                 Path("C:/Program Files/Microsoft")):
        if base.is_dir():
            for jdk in sorted(base.glob("*")):
                candidates.append(jdk / "bin" / "keytool.exe")
    for candidate in candidates:
        if candidate.is_file():
            return str(candidate)
    return None


def find_aarch64_elf(root: Path, name: str) -> Path:
    matches = sorted(p for p in root.rglob(name) if p.is_file())
    for candidate in matches:
        header = candidate.read_bytes()[:20]
        if header[:4] == b"\x7fELF" and int.from_bytes(header[18:20], "little") == 183:
            return candidate
    raise SystemExit(f"aarch64 ELF {name} not found under {root}")


def build_native(args: argparse.Namespace, ndk: Path, build_dir: Path) -> None:
    cmake = shutil.which("cmake")
    if cmake is None:
        raise SystemExit("cmake not found on PATH")
    generator = args.generator
    if not generator:
        if shutil.which("ninja"):
            generator = "Ninja"
        elif os.name == "nt":
            generator = "MinGW Makefiles"
        else:
            generator = "Unix Makefiles"
    configure = [
        cmake,
        "-S",
        APP_DIR,
        "-B",
        build_dir,
        "-G",
        generator,
        f"-DCMAKE_TOOLCHAIN_FILE={ndk / 'build' / 'cmake' / 'android.toolchain.cmake'}",
        f"-DANDROID_ABI={ABI}",
        f"-DANDROID_PLATFORM={ANDROID_PLATFORM}",
        "-DCMAKE_BUILD_TYPE=Release",
        "-DBUILD_TESTING=OFF",
    ]
    if args.openxr_sdk:
        configure.append(f"-DFETCHCONTENT_SOURCE_DIR_OPENXR_SDK={Path(args.openxr_sdk).resolve()}")
    run(configure)
    run([cmake, "--build", build_dir, "--parallel", "--target", "main", "openxr_loader"])


def package_apk(args: argparse.Namespace, sdk: Path, build_dir: Path, build_tools: Path,
                platform_jar: Path) -> Path:
    main_so = find_aarch64_elf(build_dir, "libmain.so")
    loader_so = find_aarch64_elf(build_dir, "libopenxr_loader.so")
    print(f"native: {main_so} ({main_so.stat().st_size} bytes)")
    print(f"loader: {loader_so} ({loader_so.stat().st_size} bytes)")

    unsigned = build_dir / "unsigned.apk"
    if unsigned.exists():
        unsigned.unlink()
    run([
        tool_in(build_tools, "aapt2"),
        "link",
        "-o",
        unsigned,
        "--manifest",
        APP_DIR / "android" / "AndroidManifest.xml",
        "-I",
        platform_jar,
    ])
    with zipfile.ZipFile(unsigned, "a") as archive:
        archive.write(main_so, f"lib/{ABI}/{main_so.name}", compress_type=zipfile.ZIP_STORED)
        archive.write(loader_so, f"lib/{ABI}/{loader_so.name}", compress_type=zipfile.ZIP_STORED)

    aligned = build_dir / "aligned.apk"
    zipalign = tool_in(build_tools, "zipalign")
    try:
        run([zipalign, "-f", "-P", "16", "4", unsigned, aligned])
    except subprocess.CalledProcessError:
        run([zipalign, "-f", "4", unsigned, aligned])

    out_dir = Path(args.out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)
    out_apk = out_dir / args.name

    if args.keystore:
        keystore = Path(args.keystore).resolve()
        if not keystore.is_file():
            raise SystemExit(f"keystore not found: {keystore}")
        store_pass = args.ks_pass
        key_pass = args.key_pass or args.ks_pass
        alias = args.key_alias
        if not store_pass or not alias:
            raise SystemExit("--keystore needs --ks-pass and --key-alias")
    else:
        keystore = REPO_ROOT / ".tools" / "android" / "debug.keystore"
        keystore.parent.mkdir(parents=True, exist_ok=True)
        store_pass = "android"
        key_pass = "android"
        alias = "androiddebugkey"
        if not keystore.is_file():
            keytool = find_keytool()
            if keytool is None:
                raise SystemExit("keytool not found; install a JDK or pass --keystore")
            run([
                keytool,
                "-genkeypair",
                "-noprompt",
                "-keystore",
                keystore,
                "-storepass",
                store_pass,
                "-alias",
                alias,
                "-keypass",
                key_pass,
                "-keyalg",
                "RSA",
                "-keysize",
                "2048",
                "-validity",
                "10000",
                "-dname",
                "CN=Android Debug,O=Android,C=US",
            ])

    apksigner = tool_in(build_tools, "apksigner")
    run([
        apksigner,
        "sign",
        "--ks",
        keystore,
        "--ks-pass",
        f"pass:{store_pass}",
        "--key-pass",
        f"pass:{key_pass}",
        "--ks-key-alias",
        alias,
        "--out",
        out_apk,
        aligned,
    ])
    run([apksigner, "verify", "--verbose", out_apk])
    return out_apk


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sdk", help="Android SDK root (default: ANDROID_HOME or ~/Android/Sdk)")
    parser.add_argument("--ndk", help="Android NDK root (default: newest under SDK/ndk)")
    parser.add_argument("--build-tools", help="build-tools directory (default: newest under SDK)")
    parser.add_argument("--api", type=int, default=36, help="platform android.jar API level (default 36)")
    parser.add_argument("--build-dir", default=str(REPO_ROOT / "build" / "android"))
    parser.add_argument("--out-dir", default=str(REPO_ROOT / "dist" / "android"))
    parser.add_argument("--name", default="wuhu-hello-vr-debug.apk")
    parser.add_argument("--generator", help="CMake generator (default: Ninja, else Makefiles)")
    parser.add_argument("--openxr-sdk", help="local OpenXR-SDK checkout to skip the fetch")
    parser.add_argument("--keystore", help="signing keystore (.jks/.keystore); default: debug keystore")
    parser.add_argument("--ks-pass", help="keystore password")
    parser.add_argument("--key-alias", help="key alias")
    parser.add_argument("--key-pass", help="key password (default: keystore password)")
    args = parser.parse_args()

    sdk_candidates = [args.sdk, os.environ.get("ANDROID_HOME"), os.environ.get("ANDROID_SDK_ROOT"),
                      str(Path.home() / "Android" / "Sdk")]
    sdk = next((Path(c) for c in sdk_candidates if c and Path(c).is_dir()), None)
    if sdk is None:
        raise SystemExit("Android SDK not found; pass --sdk or set ANDROID_HOME")

    if args.ndk:
        ndk = Path(args.ndk)
    elif os.environ.get("ANDROID_NDK_HOME"):
        ndk = Path(os.environ["ANDROID_NDK_HOME"])
    else:
        ndk = latest_dir(sdk / "ndk")
    build_tools = Path(args.build_tools) if args.build_tools else latest_dir(sdk / "build-tools")
    platform_jar = sdk / "platforms" / f"android-{args.api}" / "android.jar"
    if not platform_jar.is_file():
        raise SystemExit(f"missing {platform_jar}; install platforms/android-{args.api}")

    build_dir = Path(args.build_dir).resolve()
    print(f"sdk: {sdk}")
    print(f"ndk: {ndk}")
    print(f"build-tools: {build_tools}")

    build_native(args, ndk, build_dir)
    apk = package_apk(args, sdk, build_dir, build_tools, platform_jar)
    print(f"APK: {apk}")
    return 0


if __name__ == "__main__":
    sys.exit(main())

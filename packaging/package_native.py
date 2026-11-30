#!/usr/bin/env python3
"""Bundle an installed data-free tree and create the requested native archives."""
import argparse
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tarfile
import zipfile


def audit(stage):
    forbidden = {".adf", ".adz", ".hdf", ".rom", ".mod", ".raw", ".bin", ".zip", ".lha", ".dms", ".ipf", ".7z"}
    for path in stage.rglob("*"):
        if not path.is_file():
            continue
        parts = {part.lower() for part in path.relative_to(stage).parts}
        if path.suffix.lower() in forbidden or parts & {"assets", "work", "pinkie-corpus"}:
            raise RuntimeError(f"Original/private data in package: {path}")
    if not (stage / "share/pinkie/fonts/DejaVuSans.ttf").is_file():
        raise RuntimeError("Bundled menu font is missing")
    if not list(stage.glob("share/doc/*/LICENSE")):
        raise RuntimeError("Own-code license is missing")
    if not (stage / "share/pinkie/fonts/LICENSE").is_file():
        raise RuntimeError("Bundled font license is missing")
    if not list(stage.glob("share/doc/*/licenses/RNC-MIT.txt")):
        raise RuntimeError("RNC decoder license notice is missing")
    if not list(stage.glob("share/doc/*/licenses/SDL3-ZLIB.txt")):
        raise RuntimeError("SDL3 license notice is missing")


def linux(stage):
    libraries = stage / "lib"
    libraries.mkdir(exist_ok=True)
    license_dir = stage / "share/doc/pinkie-reborn/third-party"
    license_dir.mkdir(parents=True, exist_ok=True)
    omitted = ("libc.so.", "libm.so.", "libdl.so.", "libpthread.so.", "librt.so.", "libresolv.so.", "libutil.so.", "ld-linux", "libGL.so.", "libGLX.so.", "libGLdispatch.so.", "libEGL.so.", "libOpenGL.so.", "libvulkan.so.", "libdrm.so.", "libgbm.so.")
    dependencies = {}
    for executable in (stage / "bin").iterdir():
        if not executable.is_file():
            continue
        listing = subprocess.check_output(["ldd", str(executable)], text=True)
        if "not found" in listing:
            raise RuntimeError(listing)
        for name, source in re.findall(r"^\s*(\S+)\s+=>\s+(/\S+)\s+\(", listing, re.M):
            if Path(name).name.startswith(omitted):
                continue
            if Path(name).name != name:
                raise RuntimeError(f"Unexpected dependency name: {name}")
            source = Path(source).resolve()
            shutil.copy2(source, libraries / name)
            dependencies[name] = source.name
            # Debian/Ubuntu build runners expose exact runtime license notices.
            owner = subprocess.run(["dpkg-query", "-S", str(source)], capture_output=True, text=True) if shutil.which("dpkg-query") else None
            if owner and owner.returncode == 0:
                package = owner.stdout.split(": ", 1)[0].split(":", 1)[0]
                notice = Path("/usr/share/doc") / package / "copyright"
                if notice.is_file():
                    shutil.copy2(notice, license_dir / f"{package}.copyright")
            elif shutil.which("pacman"):
                owner = subprocess.run(["pacman", "-Qqo", str(source)], capture_output=True, text=True)
                if owner.returncode == 0:
                    for package in owner.stdout.splitlines():
                        notices = Path("/usr/share/licenses") / package
                        if notices.is_dir():
                            shutil.copytree(notices, license_dir / package, dirs_exist_ok=True)
    common = Path("/usr/share/common-licenses")
    if common.is_dir():
        shutil.copytree(common, license_dir / "common-licenses", dirs_exist_ok=True)
    for script, executable in [("AppRun", "pinkie"), ("pinkie-import", "pinkie-import")]:
        path = stage / script
        path.write_text('#!/bin/sh\nset -eu\nroot=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)\nexport LD_LIBRARY_PATH="$root/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"\nexec "$root/bin/' + executable + '" "$@"\n')
        path.chmod(0o755)
    shutil.copy2(stage / "share/applications/pinkie.desktop", stage / "pinkie.desktop")
    shutil.copy2(stage / "share/icons/hicolor/scalable/apps/pinkie.svg", stage / "pinkie.svg")
    shutil.copy2(stage / "pinkie.svg", stage / ".DirIcon")
    return dependencies


def windows(stage, prefix):
    if os.name != "nt":
        raise RuntimeError("Windows dependency bundling must run on Windows")
    system = Path(os.environ.get("SystemRoot", "C:/Windows")) / "System32"
    sources = {p.name.lower(): p for p in (prefix / "bin").glob("*.dll")}
    queue = list((stage / "bin").glob("*.exe"))
    seen = set()
    while queue:
        binary = queue.pop()
        for name in re.findall(r"DLL Name:\s*(\S+)", subprocess.check_output(["objdump", "-p", str(binary)], text=True)):
            lower = name.lower()
            if lower in seen:
                continue
            seen.add(lower)
            if lower in sources:
                target = stage / "bin" / sources[lower].name
                shutil.copy2(sources[lower], target)
                queue.append(target)
            elif not (system / name).is_file() and not lower.startswith(("api-ms-", "ext-ms-")):
                raise RuntimeError(f"Unresolved Windows runtime dependency: {name}")
    licenses = prefix / "share/licenses"
    if not licenses.is_dir():
        raise RuntimeError("MSYS2 dependency license directory is missing")
    shutil.copytree(licenses, stage / "share/doc/pinkie-reborn/third-party", dirs_exist_ok=True)
    (stage / "Pinkie-Reborn.cmd").write_bytes(b'@echo off\r\nstart "" "%~dp0bin\\pinkie.exe" %*\r\n')
    return {name: "bundled" if name in sources else "Windows system" for name in sorted(seen)}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--stage", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--platform", choices=["linux-x86_64", "linux-arm64", "windows-x86_64"], required=True)
    parser.add_argument("--prefix", type=Path)
    args = parser.parse_args()
    stage, output = args.stage.resolve(), args.output.resolve()
    audit(stage)
    if args.platform.startswith("linux"):
        dependencies = linux(stage)
    else:
        if args.prefix is None:
            parser.error("Windows packaging needs --prefix pointing at the UCRT64 installation")
        dependencies = windows(stage, args.prefix.resolve())
    (stage / "share/doc/pinkie-reborn").mkdir(parents=True, exist_ok=True)
    (stage / "share/doc/pinkie-reborn/runtime-libraries.json").write_text(json.dumps(dependencies, indent=2) + "\n")
    shutil.copy2(Path(__file__).with_name("README-release.txt"), stage / "README.txt")
    shutil.copy2(next(stage.glob("share/doc/*/LICENSE")), stage / "LICENSE")
    audit(stage)
    output.mkdir(parents=True, exist_ok=True)
    name = f"Pinkie-Reborn-{args.platform}"
    if args.platform == "windows-x86_64":
        path = output / f"{name}-portable.zip"
        with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as archive:
            for item in sorted(stage.rglob("*")):
                if item.is_file():
                    archive.write(item, Path("Pinkie-Reborn") / item.relative_to(stage))
    else:
        extension, mode = (".tar.xz", "w:xz") if args.platform.endswith("x86_64") else ("-preview.tar.gz", "w:gz")
        path = output / (name + extension)
        with tarfile.open(path, mode) as archive:
            archive.add(stage, arcname="Pinkie-Reborn")
    print(path)


if __name__ == "__main__":
    main()

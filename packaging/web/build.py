#!/usr/bin/env python3
"""Build a data-free, single-file browser preview with an activated Emscripten SDK."""
import argparse
import html
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tarfile

ROOT = Path(__file__).resolve().parents[2]


def run(*args, cwd=ROOT):
    subprocess.run([str(arg) for arg in args], cwd=cwd, check=True)


def source(name, build):
    archive = build / f"{name}.tar.gz"
    run(sys.executable, ROOT / "packaging/fetch_dependency.py", name, archive)
    destination = build / f"{name}-source"
    if not destination.exists():
        destination.mkdir()
        with tarfile.open(archive) as tar:
            tar.extractall(destination, filter="data")
    return next(path for path in destination.iterdir() if path.is_dir())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=ROOT / "build/web")
    parser.add_argument("--jobs", type=int, default=min(os.cpu_count() or 2, 8))
    args = parser.parse_args()
    if not shutil.which("emcmake") or not shutil.which("emconfigure"):
        parser.error("Activate Emscripten 4.0.23 (source emsdk_env.sh) first")
    build = args.build_dir.resolve()
    build.mkdir(parents=True, exist_ok=True)
    prefix = build / "dependencies"
    sdl = source("sdl3", build)
    run("emcmake", "cmake", "-S", sdl, "-B", build / "sdl", "-DCMAKE_BUILD_TYPE=Release",
        f"-DCMAKE_INSTALL_PREFIX={prefix}", "-DSDL_SHARED=OFF", "-DSDL_STATIC=ON",
        "-DSDL_TESTS=OFF", "-DSDL_TEST_LIBRARY=OFF")
    run("cmake", "--build", build / "sdl", "--parallel", args.jobs)
    run("cmake", "--install", build / "sdl")
    mpt = source("openmpt-web", build)
    mpt_build = build / "openmpt"
    mpt_build.mkdir(exist_ok=True)
    if not (mpt_build / "Makefile").exists():
        run("emconfigure", mpt / "configure", f"--prefix={prefix}", "--host=wasm32-unknown-emscripten",
            "--disable-shared", "--enable-static", "--disable-openmpt123", "--disable-examples",
            "--disable-tests", "--without-zlib", "--without-mpg123", "--without-ogg",
            "--without-vorbis", "--without-vorbisfile", "CXXFLAGS=-O2 -fexceptions",
            "CFLAGS=-O2", cwd=mpt_build)
    run("emmake", "make", f"-j{args.jobs}", cwd=mpt_build)
    run("emmake", "make", "install", cwd=mpt_build)
    notices = [ROOT / "LICENSE", *sorted((ROOT / "resources/licenses").glob("*.txt")),
               ROOT / "resources/fonts/LICENSE"]
    notice_text = "\n\n".join(path.name + "\n" + path.read_text() for path in notices)
    shell = (ROOT / "packaging/web/shell.html").read_text().replace("@@NOTICES@@", html.escape(notice_text))
    (build / "shell.html").write_text(shell)
    run("emcmake", "cmake", "-S", ROOT, "-B", build / "app",
        "-DCMAKE_BUILD_TYPE=Release", "-DBUILD_TESTING=OFF", "-DPINKIE_INSTALL_ASSETS=OFF",
        f"-DCMAKE_PREFIX_PATH={prefix}", f"-DSDL3_DIR={prefix / 'lib/cmake/SDL3'}",
        f"-DPINKIE_WEB_OPENMPT_PREFIX={prefix}",
        f"-DPINKIE_WEB_SHELL={build / 'shell.html'}")
    run("cmake", "--build", build / "app", "--target", "pinkie", "--parallel", args.jobs)
    print(build / "app/Pinkie-Reborn.html")


if __name__ == "__main__":
    main()

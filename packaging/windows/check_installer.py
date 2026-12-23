#!/usr/bin/env python3
"""Exercise the actual per-user installer on an isolated Windows runner."""
import os
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import time

if os.name != "nt":
    raise SystemExit("The installer check requires Windows")
setup = Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory(prefix="pinkie installer ") as directory:
    root = Path(directory)
    destination = root / "Grüße-東京"
    external = root / "saved-data/imports/keep.txt"
    external.parent.mkdir(parents=True)
    external.write_text("preserve imported data", encoding="utf-8")
    # NSIS consumes the unquoted remainder after its final /D= switch.
    # MinGW Python can return slash-separated paths; NSIS's /D parser requires
    # native Windows path notation to recognize an absolute destination.
    native_setup = str(setup).replace("/", "\\")
    native_destination = str(destination).replace("/", "\\")
    command = subprocess.list2cmdline([native_setup, "/S"]) + " /D=" + native_destination
    subprocess.run(command, executable=native_setup, check=True, timeout=90)
    binary = destination / "bin/pinkie-reborn.exe"
    uninstaller = destination / "Uninstall.exe"
    unrelated = destination / "keep-my-file.txt"
    try:
        deadline = time.monotonic() + 30
        while not binary.is_file() or not uninstaller.is_file():
            if time.monotonic() > deadline:
                import winreg
                locations = []
                for view in (winreg.KEY_WOW64_32KEY, winreg.KEY_WOW64_64KEY):
                    try:
                        with winreg.OpenKey(winreg.HKEY_CURRENT_USER,
                            r"Software\Microsoft\Windows\CurrentVersion\Uninstall\PinkieReborn",
                            0, winreg.KEY_READ | view) as key:
                            locations.append(winreg.QueryValueEx(key, "InstallLocation")[0])
                    except FileNotFoundError:
                        pass
                raise AssertionError(json.dumps({"expected": str(destination),
                    "found_binaries": list(map(str, root.rglob("pinkie-reborn.exe"))),
                    "registered_locations": locations}))
            time.sleep(0.1)
        assert (destination / "share/doc/pinkie-reborn/licenses/reborn-kit.txt").is_file()
        unrelated.write_text("preserve unrelated files", encoding="utf-8")
        env = dict(os.environ)
        system = Path(os.environ["SystemRoot"])
        env["PATH"] = os.pathsep.join(map(str, [destination / "bin", system / "System32", system]))
        for executable, option, expected in [
            (binary, "--version", b"Pinkie Reborn "),
            (destination / "bin/pinkie-import.exe", "--help", b"Usage:")
        ]:
            result = subprocess.run([str(executable), option], cwd=root, env=env,
                                    capture_output=True, check=True, timeout=30)
            output = result.stdout if option == "--version" else result.stderr
            assert expected in output
    finally:
        if uninstaller.exists():
            subprocess.run([str(uninstaller), "/S"], cwd=root, check=True, timeout=30)
            # NSIS's temporary uninstaller can outlive its initial process.
            deadline = time.monotonic() + 60
            while binary.exists() or uninstaller.exists():
                if time.monotonic() > deadline:
                    raise AssertionError("Uninstaller did not remove the installed program")
                time.sleep(0.1)
    assert unrelated.read_text(encoding="utf-8") == "preserve unrelated files"
    assert external.read_text(encoding="utf-8") == "preserve imported data"
print("Silent Unicode-path install, isolated startup, uninstall and user-file preservation passed")

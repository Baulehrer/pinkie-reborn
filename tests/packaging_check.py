#!/usr/bin/env python3
"""Public-data-free checks for package data exclusions and safe uninstall lists."""
import importlib.util
from pathlib import Path
import subprocess
import sys
import tempfile
from unittest.mock import patch

project = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("package_native", project / "packaging/package_native.py")
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)
with tempfile.TemporaryDirectory(prefix="pinkie-package-check-") as directory:
    stage = Path(directory) / "stage"
    for name in ["share/doc/pinkie-reborn/LICENSE", "share/doc/pinkie-reborn/licenses/reborn-kit.txt", "share/doc/pinkie-reborn/licenses/RNC-MIT.txt", "bin/pinkie-reborn", "share/applications/pinkie-reborn.desktop", "share/icons/hicolor/scalable/apps/pinkie-reborn.svg"]:
        path = stage / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text("synthetic fixture")
    try:
        module.audit(stage)
    except RuntimeError as error:
        assert "SDL3 license" in str(error)
    else:
        raise AssertionError("Package audit accepted a missing SDL3 license")
    (stage / "share/doc/pinkie-reborn/licenses/SDL3-ZLIB.txt").write_text("synthetic license fixture")
    module.audit(stage)
    for name in ["disk.adf", "music.MOD", "sprite.raw", "table.bin", "original.zip", "assets/private.txt"]:
        path = stage / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text("synthetic forbidden data")
        try:
            module.audit(stage)
        except RuntimeError:
            pass
        else:
            raise AssertionError(f"Package audit accepted {name}")
        path.unlink()
    (stage / "assets").rmdir()
    # ldd may print an absolute name for the system loader. Never join that
    # name to the destination or copy it into the bundle/system directories.
    loader = " /lib64/ld-linux-x86-64.so.2 => /usr/lib/ld-linux-x86-64.so.2 (0x1)\n"
    with patch.object(module.subprocess, "check_output", return_value=loader):
        dependencies = module.linux(stage)
    assert dependencies == {} and not list((stage / "lib").iterdir())
    output = Path(directory) / "uninstall.nsh"
    subprocess.run([sys.executable, str(project / "packaging/windows/uninstall_manifest.py"), str(stage), str(output)], check=True)
    commands = output.read_text()
    assert 'Delete "$INSTDIR\\bin\\pinkie-reborn"' in commands
    assert "RMDir /r" not in commands and "unrelated-user-file" not in commands
print("Package data exclusions, absolute loader handling and precise uninstall list passed")

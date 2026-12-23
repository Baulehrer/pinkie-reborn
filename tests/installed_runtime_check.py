#!/usr/bin/env python3
"""Exercise the installed executable with an external data pack."""
import os
import shutil
from pathlib import Path
import subprocess
import sys
import tempfile

cmake, build, config, bindir, assets = sys.argv[1:]
with tempfile.TemporaryDirectory(prefix="pinkie install ") as directory:
    root = Path(directory)
    prefix = root / "prefix"
    install = [cmake, "--install", build, "--component", "Game", "--prefix", str(prefix)]
    if config:
        install.extend(["--config", config])
    subprocess.run(install, check=True, timeout=30)
    binary = prefix / bindir / "pinkie-reborn"
    screenshot = root / "frame.ppm"
    env = dict(os.environ, PINKIE_ASSETS=str(root / "missing-pack"))
    for option, expected in [('--help', b'Usage: pinkie-reborn'), ('--version', b'Pinkie Reborn ')]:
        result = subprocess.run([str(binary), option], cwd=root, env=env,
                                capture_output=True, check=True, timeout=15)
        assert expected in result.stdout
    command = [str(binary), "--frames", "1", "--no-audio", "--screenshot", str(screenshot)]
    failed = subprocess.run(command, cwd=root, env=env, capture_output=True, timeout=15)
    assert failed.returncode == 1 and not screenshot.exists()
    assert os.fsencode(env["PINKIE_ASSETS"]) in failed.stderr
    subprocess.run(command + ["--assets", assets], cwd=root, env=env, check=True, timeout=15)
    assert screenshot.read_bytes().startswith(b"P6\n320 256\n255\n")
    assert (prefix / 'share/doc/pinkie-reborn/LICENSES-reborn-kit.txt').is_file()
    assert (prefix / 'share/applications/pinkie-reborn.desktop').is_file()
    assert (prefix / 'share/icons/hicolor/512x512/apps/pinkie-reborn.png').is_file()
    installed_assets = prefix / 'share/pinkie-reborn/assets/s1'
    shutil.copytree(assets, installed_assets, dirs_exist_ok=True)
    clean_env = dict(os.environ)
    clean_env.pop('PINKIE_ASSETS', None)
    clean_env['XDG_DATA_HOME'] = str(root / 'user-data')
    # A damaged installed pack must be reported, not silently replaced by the
    # development tree. This proves which pack the relocated binary selects.
    (installed_assets / 'physics.bin').unlink()
    failed = subprocess.run(command, cwd=root, env=clean_env, capture_output=True, timeout=15)
    assert failed.returncode == 1 and os.fsencode(str(installed_assets)) in failed.stderr
    shutil.copy2(Path(assets) / 'physics.bin', installed_assets / 'physics.bin')
    subprocess.run(command, cwd=root, env=clean_env, check=True, timeout=15)
    moved = root / 'relocated installation'
    prefix.rename(moved)
    command[0] = str(moved / bindir / 'pinkie-reborn')
    subprocess.run(command, cwd=root, env=clean_env, check=True, timeout=15)
    user_assets = root / 'user-data/pinkie/assets/s1'
    user_assets.parent.mkdir(parents=True)
    shutil.move(str(moved / 'share/pinkie-reborn/assets/s1'), user_assets)
    subprocess.run(command, cwd=root, env=clean_env, check=True, timeout=15)

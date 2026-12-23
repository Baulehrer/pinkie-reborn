#!/usr/bin/env python3
"""Exercise the installed executable with an external data pack."""
import os
import shutil
import selectors
import time
from pathlib import Path
import subprocess
import sys
import tempfile

cmake, build, config, bindir, assets = sys.argv[1:]
with tempfile.TemporaryDirectory(prefix="pinkie install ") as directory:
    root = Path(directory)
    prefix = root / "prefix"
    install = [cmake, "--install", build, "--prefix", str(prefix)]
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
    assert (prefix / 'share/doc/pinkie-reborn/licenses/reborn-kit.txt').is_file()
    assert (prefix / 'share/applications/pinkie-reborn.desktop').is_file()
    assert (prefix / 'share/icons/hicolor/scalable/apps/pinkie-reborn.svg').is_file()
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
    # Exercise the actual window loop, rather than --frames' headless path.
    # Missing audio must not prevent a valid video backend from starting.
    window_env = dict(clean_env, SDL_VIDEO_DRIVER='dummy',
                      SDL_AUDIO_DRIVER='pinkie-unavailable', SDL_RENDER_DRIVER='software')
    with subprocess.Popen([command[0]], cwd=root, env=window_env,
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE) as process:
        try:
            error=b''
            with selectors.DefaultSelector() as selector:
                selector.register(process.stderr,selectors.EVENT_READ)
                deadline=time.monotonic()+10
                while b'audio unavailable; continuing without sound:' not in error:
                    assert process.poll() is None, (process.returncode,error)
                    assert time.monotonic()<deadline, ('startup readiness timeout',error)
                    if selector.select(.1):error+=os.read(process.stderr.fileno(),4096)
            try:
                process.communicate(timeout=0.2)
                raise AssertionError(f'windowed startup exited early: {process.returncode}')
            except subprocess.TimeoutExpired:
                process.terminate()
                process.communicate(timeout=5)
        finally:
            if process.poll() is None:
                process.terminate()
                process.communicate(timeout=5)
    moved = root / 'relocated installation'
    prefix.rename(moved)
    command[0] = str(moved / bindir / 'pinkie-reborn')
    subprocess.run(command, cwd=root, env=clean_env, check=True, timeout=15)
    user_assets = root / 'user-data/pinkie/assets/s1'
    user_assets.parent.mkdir(parents=True)
    shutil.move(str(moved / 'share/pinkie-reborn/assets/s1'), user_assets)
    subprocess.run(command, cwd=root, env=clean_env, check=True, timeout=15)

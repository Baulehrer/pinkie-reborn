#!/usr/bin/env python3
"""Opt-in private-data regression; use imported XDG_DATA_HOME, never upload fixtures."""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

p = argparse.ArgumentParser(description=__doc__)
p.add_argument('executable', type=Path)
p.add_argument('data_home', type=Path)
a = p.parse_args()
env = dict(os.environ, XDG_DATA_HOME=str(a.data_home.resolve()), SDL_AUDIODRIVER='dummy')
env.pop('PINKIE_ASSETS', None)
with tempfile.TemporaryDirectory(prefix='pinkie-wide-') as tmp:
    root = Path(tmp)
    replay = root / 'inputs.txt'
    replay.write_text('80 right\n20 right jump\n40 left\n20 fire\n')
    for level in ['S1L01', 'S2L01', 'S3L01', 'S4L01', 'S5L01', 'S1BOSS', 'S2BOSS', 'S3BOSS', 'S4BOSS', 'S5BOSS', 'ENDGAME']:
        outputs = []
        for wide in [False, True]:
            trace = root / f'{level}-{wide}.json'
            image = root / f'{level}-{wide}.ppm'
            cmd = [str(a.executable.resolve()), '--level', level, '--replay', str(replay),
                   '--trace', str(trace), '--screenshot', str(image)]
            if wide:
                cmd.append('--widescreen')
            subprocess.run(cmd, env=env, check=True, capture_output=True, timeout=30)
            outputs.append(trace.read_bytes())
            header = image.read_bytes().split(b'\n', 3)[:3]
            expected = b'456 256' if wide and level != 'ENDGAME' else b'320 256'
            if header != [b'P6', expected, b'255']:
                raise RuntimeError(f'{level}: unexpected image geometry {header}')
        if outputs[0] != outputs[1]:
            raise RuntimeError(f'{level}: simulation trace changed')
        print(f'{level}: 160 matching replay ticks and expected image geometry')

"""Portable save exchange without original game files."""
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

payload = b'PKSV\x00\x01' + bytes([5]) + b'S1L01'
payload += struct.pack('>IBBHBB', 12345, 2, 145, 777, 42, 1)
payload += bytes([1] + [0] * 99) + bytes(100) + bytes([7] * 100)
payload += bytes([0, 0, 0, 0, 1, 0, 0]) + struct.pack('>I', 0x83ef2) + bytes([0])
checksum = 2166136261
for byte in payload:
    checksum = ((checksum ^ byte) * 16777619) & 0xffffffff
fixture = payload + struct.pack('>I', checksum)
with tempfile.TemporaryDirectory(prefix='pinkie-save-cli-') as name:
    root = Path(name) / 'Grüße-東京'
    root.mkdir()
    env = dict(os.environ, XDG_DATA_HOME=str(root / 'data'))
    source, exported = root / 'source.pinkiesave', root / 'exported.pinkiesave'
    source.write_bytes(fixture)
    exe = str(Path(sys.argv[1]).resolve())
    for flag, file in [('--import-save', source), ('--export-save', exported)]:
        subprocess.run([exe, flag, str(file)], env=env, check=True, capture_output=True, timeout=30)
    assert exported.read_bytes() == fixture
    local = root / 'data/pinkie/progress.pinkiesave'
    assert local.read_bytes() == fixture
    source.write_bytes(b'broken save')
    result = subprocess.run([exe, '--import-save', str(source)], env=env, capture_output=True, timeout=30)
    assert result.returncode != 0 and local.read_bytes() == fixture
print('Portable save import/export, Unicode paths and failed-import preservation passed')

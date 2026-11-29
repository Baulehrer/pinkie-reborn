#!/usr/bin/env python3
"""Download one locked build dependency; reject any changed upstream content."""
import hashlib
import json
from pathlib import Path
import sys
import urllib.request

name, destination = sys.argv[1:]
item = json.loads(Path(__file__).with_name("dependencies.json").read_text())[name]
path = Path(destination)
path.parent.mkdir(parents=True, exist_ok=True)
if not path.exists() or hashlib.sha256(path.read_bytes()).hexdigest() != item["sha256"]:
    with urllib.request.urlopen(item["url"], timeout=120) as response:
        data = response.read()
    if hashlib.sha256(data).hexdigest() != item["sha256"]:
        raise SystemExit(f"Checksum mismatch for {name}; review the dependency lock")
    path.write_bytes(data)
print(path)

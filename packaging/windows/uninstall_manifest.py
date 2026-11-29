#!/usr/bin/env python3
"""Remove only files shipped by this installer; keep unrelated files/imports."""
from pathlib import Path
import sys

stage, output = map(Path, sys.argv[1:])

def escape(path):
    return str(path).replace("/", "\\").replace("$", "$$").replace('"', '$\\"')

files = sorted(path.relative_to(stage) for path in stage.rglob("*") if path.is_file())
directories = sorted((path.relative_to(stage) for path in stage.rglob("*") if path.is_dir()), key=lambda p: (-len(p.parts), str(p)))
lines = [f'  Delete "$INSTDIR\\{escape(path)}"' for path in files]
lines += [f'  RMDir "$INSTDIR\\{escape(path)}"' for path in directories]
lines += ['  Delete "$INSTDIR\\Uninstall.exe"', '  RMDir "$INSTDIR"']
output.write_text("\n".join(lines) + "\n", encoding="utf-8")

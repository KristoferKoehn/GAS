#!/usr/bin/env python3
"""Package GAS's runtime directory as a drop-in addon ZIP.

The archive contains addons/gas/... so it can be extracted at a Godot
project root. Before writing the archive, every library declared in
addons/gas/gas.gdextension is checked to exist inside the addon.

Usage:
    python package_addon.py
    python package_addon.py --output path/to/gas-addon.zip
"""

from __future__ import annotations

import argparse
import hashlib
import re
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent
ADDON = ROOT / "addons" / "gas"
DEFAULT_OUTPUT = ROOT / "dist" / "gas-addon.zip"


def declared_libraries() -> list[tuple[str, str]]:
    manifest = ADDON / "gas.gdextension"
    if not manifest.is_file():
        raise SystemExit(f"Missing extension manifest: {manifest}")
    entries: list[tuple[str, str]] = []
    section = ""
    for raw_line in manifest.read_text(encoding="utf-8").splitlines():
        line = raw_line.split(";", 1)[0].strip()
        if not line:
            continue
        if line.startswith("[") and line.endswith("]"):
            section = line[1:-1].strip().lower()
            continue
        if section != "libraries" or "=" not in line:
            continue
        key, value = line.split("=", 1)
        key = key.strip()
        value = value.strip()
        match = re.fullmatch(r'"([^"]+)"', value)
        if match is None:
            raise SystemExit(f"Unsupported library path syntax for {key}: {value}")
        entries.append((key, match.group(1)))
    if not entries:
        raise SystemExit("gas.gdextension does not declare any libraries.")
    return entries


def library_file(path: str) -> Path:
    if path.startswith("res://"):
        resolved = ROOT / path[len("res://") :]
    else:
        resolved = ADDON / path
    try:
        resolved.resolve().relative_to(ADDON.resolve())
    except ValueError:
        raise SystemExit(f"Library path points outside the addon: {path}") from None
    if not resolved.exists():
        raise SystemExit(f"Declared library is missing from the addon: {path}")
    return resolved


def iter_addon_files() -> list[Path]:
    files: list[Path] = []
    for path in sorted(ADDON.rglob("*")):
        if not path.is_file():
            continue
        relative = path.relative_to(ADDON)
        if any(part.startswith(".") or part == "__pycache__" for part in relative.parts):
            continue
        # Windows import libraries are linker byproducts, not runtime files.
        if relative.parent == Path("bin") and re.fullmatch(r"libgas\.windows\..*\.a", path.name):
            continue
        if path.suffix in {".pdb", ".exp", ".lib", ".ilk"}:
            continue
        files.append(path)
    return files


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=DEFAULT_OUTPUT)
    args = parser.parse_args()

    entries = declared_libraries()
    print("Declared libraries:")
    for key, value in entries:
        resolved = library_file(value)
        print(f"  {key} -> {resolved.relative_to(ROOT).as_posix()}")

    files = iter_addon_files()
    if not files:
        raise SystemExit("No files found to package.")

    output = args.output.resolve()
    output.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(output, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
        for path in files:
            relative = path.relative_to(ADDON).as_posix()
            archive.write(path, f"addons/gas/{relative}")

    digest = hashlib.sha256(output.read_bytes()).hexdigest()
    print(f"Packaged {len(files)} files -> {output} ({output.stat().st_size} bytes)")
    print(f"SHA-256: {digest}")
    return 0


if __name__ == "__main__":
    sys.exit(main())

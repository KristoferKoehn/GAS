#!/usr/bin/env python3
"""Build release-ready GAS addon archives from the current addon directory.

Outputs under dist/release-assets/:
  gas-addon.zip                      all platforms, drop-in addon
  gas-addon-windows-x86_64.zip      Windows-only drop-in addon
  gas-addon-linux-x86_64.zip        Linux-only drop-in addon
  gas-addon-macos-universal.zip     macOS-only drop-in addon
  gas-addon-android.zip             Android-only drop-in addon
  gas-addon-web.zip                 Web-only drop-in addon
  SHA256SUMS.txt

The platform-specific archives contain a filtered gas.gdextension that only
lists that platform's libraries. All declared libraries must already exist.
"""

from __future__ import annotations

import hashlib
import zipfile
from pathlib import Path

import package_addon as pa

ROOT = Path(__file__).resolve().parent
ADDON = ROOT / "addons" / "gas"
OUT = ROOT / "dist" / "release-assets"

GROUPS = {
    "windows-x86_64": ("windows.",),
    "linux-x86_64": ("linux.",),
    "macos-universal": ("macos.",),
    "android": ("android.",),
    "web": ("web.",),
}


def library_relative_path(value: str) -> Path:
    if not value.startswith("res://addons/gas/"):
        raise SystemExit(f"Unexpected library path outside addons/gas: {value}")
    return Path(value[len("res://addons/gas/") :])


def addon_relative_path(path: Path) -> str:
    return path.relative_to(ADDON).as_posix()


def filtered_manifest(entries: list[tuple[str, str]], prefixes: tuple[str, ...], label: str) -> str:
    manifest = (ADDON / "gas.gdextension").read_text(encoding="utf-8")
    config = manifest.split("[libraries]", 1)[0].rstrip()
    lines = [config, "", "[libraries]", "", f"; Filtered for {label} release archive."]
    for key, value in entries:
        if any(key.startswith(prefix) for prefix in prefixes):
            lines.append(f'{key} = "{value}"')
    return "\n".join(lines) + "\n"


def write_zip(path: Path, files: list[Path], replacements: dict[str, str] | None = None) -> None:
    replacements = replacements or {}
    with zipfile.ZipFile(path, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
        for file in files:
            relative = addon_relative_path(file)
            arcname = f"addons/gas/{relative}"
            if relative in replacements:
                archive.writestr(arcname, replacements[relative])
            else:
                archive.write(file, arcname)


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main() -> None:
    entries = pa.declared_libraries()
    for key, value in entries:
        pa.library_file(value)
    all_files = pa.iter_addon_files()
    OUT.mkdir(parents=True, exist_ok=True)
    for old in OUT.iterdir():
        if old.is_file():
            old.unlink()

    combined = OUT / "gas-addon.zip"
    write_zip(combined, all_files)
    generated = [combined]

    for label, prefixes in GROUPS.items():
        selected_entries = [(key, value) for key, value in entries if any(key.startswith(prefix) for prefix in prefixes)]
        if not selected_entries:
            raise SystemExit(f"No libraries found for group {label}.")
        allowed = {library_relative_path(value).as_posix() for _, value in selected_entries}
        filtered_files: list[Path] = []
        for file in all_files:
            relative = addon_relative_path(file)
            if relative == "gas.gdextension":
                filtered_files.append(file)
            elif relative.startswith("bin/") and relative not in allowed:
                continue
            else:
                filtered_files.append(file)
        archive_path = OUT / f"gas-addon-{label}.zip"
        write_zip(
            archive_path,
            filtered_files,
            {"gas.gdextension": filtered_manifest(entries, prefixes, label)},
        )
        generated.append(archive_path)

    checksums = []
    for archive_path in generated:
        checksums.append(f"{sha256(archive_path)}  {archive_path.name}")
    (OUT / "SHA256SUMS.txt").write_text("\n".join(checksums) + "\n", encoding="utf-8")

    for archive_path in generated:
        print(f"{archive_path.name}: {archive_path.stat().st_size} bytes")
    print(f"SHA256SUMS.txt written to {OUT}")


if __name__ == "__main__":
    main()

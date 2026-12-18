#!/usr/bin/env python3
"""Package the dsh-spout2 plugin into a release zip."""

from __future__ import annotations

import argparse
import hashlib
import sys
import zipfile
from pathlib import Path


def main() -> int:
    root = Path(__file__).resolve().parent.parent
    parser = argparse.ArgumentParser(description="Package dsh-spout2 release archive")
    parser.add_argument("--out", required=True, help="output zip path")
    parser.add_argument(
        "--build-dir",
        default=str(root / "build" / "spout2"),
        help="directory containing the built dsh-spout2.dll",
    )
    args = parser.parse_args()

    version = (root / "plugins" / "spout2" / "VERSION").read_text(encoding="utf-8").strip()
    build_dir = Path(args.build_dir).resolve()
    out_path = Path(args.out).resolve()
    out_path.parent.mkdir(parents=True, exist_ok=True)

    top = "dsh-spout2"
    entries = [
        (root / "plugins" / "spout2" / "README.md", f"{top}/README.md"),
        (root / "LICENSE", f"{top}/LICENSE"),
        (root / "LICENSES" / "BSD-2-Clause-Spout2.txt", f"{top}/LICENSES/BSD-2-Clause-Spout2.txt"),
        (root / "THIRD_PARTY_NOTICES.md", f"{top}/THIRD_PARTY_NOTICES.md"),
        (root / "CHANGELOG.md", f"{top}/CHANGELOG.md"),
        (root / "plugins" / "spout2" / "VERSION", f"{top}/VERSION"),
        (root / "plugins" / "spout2" / "docs" / "usage.md", f"{top}/docs/usage.md"),
        (
            root / "plugins" / "spout2" / "docs" / "images" / "manager-properties.png",
            f"{top}/docs/images/manager-properties.png",
        ),
        (build_dir / "dsh-spout2.dll", f"{top}/plugins/dsh-spout2.dll"),
        (
            root / "third_party" / "spout2" / "bin" / "x64" / "SpoutLibrary.dll",
            f"{top}/plugins/SpoutLibrary.dll",
        ),
        (
            root / "plugins" / "spout2" / "data" / "locale" / "en-US.ini",
            f"{top}/data/plugins/dsh-spout2/locale/en-US.ini",
        ),
        (
            root / "plugins" / "spout2" / "data" / "locale" / "zh-CN.ini",
            f"{top}/data/plugins/dsh-spout2/locale/zh-CN.ini",
        ),
    ]

    with zipfile.ZipFile(out_path, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as zf:
        for src, arc in entries:
            if not src.is_file():
                raise SystemExit(f"missing input file: {src}")
            info = zipfile.ZipInfo(arc, date_time=(2026, 12, 19, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o644 << 16
            zf.writestr(info, src.read_bytes(), compress_type=zipfile.ZIP_DEFLATED, compresslevel=9)

    with zipfile.ZipFile(out_path) as zf:
        bad = zf.testzip()
        if bad is not None:
            raise SystemExit(f"zip self-test failed at: {bad}")

    data = out_path.read_bytes()
    print(f"release: {out_path}")
    print(f"plugin: dsh-spout2")
    print(f"version: {version}")
    print(f"entries: {len(entries)}")
    print(f"size: {len(data)} bytes")
    print(f"sha256: {hashlib.sha256(data).hexdigest()}")
    return 0


if __name__ == "__main__":
    sys.exit(main())

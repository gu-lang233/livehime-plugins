#!/usr/bin/env python3
"""Package the dsh-python plugin into a release zip."""

from __future__ import annotations

import argparse
import hashlib
import sys
import zipfile
from pathlib import Path


def main() -> int:
    root = Path(__file__).resolve().parent.parent
    parser = argparse.ArgumentParser(description="Package dsh-python release archive")
    parser.add_argument("--out", required=True, help="output zip path")
    parser.add_argument(
        "--build-dir",
        default=str(root / "build" / "python"),
        help="directory containing dsh-python.dll, _obspython.pyd and obspython.py",
    )
    args = parser.parse_args()

    plugin_dir = root / "plugins" / "python"
    version = (plugin_dir / "VERSION").read_text(encoding="utf-8").strip()
    build_dir = Path(args.build_dir).resolve()
    out_path = Path(args.out).resolve()
    out_path.parent.mkdir(parents=True, exist_ok=True)

    top = "dsh-python"
    entries = [
        (plugin_dir / "README.md", f"{top}/README.md"),
        (root / "LICENSE", f"{top}/LICENSE"),
        (root / "LICENSES" / "LGPL-2.1-w32-pthreads.txt", f"{top}/LICENSES/LGPL-2.1-w32-pthreads.txt"),
        (plugin_dir / "THIRD_PARTY_NOTICES.md", f"{top}/THIRD_PARTY_NOTICES.md"),
        (root / "CHANGELOG.md", f"{top}/CHANGELOG.md"),
        (plugin_dir / "VERSION", f"{top}/VERSION"),
        (plugin_dir / "docs" / "usage.md", f"{top}/docs/usage.md"),
        (plugin_dir / "examples" / "hello_script.py", f"{top}/examples/hello_script.py"),
        (build_dir / "dsh-python.dll", f"{top}/plugins/dsh-python.dll"),
        (build_dir / "obspython.py", f"{top}/data/plugins/dsh-python/python/obspython.py"),
        (build_dir / "_obspython.pyd", f"{top}/data/plugins/dsh-python/python/_obspython.pyd"),
        (plugin_dir / "data" / "locale" / "en-US.ini", f"{top}/data/plugins/dsh-python/locale/en-US.ini"),
        (plugin_dir / "data" / "locale" / "zh-CN.ini", f"{top}/data/plugins/dsh-python/locale/zh-CN.ini"),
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
    print("plugin: dsh-python")
    print(f"version: {version}")
    print(f"entries: {len(entries)}")
    print(f"size: {len(data)} bytes")
    print(f"sha256: {hashlib.sha256(data).hexdigest()}")
    return 0


if __name__ == "__main__":
    sys.exit(main())

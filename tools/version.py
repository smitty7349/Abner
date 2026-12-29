"""Prepare the game label before compiling. Record it only after linking."""
import argparse
import hashlib
import json
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
record = root / "version.json"
header = root / "build/version.h"


def fingerprint():
    # Generated labels and the release record must never hash themselves.
    digest = hashlib.sha256()
    sources = sorted(p for p in (root / "src").iterdir() if p.suffix in (".cpp", ".h", ".hlsl", ".rc"))
    inputs = [*sources, root / "build.cmd",
              root / "tests/client.cpp", *sorted((root / "tests").glob("*_client.h")), root / "tools/version.py",
              root / "art/Abner.ico", root / "build/abner.bin"]
    for path in inputs:
        data = path.read_bytes()
        if path.suffix not in (".bin", ".ico"):
            data = data.replace(b"\r\n", b"\n")
        digest.update(path.relative_to(root).as_posix().encode() + b"\0")
        digest.update(hashlib.sha256(data).digest())
    return digest.hexdigest()


def version_for(previous, digest, part):
    saved = previous.get("sha256") if isinstance(previous, dict) else None
    if not isinstance(saved, str) or not re.fullmatch(r"[0-9a-f]{64}", saved):
        raise ValueError("Invalid sha256 in version.json")
    release = previous.get("version")
    fields = release.split(".") if isinstance(release, str) else []
    if len(fields) != 3 or not all(re.fullmatch(r"0|[1-9][0-9]{0,4}", n) for n in fields):
        raise ValueError("Expected major.minor.patch in version.json")
    parts = [int(n) for n in fields]
    if max(parts) > 65535:
        raise ValueError("Invalid Windows version in version.json")
    if saved != digest:
        parts[part] += 1
        for index in range(part + 1, 3):
            parts[index] = 0
        if parts[part] > 65535:
            raise ValueError("Windows version limit reached. Choose a larger milestone.")
    return ".".join(map(str, parts))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    level = parser.add_mutually_exclusive_group()
    level.add_argument("--minor", dest="part", action="store_const", const=1)
    level.add_argument("--major", dest="part", action="store_const", const=0)
    level.add_argument("--strategic", action="store_true", help="Combined 3.1 through 3.5 milestone")
    parser.set_defaults(part=2)
    parser.add_argument("--record", action="store_true", help="Save the release after a successful link")
    args = parser.parse_args()

    previous = json.loads(record.read_text(encoding="utf-8"))
    digest = fingerprint()
    release = version_for(previous, digest, args.part)
    if args.strategic and previous["version"].startswith("3.0.") and previous["sha256"] != digest:
        release = "3.5.0"
    label = f"v{release} + {digest[:8]}"
    content = (
        f'// Game inputs {digest}\n'
        f'#define ABNER_NUMERIC_VERSION {release.replace(".", ",")},0\n'
        f'#define ABNER_RELEASE "{release}"\n'
        f'#define ABNER_BUILD "{label}"\n'
        f'#define ABNER_TITLE L"Abner  |  {label}"\n'
    )
    if not args.record:
        header.write_text(content, encoding="ascii")
        print(f"Abner {label}")
    elif header.read_text(encoding="ascii") != content:
        raise ValueError("Build inputs or version changed during compilation. Rebuild the game.")
    elif previous["sha256"] != digest:
        updated = {"version": release, "sha256": digest}
        temp = record.with_suffix(".json.tmp")
        temp.write_text(json.dumps(updated, indent=2) + "\n", encoding="ascii")
        temp.replace(record)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError) as error:
        raise SystemExit(f"Abner version error: {error}") from error

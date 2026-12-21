"""Package or check the three player files from a completed Windows build."""
import argparse
import hashlib
import json
from pathlib import Path
import re
from tempfile import TemporaryDirectory
from zipfile import BadZipFile, ZIP_DEFLATED, ZipFile, ZipInfo
import zlib

root = Path(__file__).resolve().parents[1]
out = root / "out"


def inputs(side_by_side=False):
    release = json.loads((root / "version.json").read_text(encoding="utf-8"))
    version, digest = release["version"], release["sha256"]
    if not re.fullmatch(r"[0-9]+\.[0-9]+\.[0-9]+", version) or not re.fullmatch(r"[0-9a-f]{64}", digest):
        raise ValueError("Invalid release record")
    folder = out / f"Abner-v{version}" if side_by_side else out
    exe = (folder / "Abner.exe").read_bytes()
    pe = int.from_bytes(exe[60:64], "little")
    if exe[:2] != b"MZ" or exe[pe:pe + 6] != b"PE\0\0\x64\x86":
        raise ValueError("Expected an x64 Windows executable")
    # The resource compiler aligns the ProductVersion value on a DWORD.
    key = "ProductVersion\0".encode("utf-16le")
    expected = f"v{version} + {digest[:8]}\0".encode("utf-16le")
    if key + expected not in exe and key + b"\0\0" + expected not in exe:
        raise ValueError("The executable does not match version.json. Finish the game build first.")
    files = {
        "Abner.exe": exe,
        "PLAY.txt": (root / "docs/PLAY.txt").read_bytes(),
        "RELEASE.txt": (root / "docs/RELEASE.txt").read_bytes(),
    }
    if not all(files.values()):
        raise ValueError("A required player file is empty")
    heading = files["RELEASE.txt"].splitlines()[0].rstrip()
    if not heading.endswith(f"VERSION {version}".encode("ascii")):
        raise ValueError(f"The release notes must match version.json (VERSION {version}).")
    return f"Abner-v{version}-Windows-x64.zip", files


def checksum(path):
    return f"{hashlib.sha256(path.read_bytes()).hexdigest()}  {path.name}\n".encode("ascii")


def verify(path, sidecar, files):
    if sidecar.read_bytes() != checksum(path):
        raise ValueError("SHA-256 mismatch")
    with ZipFile(path) as archive:
        if archive.namelist() != list(files):
            raise ValueError("Unexpected ZIP contents")
        for name, data in files.items():
            if archive.read(name) != data:
                raise ValueError(f"{name} differs from the build")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="Verify the existing ZIP without writing files")
    parser.add_argument("--side-by-side", action="store_true",
                        help="Use out/Abner-vVERSION/Abner.exe while a previous version is running")
    args = parser.parse_args()
    name, files = inputs(args.side_by_side)
    path, sidecar = out / name, out / (name + ".sha256")
    if not args.check:
        with TemporaryDirectory(dir=out) as staging:
            package, sha = Path(staging) / name, Path(staging) / sidecar.name
            with ZipFile(package, "w") as archive:
                for member, data in files.items():
                    # Use fixed timestamps and no local paths, owners or permissions.
                    info = ZipInfo(member)
                    info.create_system = 0
                    info.external_attr = 0x20
                    archive.writestr(info, data, compress_type=ZIP_DEFLATED, compresslevel=9)
            sha.write_bytes(checksum(package))
            verify(package, sha, files)
            package.replace(path)
            sha.replace(sidecar)
    verify(path, sidecar, files)
    print(f"Verified {path} and {sidecar.name}")
    print(sidecar.read_text(encoding="ascii").strip())


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, TypeError, KeyError, BadZipFile, zlib.error) as error:
        raise SystemExit(f"Package error: {error}") from error

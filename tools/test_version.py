"""Exercise the two build steps in a disposable Abner source tree."""

import json
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory
import unittest


class VersionTest(unittest.TestCase):
    def setUp(self):
        temp = TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        for name in ("src", "build", "art", "tests", "tools"):
            (self.root / name).mkdir()
        for name in ("build.cmd", "tests/client.cpp", "tests/campaign_client.h", "art/Abner.ico", "build/abner.bin"):
            (self.root / name).write_bytes(b"sample")
        shutil.copyfile(Path(__file__).with_name("version.py"), self.root / "tools/version.py")
        self.source = self.root / "src/game.cpp"
        self.source.write_bytes(b"initial\n")
        self.header = self.root / "build/version.h"
        self.record = self.root / "version.json"
        self.record.write_text(json.dumps({"version": "0.3.0", "sha256": "0" * 64}))

    def cli(self, *args, fail=False):
        result = subprocess.run([sys.executable, "tools/version.py", *args], cwd=self.root,
                                capture_output=True, text=True)
        self.assertEqual(result.returncode != 0, fail, result.stdout + result.stderr)

    def build(self, expected, *args):
        self.cli(*args)
        self.cli("--record", *args)
        saved = json.loads(self.record.read_text())
        self.assertEqual(saved["version"], expected)
        header = self.header.read_text()
        self.assertIn(f'#define ABNER_NUMERIC_VERSION {expected.replace(".", ",")},0', header)
        self.assertIn(f'#define ABNER_BUILD "v{expected} + {saved["sha256"][:8]}"', header)
        return header

    def test_retries_and_identical_rebuilds(self):
        before = self.record.read_bytes()
        self.cli()  # A failed compile never runs the record step.
        self.assertEqual(self.record.read_bytes(), before)
        first = self.build("0.3.1")
        self.source.write_bytes(b"initial\r\n")
        self.assertEqual(first, self.build("0.3.1"))
        (self.root / "build/abner.bin").write_bytes(b"updated models")
        self.build("0.3.2")
        (self.root / "tests/campaign_client.h").write_bytes(b"changed")
        self.build("0.3.3")
        (self.root / "tests/command_client.h").write_bytes(b"new client tests")
        self.build("0.3.4")

    def test_milestones_reset_lower_numbers_once(self):
        self.record.write_text(json.dumps({"version": "0.3.9", "sha256": "0" * 64}))
        self.build("0.3.10")
        self.source.write_bytes(b"new maps")
        minor = self.build("0.4.0", "--minor")
        self.assertEqual(minor, self.build("0.4.0", "--minor"))
        self.source.write_bytes(b"tuning")
        self.build("0.4.1")
        self.source.write_bytes(b"stable")
        self.build("1.0.0", "--major")

    def test_stale_or_damaged_header_cannot_advance_record(self):
        before = self.record.read_bytes()
        self.cli()
        self.source.write_bytes(b"edited during compilation")
        self.cli("--record", fail=True)
        self.cli()
        self.header.write_text("broken")
        self.cli("--record", fail=True)
        self.assertEqual(self.record.read_bytes(), before)

    def test_missing_or_invalid_record_cannot_restart_numbering(self):
        self.record.unlink()
        self.cli(fail=True)
        self.assertFalse(self.record.exists())
        for version, digest in [("0.3.0", "short"), ("0.3", "0" * 64), ("0.3.65536", "0" * 64)]:
            with self.subTest(version=version, digest=digest):
                self.record.write_text(json.dumps({"version": version, "sha256": digest}))
                self.cli(fail=True)
                self.assertFalse(self.header.exists())


if __name__ == "__main__":
    unittest.main()

"""Offline checks for the Sculta sample and overlay. Run with Python 3.9+."""

import json
from pathlib import Path
import struct
from tempfile import TemporaryDirectory
import unittest

import pack


BASE = pack.ROOT / "art/roster.bin"
SAMPLE = (pack.ASSETS / "Seam.glb").read_bytes()


def change_scene(edit):
    scene, buffer = pack.parse_scene(SAMPLE)
    edit(scene)
    text = json.dumps(scene).encode()
    text += b" " * (-len(text) % 4)
    return (struct.pack("<4sIII4s", b"glTF", 2, 28 + len(text) + len(buffer), len(text), b"JSON")
            + text + struct.pack("<I4s", len(buffer), b"BIN\0") + buffer)


class OverlayTest(unittest.TestCase):
    def setUp(self):
        scratch = pack.ROOT / "tmp"
        scratch.mkdir(exist_ok=True)
        temp = TemporaryDirectory(prefix="sculta-test-", dir=scratch)
        self.addCleanup(temp.cleanup)
        self.folder = Path(temp.name)
        self.asset = self.folder / "Seam.glb"
        self.asset.write_bytes(SAMPLE)
        self.output = self.folder / "output.bin"

    def test_only_seam_changes(self):
        before = dict(pack.records(BASE.read_bytes()))
        pack.pack(BASE, self.output, self.folder)
        after = dict(pack.records(self.output.read_bytes()))
        self.assertEqual([k for k in before if before[k] != after[k]], ["Seam"])
        verts = list(struct.iter_unpack("<10f", after["Seam"][4:]))
        self.assertEqual({v[-1] for v in verts}, {0, 3, 5})
        self.assertLess(min(v[1] for v in verts), 0)
        self.assertGreater(max(v[1] for v in verts), 1)
        self.assertLess(max(abs(v[2]) for v in verts), 1.5)
        second = self.folder / "second.bin"
        pack.pack(self.output, second, self.folder)
        self.assertEqual(self.output.read_bytes(), second.read_bytes())

    def test_two_models_preserve_roster_and_carrier_conventions(self):
        (self.folder / "ShieldPack.glb").write_bytes((pack.ASSETS / "ShieldPack.glb").read_bytes())
        pack.pack(BASE, self.output, self.folder)
        before = dict(pack.records(BASE.read_bytes()))
        after = dict(pack.records(self.output.read_bytes()))
        self.assertEqual(len(after), 40)
        self.assertEqual({k for k in before if before[k] != after[k]}, {"Seam", "ShieldPack"})

        original = list(struct.iter_unpack("<10f", before["ShieldPack"][4:]))
        carrier = list(struct.iter_unpack("<10f", after["ShieldPack"][4:]))
        for axis in range(3):
            self.assertEqual(min(v[axis] for v in carrier), min(v[axis] for v in original))
            self.assertEqual(max(v[axis] for v in carrier), max(v[axis] for v in original))
        # Rotating lens = light/plasma. Rotating halo = team/light.
        self.assertEqual({v[9] for v in carrier}, {0, 1, 2, 4, 5, 12, 14, 21, 22})
        for tag in {v[9] for v in original}:
            if tag >= 10:
                for bound in (min, max):
                    self.assertAlmostEqual(bound(v[1] for v in original if v[9] == tag),
                                           bound(v[1] for v in carrier if v[9] == tag), delta=.001)
            old = sorted({v[6:9] for v in original if v[9] == tag})
            new = sorted({v[6:9] for v in carrier if v[9] == tag})
            self.assertEqual(len(old), len(new))
            for old_rgb, new_rgb in zip(old, new):
                for old_channel, new_channel in zip(old_rgb, new_rgb):
                    self.assertAlmostEqual(old_channel, new_channel, delta=.001)

    def test_rejects_invalid_bundle_and_alias(self):
        base = self.folder / "base.bin"
        for invalid in (b"MESH", b"ABN1", b"ABN1\x02\0\0\0", BASE.read_bytes() + b"x"):
            base.write_bytes(invalid)
            with self.assertRaises(ValueError):
                pack.pack(base, self.output, self.folder)
            self.assertFalse(self.output.exists())
        base.write_bytes(BASE.read_bytes())
        with self.assertRaisesRegex(ValueError, "separate"):
            pack.pack(base, base, self.folder)
        self.assertEqual(base.read_bytes(), BASE.read_bytes())

    def test_bad_scene_preserves_last_output(self):
        self.output.write_bytes(b"prior build")
        scene, buffer = pack.parse_scene(SAMPLE)
        invalid_position = bytearray(SAMPLE)
        offset = len(SAMPLE) - len(buffer) + scene["bufferViews"][0]["byteOffset"]
        struct.pack_into("<f", invalid_position, offset, float("nan"))
        for invalid in (
            SAMPLE[:-8], invalid_position,
            change_scene(lambda s: s["nodes"][0].update(translation=[0, 1, 0])),
            change_scene(lambda s: s["asset"]["extras"].update(sculta_yup=False)),
            change_scene(lambda s: s["accessors"][0].update(count=1000000)),
            change_scene(lambda s: s["meshes"][0]["primitives"][0].update(indices=-1)),
        ):
            self.asset.write_bytes(invalid)
            with self.assertRaisesRegex(ValueError, "Seam.glb"):
                pack.pack(BASE, self.output, self.folder)
            self.assertEqual(self.output.read_bytes(), b"prior build")

    def test_unknown_name_has_no_slot(self):
        self.asset.rename(self.folder / "Typo.glb")
        with self.assertRaisesRegex(ValueError, "Unknown roster name"):
            pack.pack(BASE, self.output, self.folder)
        self.assertFalse(self.output.exists())

    def test_motion_preserves_material(self):
        def moving(scene):
            for mesh in scene["meshes"]:
                mesh["name"] = "motion2_" + mesh["name"]
        record = pack.mesh_record(change_scene(moving))
        self.assertEqual({v[-1] for v in struct.iter_unpack("<10f", record[4:])}, {20, 23, 25})


if __name__ == "__main__":
    unittest.main()

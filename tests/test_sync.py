# SPDX-License-Identifier: MIT
from contextlib import ExitStack, redirect_stdout
from io import StringIO
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from sync import stamped, sync


class SnapshotTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.src = self.root / "Cuero/Source"
        self.src.mkdir(parents=True)
        (self.src / "DistrhoPluginInfo.h").touch()
        self.target = self.src / "vendor/pulso/art"
        capture = ExitStack()
        capture.enter_context(redirect_stdout(StringIO()))
        self.addCleanup(capture.close)

    def test_check_and_update(self):
        self.assertFalse(sync(self.root, ["Cuero"]))
        self.assertFalse(self.target.exists())
        self.assertTrue(sync(self.root, ["Cuero"], write=True))
        self.assertEqual({p.name for p in self.target.iterdir()},
                         {"geometry.hpp", "hand_drum.hpp", "congas.hpp", "LICENSE"})
        header = self.target / "congas.hpp"
        header.write_bytes(stamped(b"an older revision"))
        self.assertFalse(sync(self.root, ["Cuero"]))
        self.assertTrue(sync(self.root, ["Cuero"], write=True))
        self.assertTrue(sync(self.root, ["Cuero"]))

    def test_no_overwrite_on_local_edits(self):
        sync(self.root, ["Cuero"], write=True)
        edited = self.target / "geometry.hpp"
        edited.write_text("local changes")
        older = self.target / "congas.hpp"
        older.write_bytes(stamped(b"old"))
        with self.assertRaisesRegex(ValueError, "Local changes"):
            sync(self.root, ["Cuero"], write=True)
        self.assertEqual(older.read_bytes(), stamped(b"old"))
        self.assertEqual(edited.read_text(), "local changes")

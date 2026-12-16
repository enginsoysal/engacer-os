"""Fault-inject copies of real inputs. No build or guest state is altered."""
from pathlib import Path
import json
import sys
from tempfile import TemporaryDirectory
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools/licenses'))
import check
import source_kit


class Inventory(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.temp = TemporaryDirectory()
        cls.root = Path(cls.temp.name)
        for name in check.PINS:
            dst = cls.root / name
            dst.parent.mkdir(parents=True, exist_ok=True)
            dst.write_bytes((ROOT / name).read_bytes())
        check.inventory(cls.root)

    @classmethod
    def tearDownClass(cls):
        cls.temp.cleanup()

    def test_modified_bearssl_source(self):
        path = self.root / 'third_party/bearssl/inc/bearssl.h'
        before = path.read_bytes()
        try:
            path.write_bytes(before + b' ')
            with self.assertRaisesRegex(ValueError, 'Changed file.*bearssl.h'):
                check.inventory(self.root)
        finally:
            path.write_bytes(before)

    def test_missing_license(self):
        path = self.root / 'third_party/libmspack/COPYING.LIB'
        before = path.read_bytes()
        try:
            path.unlink()
            with self.assertRaisesRegex(ValueError, 'missing files.*COPYING.LIB'):
                check.inventory(self.root)
        finally:
            path.write_bytes(before)

    def test_added_package(self):
        path = self.root / 'third_party/extra.bin'
        try:
            path.write_bytes(b'unknown')
            with self.assertRaisesRegex(ValueError, 'Unreviewed.*extra.bin'):
                check.inventory(self.root)
        finally:
            path.unlink()

    def test_mixed_requirement_line_endings(self):
        path = self.root / 'tools/requirements-desktop.txt'
        before = path.read_bytes()
        try:
            lines = before.splitlines(keepends=True)
            path.write_bytes(b''.join(lines[:3]) + b''.join(lines[3:]).replace(b'\n', b'\r\n'))
            with self.assertRaisesRegex(ValueError, 'Changed file tools/requirements-desktop'):
                check.inventory(self.root)
        finally:
            path.write_bytes(before)

    def test_swapped_website_license(self):
        path = self.root / 'website/public/vendor/marked-LICENSE.txt'
        before = path.read_bytes()
        try:
            path.write_bytes((self.root / 'LICENSE').read_bytes())
            with self.assertRaisesRegex(ValueError, 'Changed file.*marked-LICENSE'):
                check.inventory(self.root)
        finally:
            path.write_bytes(before)

    def test_spoofed_source_set(self):
        original = json.loads((ROOT / 'evidence/b04/results.json').read_bytes())
        manifest = self.root / 'fake.json'
        inputs = {str(i): '0' * 64 for i in range(original['sources_checked'])}
        manifest.write_text(json.dumps(dict(source_commit=original['commit'], build_id=original['build_id'],
                                            artifacts=original['media'], source_sha256=inputs)))
        with self.assertRaisesRegex(ValueError, 'Unreviewed source set'):
            source_kit.create('b04', manifest, self.root)
        self.assertFalse((self.root / 'b04-source.zip').exists())


if __name__ == '__main__':
    unittest.main(verbosity=2)

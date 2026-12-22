"""Host-only checks against copies of the original X10 receipts."""
import json
from pathlib import Path
import re
import shutil
import tempfile
import unittest

from x10_controls import check


class Evidence(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.folder = Path(temp.name)
        original = Path(__file__).resolve().parents[2] / 'evidence/x10'
        for path in original.iterdir():
            if path.is_file() and path.suffix != '.png':
                shutil.copyfile(path, self.folder / path.name)

    def get(self, name):
        return json.loads((self.folder / name).read_bytes())

    def put(self, name, data):
        (self.folder / name).write_bytes(json.dumps(data).encode())

    def reject(self, reason):
        with self.assertRaisesRegex(ValueError, reason):
            check(self.folder)

    def test_reference(self):
        self.assertEqual(check(self.folder)['commit'], self.get('results.json')['commit'])

    def test_no_install(self):
        row = self.get('generate.json')
        self.put('cmake.json', {k: row[k] for k in ('media', 'build_id', 'commit')}
                 | {'error': 'installation failed'})
        self.reject('installation')

    def test_review_only(self):
        row = self.get('cmake.json')
        self.put('cmake.json', row | {'install_log': row['review']})
        self.reject('installation')

    def test_empty_output(self):
        self.put('cmake.json', self.get('cmake.json') | {'install_output': ''})
        self.reject('installation')

    def test_other_msi(self):
        self.put('cmake.json', self.get('cmake.json') | {'sha256': '0'*64})
        self.reject('MSI')

    def test_changed_media(self):
        self.put('cmake.json', self.get('cmake.json') | {'media': {}})
        self.reject('identity')

    def test_raw_log_without_completion(self):
        path = self.folder / 'cmake-install.txt'
        path.write_bytes(path.read_bytes().replace(b'Application files, registry values and shortcuts were installed and verified.', b'Installation failed.'))
        self.reject('installation')


if __name__ == '__main__':
    unittest.main()

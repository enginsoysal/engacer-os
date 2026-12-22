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

    def mutate_log(self, name, event, change):
        path = self.folder / (name + '.txt')
        lines = path.read_text().splitlines()
        i = next(i for i,s in enumerate(lines) if s.startswith(event))
        lines[i:i+1] = change(lines[i])
        path.write_bytes(('\n'.join(lines)+'\n').encode())

    def test_false_api(self):
        self.put('api.json', self.get('api.json') |
                 {'trace': ['M8_JOB_FAILED code=1','M8_JOB_DONE code=0x0000000000000000']})
        self.reject('api trace')

    def test_conflicting_exit(self):
        self.mutate_log('cold','M142_CHILD_EXIT',lambda s:[s,s[:-1]+'1'])
        self.reject('process order')

    def test_wrong_exit(self):
        self.mutate_log('cold','M142_CHILD_EXIT',lambda s:[s[:-1]+'1'])
        self.reject('child exit')

    def test_missing_root_exit(self):
        self.mutate_log('cold','M142_ROOT_EXIT',lambda s:[])
        self.reject('process order')

    def test_duplicate_success(self):
        self.mutate_log('api','M8_JOB_DONE',lambda s:[s,s])
        self.reject('process order')

    def test_wrong_pid(self):
        self.mutate_log('cmake-install','M142_ROOT_EXIT',lambda s:[s.replace('8 code','7 code')])
        self.reject('review continuity|root exit')

    def test_refusal_also_success(self):
        self.mutate_log('refusal','M8_JOB_FAILED',lambda s:[s,'M8_JOB_DONE code=0x0000000000000000'])
        self.reject('process order')

    def test_wrong_build(self):
        self.mutate_log('cold','M7_DESKTOP_READY',lambda s:[s+'0'])
        self.reject('build')

    def test_root_child_same_pid(self):
        p = self.folder/'cold.txt'
        p.write_bytes(p.read_bytes().replace(b'pid=0x0000000000000009', b'pid=0x0000000000000008'))
        self.reject('child pid')

    def test_renumbered_child(self):
        path = self.folder / 'cold.txt'
        path.write_bytes(path.read_bytes().replace(b'pid=0x0000000000000009', b'pid=0x00000000000000fa'))
        self.assertEqual(check(self.folder)['child'], '0x00000000000000fa')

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

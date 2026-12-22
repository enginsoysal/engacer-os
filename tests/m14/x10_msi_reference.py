"""Independent Windows/Python 3.12 reader for the two pinned default MSI selections."""
import hashlib
import os
from pathlib import Path
import re
import subprocess
import tempfile

from x10_disk import require

SEVEN = Path(__file__).resolve().parents[2] / 'third_party/7zip/7z2606-x64.msi'
CMAKE_SHA = '0041a25845bc8c399b42d20f836616cb0b7020a8605348c089563bbc0c023356'
SEVEN_SHA = '6dc822569e777d9a3ecd5ffcbc22b55600af87e6c5d9810a64e8566cf5a4af9f'


def sha(data):
    return hashlib.sha256(data).hexdigest()


def reference(msi, pinned):
    import msilib
    require(pinned in (CMAKE_SHA, SEVEN_SHA), 'unsupported package profile')
    raw = Path(msi).read_bytes()
    require(sha(raw) == pinned, 'package digest')
    with tempfile.TemporaryDirectory() as tmp:
        package = Path(tmp)/'original.msi'
        package.write_bytes(raw)
        db = msilib.OpenDatabase(str(package), msilib.MSIDBOPEN_READONLY)

        def table(name):
            view = db.OpenView('SELECT * FROM ' + chr(96) + name + chr(96))
            view.Execute(None)
            while (row := view.Fetch()):
                yield tuple(row.GetString(i+1) for i in range(row.GetFieldCount()))
            view.Close()

        props = dict(table('Property'))
        root = '/Applications/Windows/' + props['ProductCode']
        features = {key for key, parent, title, description, display, level, directory, attr
                    in table('Feature') if 0 < int(level) <= int(props.get('INSTALLLEVEL', '1'))}
        selected = {component for feature, component in table('FeatureComponents') if feature in features}
        components = {k:(directory, condition) for k, guid, directory, attr, condition, key
                      in table('Component') if k in selected}
        dirs = {key:(parent, name) for key, parent, name in table('Directory')}
        anchor = props.get('WIXUI_INSTALLDIR', 'INSTALLDIR')
        require(anchor in dirs, 'install directory')

        def leaf(s):
            name = s.split(':')[0].split('|')[-1]
            require(name not in ('', '.', '..') and '/' not in name and '\\' not in name, 'invalid leaf')
            return name

        def relative(directory):
            parts = []
            seen = set()
            while directory != anchor:
                require(directory not in seen and directory in dirs, 'unresolved directory')
                seen.add(directory)
                directory, name = dirs[directory]
                if name != '.':
                    parts.append(leaf(name))
            return list(reversed(parts))

        folders = set()
        if any(row[0]=='CreateFolder' for row in table('_Tables')):
            for directory, comp in table('CreateFolder'):
                if comp not in selected:
                    continue
                condition = components[comp][1]
                # The pinned profiles only use conjunctions of property-presence tests here.
                enabled = True
                for term in condition.split(' AND ') if condition else ():
                    match = re.fullmatch(r'(NOT )?([A-Za-z_][A-Za-z_0-9.]*)', term)
                    require(match, 'unsupported directory condition')
                    enabled &= bool(props.get(match[2])) != bool(match[1])
                if enabled and directory != anchor:
                    folders.add('/'.join(relative(directory)))
        targets = {}
        for key, comp, filename, size, version, lang, flags, seq in table('File'):
            if comp not in selected:
                continue
            directory, condition = components[comp]
            require(not condition, 'conditional payload unsupported')
            require(re.fullmatch(r'[\w.]+',key), 'unsafe CAB key')
            targets[key] = ('/'.join(relative(directory)+[leaf(filename)]), int(size))
        require(targets and len({p.casefold() for p,n in targets.values()}) == len(targets),
                'missing or ambiguous targets')
        del db
        tool = Path(os.environ['ProgramFiles'])/'7-Zip/7z.exe'
        # CAB identifiers can end in periods. Never materialize them as NTFS names.
        listing = subprocess.check_output([tool,'l','-slt','-ba','-sccUTF-8',package],
                                          timeout=60).decode('utf-8')
        members = re.findall(r'^Path = ([^\r\n]+)\r?\nSize = (\d+)', listing, re.M)
        require(len(members) == len(targets) and {k for k,n in members} == set(targets),
                'CAB selection mismatch')
        raw_files = subprocess.check_output([tool,'x','-so',package],timeout=180)
        offset = 0
        files = {}
        for key, length in members:
            path, size = targets[key]
            data = raw_files[offset:offset+size]
            offset += size
            require(len(data) == size == int(length), 'MSI size ' + path)
            files[path] = dict(key=key, size=size, sha256=sha(data))
        require(offset == len(raw_files), 'extra CAB data')
        return dict(root=root, features=sorted(features), files=files, sha256=pinned, folders=sorted(folders),
                    alias='C:\\Program Files\\'+leaf(dirs[anchor][1]), anchor=anchor,
                    properties={k:props[k] for k in ('ProductCode','ProductName','ProductVersion',
                                                    'UpgradeCode','Manufacturer')})

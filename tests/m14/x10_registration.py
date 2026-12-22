"""Read the installed X10 transaction format independently of Engacer code."""
import hashlib
import struct
from x10_disk import read, require


def check(ok, reason):
    require(ok, 'product.bin: ' + reason)


def text(field):
    value, end, rest = field.partition(b'\0')
    check(end and not any(rest), 'string')
    return value.decode('utf-8')


def registration(stream, entries, ref):
    root = ref['root'] + '/'
    props = ref['properties']
    user = '/Users/Owner'
    cache = '.EngacerMSI/source.msi'

    def fetch(path):
        require(path in entries, 'missing ' + path)
        return read(stream, entries[path])

    data = fetch(root+'product.bin')
    check(1024 <= len(data) <= 4*1024*1024, 'header')
    magic, schema, size, total, *counts = struct.unpack_from('<Q8I',data)
    check(magic == 0x314e58544d474e45 and schema == 1 and size == len(data), 'header')
    check(data[72:104] == hashlib.sha256(data[:72]+bytes(32)+data[104:]).digest(), 'checksum')
    check(data[40:72].hex() == ref['sha256'], 'source')
    check(not any(data[928:1024]), 'unexpected dependency or reserved bytes')
    check(total == sum(counts) and total <= 12832, 'counts')
    for start, end, name in [(104,144,'ProductCode'), (656,752,'ProductName'),
                             (752,784,'ProductVersion'), (784,880,'Manufacturer'), (880,920,'UpgradeCode')]:
        check(text(data[start:end]) == props[name], name)
    check(text(data[144:400]) == user and user in entries and entries[user][3] == 2, 'owner')
    check(text(data[400:656]) == ref['alias'], 'alias')
    generation = int.from_bytes(data[920:928],'little')
    counter = fetch('/Data/Windows/InstallGenerations/'+props['ProductCode'])
    check(generation > 0 and data[920:928] == counter, 'generation')
    for path, entry in entries.items():
        if path.startswith(root):
            name = path[len(root):]
            if name in ('.EngacerMSI', '.EngacerMSI/stage') and entry[3] == 2:
                continue
            if name == cache:
                continue
            if (name.startswith('.EngacerMSI/') or name == 'install.plan'
                    or name.endswith(('.tmp','.partial'))):
                raise ValueError('temporary ' + name)
    cached = fetch(root+cache)
    require(hashlib.sha256(cached).hexdigest() == ref['sha256'], 'cached MSI')
    seen = [0]*5
    files, links, properties = set(), set(), {}
    offset = 1024
    for _ in range(total):
        check(offset+8 <= size, 'truncated record')
        kind, length = struct.unpack_from('<II',data,offset)
        check(1 <= kind <= 5 and length >= 16 and length%8 == 0 and offset+length <= size, 'record')
        seen[kind-1] += 1
        v = data[offset+8:offset+length]
        offset += length
        if kind in (1,3):
            check(len(v) == 304, 'file record')
            name = text(v[:256])
            check(all(s not in ('','.','..') for s in name.split('/')), 'path')
            digest = v[256:288].hex()
            n, flags, reserved = struct.unpack_from('<QII',v,288)
            check(not reserved, 'reserved')
            if kind == 3:
                check(flags <= 2 and name not in links, 'link')
                links.add(name)
                base = (user+'/', '/Data/Windows/Common/Programs/', root)[flags]
                content = fetch(base+name)
                check(len(content) == n and hashlib.sha256(content).hexdigest() == digest, 'link '+name)
            else:
                check(name not in files, 'duplicate file')
                files.add(name)
                if flags == 8:
                    entry = entries.get(root+name)
                    check(name in ref['folders'] and entry and entry[3] == 2 and entry[1] == n == 0
                          and digest == hashlib.sha256(b'').hexdigest(), 'directory '+name)
                elif name == cache:
                    check(flags == 4 and digest == ref['sha256'] and n == len(cached), 'cache record')
                else:
                    expected = ref['files'].get(name)
                    check(flags == 1 and expected and n == expected['size']
                          and digest == expected['sha256'], 'payload '+name)
            continue
        if kind == 5:
            a,b = struct.unpack_from('<II',v)
            used = 8+a+b
            check(a >= 2 and b >= 1 and used <= len(v), 'property')
            key = text(v[8:8+a])
            check(key not in properties, 'duplicate property')
            properties[key] = text(v[8+a:used])
        else:
            header = 40 if kind == 2 else 16
            check(len(v) >= header, 'registry header')
            hive,view = struct.unpack_from('<II',v)
            check(hive in (1,2) and view in (32,64), 'registry view')
            if kind == 2:
                after,before,a,b = struct.unpack_from('<4I',v,16)
                used = header+a+b+after+before
                check(b and used <= len(v), 'registry lengths')
                text(v[header+a:header+a+b])
            else:
                a,reserved = struct.unpack_from('<II',v,8)
                used = header+a
                check(not reserved, 'key reserved')
            check(used <= len(v) and text(v[header:header+a]), 'registry key')
        check(len(v)-used < 8 and not any(v[used:]), 'padding')
    check(offset == size and seen == counts, 'record totals')
    check(files == set(ref['files']) | set(ref['folders']) | {cache}, 'ownership')
    check(props.items() <= properties.items(), 'product properties')
    check(properties.get(ref['anchor'], '').rstrip('\\') == ref['alias'], 'install directory')
    return dict(identity=props, owner=user, alias=ref['alias'], install_generation=generation,
                records=total, files=counts[0], registry=counts[1], shortcuts=counts[2],
                keys=counts[3], properties=counts[4], sha256=hashlib.sha256(data).hexdigest())

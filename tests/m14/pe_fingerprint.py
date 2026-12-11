"""Reproduce the native Windows loader source-image fingerprint."""

import struct


def fingerprint(data):
    pe=struct.unpack_from('<I',data,60)[0]
    sections=struct.unpack_from('<H',data,pe+6)[0]
    options=struct.unpack_from('<H',data,pe+20)[0]
    header=struct.unpack_from('<I',data,pe+24+60)[0]
    value=2166136261
    ranges=[data[:header]]
    for i in range(sections):
        size,offset=struct.unpack_from('<II',data,pe+24+options+i*40+16)
        ranges.append(data[offset:offset+size])
    for block in ranges:
        for byte in block:value=((value^byte)*16777619)&0xffffffff
    return value

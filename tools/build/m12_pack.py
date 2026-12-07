"""Original bounded LZ4 block encoder for independent 4096-byte install pages.

No dictionary survives a page. Legacy raw/zero records remain valid; only M12
opts into compressed records. The decoder validates the whole page before I/O.
"""
import struct


def _greedy(page):
    assert len(page) == 4096
    out = bytearray(); matches = {}; anchor = i = 0
    def length(n):
        while n >= 255: out.append(255); n -= 255
        out.append(n)
    while i + 4 <= len(page):
        key = page[i:i+4]; old = matches.get(key); matches[key] = i
        if old is None: i += 1; continue
        end = i + 4
        while end < len(page) and page[old + end-i] == page[end]: end += 1
        literals = i-anchor; count = end-i-4
        out.append((min(literals,15)<<4)|min(count,15))
        if literals >= 15: length(literals-15)
        out.extend(page[anchor:i]); out.extend(struct.pack('<H',i-old))
        if count >= 15: length(count-15)
        i = anchor = end
    literals = len(page)-anchor
    out.append(min(literals,15)<<4)
    if literals >= 15: length(literals-15)
    out.extend(page[anchor:])
    return bytes(out)


def _chained(page, depth=8, lazy=False):
    """Bound the candidates per four-byte key within one page."""
    assert len(page) == 4096
    out = bytearray(); matches = {}; anchor = i = 0
    def length(n):
        while n >= 255: out.append(255); n -= 255
        out.append(n)
    def remember(at):
        if at + 4 > 4096: return
        key = page[at:at+4]; chain = matches.setdefault(key, [])
        chain.append(at)
        if len(chain) > depth: del chain[0]
    def longest(at):
        old = None; end = at + 3
        for candidate in reversed(matches.get(page[at:at+4], ())):
            stop = at + 4
            while stop < 4096 and page[candidate+stop-at] == page[stop]: stop += 1
            if stop > end: old, end = candidate, stop
            if end == 4096: break
        return old, end

    while i + 4 <= 4096:
        old, end = longest(i)
        remember(i)
        if old is None:
            i += 1
            continue
        if lazy and end < 4096 and i + 5 <= 4096:
            # One more literal can expose a longer match and avoid a short record.
            _, next_end = longest(i+1)
            if next_end > end+2:
                i += 1
                continue
        literals = i-anchor; count = end-i-4
        out.append((min(literals,15)<<4)|min(count,15))
        if literals >= 15: length(literals-15)
        out.extend(page[anchor:i]); out.extend(struct.pack('<H',i-old))
        if count >= 15: length(count-15)
        for at in range(i+1, end): remember(at)
        i = anchor = end
    literals = 4096-anchor; out.append(min(literals,15)<<4)
    if literals >= 15: length(literals-15)
    out.extend(page[anchor:]); return bytes(out)


def compress(page, extended_search=False):
    # Keep frame format and guest decoder unchanged. The deeper search is build-only.
    greedy, chained = _greedy(page), _chained(page)
    best = chained if len(chained) < len(greedy) else greedy
    if extended_search:
        extended = _chained(page, depth=16)
        lazy = _chained(page, depth=16, lazy=True)
        best = min((best, extended, lazy), key=len)
    return best


def record(lba, page, extended_search=False):
    assert lba < 0x40000000 and len(page) == 4096
    if not any(page): return struct.pack('<I',lba|0x80000000)
    data = compress(page, extended_search)
    if len(data)+2 < 4096:
        return struct.pack('<IH',lba|0x40000000,len(data))+data
    return struct.pack('<I',lba)+page

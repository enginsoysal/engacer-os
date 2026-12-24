from base import *
def hashes(folder):
    with h.disk(w/folder).open('rb') as f:
        gen,tree=h.catalog(f)
        return {k:h.sha(h.read(f,r)) for k,r in tree.items() if r[3]==1}
base=hashes('base')
for folder in ('ordered', 'unresolved', 'seven', 'firefox', 'none', 'path', 'invalid', 'name', 'extract', 'late', 'thunderbird'):
    after=hashes(folder)
    changed=sorted(k for k in base if base[k]!=after[k])
    print(folder,changed)
    h.save(w/folder/'compare.json',dict(original=base,after=after,changed=changed))

from pathlib import Path
import re,struct,hashlib
REQUIRED='InitCommonControls InitCommonControlsEx GetClassInfoW CreateWindowExW DestroyWindow GetDC ReleaseDC FillRect CreateSolidBrush DeleteObject GetTextExtentPoint32W TextOutW SetTextColor SetBkColor SetBkMode CreateFontIndirectW SelectObject GetCurrentObject'.split()
def checked(blob):
    names=blob['names'];values=blob['exports']
    if len(set(names))!=len(names) or len(set(values))!=len(names) or len(values)!=len(names):raise ValueError('duplicate or missing control')
    low=0x40100000+4*len(names)
    high=0x40100000+blob['size']
    if not (low<high<=0x40140000) or any(addr<low or addr>=high for addr in values):raise ValueError('control outside code')
    if struct.pack('<%dI'%len(names),*values).hex()!=blob['prefix']:raise ValueError('wrong exported addresses')
    pairs=dict(zip(names,values))
    if not set(REQUIRED)<=set(names):raise ValueError('missing named controls '+repr(set(REQUIRED)-set(names)))
    return [pairs[n] for n in REQUIRED]
def scan(directory):
    text=(directory/'controls36.h').read_text()
    raw=(directory/'controls36.bin').read_bytes()
    rows=re.findall(r'\{"([^"]+\.dll)","([^"]+)",(0x[0-9a-fA-F]+)u\}',text)
    info=dict(names=[n for lib,n,h in rows],exports=[int(h,16) for lib,n,h in rows],size=len(raw),prefix=raw[:4*len(rows)].hex(),sha256=hashlib.sha256(raw).hexdigest())
    if not rows or any(lib!=('comctl32.dll' if name.startswith(('InitCommonControls','ImageList_')) else 'gdi32.dll' if name in 'CreateSolidBrush DeleteObject GetTextExtentPoint32W TextOutW SetTextColor SetBkColor SetBkMode CreateFontIndirectW SelectObject GetCurrentObject'.split() else 'user32.dll') for lib,name,h in rows if name in REQUIRED):raise ValueError('unexpected library')
    checked(info)
    if raw not in (directory/'KERNEL.ELF').read_bytes():raise ValueError('control image missing')
    return info
def preflight(directory):
    info=scan(directory)
    selected=checked(info)
    for name in REQUIRED:
        mutated=info.copy()
        mutated['names']=['RemovedName' if n==name else n for n in info['names']]
        try:checked(mutated)
        except ValueError:pass
        else:raise ValueError('accepted missing export '+name)
    print('preflight by name',dict(zip(REQUIRED,[hex(i) for i in selected])),len(selected),'missing exports rejected')


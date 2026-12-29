from pathlib import Path
import re,struct,hashlib
REQUIRED='InitCommonControls'.split()
def checked(blob):
    names=blob['names'];values=blob['exports']
    if len(set(names))!=len(names) or len(set(values))!=len(names) or len(values)!=len(names):raise ValueError('duplicate or missing control')
    low=0x40100000+4*len(names)
    high=0x40100000+blob['size']
    if not (low<high<=0x40140000) or any(addr<low or addr>=high for addr in values):raise ValueError('control outside code')
    if struct.pack('<%dI'%len(names),*values).hex()!=blob['prefix']:raise ValueError('wrong exported addresses')
    pairs=dict(zip(names,values))
    if not set(REQUIRED)<=set(names):raise ValueError('missing named controls '+repr(set(REQUIRED)-set(names)))
    slots=blob['kernel_slots']
    expected={'LoadLibraryExW': 3, 'FreeLibrary': 1, 'GetModuleHandleA': 1, 'GetModuleHandleW': 1, 'GetModuleFileNameA': 3, 'GetModuleFileNameW': 3, 'CreateDirectoryW': 2, 'RemoveDirectoryW': 1, 'CopyFileW': 3, 'DeleteFileW': 1}
    selected=[]
    for name,args in expected.items():
        matches=[i for i,(n,count,lib) in enumerate(slots) if n==name and int(count)==args and int(lib)==0]
        if len(matches)!=1 or matches[0]>=251:raise ValueError('kernel thunk '+name)
        selected.append(0x40000000+16*matches[0])
    return [pairs[n] for n in REQUIRED]+selected
def scan(directory):
    text=(directory/'controls36.h').read_text()
    raw=(directory/'controls36.bin').read_bytes()
    rows=re.findall(r'\{"([^"]+\.dll)","([^"]+)",(0x[0-9a-fA-F]+)u\}',text)
    info=dict(names=[n for lib,n,h in rows],exports=[int(h,16) for lib,n,h in rows],size=len(raw),prefix=raw[:4*len(rows)].hex(),sha256=hashlib.sha256(raw).hexdigest())
    if not rows or any(lib!=('comctl32.dll' if name=='InitCommonControls' else 'kernel32.dll') for lib,name,h in rows if name in REQUIRED):raise ValueError('unexpected library')
    root=directory.parent.parent
    api=(root/'kernel/windows8/pe32_apis1410.inc').read_text()
    table=api.split('pe32_kernel1410[]={',1)[1].split('};',1)[0]
    table=re.sub(r'/\*.*?\*/','',table,flags=re.S)
    info['kernel_slots']=re.findall(r'\{\s*"([^"]+)"\s*,\s*(\d+)\s*,\s*(\d+)\s*\}',table)
    if len(info['kernel_slots'])!=table.count('{') or '#define W8_X86_BASE UINT64_C(0x40000000)' not in (root/'include/engine/windows8.h').read_text() or 'PE32_THUNKS1410+i*16u' not in api:raise ValueError('kernel layout changed')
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
    for n in ['LoadLibraryExW', 'FreeLibrary', 'GetModuleHandleA', 'GetModuleHandleW', 'GetModuleFileNameA', 'GetModuleFileNameW', 'CreateDirectoryW', 'RemoveDirectoryW', 'CopyFileW', 'DeleteFileW']:
        mutated=info.copy()
        mutated['kernel_slots']=[row for row in info['kernel_slots'] if row[0]!=n]
        try:checked(mutated)
        except ValueError:pass
        else:raise ValueError('accepted missing kernel thunk')
    print('preflight by name',dict(zip(REQUIRED+['LoadLibraryExW', 'FreeLibrary', 'GetModuleHandleA', 'GetModuleHandleW', 'GetModuleFileNameA', 'GetModuleFileNameW', 'CreateDirectoryW', 'RemoveDirectoryW', 'CopyFileW', 'DeleteFileW'],[hex(i) for i in selected])),len(selected),'missing exports rejected')


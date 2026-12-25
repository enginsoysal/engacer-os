"""Independent pefile reader for the raw PE bytes and the observed Engacer ABI."""
from fixtures import pefile,sha,w
import struct
def need(test,msg):
    if not test:raise ValueError(msg)
def get(buf,idx):return struct.unpack_from('<I',buf,idx)[0]
def expect(data,markers):
    pe=pefile.PE(data=data)
    h=pe.OPTIONAL_HEADER
    need(h.Magic==0x10b and pe.FILE_HEADER.Machine==332,'machine')
    base=0x41000000
    delta=base-h.ImageBase
    need(delta!=0 and base+h.SizeOfImage<2**32,'base')
    mem=bytearray(h.SizeOfImage)
    mem[:h.SizeOfHeaders]=data[:h.SizeOfHeaders]
    sections=[]
    flags={0x40000000:5,base:(1<<63)|5}
    for sec in pe.sections:
        va=sec.VirtualAddress
        raw=sec.PointerToRawData
        size=sec.SizeOfRawData
        actual=max(sec.Misc_VirtualSize,size)
        sections.append([va,raw,size,actual,sec.Characteristics])
        need(raw+size<=len(data),'file')
        mem[va:va+size]=data[raw:raw+size]
        permission=5 if sec.IMAGE_SCN_MEM_EXECUTE else (1<<63)|(7 if sec.IMAGE_SCN_MEM_WRITE else 5)
        for offset in range(0,actual,4096):
            need(base+va+offset not in flags,'collision')
            flags[base+va+offset]=permission
    fixes=[]
    known=[]
    for group in pe.DIRECTORY_ENTRY_BASERELOC:
        for fix in group.entries:
            if not fix.type:continue
            need(fix.type==3,'relocation')
            before=get(mem,fix.rva)
            adjusted=before+delta
            struct.pack_into('<I',mem,fix.rva,adjusted)
            deref=get(mem,adjusted-base)
            fixes.append([fix.rva,before,adjusted,deref])
            if deref in markers:known.append([fix.rva,adjusted,deref])
    need(known and known[0][2]==markers[0],'marker')
    imports=[]
    for library in pe.DIRECTORY_ENTRY_IMPORT:
        for item in library.imports:
            name=item.name.decode()
            index={'ExitProcess':0,'GetCurrentProcessId':3}[name]
            iat=item.address-h.ImageBase
            bound=0x40000000+index*16
            imports.append([library.dll.decode(),name,iat,bound])
            struct.pack_into('<I',mem,iat,bound)
    ref=dict(preferred=h.ImageBase,base=base,entry=h.AddressOfEntryPoint,size=h.SizeOfImage,sections=sections,
             flags=flags,fixups=fixes,known=known,imports=imports,mapped_sha256=sha(mem))
    return ref,mem
if __name__=='__main__':
    import json
    markers=json.loads((w/'fixtures.json').read_bytes())['markers']
    for name in ['alpha','beta']:
        result,_=expect((w/'inputs'/(name+'.bin')).read_bytes(),markers)
        (w/(name+'-reference.json')).write_text(json.dumps(result,indent=2)+'\n')
        print(name,result['known'],result['imports'],result['fixups'])

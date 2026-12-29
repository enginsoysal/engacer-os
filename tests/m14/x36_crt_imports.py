"""Static PE32 import inventory only. No execution, decompression or admission."""
from pathlib import Path
import tempfile,hashlib,subprocess,sys,struct
inventory=sys.argv[1:2]==['--inventory']
inputs=sys.argv[2:] if inventory else sys.argv[1:]
if not inputs:raise SystemExit('Pass original PE32 files')
api=Path('kernel/windows8/pe32_apis1410.inc').read_text()
def part(start,end):return api[api.index(start):api.index(end,api.index(start))]
# Resolve the real CRT entry offsets and client exports of the native build.
import re
build=Path('build/m14-native')
if not all((build/f).is_file() for f in ('kernel.map','controls36.h')):
    raise SystemExit('Build the native kernel first for its linked CRT and client exports')
symbols={}
for line in (build/'kernel.map').read_text('utf8').splitlines():
    cols=line.split()
    if len(cols)==5 and cols[4].startswith(('crt36_','seh36_')):
        symbols[cols[4]]=int(cols[0],16)
resolver=part('static uint32_t pe32_find_api1410','typedef unsigned (*resolve25)')
definitions=''.join(f'#define {k} 0x{symbols[k]:x}u\n' for k in sorted(set(re.findall(r'(?:crt36_|seh36_)\w+',resolver))))
src=r'''
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#define W8_X86_BASE 0x40000000u
#define equal8(a,b) (!strcmp((a),(b)))
#define pe32_name_equal1410(a,b) (!_stricmp((a),(b)))
'''+definitions+(build/'controls36.h').read_text('ascii')+part('#define PE32_THUNKS1410','#include <engine/winshared36.h>')+part('#define PE32_STACK_BYTES1410','static unsigned pe32_string25')+part('static const char *pe32_ordinal36','static uint32_t pe32_find_api1410')+resolver+r'''
int main(int argc,char **argv){
 if(argc!=3)return 1;
 const char *symbol=argv[2];
 if(*symbol=='#')symbol=pe32_ordinal36(argv[1],(unsigned)strtoul(symbol+1,NULL,10));
 if(!symbol)return 2;
 unsigned addr=pe32_find_api1410(argv[1],symbol);
 if(!addr)return 2;
 printf("%s %s %08x\n",argv[1],argv[2],addr);
 return 0;
}
'''
with tempfile.TemporaryDirectory() as work:
    d=Path(work)
    (d/'check.c').write_text(src)
    subprocess.run(['clang','check.c','-o','check.exe'],cwd=d,check=True)
    for path in inputs:
        data=Path(path).read_bytes()
        print(hashlib.sha256(data).hexdigest(),flush=True)
        def u32(off):return struct.unpack_from('<I',data,off)[0]
        pe=u32(60)
        opt=pe+24
        if data[pe:pe+6]!=b'PE\0\0L\x01' or data[opt:opt+2]!=b'\x0b\x01':raise ValueError('not i386 PE32')
        table=opt+struct.unpack_from('<H',data,pe+20)[0]
        sections=[struct.unpack_from('<III',data,table+40*i+12) for i in range(struct.unpack_from('<H',data,pe+6)[0])]
        def offset(rva):
            return next(raw+rva-start for start,length,raw in sections if start<=rva<start+length)
        def name(rva):
            pos=offset(rva)
            return data[pos:data.index(0,pos,pos+512)].decode('ascii')
        imports=u32(opt+104)
        count=missing=0
        for descriptor in range(imports,imports+u32(opt+108),20):
            pos=offset(descriptor)
            if not u32(pos+12):break
            dll=name(u32(pos+12))
            entry=offset(u32(pos) or u32(pos+16))
            while u32(entry):
                value=u32(entry)
                symbol='#'+str(value&65535) if value&0x80000000 else name(value+2)
                result=subprocess.run([d/'check.exe',dll,symbol])
                if result.returncode==2 and inventory:
                    missing+=1
                    print('unresolved',dll,symbol,flush=True)
                else:
                    result.check_returncode()
                entry+=4
                count+=1
        if not count:raise ValueError('empty inventory')
        if inventory:print('total',count,'unresolved',missing,flush=True)
        print(count-missing,'static bindings. ASCII module comparison simulated. Delay imports excluded.',flush=True)


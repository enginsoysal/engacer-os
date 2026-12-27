"""Run in the source checkout. Requires clang, pefile and extracted PE files.
Reads headers and import tables only. No target code executes."""
from pathlib import Path
import tempfile, hashlib, subprocess, sys, json, pefile
if len(sys.argv)<2: raise SystemExit("Supply the paths of one or more x86 PE files.")
def part(file,start,end):
    s=Path(file).read_text()
    i=s.index(start)
    return s[i:s.index(end,i)]
m='user/windows8/msi-plan147.c'
k='kernel/windows8/pe32_apis1410.inc'
source=r'''
#include <stdio.h>
#include <string.h>
#include <engine/winpe32_1410.h>
typedef struct {FILE *file;uint64_t bytes;} msi8_stream_reader;
static unsigned readfile(void *ctx,unsigned off,void *out,unsigned n){
 msi8_stream_reader *r=ctx;
 if((uint64_t)off+n>r->bytes||_fseeki64(r->file,off,SEEK_SET))return 1;
 return fread(out,1,n,r->file)!=n;
}
static int msi8_read_stream(msi8_stream_reader *r,uint64_t off,void *out,unsigned n){
 return off<=UINT32_MAX&&!readfile(r,(unsigned)off,out,n);
}
#define PE32_THUNKS1410 0x40000000u
#define equal8(a,b) (!strcmp(a,b))
#define pe32_name_equal1410(a,b) (!_stricmp(a,b))
'''
source+=part(m,'static unsigned exe_word147','/* Identify an EXE')
source+=part(m,'static unsigned writable_code36','static unsigned offer_exe18')
source+=part(k,'typedef struct {const char *name;', 'static unsigned pe32_string25')
source+=part(k,'static uint32_t pe32_find_api1410','typedef unsigned (*resolve25)')
source+=r'''
int main(int argc,char **argv){
 if(argc!=2)return 2;
 FILE *f=fopen(argv[1],"rb");if(!f||_fseeki64(f,0,SEEK_END))return 3;
 msi8_stream_reader reader={f,_ftelli64(f)};
 win_pe32_image1410 im;
 if(reader.bytes>UINT32_MAX)return 4;
 unsigned wx=writable_code36(&reader);
 printf("%u %u\n",wx,win_pe32_parse1410(readfile,&reader,(unsigned)reader.bytes,&im));
 fclose(f);
 char dll[256],name[512];
 while(scanf("%255s %511s",dll,name)==2)printf("%u\n",pe32_find_api1410(dll,name)!=0);
 return 0;
}
'''
def examine(binary,exe):
    image=pefile.PE(str(binary),fast_load=True)
    if image.FILE_HEADER.Machine!=0x14c:raise ValueError('i386 expected')
    image.parse_data_directories(directories=[1])
    symbols=[(d.dll.decode('ascii'),i.name.decode('ascii') if i.name else '#'+str(i.ordinal))
             for d in image.DIRECTORY_ENTRY_IMPORT for i in d.imports]
    result=subprocess.check_output([exe,binary],input=''.join(a+' '+b+'\n' for a,b in symbols),text=True).splitlines()
    if len(result)!=len(symbols)+1:raise ValueError('unexpected output')
    wx,accepted=map(int,result[0].split())
    sections=[s.Name.rstrip(b'\0').decode('ascii') for s in image.sections if s.Characteristics&0xa0000000==0xa0000000]
    if bool(sections)!=bool(wx) or (wx and accepted): raise ValueError('section check')
    missing=[a+'!'+b for (a,b),v in zip(symbols,result[1:]) if v=='0']
    with binary.open('rb') as f: digest=hashlib.file_digest(f,'sha256').hexdigest()
    return dict(name=binary.name,sha256=digest,bytes=binary.stat().st_size,
                image_bytes=image.OPTIONAL_HEADER.SizeOfImage,wx_sections=sections,
                parser_accepted=bool(accepted),imports=len(symbols),absent_count=len(missing),absent=missing)
with tempfile.TemporaryDirectory() as tmp:
    c=Path(tmp)/'inspect.c'
    exe=c.with_suffix('.exe')
    c.write_text(source)
    subprocess.run(['clang','-Iinclude','-D_CRT_SECURE_NO_WARNINGS',c,'-o',exe],check=True)
    print(json.dumps([examine(Path(name),exe) for name in sys.argv[1:]],indent=2))

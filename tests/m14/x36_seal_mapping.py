"""Native mapping policy on the two original streams. Host memory, not guest execution."""
from pathlib import Path
import hashlib, subprocess, sys, tempfile

if len(sys.argv)!=3:
    raise SystemExit("Supply original Firefox and Thunderbird Binary.WrappedExe streams")
adapter = Path("tests/m14/pe32_1410_host.c").read_text().split('#include "../../kernel')[0]
adapter = adapter.replace('file_bytes[65536],arena[65536]', '*file_bytes,arena[1048576]')
adapter = adapter.replace('entries[16]', 'entries[256]').replace('0x41000000u','slot')
src = 'static unsigned slot;\n'+adapter+r"""
#include "pe32_1410.inc"
static void check(const char *path,unsigned expected){
 FILE *f=fopen(path,"rb");assert(f);
 assert(!fseek(f,0,SEEK_END));
 long n=ftell(f);assert(n>0&&n<=UINT32_MAX);
 rewind(f);image_file.kind=1;image_file.size=n;
 file_bytes=malloc(n);assert(file_bytes&&fread(file_bytes,1,n,f)==(size_t)n);fclose(f);
 win_pe32_image1410 im;
 assert(!pe32_parse_file1410("fixture",&im));
 assert(pe32_reviewed36("fixture",&im)&&im.bytes==expected);
 slot=pe32_base36(&im);
 assert(slot==im.preferred);
 assert(!pe32_map1410("fixture",&im));
 assert(!pe32_protect1410(slot,&im));
 for(unsigned i=0;i<im.bytes/4096;i++){
  uint64_t bits=entries[i]&(NX|7);
  assert(bits!=7);
  if(i==0)assert(bits==(NX|5));
 }
 unsigned mixed=0;
 for(unsigned i=0;i<im.sections;i++){
  const win_pe32_section1410 *s=im.section+i;
  assert(!memcmp(arena+s->rva,file_bytes+s->raw,s->bytes));
  for(unsigned j=s->bytes;j<s->size;j++)assert(arena[s->rva+j]==0);
  if((s->flags&0xa0000000u)!=0xa0000000u)continue;
  mixed++;
  for(unsigned j=0;j<s->size;j+=4096)assert((entries[(s->rva+j)/4096]&(NX|7))==(NX|7));
 }
 assert(mixed==2);
 unsigned hdr=win_pe32_u321410(file_bytes+60);
 file_bytes[hdr+23]|=0x20;
 assert(!win_pe32_layout36(pe32_file_read1410,"fixture",n,&im,1,0,1));
 file_bytes[hdr+23]&=~0x20;
 assert(!win_pe32_layout36(pe32_file_read1410,"fixture",n,&im,0,0,0));
 assert(!win_pe32_layout36(pe32_file_read1410,"fixture",n-1,&im,0,0,1));
 printf("mapped %u bytes, no RWX pages, raw and zero-fill matched, mixed DLL and truncation rejected\n",expected);
 free(file_bytes);
}
int main(int argc,char **argv){
 assert(argc==3);
 check(argv[1],286720);check(argv[2],405504);return 0;
}
"""
with tempfile.TemporaryDirectory() as work:
    for name in sys.argv[1:]:
        with open(name,'rb') as f:
            print(hashlib.file_digest(f,'sha256').hexdigest(),flush=True)
    file=Path(work)/'check.c'
    file.write_text(src)
    exe=file.with_suffix('.exe')
    subprocess.run(['clang','-Iinclude','-Ikernel/windows8','-DENGINE_M14','-D_CRT_SECURE_NO_WARNINGS','-O2',file,'-o',exe],check=True)
    subprocess.run([exe,*sys.argv[1:]],check=True)

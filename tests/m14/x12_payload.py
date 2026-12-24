"""From repo root: python tests/m14/x12_payload.py. Compile actual helpers and kill weakened copies."""
from pathlib import Path
import tempfile, subprocess, json, shutil
def extract(file, begin, end):
    s=Path("kernel/windows8",file).read_text()
    return s[s.index(begin):s.index(end,s.index(begin))]
helpers=extract("stream147.inc","static unsigned journal_checksum1412","static unsigned patch_journal_header1412")+extract("dependency-library1412.inc","static unsigned msi_library1412","/* Resolve")
driver=r'''
#include <engine/wintxn147.h>
typedef struct {const char *path; uint64_t size;} v6_entry;
static uint8_t io8[1024],payload[4097];
static struct {win_tx_header147 h; struct {win_tx_record147 r;win_tx_file147 f;} rows[2];} journal;
static unsigned exact8(const char *p,unsigned at,void *out,unsigned n){
 if(at>sizeof(journal)||n>sizeof(journal)-at)return 1;
 memcpy(out,(char*)&journal+at,n);return 0;
}
static unsigned hash_file8(const char *p,uint64_t size,uint8_t *out){
 if(size!=sizeof(payload))return 1;
 engine_sha256(payload,size,out);return 0;
}
HELPERS
static int check(int mode){
 memset(&journal,0,sizeof(journal));
 v6_entry e={"mod.dll",sizeof(payload)};
 win_tx_header147 *h=&journal.h;
 h->files=h->records=2;h->bytes=sizeof(journal);
 for(unsigned i=0;i<2;++i){
  win_tx_file147 *f=&journal.rows[i].f;
  journal.rows[i].r.type=WIN_TX_FILE147;
  journal.rows[i].r.bytes=sizeof(journal.rows[i]);
  memcpy(f->path,i?"mod.dll":"alt.dll",8);
  engine_sha256(payload,sizeof(payload),f->sha);
  f->bytes=e.size;f->flags=WIN_TX_PAYLOAD147;
 }
 if(mode==2)memcpy(journal.rows[0].f.path,"mod.dll",8);
 if(mode==3)journal.rows[1].f.flags=WIN_TX_CACHE147;
 if(mode==4)journal.rows[1].r.bytes=0;
 if(mode==5)journal.rows[1].f.bytes++;
 if(mode==6)journal.rows[1].r.type=WIN_TX_LINK147;
 if(mode==7)h->records--;
 if(!win_tx_digest147(h,sizeof(journal),h->checksum))return 100;
 if(mode==8)h->checksum[0]^=1;
 if(mode==9)payload[0]^=1;
 int ok=msi_library1412("product.bin",h,&e,mode==1?"extra.dll":"MOD.DLL");
 return ok!=(mode==0);
}
int main(void){
 for(int i=0;i<=9;i++)if(check(i))return i+1;
 return 0;
}
'''
mutations={'unaltered':('','',0),'skip_digest':('!memcmp(expected,actual,32)','1',10),
           'skip_checksum':('if(journal_checksum1412(journal,header))','if(0)',9),
           'ignore_flags':('file.flags!=WIN_TX_PAYLOAD147||','',4),
           'allow_duplicate':('||owned)return',' )return',3)}
with tempfile.TemporaryDirectory() as t:
    f=Path(t)/'check.c'
    exe=f.with_suffix('.exe')
    for name,(old,new,expected) in mutations.items():
        if old and helpers.count(old)!=1:raise RuntimeError(name)
        f.write_text(driver.replace('HELPERS',helpers.replace(old,new)))
        subprocess.run(['clang','-Iinclude',str(f),'runtime/sha256.c','-o',str(exe)],check=True)
        status=subprocess.run([exe]).returncode
        print(name,status,flush=True)
        if status!=expected:raise RuntimeError(name)


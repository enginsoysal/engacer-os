"""Compile the production component matcher and system lookup with controlled inputs.
Run from the source checkout. Only temporary copies are mutated.
"""
from pathlib import Path
import tempfile,subprocess
def part(path,start,end):
    s=Path(path).read_text(encoding="utf8")
    a=s.index(start)
    return s[a:s.index(end,a)]
matcher=part('user/windows8/msi-service147.c','static unsigned service_requirement1412','static unsigned service_component_plan1412')
lookup=part('user/windows8/loader141.inc','static unsigned system_candidate141','static struct {uint64_t cookie;char path')
helpers=matcher+lookup
test=r'''
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <engine/windows8.h>
typedef struct {int selected;char *version,*path;} msia_file147;
typedef struct {unsigned file_count,required_file1412;msia_file147 files[2];char product_root[256];} msia_plan147;
static struct {w8_dependency_request1412 dependency_requirement1412;char product_root[256];} job,*job8=&job;
#define len8 strlen
#define case8 _stricmp
#define copy8(a,b,c) strcpy(a,b)
#define append8(a,b,c) strcat(a,b)
static int injected;
#define sys8(...) injected
static int candidate141(const char*a,const char*b,char*c){return 0;}
static int version1410(const char*s,unsigned v[4]){return sscanf_s(s,"%u.%u.%u.%u",v,v+1,v+2,v+3)==4;}
static int msia_file_path147(msia_plan147*p,unsigned i,char*out){strcpy(out,p->files[i].path);return 0;}
HELPERS
int main(void){
 msia_plan147 p={1,0,{{1,"","/app/test.dll"},{1,"","/app/test.dll"}},"/app"};
 w8_dependency_request1412 *r=&job.dependency_requirement1412;
 strcpy(r->component,"Test.DLL");r->machine=0x8664;r->error=126;r->version[0]=W8_IMPORT_MAJOR13;
 if(!service_requirement1412(&p,0x8664)||p.required_file1412!=1)return 1;
 if(service_requirement1412(&p,0x14c))return 2;
 p.files[0].path="/app/bin/test.dll";if(service_requirement1412(&p,0x8664))return 3;
 p.files[0].path="/app/other.dll";if(service_requirement1412(&p,0x8664))return 4;
 p.files[0].path="/app/test.dll";p.file_count=2;if(service_requirement1412(&p,0x8664))return 5;
 p.files[1].selected=0;r->version[0]=0;
 if(service_requirement1412(&p,0x8664))return 6;
 p.files[0].version="0.0.0.0";if(!service_requirement1412(&p,0x8664))return 7;
 int codes[]={-2,-5,-183,-87,-1117,0};char path[256];
 for(int i=0;i<6;i++){
  unsigned missing=99;injected=codes[i];
  if(system_candidate141("test.dll",path,&missing)!=(i==5)||missing!=(i==0))return 8;
 }
 return 0;
}
'''
changes=[('unaltered','','',0),('wrong_root','path+len8(plan->product_root)+1','path',1),
 ('skip_machine','if(request->machine!=machine)','if(0)',2),
 ('nested','if(leaf!=path+len8(plan->product_root)+1)','if(0)',3),
 ('duplicate','matches==1','matches>=1',5),('misclassify','result==-2','result!=0',8)]
with tempfile.TemporaryDirectory() as t:
    f=Path(t)/'check.c'
    exe=f.with_suffix('.exe')
    for name,before,after,expected in changes:
        if before and helpers.count(before)!=1:raise ValueError(name)
        f.write_text(test.replace('HELPERS',helpers.replace(before,after)))
        subprocess.run(['clang','-D_CRT_SECURE_NO_WARNINGS','-Iinclude',str(f),'-o',str(exe)],check=True)
        status=subprocess.run([exe]).returncode
        print(name,status,flush=True)
        if status!=expected:raise RuntimeError(name)




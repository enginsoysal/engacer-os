"""Verify durable dependency requests with production serialization and owner validation."""
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]
source = (ROOT / "kernel/windows8/process.c").read_text()
start = source.index("static unsigned component_target_parent1412(")
end = source.index("\n#endif", start)
bootstrap_start = source.index("static void bootstrap_record_path1412(", start, end)
bootstrap_end = source.index("static void dependency_record_path1412(", bootstrap_start, end)

files = (ROOT / "kernel/windows8/files143.inc").read_text()
remove_start = files.index("static unsigned removable_setup_tree1412(")
remove_end = files.index("\n#endif", remove_start)

fixture = r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define ENGINE_M14
#include <engine/windows8.h>
#include <engine/sha256.h>
#include <engine/storage/volume6.h>
#include <engine/winproduct147.h>
#define ROOT WIN_PRODUCT_BASE147 "{23170F69-40C1-2702-2606-000001000000}"
#define USER "/Users/Owner"
#define RECORD ROOT "/.Engacer/DependencyRequest.bin"

typedef struct {
    char app_id1410[39], named_owner1410[256];
    uint64_t app_generation1410;
    struct { const char *product_root; } input;
} private_space142;

static w8_info info, *root_info142=&info;
static uint64_t generation=1;
static unsigned damaged, fail_write;
static v6_volume volume;
static v6_entry bundle={.kind=2}, control={.kind=2}, file;
static struct { const char *product_root; } input8={ROOT};
static unsigned authorized=1;
static unsigned char disk[4096];

static unsigned length8(const char *s){return (unsigned)strlen(s);}
static int equal8(const char *a,const char *b){return !strcmp(a,b);}
static unsigned prefix8(const char *path,const char *prefix){
    size_t n=strlen(prefix);
    return !strncmp(path,prefix,n)&&(!path[n]||path[n]=='/');
}
static void copy8(char *out,const char *in,unsigned cap){snprintf(out,cap,"%s",in);}
static void path_append143(char *out,const char *in,unsigned cap){
    unsigned n=length8(out);copy8(out+n,in,cap-n);
}
static unsigned app_generation1410(const char *root,unsigned reserve,uint64_t *out){
    assert(!reserve);
    *out=equal8(root,ROOT)?generation:0;
    return V6_OK;
}
static const v6_entry *find8(const char *path){
    if(equal8(path,ROOT))return &bundle;
    if(equal8(path,ROOT "/.Engacer"))return &control;
    return equal8(path,RECORD)&&file.kind?&file:NULL;
}
static unsigned installer_remove_authority1410(void){return authorized;}
static v6_volume *m6_volume(void){return &volume;}
static unsigned protected_prepare143(const char *path){
    assert(equal8(path,ROOT "/.Engacer"));
    return V6_OK;
}
static unsigned memory_source8(void *ctx,uint64_t offset,void *out,unsigned bytes){
    memcpy(out,(const unsigned char *)ctx+offset,bytes);
    return V6_OK;
}
unsigned v6_put(v6_volume *v,const char *path,uint64_t bytes,v6_source source,void *context){
    assert(v==&volume && equal8(path,RECORD) && bytes<=sizeof(disk));
    if(fail_write)return V6_IO;
    assert(!source(context,0,disk,(unsigned)bytes));
    file=(v6_entry){.kind=1,.size=bytes};
    return V6_OK;
}
unsigned v6_verify(v6_volume *v,const char *path){
    assert(v==&volume && equal8(path,RECORD));
    return damaged?V6_INVALID:V6_OK;
}
static unsigned exact8(const char *path,uint64_t offset,void *out,unsigned bytes){
    assert(equal8(path,RECORD) && offset==0 && bytes==file.size);
    memcpy(out,disk,bytes);
    return V6_OK;
}
""" + source[start:bootstrap_start] + source[bootstrap_end:end] + files[remove_start:remove_end] + r"""
int main(void){
    private_space142 app={.app_generation1410=1,.input={ROOT}};
    app.input.product_root=ROOT "/Dependencies/{23170F69-40C1-2702-2606-000001000001}";
    init_app_owner1410(&app,ROOT,USER);
    w8_dependency_request1412 request;
    assert(w8_saved_dependency1412(ROOT,USER,&request)==V6_NOTFOUND);
    w8_install_target1412 ticket;
    memset(&ticket,255,sizeof(ticket));
    assert(w8_capture_install_target1412(W8_INSTALL,ROOT,USER,&ticket)==V6_OK);
    assert(ticket.generation==1&&ticket.directory_present&&!ticket.requirement.error);
    assert(w8_install_target_current1412(W8_INSTALL,ROOT,USER,&ticket));
    assert(!w8_install_target_current1412(W8_INSTALL,ROOT,"/Users/Other",&ticket));
    assert(!w8_install_target_current1412(W8_REMOVE,ROOT,USER,&ticket));
    bundle.kind=1;
    assert(!w8_install_target_current1412(W8_INSTALL,ROOT,USER,&ticket));
    bundle.kind=2;
    info.dependency1412=(w8_dependency_request1412){
        .component="runtime.dll",.machine=0x8664,.version={1,2,3,4},.error=126
    };
    info.dependency_generation1412=2;
    copy8(info.dependency_owner1412,app.named_owner1410,sizeof(info.dependency_owner1412));
    assert(!save_dependency_request1412(&app) && !file.kind);
    info.dependency_generation1412=1;
    fail_write=1;
    assert(save_dependency_request1412(&app)==V6_IO && !file.kind);
    fail_write=0;
    assert(!save_dependency_request1412(&app));
    size_t owner_end=offsetof(dependency_record1412,owner)+sizeof(app.named_owner1410[0])*65;
    for(size_t i=owner_end;i<offsetof(dependency_record1412,requirement);++i)disk[i]=255;
    fail_write=1;
    assert(!save_dependency_request1412(&app));
    info.dependency1412.version[3]=5;
    assert(save_dependency_request1412(&app)==V6_IO);
    fail_write=0;
    memset(&info,0,sizeof(info));
    assert(!w8_saved_dependency1412(ROOT,USER,&request));
    assert(equal8(request.component,"runtime.dll")&&request.version[3]==4&&request.error==126);
    assert(w8_saved_dependency1412(ROOT,"/Users/Other",&request)==V6_NOTFOUND);
    generation=2;
    assert(w8_saved_dependency1412(ROOT,USER,&request)==V6_NOTFOUND);
    assert(!w8_install_target_current1412(W8_INSTALL,ROOT,USER,&ticket));
    assert(w8_capture_install_target1412(W8_INSTALL,ROOT,USER,&ticket)==V6_OK);
    assert(ticket.generation==2&&w8_install_target_current1412(W8_INSTALL,ROOT,USER,&ticket));
    generation=1;
    dependency_record1412 record;
    memcpy(&record,disk,sizeof(record));
    copy8(record.requirement.component,"../runtime.dll",sizeof(record.requirement.component));
    memcpy(disk,&record,sizeof(record));
    assert(w8_saved_dependency1412(ROOT,USER,&request)==V6_INVALID);
    copy8(record.requirement.component,"runtime.dll",sizeof(record.requirement.component));
    record.requirement.version[0]=65536;
    memcpy(disk,&record,sizeof(record));
    assert(w8_saved_dependency1412(ROOT,USER,&request)==V6_INVALID);
    record.requirement.version[0]=1;
    memcpy(disk,&record,sizeof(record));
    damaged=1;
    assert(w8_saved_dependency1412(ROOT,USER,&request)==V6_INVALID);
    volume.entries[0]=(v6_entry){.path=ROOT,.kind=2};
    volume.entries[1]=(v6_entry){.path=ROOT "/.Engacer",.kind=2};
    volume.entries[2]=(v6_entry){.path=RECORD,.kind=1};
    volume.entries[3]=(v6_entry){.path=WIN_PRODUCT_BASE147 "{83170F69-40C1-2702-2606-000001000001}/keep.dll",.kind=1};
    assert(removable_bundle_tree1410(ROOT));
    assert(!removable_bundle_tree1410(volume.entries[3].path));
    authorized=0;
    assert(!removable_bundle_tree1410(ROOT));
    authorized=1;
    volume.entries[2].kind=2;
    assert(!removable_bundle_tree1410(ROOT));
    volume.entries[2].kind=1;
    volume.entries[4]=(v6_entry){.path=ROOT "/.Engacer/unrecognized.bin",.kind=1};
    assert(!removable_bundle_tree1410(ROOT));
    return 0;
}
"""

with TemporaryDirectory() as scratch:
    path = Path(scratch) / "dependency.c"
    executable = path.with_suffix(".exe")
    path.write_text(fixture, encoding="utf-8")
    subprocess.run(["clang", "-Wall", "-Wextra", "-Werror", "-I", str(ROOT / "include"),
                    str(path), str(ROOT / "runtime/sha256.c"), "-o", str(executable)], check=True)
    subprocess.run([str(executable)], check=True)
print("Durable request, foreign user, stale generation, failed write and bundle cleanup passed")

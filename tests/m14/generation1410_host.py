"""Exercise the production generation allocator with a simulated volume."""
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess

kernel = Path(__file__).resolve().parents[2] / "kernel/windows8"
source = (kernel / "process.c").read_text()
dispatch = (kernel / "process142.inc").read_text()
dispatch_start = dispatch.index("unsigned w8_start_maintenance1412(")
dispatch_end = dispatch.index("#endif", dispatch_start)
launch = dispatch.index("static unsigned w8_start_root142(")
admission_start = dispatch.index(" if(w8_pending())", launch)
admission_end = dispatch.index(" if(command!=W8_RUN", admission_start)
admission = dispatch[admission_start:admission_end]
start = source.index("static unsigned app_generation1410(")
end = source.index("/* Both strings", start)

fixture = r"""
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define WIN_PRODUCT_BASE147 "/Applications/Windows/"
#define COMPONENT_PATH WIN_PRODUCT_BASE147 "{app}/Dependencies/{component}"
enum { V6_OK, V6_INVALID, V6_FULL, V6_IO, V6_NOTFOUND, V6_BUSY, V6_EXISTS };
typedef struct { unsigned kind, size; } v6_entry;
enum { W8_REMOVE, W8_REPAIR1410, W8_UPDATE1410, W8_INSTALL };
typedef struct {
    char root[256],user[256];
    uint64_t generation;
    unsigned directory_present,command;
    uint8_t source_digest[32];
} w8_install_target1412;
static v6_entry entry, directory, completion, child_directory;
static unsigned win_product_root147(const char *path) {
    return path && !strncmp(path, WIN_PRODUCT_BASE147, sizeof(WIN_PRODUCT_BASE147)-1)
           && !strchr(path+sizeof(WIN_PRODUCT_BASE147)-1,'/');
}
static unsigned win_product_make147(char *out,unsigned capacity,const char *code){
    return snprintf(out,capacity,"%s%s",WIN_PRODUCT_BASE147,code)>0;
}
static unsigned win_component_owner1412(const char *path,char owner[39],const char **component){
    (void)component;
    if(!path||strcmp(path,COMPONENT_PATH))return 0;
    memcpy(owner,"{app}",6);
    return 1;
}
static size_t length8(const char *a) { return strlen(a); }
static unsigned prefix8(const char *path,const char *prefix) {
    size_t n = strlen(prefix);
    return !strncmp(path,prefix,n) && (!path[n] || path[n]=='/');
}
static int equal8(const char *a, const char *b) { return !strcmp(a,b); }
static uint64_t disk;
static unsigned damaged, fail_write;
static const char expected[] = "/Data/Windows/InstallGenerations/{app}";
static void copy8(char *out, const char *in, size_t size) {
    snprintf(out, size, "%s", in);
}
static void path_append143(char *out, const char *in, size_t size) {
    size_t used = strlen(out);
    copy8(out + used, in, size - used);
}
static unsigned win_product_completion147(char *out, unsigned capacity, const char *root) {
    if (!win_product_root147(root)) return 0;
    copy8(out, "/Data/Windows/Transactions/{app}.done", capacity);
    return 1;
}
static const v6_entry *find8(const char *path) {
    if (!strcmp(path, "/Data/Windows/Transactions/{app}.done"))
        return completion.kind ? &completion : NULL;
    if (!strcmp(path,COMPONENT_PATH))return child_directory.kind?&child_directory:NULL;
    if (win_product_root147(path)) return directory.kind ? &directory : NULL;
    assert(!strcmp(path, expected));
    return entry.kind ? &entry : NULL;
}
static void *m6_volume(void) { return &entry; }
static unsigned v6_verify(void *volume, const char *path) {
    assert(volume == &entry && !strcmp(path, expected));
    return damaged;
}
static unsigned exact8(const char *path, unsigned offset, void *out, unsigned bytes) {
    assert(!strcmp(path, expected) && offset == 0 && bytes == sizeof(disk));
    memcpy(out, &disk, bytes);
    return 0;
}
static unsigned protected_prepare143(const char *path) {
    assert(!strcmp(path, "/Data/Windows/InstallGenerations"));
    return 0;
}
static void memory_source8(void) {}
static unsigned v6_put(void *volume, const char *path, unsigned bytes,
                       void (*source)(void), void *value) {
    assert(volume == &entry && !strcmp(path, expected));
    assert(bytes == sizeof(disk) && source == memory_source8);
    if (fail_write) return V6_IO;
    memcpy(&disk, value, bytes);
    entry = (v6_entry){1, bytes};
    return V6_OK;
}
static unsigned launches, reviewed;
static unsigned w8_start(unsigned command,const char *source,const char *root,
                         const char *user,const char *arguments) {
    assert(source && root && user && !*arguments && command!=W8_UPDATE1410);
    ++launches;
    return V6_OK;
}
static unsigned w8_start_reviewed147(unsigned command,const char *source,const char *root,
                                     const char *user,const char *arguments,const uint8_t digest[32]) {
    assert(source && root && user && !*arguments && command==W8_UPDATE1410 && digest[0]==42);
    ++reviewed;
    return V6_OK;
}
#define SPACES142 2
static struct host_space {struct {const char *product_root;} input;} *spaces142[SPACES142];
static unsigned w8_start_root142(unsigned command,const char *source,const char *root,const char *user,
                                  const char *arguments,unsigned component){
    assert(component&&(command==W8_REMOVE||command==W8_REPAIR1410)&&!strcmp(root,COMPONENT_PATH));
    return w8_start(command,source,root,user,arguments);
}
static unsigned w8_start_reviewed_root147(unsigned command,const char *source,const char *root,
                                           const char *user,const char *arguments,
                                           const uint8_t digest[32],unsigned component){
    assert(component&&!strcmp(root,COMPONENT_PATH));
    return w8_start_reviewed147(command,source,root,user,arguments,digest);
}
static unsigned w8_pending(void) { return 0; }
static unsigned install_admission(unsigned command, const char *root, const char *user) {
    const unsigned component=0;
""" + admission + r"""
    return V6_OK;
}
""" + source[start:end] + dispatch[dispatch_start:dispatch_end] + r"""
int main(void) {
    const char root[] = WIN_PRODUCT_BASE147 "{app}";
    const char user[] = "/Users/Owner";
    uint64_t epoch;
    assert(!app_generation1410(root, 0, &epoch) && epoch == 0);
    assert(!app_generation1410(root, 1, &epoch) && epoch == 1);
    assert(!app_generation1410(root, 0, &epoch) && epoch == 1);
    w8_install_target1412 target;
    assert(install_admission(W8_INSTALL, root, user) == V6_OK);
    assert(w8_capture_install_target1412(W8_INSTALL, root, user, &target)==V6_NOTFOUND);
    completion.kind = 1;
    assert(install_admission(W8_INSTALL, root, user) == V6_EXISTS);
    assert(!app_generation1410(root, 0, &epoch) && epoch == 1);
    completion.kind = 0;
    directory.kind = 2;
    assert(install_admission(W8_INSTALL, root, user) == V6_EXISTS);
    assert(install_admission(W8_REPAIR1410, root, user) == V6_OK);
    assert(!app_generation1410(root, 0, &epoch) && epoch == 1);
    w8_install_target1412 dependency;
    assert(!w8_capture_install_target1412(W8_INSTALL, root, user, &dependency));
    assert(w8_install_target_current1412(W8_INSTALL, root, user, &dependency));
    assert(!w8_install_target_current1412(W8_INSTALL, root, "/Users/Other", &dependency));
    assert(!w8_capture_install_target1412(W8_REMOVE, root, user, &target));
    assert(w8_install_target_current1412(W8_REMOVE, root, user, &target));
    assert(!w8_install_target_current1412(W8_REMOVE, WIN_PRODUCT_BASE147 "{other}", user, &target));
    assert(!w8_install_target_current1412(W8_REPAIR1410, root, user, &target));
    assert(!w8_install_target_current1412(W8_REMOVE, root, "/Users/Other", &target));
    directory.kind = 0;
    assert(!w8_install_target_current1412(W8_REMOVE, root, user, &target));
    directory.kind = 2;
    fail_write = 1;
    assert(app_generation1410(root, 1, &epoch) == V6_IO);
    assert(!app_generation1410(root, 0, &epoch) && epoch == 1);
    fail_write = 0;
    assert(!app_generation1410(root, 1, &epoch) && epoch == 2);
    assert(!w8_install_target_current1412(W8_INSTALL, root, user, &dependency));
    assert(!w8_install_target_current1412(W8_REMOVE, root, user, &target));
    assert(!w8_capture_install_target1412(W8_REMOVE, root, user, &target));
    assert(w8_install_target_current1412(W8_REMOVE, root, user, &target));
    const char source_path[] = "/Users/Owner/Downloads/setup.msi";
    assert(!w8_start_maintenance1412(W8_REMOVE, source_path, root, user, NULL, &target));
    assert(w8_start_maintenance1412(W8_REPAIR1410, source_path, root, user, NULL, &target)==V6_NOTFOUND);
    assert(launches==1 && reviewed==0);
    assert(!w8_capture_install_target1412(W8_UPDATE1410, root, user, &target));
    memset(target.source_digest,0,sizeof(target.source_digest));
    target.source_digest[0]=42;
    const uint8_t correct[32]={42}, changed[32]={43};
    assert(w8_start_maintenance1412(W8_UPDATE1410, source_path, root, user, changed, &target)==V6_NOTFOUND);
    assert(w8_start_maintenance1412(W8_UPDATE1410, source_path, root, user, NULL, &target)==V6_NOTFOUND);
    assert(reviewed==0);
    assert(!w8_start_maintenance1412(W8_UPDATE1410, source_path, root, user, correct, &target));
    assert(launches==1 && reviewed==1);
    child_directory.kind=2;
    w8_install_target1412 component;
    assert(!w8_capture_install_target1412(W8_REMOVE,COMPONENT_PATH,user,&component));
    assert(component.generation==2);
    assert(w8_capture_install_target1412(W8_INSTALL,COMPONENT_PATH,user,&component)==V6_INVALID);
    struct host_space active={.input={.product_root=root}};
    spaces142[1]=&active;
    assert(w8_start_maintenance1412(W8_REMOVE,source_path,COMPONENT_PATH,user,NULL,&component)==V6_BUSY);
    spaces142[1]=NULL;
    assert(!w8_start_maintenance1412(W8_REMOVE,source_path,COMPONENT_PATH,user,NULL,&component));
    assert(!w8_capture_install_target1412(W8_REPAIR1410,COMPONENT_PATH,user,&component));
    assert(w8_start_maintenance1412(W8_REMOVE,source_path,COMPONENT_PATH,user,NULL,&component)==V6_NOTFOUND);
    assert(!w8_start_maintenance1412(W8_REPAIR1410,source_path,COMPONENT_PATH,user,NULL,&component));
    assert(!w8_capture_install_target1412(W8_UPDATE1410,COMPONENT_PATH,user,&component));
    memcpy(component.source_digest,correct,sizeof(correct));
    assert(w8_start_maintenance1412(W8_UPDATE1410,source_path,COMPONENT_PATH,user,changed,&component)==V6_NOTFOUND);
    assert(!w8_start_maintenance1412(W8_UPDATE1410,source_path,COMPONENT_PATH,user,correct,&component));
    damaged = 1;
    assert(!w8_install_target_current1412(W8_UPDATE1410, root, user, &target));
    assert(app_generation1410(root, 1, &epoch) == V6_INVALID && disk == 2);
    damaged = 0;
    disk = UINT64_MAX;
    assert(app_generation1410(root, 1, &epoch) == V6_FULL && disk == UINT64_MAX);
    return 0;
}
"""

with TemporaryDirectory() as scratch:
    path = Path(scratch) / "generation.c"
    executable = path.with_suffix(".exe")
    path.write_text(fixture, encoding="utf-8")
    subprocess.run(["clang", "-Wall", "-Wextra", "-Werror", str(path), "-o", str(executable)], check=True)
    subprocess.run([str(executable)], check=True)
print("Installation generation, duplicate install refusal, stale maintenance targets and disk failures passed")

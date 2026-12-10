"""Compile and execute the production installation-generation guard."""
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess

root = Path(__file__).resolve().parents[2]
source = (root / "kernel/windows8/process.c").read_text(encoding="utf-8")
allocator_start = source.index("static unsigned app_generation1410(", source.index("static unsigned app_generation1410(") + 1)
allocator_end = source.index("static unsigned component_target_parent1412", allocator_start)
context_start = source.index("static unsigned app_context_current1410(")
context_end = source.index("\n}\n", context_start) + 2
context = source[context_start:context_end]
context = context.replace("static unsigned app_context_current1410(", "static unsigned production_app_context_current1410(")

fixture = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define WIN_PRODUCT_BASE147 "/Applications/Windows/"
#define V6_INVALID 1
#define V6_OK 0
#define V6_IO 3
#define V6_FULL 2
typedef struct { unsigned kind,size; } v6_entry;
typedef struct {
 char app_id1410[39],named_owner1410[256];
 uint64_t app_generation1410;
 unsigned app_admission1410,install_authority147,exe_context148,image_pin148,object;
} private_space142;
#define W8_REMOVE 4
static v6_entry generation_entry;
static uint64_t stored_generation;
static unsigned corrupt, fail_write;
static const char generation_path[]="/Data/Windows/InstallGenerations/{23170F69-40C1-2702-2606-000001000000}";
static void copy8(char *out,const char *in,unsigned cap){snprintf(out,cap,"%s",in);}
static unsigned path_append143(char *out,const char *in,unsigned cap){size_t n=strlen(out),m=strlen(in);if(n+m>=cap)return 1;memcpy(out+n,in,m+1);return 0;}
static const v6_entry *find8(const char *path){return !strcmp(path,generation_path)&&generation_entry.kind?&generation_entry:0;}
static void *m6_volume(void){return &generation_entry;}
static unsigned v6_verify(void *volume,const char *path){assert(volume==&generation_entry&&!strcmp(path,generation_path));return corrupt;}
static unsigned exact8(const char *path,unsigned offset,void *out,unsigned size){assert(!strcmp(path,generation_path)&&!offset&&size==8);memcpy(out,&stored_generation,8);return 0;}
static unsigned protected_prepare143(const char *path){assert(!strcmp(path,"/Data/Windows/InstallGenerations"));return 0;}
static void memory_source8(void){}
static unsigned v6_put(void *volume,const char *path,unsigned size,void(*source)(void),void *value){assert(volume==&generation_entry&&!strcmp(path,generation_path)&&size==8&&source==memory_source8);if(fail_write)return V6_IO;memcpy(&stored_generation,value,8);generation_entry=(v6_entry){1,8};return 0;}
static unsigned win_product_make147(char *out,unsigned cap,const char *code){if(cap<sizeof(WIN_PRODUCT_BASE147)+38||strlen(code)!=38)return 0;snprintf(out,cap,"%s%s",WIN_PRODUCT_BASE147,code);return 1;}
''' + source[allocator_start:allocator_end] + context + r'''
static int app_context_current1410(const private_space142 *space){
 return production_app_context_current1410(space);
}
static int dispatch_file_read(const private_space142 *space){return app_context_current1410(space)?0:-5;}
static int dispatch_registry_query(const private_space142 *space){return app_context_current1410(space)?0:-5;}
int main(void){
 private_space142 old={.app_id1410="{23170F69-40C1-2702-2606-000001000000}",.app_generation1410=1,.app_admission1410=1,.named_owner1410="old-owner"};
 assert(dispatch_file_read(&old)==-5); /* no generation record yet */
 assert(!app_generation1410("/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}",1,&old.app_generation1410));
 assert(dispatch_file_read(&old)==0&&dispatch_registry_query(&old)==0);
 uint64_t open_file_handle_generation=old.app_generation1410;
 uint64_t registry_handle_generation=old.app_generation1410;
 uint64_t replacement=0;
 assert(!app_generation1410("/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}",1,&replacement));
 assert(replacement==2);
 assert(dispatch_file_read(&old)==-5&&dispatch_registry_query(&old)==-5);
 assert(open_file_handle_generation!=replacement&&registry_handle_generation!=replacement);
 corrupt=1;
 assert(dispatch_file_read(&old)==-5&&dispatch_registry_query(&old)==-5);
 corrupt=0;
 fail_write=1;
 assert(app_generation1410("/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}",1,&replacement)==V6_IO);
 assert(stored_generation==2);
 return 0;
}
'''

with TemporaryDirectory() as work:
    c = Path(work) / "generation.c"
    exe = c.with_suffix(".exe")
    c.write_text(fixture, encoding="utf-8")
    subprocess.run(["clang", "-Wall", "-Wextra", "-Werror", str(c), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
print("PASS production generation allocator rejects stale file and registry contexts after reinstall")

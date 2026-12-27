"""Compile and execute the production installation-generation guard."""
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess

root = Path(__file__).resolve().parents[2]
source = (root / "kernel/windows8/process.c").read_text(encoding="utf-8")
allocator_start = source.index("static unsigned app_generation1410(", source.index("static unsigned app_generation1410(") + 1)
allocator_end = source.index('#include "stage18.inc"', allocator_start)
context_start = source.index("static unsigned app_context_matches1410(")
context_end = source.index("static unsigned installer_authority147(", context_start)
context = source[context_start:context_end]

fixture = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "engine/winproduct147.h"
#include "engine/windows8.h"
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
static unsigned v6_put(void *volume,const char *path,unsigned size,void(*source)(void),void *value){assert(volume==&generation_entry&&!strcmp(path,generation_path)&&size==8&&source==memory_source8);if(fail_write==1)return V6_IO;if(fail_write==2)return V6_OK;memcpy(&stored_generation,value,8);generation_entry=(v6_entry){1,8};return 0;}
''' + source[allocator_start:allocator_end] + context + r'''
int main(void){
 private_space142 old={.app_id1410="{23170F69-40C1-2702-2606-000001000000}",.app_admission1410=W8_PREVIEW,.named_owner1410="old-owner"};
 assert(!app_context_current1410(&old)&&app_context_matches1410(&old,1));
 old.app_admission1410=W8_RUN;
 assert(!app_context_matches1410(&old,1));
 assert(!app_generation1410("/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}",1,&old.app_generation1410));
 assert(old.app_generation1410==1&&app_context_current1410(&old));
 uint64_t replacement=0;
 assert(!app_generation1410("/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}",1,&replacement));
 assert(replacement==2);
 private_space142 current=old;
 current.app_generation1410=replacement;
 unsigned stale=app_context_current1410(&old),fresh=app_context_current1410(&current);
 printf("generation 1 -> 2: stale=%u current=%u\n",stale,fresh);
 if(stale!=0||fresh!=1)return 21;
 corrupt=1;
 assert(!app_context_current1410(&current));
 corrupt=0;
 fail_write=1;
 assert(app_generation1410("/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}",1,&replacement)==V6_IO);
 assert(stored_generation==2);
 /* A reported success with no durable change cannot grant generation 3. */
 fail_write=2;
 assert(app_generation1410("/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}",1,&replacement)==V6_IO);
 assert(stored_generation==2&&replacement==2&&app_context_current1410(&current));
 return 0;
}
'''

with TemporaryDirectory() as work:
    c = Path(work) / "generation.c"
    exe = c.with_suffix(".exe")
    c.write_text(fixture, encoding="utf-8")
    subprocess.run(["clang", "-Wall", "-Wextra", "-Werror", "-I", str(root/"include"), str(c), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
print("PASS production generation allocator and context check with in-memory storage")

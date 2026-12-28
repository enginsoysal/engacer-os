"""Host test of both directory dispatch paths and error propagation.
V6, file policy, path resolution and caller memory are simulated. No guest or disk.
"""
from pathlib import Path
import tempfile,subprocess
root=Path('kernel/windows8')
proc=(root/'process.c').read_text()
api=(root/'pe32_apis1410.inc').read_text()
src=r'''
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define V6_ENTRIES 4
#define ENGINE_M14
typedef struct {char path[256];unsigned kind;} v6_entry;
struct volume {v6_entry entries[V6_ENTRIES];};
static struct volume v;
static struct volume *m6_volume(void){return &v;}
static const v6_entry *find8(const char *p){
 for(unsigned i=0;i<V6_ENTRIES;i++)if(v.entries[i].kind&&!strcmp(v.entries[i].path,p))return &v.entries[i];
 return 0;
}
static unsigned fail,write_grant,created,removed,last;
static int path8(const char *path,unsigned write){return *path&&(!write||write_grant);}
static int equal8(const char *a,const char *b){return !strcmp(a,b);}
static int prefix8(const char *a,const char *b){size_t n=strlen(b);return !strncmp(a,b,n)&&a[n]=='/';}
static void copy8(char *out,const char *s,unsigned size){snprintf(out,size,"%s",s);}
#define length8 strlen
static int removable_bundle_tree1410(const char *p){(void)p;return 0;}
static int assembly_download_parent1411(const char *p){(void)p;return 0;}
static unsigned protected_prepare143(const char *p){(void)p;return 5;}
static unsigned v6_mkdir(struct volume *vol,const char *p){
 if(fail)return 1;
 strcpy(vol->entries[1].path,p);vol->entries[1].kind=2;++created;return 0;
}
static unsigned file_delete143(const char *p){
 if(fail)return 1117;
 if(!find8(p))return 2;
 ++removed;v.entries[1].kind=0;return 0;
}
typedef struct {unsigned kind,attributes;} w8_file_info;
typedef struct {char native[256];} w8_path_result143;
static int64_t path_user_resolve1410(unsigned arg,unsigned dir,w8_path_result143 *out,unsigned flags){
 (void)dir;
 if(arg==1&&!flags)strcpy(out->native,"/root/dir");
 else if(arg==2&&flags==4)strcpy(out->native,"/root/new");
 else return -5;
 return 0;
}
/* Synthetic narrow argument, distinct from the wide handle above. */
static int64_t path_ansi26(unsigned arg,w8_path_result143 *out){
 if(arg!=9)return -1113;
 strcpy(out->native,"/root/dir");return 0;
}
static int64_t path_ansi_mode36(unsigned arg,w8_path_result143 *out,unsigned flags){
 if(arg!=10||flags!=4)return -1113;
 strcpy(out->native,"/root/new");return 0;
}
static unsigned file_move143(const char *from,const char *to,unsigned replace){
 if(strcmp(from,"/root/dir")||strcmp(to,"/root/new"))return 87;
 return replace?0:183;
}
static unsigned file_attributes143(const char *p,unsigned a){return fail?1117:*p&&a==32?0:87;}
static unsigned information8(const v6_entry *e,w8_file_info *r){r->kind=e->kind;r->attributes=16;return 0;}
static uint32_t pe32_error1410(unsigned e,uint32_t r){last=e;return r;}
'''+api[api.index('enum {'):api.index('typedef struct {const char *name;')]+proc[proc.index('static int64_t directory_change36'):proc.index('static int64_t dispatch8(trap_frame*f){')]+(root/'pe32_paths36.inc').read_text()
checks=r'''
#define CALL(k,b,c) pe32_path_op36(k,(uint32_t[]){1,b,c})
#define C(expr,label) do {if(!(expr)){puts(label);return 1;}}while(0)
int main(void){
 const char *path="/root/dir";
 C(!CALL(X86_MKDIR36,0,0)&&last==5&&!created,"grant");
 write_grant=1;
 C(!CALL(X86_MKDIR36,1,0)&&last==50&&!created,"security");
 C(directory_change36(path,16)==-3&&!created,"parent");
 strcpy(v.entries[0].path,"/root");v.entries[0].kind=2;
 fail=1;
 C(!CALL(X86_MKDIR36,0,0)&&last==1117&&!created,"create failure");
 fail=0;
 C(CALL(X86_MKDIR36,0,0)&&created==1&&find8(path),"create");
 C(directory_change36(path,16)==-183&&created==1,"exists");
 C(CALL(X86_GETATTR36,0,0)==16&&CALL(X86_SETATTR36,32,0),"attributes");
 C(pe32_path_op36(X86_GETATTR_A36,(uint32_t[]){9})==16,"narrow get");
 C(pe32_path_op36(X86_SETATTR_A36,(uint32_t[]){9,32})==1,"narrow set");
 C(CALL(X86_GETATTR_A36,0,0)==UINT32_MAX&&last==1113,"narrow invalid");
 C(!pe32_path_op36(X86_SETATTR_A36,(uint32_t[]){0,32})&&last==87,"narrow null");
 fail=1;
 C(!pe32_path_op36(X86_SETATTR_A36,(uint32_t[]){9,32})&&last==1117,"narrow I/O");
 fail=0;
 C(!CALL(X86_DELETE36,0,0)&&last==5&&!removed,"wrong kind");
 strcpy(v.entries[2].path,"/root/dir/child");v.entries[2].kind=1;
 C(!CALL(X86_RMDIR36,0,0)&&last==145&&!removed,"child");
 C(!CALL(X86_MOVE36,2,0)&&last==183&&CALL(X86_MOVEEX36,2,1),"replace");
 C(!CALL(X86_MOVEEX36,2,2)&&last==50,"move flags");
 C(!CALL(X86_MOVEEX36,3,1)&&last==5,"destination");
 C(!pe32_path_op36(X86_MOVE_A36,(uint32_t[]){9,10})&&last==183,"move no replace");
 C(pe32_path_op36(X86_MOVEEX_A36,(uint32_t[]){9,10,1})==1,"move replace");
 C(!pe32_path_op36(X86_MOVEEX_A36,(uint32_t[]){9,11,1})&&last==1113,"move invalid");
 C(!pe32_path_op36(X86_MOVE_A36,(uint32_t[]){9,0})&&last==87,"move null");
 C(!pe32_path_op36(X86_RMDIR_A36,(uint32_t[]){9})&&last==145&&!removed,"nonempty narrow");
 v.entries[2].kind=0;fail=1;
 C(!CALL(X86_RMDIR36,0,0)&&last==1117&&!removed,"delete failure");
 fail=0;
 C(CALL(X86_RMDIR36,0,0)&&removed==1&&!find8(path),"remove");
 C(CALL(X86_GETATTR36,0,0)==UINT32_MAX&&last==2,"absent");
 puts("matched");return 0;
}
'''
mutations=[
 ('narrow get','path_ansi26(args[0],&source)','path_ansi26(1,&source)'),
 ('narrow set','case X86_SETATTR_A36:api=X86_SETATTR36','case X86_SETATTR_A36:api=X86_GETATTR36'),
 ('move no replace','path_ansi_mode36(args[1],&destination,4)','path_ansi_mode36(args[1],&destination,0)'),
 ('move invalid','path_ansi_mode36(args[1],&destination,4)','path_ansi_mode36(10,&destination,4)'),
 ('nonempty narrow','case X86_RMDIR_A36:api=X86_RMDIR36','case X86_RMDIR_A36:api=X86_DELETE36'),
 ('narrow null','if(narrow&&!args[0])','if(0)'),
 ('narrow I/O','error=file_attributes143(path,args[1]);','file_attributes143(path,args[1]);'),
 ('grant','if(!path8(path,1))return -5;',''),
 ('create failure','? -1117:0'.replace(' ',''),'?0:0'),
 ('child','return -145;','return -3;'),
 ('replace','api==X86_MOVE36?0:args[2]','0'),
 ('wrong kind','info.kind==1?','info.kind==2?'),
 ('destination','path_user_resolve1410(args[1],0,&destination,4)','path_user_resolve1410(2,0,&destination,4)'),
 ('delete failure','return -(int64_t)file_delete143(path);','file_delete143(path);return 0;')]
with tempfile.TemporaryDirectory() as work:
    for idx,(label,old,new) in enumerate([('matched',None,None)]+mutations):
        if old and src.count(old)!=1:raise RuntimeError(old)
        (Path(work)/'host.c').write_text((src.replace(old,new) if old else src)+checks)
        exe=Path(work)/f't{idx}.exe'
        subprocess.run(['clang','-O2','-D_CRT_SECURE_NO_WARNINGS','host.c','-o',exe],check=True,cwd=work)
        r=subprocess.run([exe],capture_output=True,text=True)
        if r.returncode!=int(bool(idx)) or r.stdout.strip()!=label:raise RuntimeError((label,r))
        print(idx,'detected' if idx else 'original',label)


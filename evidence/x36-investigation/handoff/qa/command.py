"""Independent check of the reviewed i386 alias branch. No task execution."""
from pathlib import Path
import tempfile,hashlib,subprocess
def read(n):
    b=Path(n).read_bytes()
    print(hashlib.sha256(b).hexdigest(),n,flush=True)
    return b.decode().replace('\r\n','\n')
def cut(s,a,b):
    i=s.index(a)
    return s[i:s.index(b,i)]
p=read('kernel/windows8/process.c')
ops=read('kernel/windows8/process142.inc')
read('include/engine/windows8.h')
src=r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <engine/windows8.h>
static w8_mailbox input8;
"""
src+='\n'.join(cut(p,key,'\n') for key in ('static unsigned length8(const char*s){','static void copy8(char*out','static int prefix8(const char*p'))
src+="""
static int build(const char *source,const char *root,const char *alias,const char *arguments){
 const char *base=root;
 if(!alias)return -2;
"""+cut(p,"   if(!prefix8(source,base)||source[length8(base)]!='/')goto failure;","  }\n  if(pe32_start1410")+"""
 return 0;
 failure:return 1;
}
static unsigned classify(const char *alias,unsigned reviewed_i386){
"""+cut(ops,' unsigned app=alias!=0',' unsigned x86=reviewed_i386;')+"""
 return app;
}
"""
tests=r"""
#define ROOT "/Applications/Windows/{BB188DEB-1743-47C4-B383-F7C9F182C111}"
#define SOURCE ROOT "/.Engacer/Installer.exe"
#define ALIAS "C:\\Program Files\\Engacer Application"
#define EXE "\"C:\\Program Files\\Engacer Application\\.Engacer\\Installer.exe\""
int main(void){
 if(classify(ALIAS,1)||!classify(ALIAS,0)||classify(NULL,0))return 1;
 if(build(SOURCE,ROOT,ALIAS,"")||strcmp(input8.startup_command,EXE))return 2;
 const char tail[]="  --flag \"one two\" /X=abc  ";
 if(build(SOURCE,ROOT,ALIAS,tail)||strncmp(input8.startup_command,EXE " ",sizeof(EXE))||
    strcmp(input8.startup_command+sizeof(EXE),tail))return 3;
 char extra[1300];memset(extra,'a',sizeof(extra));extra[1023]=0;
 if(build(SOURCE,ROOT,ALIAS,extra)||strlen(input8.startup_command)!=sizeof(EXE)+1023||
    strcmp(input8.startup_command+sizeof(EXE),extra))return 4;
 extra[1023]='a';extra[1299]=0;
 if(build(SOURCE,ROOT,ALIAS,extra)!=1)return 5;
 if(build(ROOT "x/.Engacer/Installer.exe",ROOT,ALIAS,tail)!=1)return 6;
 return 0;
}
"""
changes=[('classification','alias!=0&&!reviewed_i386','alias!=0',1),
         ('quote',"""line[0]='"';""","""line[0]=' ';""",2),
         ('arguments','copy8(line+n,arguments,','copy8(line+n,"",',3)]
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    for label,old,new,expected in [('production','','',0),*changes]:
        if old and src.count(old)!=1:raise RuntimeError(label)
        (d/'command.c').write_text(src.replace(old,new)+tests)
        subprocess.run(['clang','-DENGINE_M14','-O1','-Werror','-I',str(Path('include').resolve()),'command.c','-o','observe.exe'],check=True,cwd=d)
        result=subprocess.run([str(d/'observe.exe')],cwd=d,timeout=10)
        if result.returncode!=expected:raise RuntimeError((label,result.returncode))
        print(label,result.returncode)
print('Host-only reviewed alias branch. Quoting, separators, empty and 1023-byte arguments, overflow, unrelated path and setup classification checked.')


"""Compile the actual desktop drop consumer with a controlled COM source.
The QEMU run separately exercises real clipboard memory, I/O and user input.
Run from the repository root with Python and clang.
"""
import subprocess,tempfile
from pathlib import Path
src=Path('user/windows8/api.c').read_text(encoding='utf8')
fragment=src[src.index('typedef struct {uint16_t format;void *device;'):src.index('#endif',src.index('static int MS f_DoDragDrop'))]
driver=r'''
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <uchar.h>
#define MS
typedef uint16_t WCHAR;
typedef uintptr_t HANDLE;
typedef struct {unsigned message,wp;} ui_msg144;
static int phase,mode,copied,released,locked,accepted;
static HANDLE capture;
static uint16_t data[64];
static int f_GetMessageW(ui_msg144 *m,int a,int b,int c){
 if(phase++>1)return -1;
 m->message=mode==1&&phase==1?0x100:0x202;m->wp=m->message==0x100?27:0;return 1;
}
static HANDLE f_GetCapture(void){return capture;}
static HANDLE f_GetFocus(void){return 1;}
static void f_SetCapture(HANDLE h){capture=h;}
static void f_ReleaseCapture(void){capture=0;}
static void f_PostQuitMessage(int a){}
static void f_TranslateMessage(void *a){}
static void f_DispatchMessageW(void *a){}
#define WUI_DROP_FOLDER14 1
static int ui_call144(int op,HANDLE window,char *s,int arg){strcpy(s,"C:\\out");return mode==2?-2:0;}
static void winpath8(const char*s,char*out,int cap){strcpy(out,s);}
static int utf8_to16(const char*s,WCHAR*out,int cap){int i=0;while(*s)out[i++]=*s++;out[i]=0;return i;}
static size_t f_GlobalSize(HANDLE h){return sizeof(data);}
static const void*f_GlobalLock(HANDLE h){++locked;return data;}
static void f_GlobalUnlock(HANDLE h){--locked;}
static void f_GlobalFree(HANDLE h){++released;}
static int f_GetLastError(void){return 80;}
static int f_CopyFileW(const WCHAR*a,const WCHAR*b,int exclusive){
 ++copied;
 if(!exclusive||memcmp(a,u"C:\\src\\item",sizeof(u"C:\\src\\item"))||
    memcmp(b,u"C:\\out\\item",sizeof(u"C:\\out\\item")))return 0;
 return mode!=5;
}
FRAGMENT
static int feedback(void*s,unsigned allowed){accepted=allowed;return 0;}
static int query(void*s,int escape,unsigned state){return escape?0x40101:0x40100;}
static int get(void*s,drop_format14*f,drop_medium14*m){
 if(!accepted||f->format!=15||f->aspect!=1||f->index!=-1||f->medium!=1)return -1;
 m->type=1;m->memory=1;
 memset(data,0,sizeof data);data[0]=mode==3?129:20;data[8]=1;
 memcpy(data+10,u"C:\\src\\item\0extra",sizeof(u"C:\\src\\item\0extra"));
 if(mode!=4)data[22]=0;
 return 0;
}
int main(void){
 void *dataops[]={0,0,0,get},*sourceops[]={0,0,0,query,feedback};
 void **a=dataops,**b=sourceops;
 for(mode=0;mode<6;mode++){
  phase=copied=released=locked=accepted=0;
  unsigned effect=99;
  int r=f_DoDragDrop(&a,&b,1,&effect);
  if(capture||locked||effect!=(mode==0)||copied!=(mode==0||mode==5)||
     released!=(mode!=1&&mode!=2)||
     (mode==0?r!=0x40100:mode<=2?r!=0x40101:r>=0))return 1+mode;
 }
 return 0;
}
'''
changes=[('original','','',0),('ignore_escape','msg.wp==27','msg.wp==28',2),
 ('allow_multi','&&!source[n+1]','',5),('overwrite','source,target,1','source,target,0',1),
 ('invent_success','if(error)result=error;','if(error&&error!=(int)0x80070050)result=error;',6),
 ('leak_memory','f_GlobalFree(medium.memory);','(void)0;',1)]
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'consumer.c'
 for name,old,new,expected in changes:
  if old and fragment.count(old)!=1:raise RuntimeError(name)
  p.write_text(driver.replace('FRAGMENT',fragment.replace(old,new)))
  exe=p.with_suffix('.exe')
  subprocess.run(['clang','-D_CRT_SECURE_NO_WARNINGS',str(p),'-o',str(exe)],check=True)
  result=subprocess.run([exe]).returncode
  print(name,result)
  if result!=expected:raise RuntimeError(name)




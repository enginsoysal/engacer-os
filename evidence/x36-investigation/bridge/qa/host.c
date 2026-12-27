/* RAM-only typed backing for selected bridge calls. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "interpret36.h"
#include <engine/winmap146.h>
#include <engine/windows8.h>
#include "providers145.inc"
typedef uint64_t HANDLE;
#define equal8(a,b) (!strcmp((a),(b)))
#define case8 _stricmp
#define len8 strlen
static unsigned allocs,live,fail,mode,checks,wrong,closed,created,views,vm,last,unmap_fail,calls;
static unsigned char data[4096],private_mem[8192];
static const HANDLE token=UINT64_C(0x1511000010223040);
void *calloc8(size_t n,size_t size){
 allocs++;if(fail){fail=0;return NULL;}
 void *p=calloc(n,size);if(p)live++;return p;
}
void free8(void*p){if(p){if(!live)abort();live--;free(p);}}
void exit8(unsigned code){abort();}
static void last8(unsigned n){last=n;}
static HANDLE f_CreateFileMappingA(HANDLE h,unsigned attr,unsigned prot,unsigned hi,unsigned lo,void *name){
 if(h!=UINT64_MAX||attr||prot!=4||hi||lo!=sizeof(data)||name)abort();
 created++;if(mode==9)fail=1;
 return token;
}
static int f_CloseHandle(HANDLE h){
 if(h!=token||closed)return 0;
 closed++;return 1;
}
static int f_FindClose(HANDLE h){if(h!=token)abort();wrong++;return 0;}
static int64_t sys8(unsigned cmd,unsigned op,uintptr_t request,uintptr_t result,unsigned x,unsigned y){
 if(cmd!=W8_SYS_MAPPING146||op!=WMAP_VIEW146||x||y)abort();
 wmap_view146 *r=(void*)request;
 wmap_result146 *out=(void*)result;
 if(r->handle!=token||closed)return -6;
 if(r->offset||r->bytes!=sizeof(data))return -87;
 out->handle=(uintptr_t)data;out->bytes=sizeof(data);views++;
 if(mode==4)fail=1;
 return 0;
}
static int f_UnmapViewOfFile(void *p){
 if(p==private_mem){wrong++;return 0;}
 if(p!=data||!views)abort();
 if(mode==3&&!unmap_fail++){last=87;return 0;}
 views--;return 1;
}
static void *f_VirtualAlloc(unsigned a,unsigned bytes,unsigned type,unsigned protect){
 if(a||bytes!=8192||type!=0x3000||protect!=4||vm)abort();
 vm++;if(mode==5)fail=1;return private_mem;
}
static int f_VirtualFree(void *p,unsigned n,unsigned how){
 if(p==data){wrong++;return 0;}
 if(p!=private_mem||n||how!=0x8000||!vm)abort();
 vm--;return 1;
}
#define CHECK(x) do{if(!(x)){fprintf(stderr,"failed %s\n",#x);exit(3);}checks++;}while(0)
/* FILE BRIDGE */
/* MEMORY BRIDGE */
static int inspect(interp36 *p){
 unsigned a=allocate36(p,33,1),b=allocate36(p,17,2);
 CHECK(a&&b&&b!=a&&!(a&15)&&!(b&15));
 CHECK(!release36(p,a,2)&&!release36(p,b+1,2)&&!release36(p,a,0));
 CHECK(capacity36(p,a,1)==33&&!capacity36(p,a,2)&&capacity36(p,b,2)==17);
 CHECK(span36(p,a+32,1,1)&&!span36(p,a+32,2,0)&&!span36(p,a+33,1,0));
 unsigned char backing[19]={0};
 fail=1;CHECK(!allocate36(p,32,1)&&capacity36(p,a,1)==33);
 unsigned ro=view36(p,backing,19,0),rw=view36(p,backing,19,1);
 CHECK(ro&&rw&&!(ro&65535)&&!(rw&65535)&&rw!=ro);
 CHECK(unview36(p,ro)==backing&&!unview36(p,ro+1)&&!unview36(p,a));
 CHECK(!release36(p,ro,1)&&!release36(p,rw,2));
 CHECK(!span36(p,ro,1,1)&&span36(p,ro,19,0)==backing);
 CHECK(span36(p,rw+18,1,1)==backing+18&&!span36(p,rw+18,2,0));
 CHECK(!span36(p,rw-1,2,0)&&!span36(p,rw,0,1));
 *(unsigned char*)span36(p,rw+5,1,1)=89;
 CHECK(*(unsigned char*)span36(p,ro+5,1,0)==89);
 CHECK(release36(p,ro,0)&&!release36(p,ro,0)&&!span36(p,ro,1,0));
 CHECK(release36(p,rw,0)&&!span36(p,rw,1,1)&&backing[5]==89);
 CHECK(release36(p,a,1)&&release36(p,b,2));
 CHECK(!allocate36(p,8,0)&&!view36(p,0,1,1)&&!view36(p,backing,0,1));
 return 0;
}
static unsigned dispatch(interp36 *p,const char*lib,const char*sym){
 if(!calls++)inspect(p);
 if(mode==10&&equal8(sym,"HeapReAlloc"))fail=1;
 return call36(p,lib,sym);
}
static unsigned reader(void*f,unsigned off,void*out,unsigned size){
 return fseek(f,off,SEEK_SET)||fread(out,1,size,f)!=size;
}
int main(int argc,char **argv){
 if(argc!=3)return 1;
 FILE*f=fopen(argv[1],"rb");if(!f)return 2;
 mode=atoi(argv[2]);fseek(f,0,SEEK_END);unsigned size=(unsigned)ftell(f);
 result36 r={0};
 unsigned rc=interpret36(reader,f,size,dispatch,&r);
 fclose(f);
 printf("%u %u %u %u %u %u %u %u %u %u %u %u %u %s\n",rc,r.exit_code,live,vm,views,wrong,closed,last,checks,calls,(unsigned)r.steps,created-closed,handles36!=NULL,r.symbol);
 return 0;
}

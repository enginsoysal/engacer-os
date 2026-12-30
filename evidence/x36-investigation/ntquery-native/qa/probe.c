#include "prefix.h"
API B *VirtualAlloc(B*,H,U,U);
API U VirtualFree(B*,H,U);
API H VirtualQuery(B*,void*,H);
API U NtQueryVirtualMemory(H,B*,U,void*,H,H*);
static U r[176];
typedef struct{H start,alloc;U ap,pad;H size;U state,prot,type,last;} M;
_Static_assert(sizeof(M)==48,"x64");
static const B seed[128]={
#include "seed.h"
};
static void check(B*base,B*ptr,U num,U len,H proc,U kind,U output){
 U *a=r+num*12;
 H returned=97;
 struct {H left;M m;H right;} box;
 M win;
 for(U i=0;i<sizeof box;i++)((B*)&box)[i]=0xad;
 SetLastError(912+num);
 a[0]=NtQueryVirtualMemory(proc,ptr,kind,output==2?0:&box.m,len,output==1?0:&returned);
 a[1]=GetLastError();a[2]=returned;
 U diff=0;for(U i=0;i<sizeof box;i++)if(((B*)&box)[i]!=0xad)diff++;
 a[3]=box.left==0xadadadadadadadadULL&&box.right==box.left;
 if(a[0]){a[4]=diff;return;}
 a[4]=box.m.start-(H)base;a[5]=box.m.alloc==(H)base;a[6]=box.m.size;a[7]=box.m.state;a[8]=box.m.prot;a[9]=box.m.type;
 a[10]=VirtualQuery(ptr,&win,sizeof win);
 if(a[10]==48)for(U i=0;i<48;i++)a[11]+=((B*)&win)[i]!=((B*)&box.m)[i];
}
void entry(void){
 InitCommonControls();
 B*p=VirtualAlloc(0,0x5000,0x2000,4);if(!p)ExitProcess(74);
 check(p,p,0,48,-1,0,0);
 r[156]=VirtualAlloc(p+4096,0x3000,0x1000,4)==p+4096;
 if(!r[156])ExitProcess(75);
 for(U i=0;i<3;i++)p[4096*(1+i)]=(B)(1+(seed[i]&127));
 check(p,p+4099,1,48,-1,0,0);
 r[157]=VirtualFree(p+8198,17,0x4000);
 check(p,p+4099,2,48,-1,0,1);
 check(p,p+8201,3,48,-1,0,0);
 check(p,p+12290,4,48,-1,0,0);
 r[158]=VirtualAlloc(p+8192,4096,0x1000,4)==p+8192;
 if(!r[158])ExitProcess(76);
 for(U i=0;i<3;i++)r[159+i]=p[4096*(1+i)];
 check(p,p+4096,5,64,-1,0,0);
 check(p,p+4096,6,47,-1,0,0);
 check(p,p+4096,7,48,-1,98,0);
 check(p,p+4096,8,48,0,0,0);
 check(p,p+4096,9,48,-1,0,2);
 check(p,(B*)0x70010000,10,48,-1,0,0);
 check(p,p+16384,11,48,-1,0,0);
 check(p,p+4096,12,48,0x4455,0,0);
 r[162]=VirtualFree(p,0,0x8000);
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U written=0;
 if(!WriteFile(f,r,sizeof r,&written,0)||written!=sizeof r||!CloseHandle(f))ExitProcess(82);
 ExitProcess(0);
}

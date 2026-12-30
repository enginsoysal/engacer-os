#include "prefix.h"
typedef struct {U start,end,unwind;} Func;
API U RtlAddGrowableFunctionTable(H*,Func*,U,U,H,H);
API void RtlGrowFunctionTable(H,U);
API void RtlDeleteGrowableFunctionTable(H);
API Func*RtlLookupFunctionEntry(H,H*,void*);
API H RtlVirtualUnwind(U,H,H,const Func*,H*,H*,H*,void*);
API H VirtualAlloc(H,H,U,U);
API U VirtualFree(H,H,U);
API H VirtualQuery(H,void*,H);
static U out[512],n;
#define add(x) do{U val=(U)(x);out[n++]=val;}while(0)
static H base;static Func table[3]={{64,128,512},{192,288,512},{352,400,512}};
static __declspec(align(16)) H ctx[160],stack[12],info[8];
static U lookup(unsigned index,U visible){
 H found=0;Func*r=RtlLookupFunctionEntry(base+table[index].start+12,&found,0);
 return visible?(r==&table[index]&&found==base):!r;
}
void entry(void){
 InitCommonControls();
 H h=0,stale=0;U size=4096;
 base=VirtualAlloc(0,size,0x3000,4);if(!base)ExitProcess(81);
 add(VirtualQuery(base,info,48));add(((U*)info)[9]);
 B *meta=(B*)(base+512);
 meta[0]=1;meta[1]=4;meta[2]=1;meta[3]=0;meta[4]=4;meta[5]=0x32;
 add(RtlAddGrowableFunctionTable(&h,table,3,2,base,base+size));
 add(RtlAddGrowableFunctionTable(&h,table,2,3,base,base+220));
 table[1].start=32;add(RtlAddGrowableFunctionTable(&h,table,2,3,base,base+size));table[1].start=192;
 add(RtlAddGrowableFunctionTable(&h,table,0,3,base,base+size));add(h!=0);add(lookup(0,0));
 RtlGrowFunctionTable(h,1);add(lookup(0,1));add(lookup(1,0));
 RtlGrowFunctionTable(h,4);add(lookup(1,0));
 RtlGrowFunctionTable(h,2);add(lookup(0,1));add(lookup(1,1));add(lookup(2,0));
 H data=0,frame=0,pc=base+224;
 stack[4]=0x777777;ctx[19]=(H)stack;ctx[31]=pc;
 add(!RtlVirtualUnwind(0,base,pc,&table[1],ctx,&data,&frame,0));
 add(frame==(H)stack);add(ctx[19]==(H)&stack[5]);add(ctx[31]==stack[4]);
 RtlDeleteGrowableFunctionTable(h);add(lookup(0,0));add(lookup(1,0));stale=h;
 add(RtlAddGrowableFunctionTable(&h,table,1,3,base,base+size));add(lookup(0,1));
 RtlGrowFunctionTable(stale,3);add(lookup(1,0));RtlDeleteGrowableFunctionTable(stale);add(lookup(0,1));
 RtlDeleteGrowableFunctionTable(h);add(lookup(0,0));add(VirtualFree(base,0,0x8000));
 out[511]=n;
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}

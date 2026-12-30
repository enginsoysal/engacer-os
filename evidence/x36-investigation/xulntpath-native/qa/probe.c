#include "prefix.h"
typedef struct {W len,max; W *ptr;} Text;
API void RtlInitUnicodeString(Text*,const W*);
API void RtlFreeUnicodeString(Text*);
API U RtlDosPathNameToNtPathName_U_WithStatus(const W*,Text*,W**,void*);
API B RtlFreeHeap(H,U,void*);
API U NtClose(H);
API H GetProcessHeap(void);
API B *HeapAlloc(H,U,H);
API H HeapSize(H,U,void*);
API U SetCurrentDirectoryW(const W*);
static const B seed[128]={
#include "seed.h"
};
static U out[160],n;
static W paths[6][90];
#define add(v) out[n++]=(U)(v)
void entry(void){
 InitCommonControls();
 Text t;W init[]=L"k\u0394\U00010400";
 RtlInitUnicodeString(&t,init);add(t.len);add(t.max);add(t.ptr==init);
 init[1]=0x1234;add(t.ptr?t.ptr[1]:0);
 RtlInitUnicodeString(&t,0);add(t.len);add(t.max);add(!t.ptr);
 H heap=GetProcessHeap();
 add(SetCurrentDirectoryW(L"C:\\Users\\Owner\\Documents"));
 const W*names[]={DOC L".\\nt-\u0394.txt",L"folder\\..\\restart.bin",L"..\\Documents\\q.bin",DOC,L"\\\\?\\C:\\Users\\Owner\\Documents\\deep.txt",L""};
 for(U i=0;i<6;i++){
 W *part=(W*)1;SetLastError(813);
 add(RtlDosPathNameToNtPathName_U_WithStatus(names[i],&t,&part,0));add(GetLastError());
 add(t.len);add(t.max);add(part?(H)part-(H)t.ptr:0);
 W*buf=t.ptr;
 add(buf&&buf!=names[i]&&HeapSize(heap,0,buf)>=t.max);
 if(buf)for(U j=0;j<90&&j<=t.len/2;j++)paths[i][j]=buf[j];
 RtlFreeUnicodeString(&t);add(!t.ptr&&!t.max&&!t.len);
 add(!buf||HeapSize(heap,0,buf)==~(H)0);
 }
 add(RtlDosPathNameToNtPathName_U_WithStatus(0,&t,0,0));add(RtlDosPathNameToNtPathName_U_WithStatus(L"ok",0,0,0));
 B*bytes=HeapAlloc(heap,0,128);
 add(!!bytes);if(!bytes)ExitProcess(33);
 for(U i=0;i<128;i++)bytes[i]=seed[i];
 SetLastError(874);add(RtlFreeHeap(0,0,bytes));add(GetLastError());add(HeapSize(heap,0,bytes)>=128);
 H f=CreateFileW(DOC L"restart.bin",0x40000000,0,0,1,0,0);
 U count=0;add(WriteFile(f,bytes,128,&count,0));add(count);
 SetLastError(552);add(NtClose(f));add(GetLastError());add(NtClose(f));add(GetLastError());
 add(WriteFile(f,seed,11,&count,0));add(GetLastError());
 SetLastError(332);add(RtlFreeHeap(heap,0,bytes));add(GetLastError());add(HeapSize(heap,0,bytes)==~(H)0);
 out[159]=n;
 H file=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&count,0)||count!=sizeof out||!WriteFile(file,paths,sizeof paths,&count,0)||count!=sizeof paths||!CloseHandle(file))ExitProcess(82);
 ExitProcess(0);
}

#include "prefix.h"
typedef struct {U size,flags,type,reserved;W id[200];} Filter;
typedef struct {U type,reserved;W id[200];} Event;
typedef U(*Notify)(H,H,U,Event*,U);
API U CM_Register_Notification(Filter*,H,Notify,H*);
API U CM_Unregister_Notification(H);
API U CM_Get_Device_IDW(U,W*,U,U);
API U CM_Locate_DevNodeW(U*,W*,U);
API U GetCurrentThreadId(void);
static Filter filter={416,2,2,0,{0}};
static const B seed[128]={
#include "seed.h"
};
static H handles[2];
typedef struct {U action,valid,size,type,tid,reserved;W id[200];} Rec;
typedef struct {U found,node,rc,short_rc,guard,gone,idgone,ready;W name[200],small[6];} Query;
static struct {U regs[2],close[2],stale[2],missing,parent;volatile U count[2];Query q[2];Rec logs[2][8];} report;
static U cb(H h,H context,U action,Event*payload,U size){
 U k=(U)context-0x712;
 if(k>1)return 0;
 U i=report.count[k];
 if(i>=8){report.count[k]=9;return 0;}
 Rec*r=&report.logs[k][i];
 r->action=action;r->valid=h==handles[k]&&!!h;r->size=size;r->tid=GetCurrentThreadId();
 if(size>=10&&payload){
  r->type=payload->type;r->reserved=payload->reserved;
  for(U j=0;j<200&&j*2+10<=size;j++){r->id[j]=payload->id[j];if(!r->id[j])break;}
 }
 __atomic_store_n(&report.count[k],i+1,__ATOMIC_RELEASE);return 0;
}
static U phase(U index){
 W path[]=DOC L"phase0.bin";
 path[sizeof(path)/2-6]='0'+index;
 H f=CreateFileW(path,0x40000000,0,0,1,0,0);U written=0;
 if(!WriteFile(f,seed+index,11,&written,0)||written!=11||!CloseHandle(f))return 0;
 U goal=3*(index/2)+2+index%2;
 for(U i=0;i<1200;i++){
   if(report.count[1]>=goal&&(index>=2||report.count[0]>=goal))return 1;
   Sleep(25);
 }
 return 0;
}
void entry(void){
 InitCommonControls();
 U unknown=0;report.missing=CM_Locate_DevNodeW(&unknown,L"USB\\QA_DOES_NOT_EXIST\\PROBE36",0);
 report.parent=GetCurrentThreadId();
 for(U i=0;i<2;i++)report.regs[i]=CM_Register_Notification(&filter,0x712+i,cb,&handles[i]);
 for(U i=0;i<2&&!report.regs[0]&&!report.regs[1];i++){
  if(!phase(2*i))break;
  Query*q=report.q+i;q->ready=1;
  W*id=report.logs[1][3*i+1].id;
  q->found=CM_Locate_DevNodeW(&q->node,id,0);
  q->rc=CM_Get_Device_IDW(q->node,q->name,200,0);
  q->small[4]=0x1234;q->small[5]=0xfedc;
  q->short_rc=CM_Get_Device_IDW(q->node,q->small,4,0);
  q->guard=q->small[4]==0x1234&&q->small[5]==0xfedc;
  if(!phase(2*i+1))break;
  q->ready=2;
  W buffer[200];q->gone=CM_Get_Device_IDW(q->node,buffer,200,0);
  q->idgone=CM_Locate_DevNodeW(&unknown,id,0);
  report.close[i]=CM_Unregister_Notification(handles[i]);
  report.stale[i]=CM_Unregister_Notification(handles[i]);
 }
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U written=0;
 if(!WriteFile(f,&report,sizeof report,&written,0)||written!=sizeof report||!CloseHandle(f))ExitProcess(82);
 ExitProcess(0);
}

/* Immutable snapshots of actual live Windows execution-domain processes.
 * Native desktop components are outside this compatibility PID namespace. */
#include <engine/sha256.h>
#define SNAPSHOT_TAG148 UINT64_C(0xd0000000)
static HANDLE snapshot_handle148(HANDLE handle){uint64_t low=(uint32_t)handle;if(handle!=low&&handle!=(uint64_t)(int64_t)(int32_t)low)return 0;return(low&UINT64_C(0xf0000000))==SNAPSHOT_TAG148?low:0;}
typedef struct {uint32_t size,usage,pid,pad;uint64_t heap;uint32_t module,threads,parent;int32_t priority;uint32_t flags;WCHAR name[260];uint32_t tail;} process_entry148;
_Static_assert(sizeof(process_entry148)==568&&offsetof(process_entry148,name)==44,"AMD64 PROCESSENTRY32W layout");
typedef struct {HANDLE handle;unsigned next,reserved;w8_process_snapshot148 view;} snapshot148;
static snapshot148*snapshots148[8];static unsigned snapshot_generation148;static lock142 snapshot_lock148;
static snapshot148*snapshot_find148(HANDLE handle){handle=snapshot_handle148(handle);if(!handle)return 0;unsigned slot=(unsigned)(handle&7u);snapshot148*s=snapshots148[slot];return s&&s->handle==handle?s:0;}
static int snapshot_close148(HANDLE handle){lock_enter142(&snapshot_lock148);snapshot148*s=snapshot_find148(handle);if(!s){lock_leave142(&snapshot_lock148);last8(6);return 0;}snapshots148[handle&7u]=0;free8(s);lock_leave142(&snapshot_lock148);return 1;}
static HANDLE MS f_CreateToolhelp32Snapshot(unsigned flags,unsigned pid){
 (void)pid;if(flags!=2){last8(50);return UINT64_MAX;}
 lock_enter142(&snapshot_lock148);unsigned slot=0;while(slot<8&&snapshots148[slot])++slot;
 if(slot==8||snapshot_generation148==0xffffff){lock_leave142(&snapshot_lock148);last8(8);return UINT64_MAX;}
 snapshot148*s=calloc8(1,sizeof(*s));if(!s){lock_leave142(&snapshot_lock148);last8(8);return UINT64_MAX;}
 int64_t status=(int64_t)sys8(W8_SYS_PROCESSES148,(uint64_t)(uintptr_t)&s->view,0,0,0,0);
 if(status<0||s->view.count>W8_PROCESS_SNAPSHOT_MAX148){free8(s);lock_leave142(&snapshot_lock148);last8(status<0?(unsigned)-status:13);return UINT64_MAX;}
 s->handle=SNAPSHOT_TAG148|((uint64_t)(++snapshot_generation148)<<3)|slot;snapshots148[slot]=s;HANDLE result=s->handle;lock_leave142(&snapshot_lock148);return result;
}
static int process_next148(HANDLE handle,process_entry148*out,unsigned first){
 if(!out){last8(87);return 0;}if(sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)out,sizeof(*out),3,0,0)){last8(998);return 0;}if(out->size!=sizeof(*out)){last8(24);return 0;}
 lock_enter142(&snapshot_lock148);snapshot148*s=snapshot_find148(handle);if(!s){lock_leave142(&snapshot_lock148);last8(6);return 0;}if(first)s->next=0;
 if(s->next>=s->view.count){lock_leave142(&snapshot_lock148);last8(18);return 0;}
 w8_process_record148 record=s->view.records[s->next];process_entry148 result={.size=sizeof(result),.pid=record.pid,.threads=record.threads,.parent=record.parent,.priority=8};
 if(utf8_to16(record.name,result.name,260)<0){lock_leave142(&snapshot_lock148);last8(1113);return 0;}++s->next;lock_leave142(&snapshot_lock148);memcpy(out,&result,sizeof(result));return 1;
}
static int MS f_Process32FirstW(HANDLE handle,process_entry148*out){return process_next148(handle,out,1);}
static int MS f_Process32NextW(HANDLE handle,process_entry148*out){return process_next148(handle,out,0);}
typedef struct {
 uint32_t session,pid;
 WCHAR *name;
 void *sid;
} wts_process_info1411;
static int MS f_WTSEnumerateProcessesW(HANDLE server,unsigned reserved,unsigned version,
                                      wts_process_info1411 **out,unsigned *count){
 if(!out||!count||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)count,sizeof(*count),2,0,0)){last8(87);return 0;}
 *out=0;*count=0;
 if(server||reserved||version!=1){last8(87);return 0;}
 w8_process_snapshot148 view;
 int64_t status=(int64_t)sys8(W8_SYS_PROCESSES148,(uintptr_t)&view,13,0,0,0);
 if(status<0||view.count>W8_PROCESS_SNAPSHOT_MAX148){
  last8(status<0?(unsigned)-status:13);return 0;
 }
 if(!view.count)return 1;
 wts_process_info1411 *records=alloc8(view.count*(sizeof(*records)+128+28));
 if(!records){last8(8);return 0;}
 uint8_t *extra=(uint8_t *)(records+view.count);
 uint8_t sid[28]={1,5,0,0,0,0,0,5};
 uint32_t parts[5]={21,0,0,0,1000};
 uint8_t digest[32];
 engine_sha256(job8->user_root,len8(job8->user_root),digest);
 memcpy(parts+1,digest,12);
 memcpy(sid+8,parts,sizeof(parts));
 for(unsigned i=0;i<view.count;++i,extra+=156){
  WCHAR *name=(WCHAR *)extra;
  if(utf8_to16(view.records[i].name,name,64)<0){
   free8(records);last8(1113);return 0;
  }
  memcpy(extra+128,sid,sizeof(sid));
  records[i]=(wts_process_info1411){1,view.records[i].pid,name,extra+128};
 }
 *out=records;*count=view.count;
 return 1;
}
static void MS f_WTSFreeMemory(void *memory){
 if(memory&&allocation_size8(memory)!=SIZE_MAX)free8(memory);
}

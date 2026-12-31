/* Native child startup is brokered by the kernel, never a host/guest OS launch. */
typedef struct {unsigned size,pad;uint64_t reserved,desktop,title;unsigned x,y,width,height,columns,rows,fill,flags;uint16_t show,reserved_bytes;unsigned pad2;uint64_t reserved_data,input,output,error;} startup142;
_Static_assert(sizeof(startup142)==104,"Win64 STARTUPINFO layout");
_Static_assert(sizeof(w8_process_result)==24,"Win64 PROCESS_INFORMATION layout");
static int first_executable142(const WCHAR*command,WCHAR*out,unsigned cap){unsigned at=0,n=0,quoted=0;if(!command)return 0;while(command[at]==' '||command[at]=='\t')++at;if(command[at]=='"'){quoted=1;++at;}
 while(command[at]){WCHAR c=command[at++];if((quoted&&c=='"')||(!quoted&&(c==' '||c=='\t')))break;if(n+1>=cap)return 0;out[n++]=c;}out[n]=0;return n!=0;
}
static int create_process_with_service1411(const WCHAR*application,WCHAR*command,void*process_security,void*thread_security,int inherit,unsigned flags,void*environment,const WCHAR*directory,startup142*startup,w8_process_result*result,const WCHAR *service){
 if(!result||!startup||startup->size!=sizeof(*startup)||(!application&&!command)){last8(87);return 0;}memset(result,0,sizeof(*result));
 if(process_security||thread_security||(flags&~W8_CREATE_FLAGS147)||startup->reserved||startup->desktop||startup->title||startup->reserved_bytes||startup->reserved_data){last8(50);return 0;}
#ifdef ENGINE_M14
 if((startup->flags&~0x100u)){last8(50);return 0;}
#else
 if(inherit||startup->flags){last8(50);return 0;}
#endif
 w8_process_request request;memset(&request,0,sizeof(request));request.flags=flags;
#ifdef ENGINE_M14
 request.inherit147=inherit!=0;request.startup_flags147=startup->flags;request.std_handles147[0]=startup->input;request.std_handles147[1]=startup->output;request.std_handles147[2]=startup->error;
 request.error_mode148=(flags&0x04000000u)?0:f_GetErrorMode();
#endif
 WCHAR executable[256];const WCHAR*name=application;
 if(!name){if(!first_executable142(command,executable,256)){last8(87);return 0;}name=executable;}
 if(!*name){last8(2);return 0;}if(utf16_to8(command?command:name,request.command,sizeof(request.command))<0){last8(206);return 0;}
 unsigned relative=1,dot=0;for(unsigned i=0;name[i];++i)if(name[i]=='/'||name[i]=='\\'||name[i]==':')relative=0;
 if(!application&&relative){widecopy8(executable,name,256);unsigned n=wlen8(executable);for(unsigned i=0;i<n;++i)if(executable[i]=='.')dot=1;if(!dot){if(n+5>=256){last8(206);return 0;}executable[n++]='.';executable[n++]='e';executable[n++]='x';executable[n++]='e';executable[n]=0;}name=executable;
  char leaf[256];if(utf16_to8(name,leaf,256)<0){last8(206);return 0;}copy8(request.source,job8->source,256);char*end=request.source+len8(request.source);while(end>request.source&&end[-1]!='/')--end;*end=0;append8(request.source,leaf,256);w8_file_info info;if(stat8(request.source,&info)||info.kind!=1)request.source[0]=0;
#ifdef ENGINE_M14
  if(!request.source[0]&&!case8(leaf,"msiexec.exe")){
   WCHAR system_installer[64];
   if(utf8_to16("C:\\Windows\\System32\\msiexec.exe",system_installer,64)<0||!nativepath8(system_installer,request.source))return 0;
  }
#endif
 }
 if(!request.source[0]&&!nativepath8(name,request.source)){last8(5);return 0;}
 WCHAR working[512];if(!directory){lock_enter142(&cwd_lock143);widecopy8(working,cwd8,512);lock_leave142(&cwd_lock143);}if(!nativepath8(directory?directory:working,request.directory))return 0;
 unsigned environment_bytes=0;WCHAR*snapshot=environment_snapshot143(environment,flags,&environment_bytes);if(!snapshot)return 0;request.environment=(uint64_t)(uintptr_t)snapshot;request.environment_bytes=environment_bytes;
 int64_t status=(int64_t)sys8(W8_SYS_PROCESS_CREATE,(uint64_t)(uintptr_t)&request,(uint64_t)(uintptr_t)result,(uintptr_t)service,0,0);
 if(environment)free8(snapshot);else f_FreeEnvironmentStringsW(snapshot);
 if(status<0){last8((unsigned)-status);return 0;}last8(0);return 1;
}
static int MS f_CreateProcessW(const WCHAR*application,WCHAR*command,void*process_security,void*thread_security,int inherit,unsigned flags,void*environment,const WCHAR*directory,startup142*startup,w8_process_result*result){
 return create_process_with_service1411(application,command,process_security,thread_security,
                                         inherit,flags,environment,directory,startup,result,0);
}
static int MS f_CreateProcessA(const char*application,char*command,void*process_security,void*thread_security,int inherit,unsigned flags,void*environment,const char*directory,startup142*startup,w8_process_result*result){
 WCHAR app[256],line[1200],cwd[256];if((application&&utf8_to16(application,app,256)<0)||(command&&utf8_to16(command,line,1200)<0)||(directory&&utf8_to16(directory,cwd,256)<0)){last8(206);return 0;}
 return f_CreateProcessW(application?app:0,command?line:0,process_security,thread_security,inherit,flags,environment,directory?cwd:0,startup,result);
}
static int MS f_GetExitCodeProcess(HANDLE handle,unsigned*code){if(!code){last8(87);return 0;}int64_t state=(int64_t)sys8(W8_SYS_PROCESS_STATUS,handle,(uint64_t)(uintptr_t)code,1,0,0);if(state<0){last8(state==-1?6:(unsigned)-state);return 0;}if(state==259)*code=259;return 1;}
static unsigned MS f_GetProcessId(HANDLE handle){int64_t id=(int64_t)sys8(W8_SYS_PROCESS_ID,handle,0,0,0,0);if(id<0){last8(id==-1?6:(unsigned)-id);return 0;}return (unsigned)id;}
#ifdef ENGINE_M14
static int MS f_IsWow64Process2(HANDLE process,uint16_t *machine,uint16_t *native){
 int64_t status=(int64_t)sys8(W8_SYS_PROCESSES148,process,W8_PROCESS_MACHINE36,(uintptr_t)machine,(uintptr_t)native,0);
 if(status<0){last8((unsigned)-status);return 0;}
 return 1;
}
static int MS f_IsWow64Process(HANDLE process,int *result){
 int64_t status=(int64_t)sys8(W8_SYS_PROCESSES148,process,17,(uintptr_t)result,0,0);
 if(status<0){last8((unsigned)-status);return 0;}
 return 1;
}
#endif
#ifdef ENGINE_M14
static HANDLE MS f_OpenProcess(unsigned access,int inherit,unsigned pid){int64_t result=(int64_t)sys8(W8_SYS_PROCESSES148,pid,2,access,inherit!=0,0);if(result<0){last8((unsigned)-result);return 0;}return(HANDLE)result;}
#ifdef ENGINE_M14
typedef struct {
 uint32_t size,faults;
 uint64_t peak_working_set,working_set,peak_paged_pool,paged_pool;
 uint64_t peak_nonpaged_pool,nonpaged_pool,commit,peak_commit,private_usage;
} process_memory_counters1411;
_Static_assert(sizeof(process_memory_counters1411)==80,"Win64 process memory counters ABI");
static int32_t restart_result36(int64_t status){
 return status<0?(int32_t)(0x80070000u|((unsigned)-status&65535u)):0;
}
static int32_t MS f_RegisterApplicationRestart(const WCHAR*command,unsigned flags){
 return restart_result36((int64_t)sys8(W8_SYS_PROCESSES148,(uintptr_t)command,W8_PROCESS_RESTART_SET36,flags,0,0));
}
static int32_t MS f_UnregisterApplicationRestart(void){
 return restart_result36((int64_t)sys8(W8_SYS_PROCESSES148,0,W8_PROCESS_RESTART_CLEAR36,0,0,0));
}
static int32_t MS f_GetApplicationRestartSettings(HANDLE process,WCHAR*command,unsigned*capacity,unsigned*flags){
 return restart_result36((int64_t)sys8(W8_SYS_PROCESSES148,process,W8_PROCESS_RESTART_GET36,
                                       (uintptr_t)command,(uintptr_t)capacity,(uintptr_t)flags));
}
static int MS f_K32GetPerformanceInfo(void*out,unsigned bytes){
 int64_t s=(int64_t)sys8(W8_SYS_INFO,W8_INFO_PERFORMANCE36,(uintptr_t)out,bytes,0,0);
 if(s<0){last8((unsigned)-s);return 0;}return 1;
}
static int MS f_K32QueryWorkingSet(HANDLE process,void *out,unsigned bytes){
 int64_t status=(int64_t)sys8(W8_SYS_VMINFO,process,2,(uintptr_t)out,bytes,0);
 if(status<0){last8((unsigned)-status);return 0;}return 1;
}
static int MS f_K32GetProcessMemoryInfo(HANDLE process,process_memory_counters1411 *out,
                                        unsigned bytes){
 if(bytes<72){last8(122);return 0;}
 unsigned size=bytes>=sizeof(*out)?sizeof(*out):72;
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,size,2,0,0)){last8(998);return 0;}
 uint64_t values[5];
 int64_t status=(int64_t)sys8(W8_SYS_PROCESSES148,process,19,(uintptr_t)values,0,0);
 if(status<0){last8((unsigned)-status);return 0;}
 process_memory_counters1411 result={
  .size=size,.faults=(uint32_t)values[0],
  .working_set=values[1]*4096,.peak_working_set=values[2]*4096,
  .commit=values[3]*4096,.peak_commit=values[4]*4096,.private_usage=values[3]*4096
 };
 memcpy(out,&result,size);
 return 1;
}
#endif
static int MS f_ReadProcessMemory(HANDLE handle,const void*source,void*destination,size_t bytes,size_t*transferred){
 w8_process_read1411 request={(uint64_t)(uintptr_t)source,(uint64_t)(uintptr_t)destination,
                              bytes,(uint64_t)(uintptr_t)transferred};
 int64_t status=(int64_t)sys8(W8_SYS_PROCESSES148,handle,4,(uint64_t)(uintptr_t)&request,0,0);
 if(status<0){last8((unsigned)-status);return 0;}
 return 1;
}
static int MS f_FlushInstructionCache(HANDLE handle,const void *address,size_t bytes){
 (void)address;
 (void)bytes;
 int64_t status=(int64_t)sys8(W8_SYS_PROCESSES148,handle,5,0,0,0);
 if(status<0){last8((unsigned)-status);return 0;}
 return 1;
}
static void MS f_FlushProcessWriteBuffers(void){
 // The Windows scheduler dispatches every thread on the desktop CPU.
 __asm__ volatile("mfence" ::: "memory");
}
static int MS f_ProcessIdToSessionId(unsigned pid,unsigned *session){
 int64_t status=(int64_t)sys8(W8_SYS_PROCESSES148,pid,7,(uintptr_t)session,0,0);
 if(status<0){last8((unsigned)-status);return 0;}
 return 1;
}
static int thread_context_api1411(HANDLE thread,const w8_context142 *context,unsigned write){
 int64_t result=(int64_t)sys8(W8_SYS_PROCESSES148,thread,8,(uintptr_t)context,write,0);
 if(result<0){last8((unsigned)-result);return 0;}
 return 1;
}
static int MS f_SetThreadContext(HANDLE thread,const w8_context142 *context){
 return thread_context_api1411(thread,context,1);
}
static int MS f_GetThreadContext(HANDLE thread,w8_context142 *context){
 return thread_context_api1411(thread,context,0);
}
static uint64_t MS f_GetEnabledXStateFeatures(void){
 // The Windows scheduler saves x87 and SSE state using FXSAVE64.
 return UINT64_C(3);
}
static int MS f_GetThreadPriority(HANDLE thread){
 int64_t status=(int64_t)sys8(W8_SYS_PROCESSES148,thread,9,0,0,0);
 if(status<0){last8((unsigned)-status);return INT32_MAX;}
 return (int)status-15;
}
static int MS f_SetThreadPriority(HANDLE thread,int priority){
 int64_t status=(int64_t)sys8(W8_SYS_PROCESSES148,thread,9,(uint32_t)priority,1,0);
 if(status<0){last8((unsigned)-status);return 0;}
 return 1;
}
static unsigned MS f_SignalObjectAndWait(HANDLE signal,HANDLE wait,unsigned timeout,int alertable){
 int64_t result=(int64_t)sys8(W8_SYS_PROCESSES148,signal,10,wait,timeout,alertable!=0);
 if(result<0){last8((unsigned)-result);return UINT32_MAX;}
 if(result==192)dispatch_user_apcs1411();
 return (unsigned)result;
}
static int MS f_IsThreadAFiber(void){
 // The runtime currently exposes threads only.
 return 0;
}
static int MS f_Beep(unsigned frequency,unsigned duration){
 (void)duration;
 // The HDA playback path currently accepts PCM files.
 last8(frequency<37||frequency>32767?87:50);
 return 0;
}
static int MS f_SetLocalTime(const void *time){
 if(!time){last8(87);return 0;}
 // Protected Windows processes have no system clock mutation privilege.
 last8(1314);
 return 0;
}
static int MS f_QueryProcessCycleTime(HANDLE process,uint64_t *cycles){
 if(!cycles){last8(87);return 0;}
 int64_t status=(int64_t)sys8(W8_SYS_PROCESSES148,process,W8_PROCESS_CYCLES36,(uintptr_t)cycles,0,0);
 if(status<0){last8((unsigned)-status);return 0;}
 return 1;
}
static int MS f_QueryThreadCycleTime(HANDLE thread,uint64_t *cycles){
 if(!cycles){last8(87);return 0;}
 int64_t status=(int64_t)sys8(W8_SYS_PROCESSES148,thread,14,(uintptr_t)cycles,0,0);
 if(status<0){last8((unsigned)-status);return 0;}
 return 1;
}
static int MS f_GetThreadTimes(HANDLE thread,void *created,void *exited,
                               void *kernel,void *user){
 void *outputs[]={created,exited,kernel,user};
 for(unsigned i=0;i<4;++i){
  if(!outputs[i]){last8(87);return 0;}
  if(sys8(W8_SYS_ACCESS,(uintptr_t)outputs[i],8,2,0,0)){last8(998);return 0;}
 }
 uint64_t times[4];
 int64_t status=(int64_t)sys8(W8_SYS_PROCESSES148,thread,11,(uintptr_t)times,0,0);
 if(status<0){last8((unsigned)-status);return 0;}
 for(unsigned i=0;i<4;++i)memcpy(outputs[i],times+i,8);
 return 1;
}
typedef struct {int32_t offset;uint32_t length;} context_chunk1411;
typedef struct {
 context_chunk1411 all,legacy,xstate;
 uint64_t padding;
} context_extension1411;

static int MS f_InitializeContext(void *buffer,unsigned flags,w8_context142 **context,
                                  unsigned *length){
 if(!length||(flags&~0x5fu)!=0x100000u){last8(87);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)length,sizeof(*length),3,0,0)){last8(998);return 0;}
 unsigned needed=sizeof(w8_context142)+sizeof(context_extension1411)+15;
 unsigned supplied=*length;
 *length=needed;
 if(!buffer||supplied<needed){last8(122);return 0;}
 uintptr_t base=(uintptr_t)buffer;
 if(base>UINTPTR_MAX-needed||
    sys8(W8_SYS_ACCESS,base,needed,2,0,0)||
    (context&&sys8(W8_SYS_ACCESS,(uintptr_t)context,sizeof(*context),2,0,0))){
  last8(998);return 0;
 }
 w8_context142 *result=(void *)((base+15)&~(uintptr_t)15);
 result->flags=flags&~0x40u;
 context_extension1411 *extension=(void *)(result+1);
 *extension=(context_extension1411){
  .all={-(int32_t)sizeof(*result),sizeof(*result)+sizeof(*extension)},
  .legacy={-(int32_t)sizeof(*result),sizeof(*result)},
  .xstate={33,0}
 };
 if(context)*context=result;
 return 1;
}

static void *MS f_LocateXStateFeature(const w8_context142 *context,unsigned feature,
                                    unsigned *length){
 (void)context;
 (void)feature;
 (void)length;
 // InitializeContext clears CONTEXT_XSTATE because only FXSAVE is supported.
 return 0;
}

static int MS f_SetXStateFeaturesMask(w8_context142 *context,uint64_t features){
 if(!context||(features&~f_GetEnabledXStateFeatures())){last8(87);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)&context->flags,sizeof(context->flags),3,0,0)){
  last8(998);return 0;
 }
 if((context->flags&~0x1fu)!=0x100000u){last8(87);return 0;}
 // AMD64 CONTEXT_FLOATING_POINT selects x87 and SSE together.
 if(features)context->flags|=8;
 return 1;
}

static int MS f_GetXStateFeaturesMask(const w8_context142 *context,uint64_t *features){
 if(!context||!features){last8(87);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)&context->flags,sizeof(context->flags),1,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)features,sizeof(*features),2,0,0)){
  last8(998);return 0;
 }
 if((context->flags&~0x1fu)!=0x100000u){last8(87);return 0;}
 *features=(context->flags&8)?f_GetEnabledXStateFeatures():0;
 return 1;
}

static int MS f_CopyContext(w8_context142 *destination,unsigned flags,const w8_context142 *source){
 if(!destination||!source||(flags&~0x5fu)!=0x100000u){last8(87);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)source,sizeof(*source),1,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)destination,sizeof(*destination),3,0,0)){
  last8(998);return 0;
 }
 w8_context142 saved=*source;
 unsigned groups=flags&saved.flags&0x1f;
 if(groups&1){
  destination->cs=saved.cs;destination->ss=saved.ss;destination->eflags=saved.eflags;
  destination->rsp=saved.rsp;destination->rip=saved.rip;
 }
 if(groups&2){
  memcpy(&destination->rax,&saved.rax,4*sizeof(uint64_t));
  memcpy(&destination->rbp,&saved.rbp,11*sizeof(uint64_t));
 }
 if(groups&4){
  destination->ds=saved.ds;destination->es=saved.es;
  destination->fs=saved.fs;destination->gs=saved.gs;
 }
 if(groups&8){
  destination->mxcsr=saved.mxcsr;
  memcpy(destination->fx,saved.fx,sizeof(saved.fx));
 }
 if(groups&16){
  memcpy(destination->debug,saved.debug,sizeof(saved.debug));
  destination->debug_control=saved.debug_control;
  destination->last_branch_to=saved.last_branch_to;
  destination->last_branch_from=saved.last_branch_from;
  destination->last_exception_to=saved.last_exception_to;
  destination->last_exception_from=saved.last_exception_from;
 }
 destination->flags|=groups;
 return 1;
}
static int MS f_IsProcessInJob(HANDLE process,HANDLE job,int *member){
 int64_t status=(int64_t)sys8(W8_SYS_PROCESSES148,process,6,job,(uintptr_t)member,0);
 if(status<0){last8((unsigned)-status);return 0;}
 return 1;
}
static int MS f_QueryInformationJobObject(HANDLE job,unsigned type,void *out,
                                          unsigned length,unsigned *written){
 (void)job;
 (void)type;
 (void)out;
 (void)length;
 (void)written;
 /* No Win32 job handle or implicit process membership is available. */
 last8(6);
 return 0;
}
static int MS f_QueryFullProcessImageNameW(HANDLE handle,unsigned flags,WCHAR*out,unsigned*capacity){
 if(!capacity||!out){last8(87);return 0;}if(flags){last8(flags==1?50:87);return 0;}if(sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)capacity,4,3,0,0)||*capacity>INT32_MAX||(*capacity&&sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)out,(uint64_t)*capacity*2,2,0,0))){last8(998);return 0;}
 char native[256],windows[512];int64_t result=(int64_t)sys8(W8_SYS_PROCESSES148,handle,3,(uint64_t)(uintptr_t)native,0,0);if(result<0){last8((unsigned)-result);return 0;}winpath8(native,windows,512);WCHAR wide[512];int count=utf8_to16(windows,wide,512);if(count<0){last8(1113);return 0;}if((unsigned)count>=*capacity){last8(122);return 0;}memcpy(out,wide,((unsigned)count+1)*2);*capacity=(unsigned)count;return 1;
}
#endif
static int MS f_TerminateProcess(HANDLE handle,unsigned code){int64_t status=(int64_t)sys8(W8_SYS_PROCESS_TERMINATE,handle,code,0,0,0);if(status<0){last8(status==-1?6:(unsigned)-status);return 0;}return 1;}
static void MS f_GetStartupInfoW(startup142*startup){if(startup){memset(startup,0,sizeof(*startup));startup->size=sizeof(*startup);startup->input=1;startup->output=2;startup->error=3;
#ifdef ENGINE_M14
 startup->flags=job8->startup_flags147;if(startup->flags&0x100u){startup->input=job8->std_handles147[0];startup->output=job8->std_handles147[1];startup->error=job8->std_handles147[2];}
#endif
 }}
static void MS f_GetStartupInfoA(startup142*startup){f_GetStartupInfoW(startup);}

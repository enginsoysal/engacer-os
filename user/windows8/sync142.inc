/* Kernel-backed objects and atomic mixed waits across private processes. */
static HANDLE sync_create_with_inheritance1411(unsigned kind,int count,int maximum,unsigned manual,const WCHAR*name,unsigned access,unsigned open_only,unsigned inherit,unsigned explicit_access){
 if(name&&wlen8(name)>95){last8(206);return 0;}w8_sync_request142 request={.kind=kind,.manual=manual,.count=count,.maximum=maximum,.access=access};widecopy8(request.name,name,96);w8_sync_result142 result={0};int64_t status=(int64_t)sys8(W8_SYS_SYNC_CREATE,(uint64_t)&request,(uint64_t)&result,open_only,inherit,explicit_access);if(status<0){last8((unsigned)-status);return 0;}if(!open_only)last8(result.existed?183:0);return result.handle;
}
static HANDLE sync_create_api142(unsigned kind,int count,int maximum,unsigned manual,const WCHAR*name,unsigned access,unsigned open_only){
 return sync_create_with_inheritance1411(kind,count,maximum,manual,name,access,open_only,0,0);
}
static int sync_operate_api142(HANDLE handle,unsigned operation,uint64_t value,uint64_t argument){int64_t result=(int64_t)sys8(W8_SYS_SYNC_OPERATION,handle,operation,value,argument,0);if(result<0){last8((unsigned)-result);return 0;}return 1;}
#ifdef ENGINE_M14
static int sync_security_attributes1411(const void *security,unsigned *inherit){
 *inherit=0;
 if(security){
  struct {unsigned size,padding;const void *descriptor;int inherit;} attributes;
  if(sys8(W8_SYS_ACCESS,(uintptr_t)security,sizeof(attributes),1,0,0)){
   last8(998);return 0;
  }
  memcpy(&attributes,security,sizeof(attributes));
  if(attributes.size!=sizeof(attributes)){last8(87);return 0;}
  if(attributes.descriptor){last8(50);return 0;}
  *inherit=attributes.inherit!=0;
 }
 return 1;
}
#endif
static HANDLE MS f_CreateEventW(const void *security,int manual,int initial,const WCHAR *name){
 unsigned inherit=0;
#ifdef ENGINE_M14
 if(!sync_security_attributes1411(security,&inherit))return 0;
#else
 if(security){last8(50);return 0;}
#endif
 return sync_create_with_inheritance1411(1,initial!=0,1,manual!=0,name,0,0,inherit,0);
}
#ifdef ENGINE_M14
static int sync_name_a142(const char *name,WCHAR *wide){
 unsigned bytes=0;
 while(bytes<96){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)(name+bytes),1,1,0,0)){last8(998);return 0;}
  if(!name[bytes++])break;
 }
 if(name[bytes-1]){last8(206);return 0;}
 return f_MultiByteToWideChar(0,0,name,(int)bytes,wide,96)!=0;
}
static HANDLE MS f_CreateEventA(const void *security,int manual,int initial,const char *name){
 WCHAR wide[96];
 if(name&&!sync_name_a142(name,wide))return 0;
 return f_CreateEventW(security,manual,initial,name?wide:0);
}
#endif
static HANDLE MS f_CreateSemaphoreW(void*security,int initial,int maximum,const WCHAR*name){if(security){last8(50);return 0;}if(initial<0||maximum<=0||initial>maximum){last8(87);return 0;}return sync_create_api142(2,initial,maximum,0,name,0,0);}
#ifdef ENGINE_M14
static HANDLE MS f_CreateSemaphoreA(void *security,int initial,int maximum,const char *name){
 WCHAR wide[96];
 if(name&&!sync_name_a142(name,wide))return 0;
 return f_CreateSemaphoreW(security,initial,maximum,name?wide:0);
}
static HANDLE MS f_CreateSemaphoreExW(void *security,int initial,int maximum,
                                      const WCHAR *name,unsigned flags,unsigned access){
 if(flags||access&~0x1f0003u){last8(87);return 0;}
 if(security){last8(50);return 0;}
 if(initial<0||maximum<=0||initial>maximum){last8(87);return 0;}
 return sync_create_with_inheritance1411(2,initial,maximum,0,name,access,0,0,1);
}
#endif
#ifdef ENGINE_M14
static HANDLE MS f_CreateMutexExW(const void *security,const WCHAR *name,unsigned flags,unsigned access){
 if((flags&~1u)||(access&~0x1f0001u)){last8(87);return 0;}
 unsigned inherit;
 if(!sync_security_attributes1411(security,&inherit))return 0;
 return sync_create_with_inheritance1411(4,flags&1u,1,0,name,access,0,inherit,1);
}
#endif
static HANDLE MS f_CreateMutexW(void *security,int initial,const WCHAR *name){
 if(security){last8(50);return 0;}
 return sync_create_api142(4,initial!=0,1,0,name,0,0);
}
#ifdef ENGINE_M14
static HANDLE MS f_CreateWaitableTimerExW(const void *security,const WCHAR *name,unsigned flags,unsigned access){
 if((flags&~3u)||(access&~0x1f0003u)){last8(87);return 0;}
 /* This clock cannot deliver high resolution waits. */
 if(flags&2u){last8(50);return 0;}
 unsigned inherit;
 if(!sync_security_attributes1411(security,&inherit))return 0;
 return sync_create_with_inheritance1411(3,0,1,flags&1u,name,access,0,inherit,1);
}
static HANDLE MS f_CreateWaitableTimerA(const void *security,int manual,const char *name){
 WCHAR wide[96];
 if(name){
  unsigned n=0;
  while(n<96){
   if(sys8(W8_SYS_ACCESS,(uintptr_t)(name+n),1,1,0,0)){last8(998);return 0;}
   if(!name[n++])break;
  }
  if(name[n-1]){last8(206);return 0;}
  if(!f_MultiByteToWideChar(0,0,name,(int)n,wide,96))return 0;
 }
 return f_CreateWaitableTimerExW(security,name?wide:0,manual!=0,0x1f0003u);
}
#endif
static HANDLE MS f_CreateWaitableTimerW(void*security,int manual,const WCHAR*name){if(security){last8(50);return 0;}return sync_create_api142(3,0,1,manual!=0,name,0,0);}
static HANDLE MS f_CreateMemoryResourceNotification(unsigned type){
 if(type>1){last8(87);return 0;}
 return sync_create_api142(5,(int)type,1,1,0,0,0);
}
static int MS f_QueryMemoryResourceNotification(HANDLE handle,int *state){
 if(!state){last8(87);return 0;}
 return sync_operate_api142(handle,7,(uintptr_t)state,0);
}
static HANDLE sync_open_api142(unsigned kind,unsigned access,int inherit,const WCHAR*name){if(!name||!name[0]||inherit||(access&~0x1f0003u)){last8(87);return 0;}return sync_create_api142(kind,0,1,0,name,access,1);}
static HANDLE MS f_OpenEventW(unsigned access,int inherit,const WCHAR*name){return sync_open_api142(1,access,inherit,name);}
static HANDLE MS f_OpenSemaphoreW(unsigned access,int inherit,const WCHAR*name){return sync_open_api142(2,access,inherit,name);}
static HANDLE MS f_OpenWaitableTimerW(unsigned access,int inherit,const WCHAR*name){return sync_open_api142(3,access,inherit,name);}
static HANDLE MS f_OpenMutexW(unsigned access,int inherit,const WCHAR *name){
 return sync_open_api142(4,access,inherit,name);
}
static int MS f_ReleaseMutex(HANDLE mutex){return sync_operate_api142(mutex,6,0,0);}
static int MS f_SetEvent(HANDLE handle){return sync_operate_api142(handle,1,0,0);}
static int MS f_ResetEvent(HANDLE handle){return sync_operate_api142(handle,2,0,0);}
#ifdef ENGINE_M14
static int32_t MS f_NtSetEvent(HANDLE handle,int32_t *previous){
 switch((int64_t)sys8(W8_SYS_SYNC_OPERATION,handle,1,(uintptr_t)previous,0,0)){
 case 0:return 0;
 case -5:return (int32_t)0xc0000022u;
 case -6:return (int32_t)0xc0000008u;
 default:return (int32_t)0xc0000005u;
 }
}
#endif
static int MS f_ReleaseSemaphore(HANDLE handle,int count,int*previous){return sync_operate_api142(handle,3,(uint64_t)(int64_t)count,(uint64_t)previous);}
static int MS f_SetWaitableTimer(HANDLE handle,const int64_t*due,int period,void*callback,void*argument,int resume){
 (void)argument;if(!due||period<0){last8(87);return 0;}if(callback||resume){last8(50);return 0;}int64_t value=*due;uint64_t now=sys8(W8_SYS_TIME,0,0,0,0,0),delay;
 if(value<0){uint64_t units=(uint64_t)(-(value+1))+1;delay=units/10000+(units%10000!=0);}else{uint64_t clock=sys8(W8_SYS_TIME,1,0,0,0,0),units=(uint64_t)value>clock?(uint64_t)value-clock:0;delay=units/10000+(units%10000!=0);}if(delay>UINT64_MAX-now){last8(87);return 0;}return sync_operate_api142(handle,4,now+delay,(unsigned)period);
}
static int MS f_CancelWaitableTimer(HANDLE handle){return sync_operate_api142(handle,5,0,0);}
static void dispatch_user_apcs1411(void){
 for(unsigned n=0;n<32;++n){
  uint64_t packet[2];
  if((int64_t)sys8(W8_SYS_PROCESSES148,(uintptr_t)packet,16,0,0,0)!=1)return;
  if(!sys8(W8_SYS_ACCESS,packet[0],1,5,0,0))
   ((void(MS*)(uintptr_t))(uintptr_t)packet[0])(packet[1]);
 }
}
static unsigned MS f_QueueUserAPC(uint64_t callback,HANDLE thread,uintptr_t data){
 int64_t status=(int64_t)sys8(W8_SYS_PROCESSES148,thread,15,callback,data,0);
 if(status<0){last8((unsigned)-status);return 0;}
 return 1;
}
static unsigned MS f_SleepEx(unsigned timeout,int alertable){
 unsigned result=(unsigned)sys8(W8_SYS_SLEEP,timeout,alertable!=0,0,0,0);
 if(result==192)dispatch_user_apcs1411();
 return result;
}
static unsigned MS f_WaitForMultipleObjectsEx(unsigned count,const HANDLE *handles,
                                              int all,unsigned timeout,int alertable){
 if(!count||count>32||!handles){last8(87);return UINT32_MAX;}
 w8_wait_request142 request={.count=count,.all=all!=0,.timeout=timeout,.pad=alertable!=0};
 memcpy(request.handles,handles,count*8);
 int64_t result=(int64_t)sys8(W8_SYS_WAIT_OBJECTS,(uintptr_t)&request,0,0,0,0);
 if(result<0){last8((unsigned)-result);return UINT32_MAX;}
 if(result==192)dispatch_user_apcs1411();
 return (unsigned)result;
}
static unsigned MS f_WaitForMultipleObjects(unsigned count,const HANDLE *handles,int all,unsigned timeout){
 return f_WaitForMultipleObjectsEx(count,handles,all,timeout,0);
}
static unsigned MS f_WaitForSingleObject(HANDLE handle,unsigned timeout){
 return f_WaitForMultipleObjects(1,&handle,0,timeout);
}
static unsigned MS f_WaitForSingleObjectEx(HANDLE handle,unsigned timeout,int alertable){
 return f_WaitForMultipleObjectsEx(1,&handle,0,timeout,alertable);
}
#ifdef ENGINE_M14
static int iocp_handle1411(HANDLE);
static int iocp_close1411(HANDLE);
#endif
static int MS f_CloseHandle(HANDLE handle){
#ifdef ENGINE_M14
 if(serial_handle36(handle))return serial_control36(handle,1,0);
 if((handle>>48)==0x4b54u)return tx_close36(handle);
 if((handle>>48)==0x4f44u)return directory_close36(handle);
 if(usb_file_handle1413(handle)){
  if(pe8_usb_close1413(handle))return 1;
  last8(6);return 0;
 }
 int console=console_output_handle(handle,1);
 if(console){if(console<0)last8(6);return console>0;}
 int token=token_close1411(handle);
 if(token){if(token<0)last8(6);return token>0;}
 if(iocp_handle1411(handle))return iocp_close1411(handle);
 if(snapshot_handle148(handle))return snapshot_close148(handle);
 if(pipe_handle147(handle))return pipe_api147(WPIPE_CLOSE147,handle,0,0)>=0;
#endif
 if((handle&W8_HANDLE_TAG_MASK)==WMAP_TAG146){int64_t result=(int64_t)sys8(W8_SYS_MAPPING146,WMAP_CLOSE146,handle,0,0,0);if(result<0){last8((unsigned)-result);return 0;}return 1;}
 if((handle&UINT64_C(0xfffffffff0000000))==W8_FILE_TAG143){int64_t result=(int64_t)sys8(W8_SYS_FILE_OP143,handle,7,0,0,0);if(result<0){last8((unsigned)-result);return 0;}return 1;}
 if((handle&W8_HANDLE_TAG_MASK)==UINT64_C(0x20000000)){int64_t result=(int64_t)sys8(W8_SYS_SYNC_CLOSE,handle,0,0,0,0);if(result<0){last8((unsigned)-result);return 0;}return 1;}
 if((handle&W8_HANDLE_TAG_MASK)==W8_PROCESS_TAG){if((int64_t)sys8(W8_SYS_PROCESS_CLOSE,handle,0,0,0,0)<0){last8(6);return 0;}return 1;}
 if((handle&UINT64_C(0xffffffffc0000000))==UINT64_C(0x40000000)||(handle&UINT64_C(0xffff000000000000))==W8_THREAD_DUP_TAG1411){if((int64_t)sys8(W8_SYS_THREAD_CLOSE,handle,0,0,0,0)<0){last8(6);return 0;}return 1;}
 if(handle>=256&&handle<288){if(close8((int)(handle-256))){last8(29);return 0;}return 1;}last8(6);return 0;
}

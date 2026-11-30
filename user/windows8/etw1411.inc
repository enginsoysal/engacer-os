/* Registrations belong to the Windows process. No trace session is active. */
#define ETW_REGISTRATIONS1411 1024
#define ETW_HANDLE_KIND1411 UINT64_C(0x4554000000000000)
#define ETW_GENERATION_MASK1411 UINT64_C(0x3fffffffff)
static lock142 etw_lock1411;
static uint64_t etw_handles1411[ETW_REGISTRATIONS1411];
static uint64_t etw_generation1411;

static unsigned MS f_EventRegister(const void *id,const void *callback,void *context,uint64_t *result){
 (void)callback;
 (void)context;
 if(!result||sys8(W8_SYS_ACCESS,(uintptr_t)result,sizeof(*result),2,0,0))return 87;
 *result=0;
 if(!id||sys8(W8_SYS_ACCESS,(uintptr_t)id,16,1,0,0))return 87;
 lock_enter142(&etw_lock1411);
 unsigned index=0;
 while(index<ETW_REGISTRATIONS1411&&etw_handles1411[index])++index;
 if(index==ETW_REGISTRATIONS1411||etw_generation1411==ETW_GENERATION_MASK1411){
  lock_leave142(&etw_lock1411);return 8;
 }
 *result=etw_handles1411[index]=ETW_HANDLE_KIND1411|(++etw_generation1411<<10)|index;
 lock_leave142(&etw_lock1411);
 return 0;
}

static unsigned etw_handle_status1411(uint64_t handle,int remove){
 unsigned index=handle&(ETW_REGISTRATIONS1411-1);
 lock_enter142(&etw_lock1411);
 int valid=handle&&etw_handles1411[index]==handle;
 if(valid&&remove)etw_handles1411[index]=0;
 lock_leave142(&etw_lock1411);
 return valid?0:6;
}

static unsigned MS f_EventUnregister(uint64_t handle){return etw_handle_status1411(handle,1);}

static unsigned MS f_EventSetInformation(uint64_t handle,unsigned information_class,
                                         const void *information,unsigned bytes){
 (void)information_class;
 (void)information;
 (void)bytes;
 unsigned error=etw_handle_status1411(handle,0);
 return error?error:50;
}

static unsigned MS f_EventWrite(uint64_t handle,const void *event,unsigned count,const void *data){
 (void)event;
 (void)count;
 (void)data;
 return etw_handle_status1411(handle,0);
}

static unsigned MS f_EventWriteTransfer(uint64_t handle,const void *event,
                                       const void *activity,const void *related,
                                       unsigned count,const void *data){
 (void)activity;
 (void)related;
 return f_EventWrite(handle,event,count,data);
}

/* Registrations belong to the Windows process. No trace session is active. */
#define ETW_REGISTRATIONS1411 1024
#define ETW_HANDLE_KIND1411 UINT64_C(0x4554000000000000)
#define ETW_GENERATION_MASK1411 UINT64_C(0x1fffffffff)
#define ETW_DRIVER_KIND1413 (UINT64_C(1)<<47)
static lock142 etw_lock1411;
static uint64_t etw_handles1411[ETW_REGISTRATIONS1411];
static uint64_t etw_generation1411;

static unsigned etw_register1411(const void *id,uint64_t *result,uint64_t scope){
 if(!result||sys8(W8_SYS_ACCESS,(uintptr_t)result,sizeof(*result),2,0,0))return 87;
 *result=0;
 if(!id||sys8(W8_SYS_ACCESS,(uintptr_t)id,16,1,0,0))return 87;
 lock_enter142(&etw_lock1411);
 unsigned index=0;
 while(index<ETW_REGISTRATIONS1411&&etw_handles1411[index])++index;
 if(index==ETW_REGISTRATIONS1411||etw_generation1411==ETW_GENERATION_MASK1411){
  lock_leave142(&etw_lock1411);return 8;
 }
 *result=etw_handles1411[index]=ETW_HANDLE_KIND1411|scope|(++etw_generation1411<<10)|index;
 lock_leave142(&etw_lock1411);
 return 0;
}

static unsigned MS f_EventRegister(const void *id,const void *callback,void *context,uint64_t *result){
 (void)callback;(void)context;
 return etw_register1411(id,result,0);
}

static unsigned etw_handle_status1411(uint64_t handle,int remove,uint64_t scope){
 unsigned index=handle&(ETW_REGISTRATIONS1411-1);
 lock_enter142(&etw_lock1411);
 int valid=handle&&(handle&ETW_DRIVER_KIND1413)==scope&&etw_handles1411[index]==handle;
 if(valid&&remove)etw_handles1411[index]=0;
 lock_leave142(&etw_lock1411);
 return valid?0:6;
}

static unsigned MS f_EventUnregister(uint64_t handle){return etw_handle_status1411(handle,1,0);}

static unsigned MS f_EventSetInformation(uint64_t handle,unsigned information_class,
                                         const void *information,unsigned bytes){
 (void)information_class;
 (void)information;
 (void)bytes;
 unsigned error=etw_handle_status1411(handle,0,0);
 return error?error:50;
}

static unsigned MS f_EventWrite(uint64_t handle,const void *event,unsigned count,const void *data){
 (void)event;
 (void)count;
 (void)data;
 return etw_handle_status1411(handle,0,0);
}

static unsigned MS f_EventWriteTransfer(uint64_t handle,const void *event,
                                       const void *activity,const void *related,
                                       unsigned count,const void *data){
 (void)activity;
 (void)related;
 return f_EventWrite(handle,event,count,data);
}

#ifdef ENGINE_M14
int32_t MS driver_etw_register1413(const void *id,const void *callback,void *context,uint64_t *result){
 (void)callback;(void)context;
 unsigned error=etw_register1411(id,result,ETW_DRIVER_KIND1413);
 if(error==87)return (int32_t)0xc000000du;
 return error?(int32_t)0xc000009au:0;
}

int32_t MS driver_etw_unregister1413(uint64_t handle){
 return etw_handle_status1411(handle,1,ETW_DRIVER_KIND1413)?(int32_t)0xc0000008u:0;
}

int32_t MS driver_etw_write_transfer1413(uint64_t handle,const void *event,const void *activity,
                                        const void *related,unsigned count,const void *data){
 if(etw_handle_status1411(handle,0,ETW_DRIVER_KIND1413))return (int32_t)0xc0000008u;
 if(count>128||!event||(count&&!data)||sys8(W8_SYS_ACCESS,(uintptr_t)event,16,1,0,0)||
    (activity&&sys8(W8_SYS_ACCESS,(uintptr_t)activity,16,1,0,0))||
    (related&&sys8(W8_SYS_ACCESS,(uintptr_t)related,16,1,0,0))||
    (count&&sys8(W8_SYS_ACCESS,(uintptr_t)data,count*16,1,0,0)))return (int32_t)0xc000000du;
 /* No trace session is listening to these providers. */
 return 0;
}

int32_t MS driver_etw_write1413(uint64_t handle,const void *event,const void *activity,
                               unsigned count,const void *data){
 return driver_etw_write_transfer1413(handle,event,activity,0,count,data);
}

int32_t MS driver_etw_information1413(uint64_t handle,unsigned type,const void *info,unsigned size){
 (void)type;(void)info;(void)size;
 return etw_handle_status1411(handle,0,ETW_DRIVER_KIND1413)?(int32_t)0xc0000008u:(int32_t)0xc00000bbu;
}

void driver_etw_close1413(void){
 lock_enter142(&etw_lock1411);
 for(unsigned i=0;i<ETW_REGISTRATIONS1411;i++)
  if(etw_handles1411[i]&ETW_DRIVER_KIND1413)etw_handles1411[i]=0;
 lock_leave142(&etw_lock1411);
}
#endif

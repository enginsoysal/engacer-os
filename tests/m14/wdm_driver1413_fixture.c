/* Bounded WDM ABI fixture for an app-private buffered request. */
#include <engine/windows/wdm1413.h>
#ifdef COUNTER_FIXTURE1413
__declspec(dllimport) int64_t KeQueryPerformanceCounter(int64_t *);
#endif
#ifdef KEVENT_FIXTURE1413
__declspec(dllimport) void KeInitializeEvent(void *,unsigned,uint8_t);
__declspec(dllimport) int32_t KeSetEvent(void *,int32_t,uint8_t);
__declspec(dllimport) int32_t KeWaitForSingleObject(void *,unsigned,int8_t,uint8_t,const int64_t *);
static uint64_t worker_event[3];
static int check_events(void){
    uint64_t manual[3],automatic[3],unregistered[3];
    int64_t poll=0,short_wait=-10000;
    KeInitializeEvent(manual,0,0);
    KeInitializeEvent(automatic,1,1);
    return KeWaitForSingleObject(manual,0,0,0,&poll)==258&&
           KeWaitForSingleObject(manual,0,0,0,&short_wait)==258&&
           KeSetEvent(manual,0,0)==0&&KeSetEvent(manual,0,0)!=0&&
           KeWaitForSingleObject(manual,0,0,0,&poll)==0&&
           KeWaitForSingleObject(manual,0,0,0,&poll)==0&&
           KeWaitForSingleObject(automatic,0,0,0,&poll)==0&&
           KeWaitForSingleObject(automatic,0,0,0,&poll)==258&&
           KeWaitForSingleObject(unregistered,0,0,0,&poll)==(int32_t)0xc00000bbu;
}
#endif
#ifdef POOL_FIXTURE1413
__declspec(dllimport) void *ExAllocatePool2(uint64_t,size_t,uint32_t);
__declspec(dllimport) void ExFreePoolWithTag(void *,uint32_t);
static int check_driver_pool(void){
    const uint32_t tag=0x6c6f6f50u;
    unsigned char *slots[16];
    if(ExAllocatePool2(0x80,16,tag)||ExAllocatePool2(0x40,0,tag)||
       ExAllocatePool2(0x40,16,0)||ExAllocatePool2(0x40,65537,tag))return 0;
    for(unsigned i=0;i<16;++i){
        unsigned bytes=i?37:65536;
        slots[i]=ExAllocatePool2(0x40,bytes,tag);
        if(!slots[i]||((uintptr_t)slots[i]&4095))return 0;
        for(unsigned j=0;j<i;++j)if(slots[i]==slots[j])return 0;
        if(slots[i][0]||slots[i][bytes-1])return 0;
        slots[i][bytes-1]=0x95;
    }
    if(ExAllocatePool2(0x40,1,tag))return 0;
    ExFreePoolWithTag(slots[15],tag);
    unsigned char *replacement=ExAllocatePool2(0x40,37,tag);
    if(!replacement||replacement[36])return 0;
    ExFreePoolWithTag(replacement,tag);
    /* Leave one live block for the loader's driver unload cleanup. */
    for(unsigned i=1;i<15;++i)ExFreePoolWithTag(slots[i],tag);
    return 1;
}
#endif
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,int8_t);
__declspec(dllimport) void RtlInitUnicodeString(wdm1413_unicode_string *,const uint16_t *);
__declspec(dllimport) void RtlCopyUnicodeString(wdm1413_unicode_string *,const wdm1413_unicode_string *);
__declspec(dllimport) void IoInitializeRemoveLockEx(wdm1413_remove_lock *,uint32_t,uint32_t,uint32_t,uint32_t);
__declspec(dllimport) int32_t IoAcquireRemoveLockEx(wdm1413_remove_lock *,void *,const char *,uint32_t,uint32_t);
__declspec(dllimport) void IoReleaseRemoveLockEx(wdm1413_remove_lock *,void *,uint32_t);
__declspec(dllimport) void IoReleaseRemoveLockAndWaitEx(wdm1413_remove_lock *,void *,uint32_t);
__declspec(dllimport) void *IoAllocateWorkItem(wdm1413_device_object *);
__declspec(dllimport) void IoFreeWorkItem(void *);
__declspec(dllimport) void IoQueueWorkItem(void *,void (*)(wdm1413_device_object *,void *),unsigned,void *);
__declspec(dllimport) void *MmGetSystemRoutineAddress(const wdm1413_unicode_string *);
__declspec(dllimport) void IoAcquireCancelSpinLock(uint8_t *);
__declspec(dllimport) void IoReleaseCancelSpinLock(uint8_t);
static wdm1413_remove_lock device_lifetime;
#ifdef FAST_MUTEX_FIXTURE1413
__declspec(dllimport) void ExAcquireFastMutexUnsafe(wdm1413_fast_mutex_state *);
__declspec(dllimport) void ExReleaseFastMutexUnsafe(wdm1413_fast_mutex_state *);
static wdm1413_fast_mutex_state fixture_mutex={.count=1};
static unsigned mutex_worker_started,mutex_phase;
#endif
#ifdef COMPARE_MEMORY_FIXTURE1413
__declspec(dllimport) size_t RtlCompareMemory(const void *,const void *,size_t);
static int compare_memory(uint32_t value){
    unsigned char left[32],right[32];
    for(size_t i=0;i<sizeof(left);++i){
        value=value*1664525u+1013904223u;
        right[i]=left[i]=(unsigned char)(value>>24);
    }
    if(RtlCompareMemory(left,right,0)||RtlCompareMemory(left,right,sizeof(left))!=sizeof(left))
        return 0;
    for(size_t i=0;i<sizeof(left);++i){
        right[i]^=0xff;
        if(RtlCompareMemory(left,right,sizeof(left))!=i)return 0;
        right[i]=left[i];
    }
    return 1;
}
#endif
typedef struct {
    wdm1413_irp *request;
    wdm1413_device_object *device;
    void *item;
    uint64_t dispatch_tid;
    unsigned removing,cancelable,callback_cancelled;
} pending_control1413;
static pending_control1413 pending;
static uint64_t current_tid(void){
    uint64_t id;
    __asm__ volatile("movq %%gs:0x48,%0":"=r"(id));
    return id;
}
static void cancel_pending(wdm1413_device_object *device,wdm1413_irp *request){
    IoReleaseCancelSpinLock(request->cancel_irql);
    request->io_status.result.status=
        device==pending.device&&request==pending.request&&current_tid()!=pending.dispatch_tid&&
        __atomic_load_n(&request->cancel,__ATOMIC_ACQUIRE)&&
        !__atomic_load_n(&request->cancel_routine,__ATOMIC_ACQUIRE)?
        (int32_t)0xc0000120u:(int32_t)0xc000000du;
    IofCompleteRequest(request,0);
    __atomic_store_n(&pending.callback_cancelled,1,__ATOMIC_RELEASE);
}
static void complete_pending(wdm1413_device_object *device,void *context){
    pending_control1413 *operation=context;
    wdm1413_irp *request=operation->request;
    int32_t new_reference=(int32_t)0xc0000056u;
#ifdef FAST_MUTEX_FIXTURE1413
    if(!operation->removing&&!operation->cancelable){
        __atomic_store_n(&mutex_worker_started,1,__ATOMIC_RELEASE);
        ExAcquireFastMutexUnsafe(&fixture_mutex);
        if(__atomic_load_n(&mutex_phase,__ATOMIC_ACQUIRE)!=1)new_reference=0;
        ExReleaseFastMutexUnsafe(&fixture_mutex);
    }
#endif
    if(operation->removing){
        while(!(__atomic_load_n(&device_lifetime.state,__ATOMIC_ACQUIRE)&1))
            __asm__ volatile("pause");
        new_reference=IoAcquireRemoveLockEx(&device_lifetime,operation,__FILE__,__LINE__,
                                           sizeof(device_lifetime));
        if(!new_reference)IoReleaseRemoveLockEx(&device_lifetime,operation,sizeof(device_lifetime));
    }
    if(operation->cancelable==2){
        while(!__atomic_load_n(&operation->callback_cancelled,__ATOMIC_ACQUIRE))__asm__ volatile("pause");
    }else if(operation->cancelable){
        while(!__atomic_load_n(&request->cancel,__ATOMIC_ACQUIRE))__asm__ volatile("pause");
        request->io_status.result.status=(int32_t)0xc0000120u;
    }else if(device==operation->device&&current_tid()!=operation->dispatch_tid&&
             new_reference==(int32_t)0xc0000056u){
        uint32_t *buffer=(void *)(uintptr_t)request->system_buffer;
        *buffer=*buffer+37;
        request->io_status.result.status=0;
        request->io_status.information=4;
    }else request->io_status.result.status=(int32_t)0xc000000du;
#ifdef KEVENT_FIXTURE1413
    if(!operation->removing&&!operation->cancelable)KeSetEvent(worker_event,0,0);
#endif
    IoFreeWorkItem(operation->item);
    IoReleaseRemoveLockEx(&device_lifetime,request,sizeof(device_lifetime));
    if(operation->cancelable!=2)IofCompleteRequest(request,0);
}
#ifdef UNSUPPORTED_DRIVER_IMPORT1413
__declspec(dllimport) int8_t ExGetPreviousMode(void);
#endif

#ifdef USB_INTERFACE_PROPERTY_FIXTURE1413
static unsigned interface_properties(wdm1413_device_object *,unsigned,uint32_t *);
#endif
#ifdef FEATURE_PROVIDER_FIXTURE1413
static unsigned feature_dispatch_ready(void);
#endif
static int32_t control(wdm1413_device_object *device,wdm1413_irp *request){
    wdm1413_io_stack *stack=(void *)(uintptr_t)request->current_stack;
    uint32_t *buffer=(void *)(uintptr_t)request->system_buffer;
    int32_t status=(int32_t)0xc000000du;
#ifdef FEATURE_PROVIDER_FIXTURE1413
    if(!feature_dispatch_ready())return (int32_t)0xc000003eu;
#endif
    if(IoAcquireRemoveLockEx(&device_lifetime,request,__FILE__,__LINE__,sizeof(device_lifetime)))
        return status;
    if(device->device_type==0x8000&&stack->major_function==14&&
       stack->parameters.device_control.code==0x80002000u&&
       stack->parameters.device_control.input_length==4&&stack->parameters.device_control.output_length==4){
#ifdef COMPARE_MEMORY_FIXTURE1413
        if(!compare_memory(*buffer)){
            IoReleaseRemoveLockEx(&device_lifetime,request,sizeof(device_lifetime));
            return status;
        }
#endif
        *buffer=*buffer*2+1;
        request->io_status.information=4;
        status=0;
    }
    if(device->device_type==0x8000&&stack->parameters.device_control.code==0x80002008u&&
       stack->parameters.device_control.input_length==2&&stack->parameters.device_control.output_length==8){
        if(*buffer==0x4241u){
            *buffer=0x5a59u;
            request->io_status.information=2;
            status=0;
        }
    }
    unsigned code=stack->parameters.device_control.code;
#ifdef USB_INTERFACE_PROPERTY_FIXTURE1413
    if((code==0x80002040u||code==0x80002044u||code==0x80002048u)&&buffer&&
       stack->parameters.device_control.input_length==4&&stack->parameters.device_control.output_length==4&&
       interface_properties(device,code,buffer)){
        request->io_status.information=4;
        status=0;
    }
#endif
    unsigned removing=code==0x80002018u,cancelable=code==0x80002020u?2:code==0x8000201cu;
    if((code==0x80002014u||removing||cancelable)&&stack->parameters.device_control.input_length==4&&
       stack->parameters.device_control.output_length==4){
        void *item=IoAllocateWorkItem(device);
        if(item){
            if(removing&&IoAcquireRemoveLockEx(&device_lifetime,device,__FILE__,__LINE__,
                                               sizeof(device_lifetime))){
                IoFreeWorkItem(item);
                IoReleaseRemoveLockEx(&device_lifetime,request,sizeof(device_lifetime));
                return status;
            }
            pending=(pending_control1413){request,device,item,current_tid(),removing,cancelable,0};
            if(cancelable==2){
                uint8_t level;
                IoAcquireCancelSpinLock(&level);
                __atomic_store_n(&request->cancel_routine,(uintptr_t)cancel_pending,__ATOMIC_RELEASE);
                IoReleaseCancelSpinLock(level);
            }
            stack->control|=1;
#ifdef FAST_MUTEX_FIXTURE1413
            if(!removing&&!cancelable){
                __atomic_store_n(&mutex_worker_started,0,__ATOMIC_RELAXED);
                __atomic_store_n(&mutex_phase,0,__ATOMIC_RELAXED);
                ExAcquireFastMutexUnsafe(&fixture_mutex);
            }
#endif
#ifdef KEVENT_FIXTURE1413
            if(!removing&&!cancelable)KeInitializeEvent(worker_event,1,0);
#endif
            IoQueueWorkItem(item,complete_pending,1,&pending);
#ifdef FAST_MUTEX_FIXTURE1413
            if(!removing&&!cancelable){
                unsigned spins=0;
                while(!__atomic_load_n(&mutex_worker_started,__ATOMIC_ACQUIRE)&&spins++<10000000)
                    __asm__ volatile("pause");
                if(__atomic_load_n(&mutex_worker_started,__ATOMIC_ACQUIRE)){
                    for(unsigned delay=0;delay<100000;++delay)__asm__ volatile("pause");
                    __atomic_store_n(&mutex_phase,1,__ATOMIC_RELEASE);
                }
                ExReleaseFastMutexUnsafe(&fixture_mutex);
            }
#endif
#ifdef KEVENT_FIXTURE1413
            if(!removing&&!cancelable){
                int64_t limit=-20000000;
                if(KeWaitForSingleObject(worker_event,0,0,0,&limit)){
                    stack->control&=(uint8_t)~1u;
                    return 0x103;
                }
            }
#endif
            if(removing){
                IoReleaseRemoveLockAndWaitEx(&device_lifetime,device,sizeof(device_lifetime));
                if(__atomic_load_n(&device_lifetime.state,__ATOMIC_ACQUIRE)!=1){
                    IofCompleteRequest(request,0);
                    return status;
                }
            }
            return 0x103;
        }
    }
#ifdef DISPATCH_STATUS_FIXTURE1413
    if((code==0x80002030u||code==0x80002034u)&&buffer){
        *buffer=0;
        request->io_status.result.status=0;
        request->io_status.information=4;
        IoReleaseRemoveLockEx(&device_lifetime,request,sizeof(device_lifetime));
        if(code==0x80002034u)stack->control|=1;
        IofCompleteRequest(request,0);
        return code==0x80002030u?(int32_t)0xc000000du:0;
    }
#endif
    if((code==0x80002024u||code==0x80002028u)&&buffer){
        *buffer=0;
        request->io_status.result.status=0;
        request->io_status.information=4;
        IoReleaseRemoveLockEx(&device_lifetime,request,sizeof(device_lifetime));
        if(code==0x80002028u){
            IofCompleteRequest(request,0);
            IofCompleteRequest(request,0);
        }
        return 0;
    }
#ifdef COUNTER_FIXTURE1413
    if(code==0x8000202cu&&buffer&&stack->parameters.device_control.output_length==4){
        int64_t frequency=0,first=KeQueryPerformanceCounter(&frequency),last=first;
        for(unsigned i=0;i<4096&&last==first;++i)last=KeQueryPerformanceCounter(0);
        if(first>=0&&last>first&&frequency>=10000000&&frequency<=UINT32_MAX){
            *buffer=(uint32_t)frequency;
            request->io_status.information=4;
            status=0;
        }
    }
#endif
    if(stack->parameters.device_control.code==0x8000200cu){
        request->io_status.information=stack->parameters.device_control.output_length+1;
        status=0;
    }
    IoReleaseRemoveLockEx(&device_lifetime,request,sizeof(device_lifetime));
    if(stack->parameters.device_control.code==0x80002010u&&
       !IoAcquireRemoveLockEx(&device_lifetime,request,__FILE__,__LINE__,sizeof(device_lifetime))){
        IoReleaseRemoveLockAndWaitEx(&device_lifetime,request,sizeof(device_lifetime));
        int32_t acquire=IoAcquireRemoveLockEx(&device_lifetime,request,__FILE__,__LINE__,sizeof(device_lifetime));
#ifdef STATUS_FIXTURE1413
        status=acquire;
#else
        if(acquire==(int32_t)0xc0000056u)status=0;
#endif
    }
    request->io_status.result.status=status;
    IofCompleteRequest(request,0);
    return status;
}
#ifdef USB_DESCRIPTOR_FIXTURE1413
__declspec(dllimport) const void *USBD_ParseDescriptors(const void *,uint32_t,const void *,int32_t);
__declspec(dllimport) const void *USBD_ParseConfigurationDescriptorEx(const void *,const void *,
                                                                   int32_t,int32_t,int32_t,int32_t,int32_t);
static int usb_descriptors(void){
    uint8_t bytes[]={
        9,2,34,0,1,1,0,0x80,50,
        9,4,0,0,1,8,6,80,0,
        7,5,0x81,2,0,2,0,
        9,4,0,1,0,8,6,98,0
    };
    if(USBD_ParseDescriptors(bytes,sizeof(bytes),bytes,5)!=bytes+18||
       USBD_ParseDescriptors(bytes,sizeof(bytes),bytes+25,4)!=bytes+25||
       USBD_ParseConfigurationDescriptorEx(bytes,bytes,-1,1,8,6,98)!=bytes+25||
       USBD_ParseConfigurationDescriptorEx(bytes,bytes+25,0,-1,-1,-1,-1)!=bytes+25||
       USBD_ParseConfigurationDescriptorEx(bytes,bytes+25,0,0,8,6,80)||
       USBD_ParseDescriptors(bytes,sizeof(bytes)-1,bytes+25,4)||
       USBD_ParseDescriptors(bytes,sizeof(bytes),bytes+sizeof(bytes),4))return 0;
    bytes[9]=0;
    return !USBD_ParseDescriptors(bytes,sizeof(bytes),bytes,5)&&
           !USBD_ParseConfigurationDescriptorEx(bytes,bytes,-1,1,8,6,98);
}
#endif
#ifdef GUID_FIXTURE1413
__declspec(dllimport) int32_t RtlGUIDFromString(const wdm1413_unicode_string *,void *);
static int guid_from_string(void){
    static const uint16_t text[]=L"{00112233-4455-6677-8899-aAbBcCdDeEfF}";
    static const uint16_t invalid[]=L"{00112233-4455-6677-8899-aAbBcCdDeExF}";
    static const uint8_t expected[]={0x33,0x22,0x11,0,0x55,0x44,0x77,0x66,
                                     0x88,0x99,0xaa,0xbb,0xcc,0xdd,0xee,0xff};
    uint8_t actual[16];
    wdm1413_unicode_string guid={.length=sizeof(text)-2,.maximum_length=sizeof(text),
                                  .buffer=(uintptr_t)text};
    if(RtlGUIDFromString(&guid,actual))return 0;
    for(unsigned i=0;i<sizeof(actual);++i)if(actual[i]!=expected[i])return 0;
    guid.buffer=(uintptr_t)invalid;
    if(RtlGUIDFromString(&guid,actual)!=(int32_t)0xc000000du)return 0;
    for(unsigned i=0;i<sizeof(actual);++i)if(actual[i]!=expected[i])return 0;
    guid.buffer=(uintptr_t)text;
    guid.length-=2;
    return RtlGUIDFromString(&guid,actual)==(int32_t)0xc000000du;
}
#endif
#ifdef CRITICAL_REGION_FIXTURE1413
__declspec(dllimport) void KeEnterCriticalRegion(void);
__declspec(dllimport) void KeLeaveCriticalRegion(void);
__declspec(dllimport) uint8_t KeAreApcsDisabled(void);
static unsigned check_critical_regions(void){
    if(KeAreApcsDisabled())return 0;
    KeEnterCriticalRegion();
    unsigned outer=KeAreApcsDisabled();
    KeEnterCriticalRegion();
    unsigned inner=KeAreApcsDisabled();
    KeLeaveCriticalRegion();
    unsigned after_inner=KeAreApcsDisabled();
    KeLeaveCriticalRegion();
    return outer&&inner&&after_inner&&!KeAreApcsDisabled();
}
#endif
#if defined(DEVICE_REFERENCE_FIXTURE1413) || defined(USB_PROPERTY_FIXTURE1413)
__declspec(dllimport) wdm1413_device_object *IoGetAttachedDeviceReference(wdm1413_device_object *);
__declspec(dllimport) wdm1413_device_object *IoGetLowerDeviceObject(wdm1413_device_object *);
__declspec(dllimport) intptr_t ObfDereferenceObject(const void *);
#endif
#ifdef DEVICE_REFERENCE_FIXTURE1413
static unsigned check_device_references(wdm1413_device_object *device){
    wdm1413_device_object *first=IoGetAttachedDeviceReference(device);
    wdm1413_device_object *second=IoGetAttachedDeviceReference(device);
    if(first!=device||second!=device||IoGetLowerDeviceObject(device))return 0;
    ObfDereferenceObject(first);
#ifndef RETAIN_DEVICE_REFERENCE1413
    ObfDereferenceObject(second);
#endif
    return 1;
}
#endif
#ifdef USB_PROPERTY_FIXTURE1413
__declspec(dllimport) int32_t IoGetDevicePropertyData(wdm1413_device_object *,
    const wdm1413_property_key *,uint32_t,uint32_t,uint32_t,void *,uint32_t *,uint32_t *);
static unsigned check_usb_property(wdm1413_device_object *device){
    wdm1413_device_object *pdo=IoGetLowerDeviceObject(device);
    if(!pdo||pdo==device||IoGetLowerDeviceObject(pdo))return 0;
    wdm1413_device_object *top=IoGetAttachedDeviceReference(pdo);
    if(top!=device)return 0;
    ObfDereferenceObject(top);
    wdm1413_property_key key={{0x4e,0x25,0x5c,0xa4,0x1c,0xdf,0xfd,0x4e,
                              0x80,0x20,0x67,0xd1,0x46,0xa8,0x50,0xe0},3};
    static const uint16_t expected[]=L"USB\\VID_0627&PID_0001&REV_0000\0USB\\VID_0627&PID_0001\0";
    uint16_t actual[sizeof(expected)/2]={0};
    uint32_t required=0,type=0;
    unsigned valid=IoGetDevicePropertyData(device,&key,0,0,0,0,&required,&type)==(int32_t)0xc000000du&&
       IoGetDevicePropertyData(pdo,&key,0,1,0,0,&required,&type)==(int32_t)0xc000000du&&
       IoGetDevicePropertyData(pdo,&key,0,0,0,0,&required,&type)==(int32_t)0xc0000023u&&
       required==sizeof(expected)&&
       IoGetDevicePropertyData(pdo,&key,0,0,sizeof(actual),actual,&required,&type)==0&&
       type==0x2012&&required==sizeof(expected);
    for(unsigned i=0;i<sizeof(expected)/2;++i)if(actual[i]!=expected[i])valid=0;
    ++key.property_id;
    valid=valid&&IoGetDevicePropertyData(pdo,&key,0,0,sizeof(actual),actual,&required,&type)==(int32_t)0xc0000034u;
    ObfDereferenceObject(pdo);
    return valid;
}
#endif
#ifdef USB_INTERFACE_PROPERTY_FIXTURE1413
__declspec(dllimport) int32_t IoRegisterDeviceInterface(wdm1413_device_object *,const uint8_t *,
    const wdm1413_unicode_string *,wdm1413_unicode_string *);
__declspec(dllimport) int32_t IoSetDeviceInterfacePropertyData(const wdm1413_unicode_string *,
    const wdm1413_property_key *,uint32_t,uint32_t,uint32_t,uint32_t,const void *);
__declspec(dllimport) int32_t IoGetDeviceInterfacePropertyData(const wdm1413_unicode_string *,
    const wdm1413_property_key *,uint32_t,uint32_t,uint32_t,void *,uint32_t *,uint32_t *);
__declspec(dllimport) void RtlFreeUnicodeString(wdm1413_unicode_string *);

static unsigned interface_properties(wdm1413_device_object *device,unsigned operation,uint32_t *buffer){
    uint8_t class_id[16]={2,0xa9,0x6d,0x0b,0x0d,0xc0,0x42,0x4c,0xa8,0x20,0x18,0x33,0x66,0x77,0x11,1};
    const wdm1413_property_key key={{0x48,0xb9,0x6d,0xb,0xd1,0x90,0x42,0x4c,0xa8,0x20,0x18,0x33,0x66,0x77,0x11,1},2};
    wdm1413_unicode_string link={0};
    wdm1413_device_object *pdo=IoGetLowerDeviceObject(device);
    if(!pdo)return 0;
    int32_t registered=IoRegisterDeviceInterface(pdo,class_id,0,&link);
    unsigned valid=registered>=0&&link.buffer&&link.length&&
                   (operation==0x80002040u||registered==0x40000000);
    uint32_t required=0,type=0,value=0;
    if(valid&&operation==0x80002040u){
        uint16_t *characters=(uint16_t *)(uintptr_t)link.buffer;
        characters[0]^=1;
        valid=IoSetDeviceInterfacePropertyData(&link,&key,0,1,7,4,buffer)==(int32_t)0xc0000034u;
        characters[0]^=1;
        valid=valid&&!IoSetDeviceInterfacePropertyData(&link,&key,0,1,7,4,buffer);
    }else if(valid&&operation==0x80002044u){
        uint32_t overlay=~*buffer;
        valid=IoGetDeviceInterfacePropertyData(&link,&key,0,0,0,0,&required,&type)==(int32_t)0xc0000023u&&required==4&&
           !IoGetDeviceInterfacePropertyData(&link,&key,0,0,4,&value,&required,&type)&&value==*buffer&&type==7&&
           !IoSetDeviceInterfacePropertyData(&link,&key,0,0,7,4,&overlay)&&
           !IoGetDeviceInterfacePropertyData(&link,&key,0,0,4,&value,&required,&type)&&value==overlay&&
           !IoSetDeviceInterfacePropertyData(&link,&key,0,0,0,0,0)&&
           !IoGetDeviceInterfacePropertyData(&link,&key,0,0,4,&value,&required,&type)&&value==*buffer;
    }else if(valid){
        valid=!IoSetDeviceInterfacePropertyData(&link,&key,0,1,0,0,0)&&
           IoGetDeviceInterfacePropertyData(&link,&key,0,0,4,&value,&required,&type)==(int32_t)0xc0000034u;
    }
    RtlFreeUnicodeString(&link);
    ObfDereferenceObject(pdo);
    return valid;
}
#endif
static void unload(wdm1413_driver_object *driver){driver->major_function[14]=0;}
static void (*volatile relocate_fixture)(wdm1413_driver_object *)=unload;

#ifdef INTERLOCKED_LIST_FIXTURE1413
__declspec(dllimport) void KeInitializeSpinLock(uint64_t *);
__declspec(dllimport) wdm1413_list_entry *ExInterlockedInsertHeadList(wdm1413_list_entry *,wdm1413_list_entry *,uint64_t *);
__declspec(dllimport) wdm1413_list_entry *ExInterlockedInsertTailList(wdm1413_list_entry *,wdm1413_list_entry *,uint64_t *);
__declspec(dllimport) wdm1413_list_entry *ExInterlockedRemoveHeadList(wdm1413_list_entry *,uint64_t *);
static unsigned check_interlocked_lists(void){
    uint64_t lock;
    KeInitializeSpinLock(&lock);
    wdm1413_list_entry head={&head,&head},first={0},second={0},third={0};
    if(ExInterlockedRemoveHeadList(&head,&lock)||
       ExInterlockedInsertTailList(&head,&first,&lock)||
       ExInterlockedInsertHeadList(&head,&second,&lock)!=&first||
       ExInterlockedInsertTailList(&head,&third,&lock)!=&first)return 0;
    if(head.next!=&second||head.previous!=&third||
       second.previous!=&head||second.next!=&first||
       first.previous!=&second||first.next!=&third||
       third.previous!=&first||third.next!=&head)return 0;
#ifdef INVALID_INTERLOCKED_LIST_FIXTURE1413
    first.previous=&head;
    ExInterlockedRemoveHeadList(&head,&lock);
#endif
    if(ExInterlockedRemoveHeadList(&head,&lock)!=&second||head.next!=&first||first.previous!=&head||
       ExInterlockedRemoveHeadList(&head,&lock)!=&first||head.next!=&third||third.previous!=&head||
       ExInterlockedRemoveHeadList(&head,&lock)!=&third||head.next!=&head||head.previous!=&head||
       ExInterlockedRemoveHeadList(&head,&lock))return 0;
    return !ExInterlockedInsertHeadList(&head,&first,&lock)&&
           ExInterlockedRemoveHeadList(&head,&lock)==&first&&!lock;
}
#endif

#ifdef MDL_FIXTURE1413
#include <engine/windows8.h>
#ifndef POOL_FIXTURE1413
__declspec(dllimport) void *ExAllocatePool2(uint64_t,size_t,uint32_t);
__declspec(dllimport) void ExFreePoolWithTag(void *,uint32_t);
#endif
__declspec(dllimport) wdm1413_mdl *IoAllocateMdl(void *,uint32_t,uint8_t,uint8_t,wdm1413_irp *);
__declspec(dllimport) void IoFreeMdl(wdm1413_mdl *);
__declspec(dllimport) void IoBuildPartialMdl(wdm1413_mdl *,wdm1413_mdl *,void *,uint32_t);
__declspec(dllimport) void MmBuildMdlForNonPagedPool(wdm1413_mdl *);
__declspec(dllimport) void MmProbeAndLockPages(wdm1413_mdl *,uint8_t,unsigned);
__declspec(dllimport) void MmUnlockPages(wdm1413_mdl *);

static int64_t try_unmap(void *p){
    register uint64_t fourth __asm__("r10") = 0;
    register uint64_t fifth __asm__("r8") = 0;
    uint64_t call=W8_SYS_UNMAP;
    __asm__ volatile("int $0x80" : "+a"(call)
                     : "D"((uintptr_t)p),"S"(UINT64_C(8192)),"d"(UINT64_C(0)),
                       "r"(fourth),"r"(fifth) : "memory","rcx","r11");
    return (int64_t)call;
}

static unsigned check_mdl(void){
    const uint32_t tag=0x46544c4du;
    uint8_t *buffer=ExAllocatePool2(0x40,8192,tag);
    if(!buffer)return 0;
    for(unsigned i=0;i<8192;++i)buffer[i]=(uint8_t)(i*19u+73u);
    wdm1413_mdl *root=IoAllocateMdl(buffer+37,8010,0,0,0);
    wdm1413_mdl *child=IoAllocateMdl(buffer+4080,200,0,0,0);
    if(!root||!child||root->byte_count!=8010||root->byte_offset!=37||root->flags)return 0;
    MmBuildMdlForNonPagedPool(root);
#ifdef INVALID_PARTIAL_MDL_FIXTURE1413
    IoBuildPartialMdl(root,child,buffer+36,200);
#endif
    IoBuildPartialMdl(root,child,buffer+4080,200);
    unsigned valid=child->byte_count==200&&child->byte_offset==4080&&
       child->mapped_system_va==(uintptr_t)(buffer+4080)&&try_unmap(buffer)==-5;
    const uint8_t *view=(const uint8_t *)(uintptr_t)child->mapped_system_va;
    for(unsigned i=0;i<200;++i)if(view[i]!=(uint8_t)((i+4080u)*19u+73u))valid=0;
    IoFreeMdl(child);
    IoFreeMdl(root);
    root=IoAllocateMdl(buffer,8192,0,0,0);
    if(!root)return 0;
    MmProbeAndLockPages(root,1,1);
    valid=valid&&(root->flags&2)&&try_unmap(buffer)==-5;
    MmUnlockPages(root);
    valid=valid&&!root->flags;
    IoFreeMdl(root);
    ExFreePoolWithTag(buffer,tag);
    return valid;
}
#endif

#ifdef RANDOM_EX_FIXTURE1413
__declspec(dllimport) uint32_t RtlRandomEx(uint32_t *);
static unsigned check_random_ex(void){
    uint32_t zero=0,large=0xffffffffu,seed=0x10203040u;
    if(RtlRandomEx(&zero)!=0x7fffffc3u||zero!=0x7fffffc3u||
       RtlRandomEx(&large)!=0x7fffffb1u||large!=0x7fffffb1u||
       RtlRandomEx(&seed)!=0x5dbc9b41u||seed!=0x5dbc9b41u)return 0;
    uint32_t second=RtlRandomEx(&seed);
    return second==seed&&second!=0x5dbc9b41u&&second<0x7fffffffu;
}
#endif

#ifdef FEATURE_PROVIDER_FIXTURE1413
typedef struct {uintptr_t begin,end;void *context;uint32_t flags,reserved;} provider_data;
typedef struct {uint32_t feature;uint16_t kind,count;} usage_entry;
typedef void (*provider_callback)(uint32_t,uintptr_t,void *);
__declspec(dllimport) int32_t RtlRegisterFeatureUsageProvider(provider_callback,const provider_data *,uint64_t *);
__declspec(dllimport) void RtlUnregisterFeatureUsageProvider(uint64_t);
__declspec(dllimport) void RtlArmFeatureUsageProviderFlushNotification(uint64_t,uint32_t);
__declspec(dllimport) void RtlRecordFeatureUsage(const usage_entry *,size_t);
static uint64_t deferred_provider;
static unsigned sync_count,deferred_count;
static void feature_callback(uint32_t reason,uintptr_t extra,void *context){
    if(reason!=1||extra||(context!=&sync_count&&context!=&deferred_count))return;
    ++*(unsigned *)context;
    const usage_entry item={372614,2,context==&sync_count?11:13};
    RtlRecordFeatureUsage(&item,1);
}
static unsigned feature_start(void){
    uint64_t first=0;
    provider_data description={.context=&sync_count,.flags=1};
    if(RtlRegisterFeatureUsageProvider(feature_callback,&description,&first)||!first)return 0;
    RtlArmFeatureUsageProviderFlushNotification(first,1);
    RtlArmFeatureUsageProviderFlushNotification(first,1);
    if(sync_count)return 0;
    RtlUnregisterFeatureUsageProvider(first);
    if(sync_count!=1)return 0;
#ifdef STALE_FEATURE_PROVIDER_FIXTURE1413
    RtlArmFeatureUsageProviderFlushNotification(first,1);
#endif
    const usage_entry item={372614,2,7};
    RtlRecordFeatureUsage(&item,1);
    description.context=&deferred_count;
    if(RtlRegisterFeatureUsageProvider(feature_callback,&description,&deferred_provider)||
       !deferred_provider||deferred_provider==first)return 0;
    RtlArmFeatureUsageProviderFlushNotification(deferred_provider,1);
    return !deferred_count;
}
static unsigned feature_dispatch_ready(void){
    if(deferred_count!=1||!deferred_provider)return 0;
    RtlUnregisterFeatureUsageProvider(deferred_provider);
    return deferred_count==1;
}
#endif

#ifdef FEATURE_NOTIFICATION_FIXTURE1413
typedef struct {uint32_t feature;uint16_t kind,options;} feature_notice;
__declspec(dllimport) int32_t RtlNotifyFeatureUsage(const feature_notice *);
static unsigned check_feature_notifications(void){
    feature_notice report={372615,9,13};
    if(RtlNotifyFeatureUsage(0)!=(int32_t)0xc000000du||RtlNotifyFeatureUsage(&report))return 0;
    report.options=19;
    if(RtlNotifyFeatureUsage(&report))return 0;
    ++report.feature;
    report.kind=40;
    return !RtlNotifyFeatureUsage(&report);
}
#endif

#ifdef SPIN_LOCK_FIXTURE1413
#include <engine/windows8.h>
__declspec(dllimport) void KeInitializeSpinLock(uint64_t *);
__declspec(dllimport) uint8_t KeAcquireSpinLockRaiseToDpc(uint64_t *);
__declspec(dllimport) void KeReleaseSpinLock(uint64_t *,uint8_t);
__declspec(dllimport) uint8_t KeGetCurrentIrql(void);
static int64_t spin_call(uint64_t call,uint64_t a,uint64_t b,uint64_t c){
    register uint64_t fourth __asm__("r10") = 0;
    register uint64_t fifth __asm__("r8") = 0;
    __asm__ volatile("int $0x80" : "+a"(call)
                     : "D"(a),"S"(b),"d"(c),"r"(fourth),"r"(fifth) : "memory","rcx","r11");
    return (int64_t)call;
}

static unsigned check_spin_locks(void){
    static uint64_t first,second;
    KeInitializeSpinLock(&first);
    KeInitializeSpinLock(&second);
    unsigned valid=KeGetCurrentIrql()==0&&!first&&!second;
    uint8_t a=KeAcquireSpinLockRaiseToDpc(&first);
    uint8_t b=KeAcquireSpinLockRaiseToDpc(&second);
    valid=valid&&!a&&b==2&&KeGetCurrentIrql()==2&&first&&second&&
       spin_call(W8_SYS_SLEEP,1,0,0)==-87&&
       spin_call(W8_SYS_WDM_SPIN1413,W8_SPIN_ACQUIRE1413,(uintptr_t)&first,0)==-87&&
       spin_call(W8_SYS_WDM_SPIN1413,W8_SPIN_RELEASE1413,(uintptr_t)&first,a)==-87;
#ifdef SPIN_BAD_RELEASE_FIXTURE1413
    KeReleaseSpinLock(&second,0);
#endif
    KeReleaseSpinLock(&second,b);
    valid=valid&&KeGetCurrentIrql()==2&&first&&!second;
    KeReleaseSpinLock(&first,a);
    return valid&&KeGetCurrentIrql()==0&&!first&&!second;
}
#endif

#ifdef WCSNICMP_FIXTURE1413
__declspec(dllimport) int _wcsnicmp(const uint16_t *,const uint16_t *,size_t);
static unsigned check_wcsnicmp(void){
    const uint16_t first[]={'U','s','B','a'},second[]={'u','S','b','b'};
    const uint16_t nuls[]={'G',0,'Z'},other[]={'g',0,'q'};
    const uint16_t upper[]={0x00c4,0},lower[]={0x00e4,0};
    const uint16_t high[]={0xffff,0};
    return !_wcsnicmp(0,0,0)&&!_wcsnicmp(first,second,3)&&
           _wcsnicmp(first,second,4)==-1&&_wcsnicmp(second,first,4)==1&&
           !_wcsnicmp(nuls,other,3)&&_wcsnicmp(nuls,second,3)=='g'-'u'&&
           _wcsnicmp(upper,lower,1)==-32&&_wcsnicmp(high,upper,1)==0xffff-0x00c4&&
           _wcsnicmp(L"[",L"A",1)==-6&&_wcsnicmp(L"A",L"Ab",3)==-'b';
}
#endif

int32_t DriverEntry(wdm1413_driver_object *driver,wdm1413_unicode_string *registry){
#ifdef INTERLOCKED_LIST_FIXTURE1413
    if(!check_interlocked_lists())return (int32_t)0xc000003eu;
#endif
#ifdef MDL_FIXTURE1413
    if(!check_mdl())return (int32_t)0xc000003eu;
#endif
#ifdef RANDOM_EX_FIXTURE1413
    if(!check_random_ex())return (int32_t)0xc000003eu;
#endif
#ifdef FEATURE_NOTIFICATION_FIXTURE1413
    if(!check_feature_notifications())return (int32_t)0xc000003eu;
#endif
#ifdef FEATURE_PROVIDER_FIXTURE1413
    if(!feature_start())return (int32_t)0xc000003eu;
#endif
#ifdef SPIN_LOCK_FIXTURE1413
    if(!check_spin_locks())return (int32_t)0xc000003eu;
#endif
#ifdef WCSNICMP_FIXTURE1413
    if(!check_wcsnicmp())return (int32_t)0xc000003eu;
#endif
#ifdef CRITICAL_REGION_FIXTURE1413
    if(!check_critical_regions())return (int32_t)0xc000000du;
#endif
#ifdef UNSUPPORTED_DRIVER_IMPORT1413
    if(ExGetPreviousMode()!=1)return (int32_t)0xc000000du;
#endif
#ifdef KEVENT_FIXTURE1413
    if(!check_events())return (int32_t)0xc000000du;
#endif
#ifdef POOL_FIXTURE1413
    if(!check_driver_pool())return (int32_t)0xc000000du;
#endif
    if(!registry||driver->size!=sizeof(*driver)||!driver->device_object)return (int32_t)0xc000000du;
#ifdef USB_PROPERTY_FIXTURE1413
    if(!check_usb_property((wdm1413_device_object *)driver->device_object))return (int32_t)0xc000003eu;
#endif
#ifdef DEVICE_REFERENCE_FIXTURE1413
    if(!check_device_references((wdm1413_device_object *)driver->device_object))
        return (int32_t)0xc000000du;
#endif
#ifdef USB_DESCRIPTOR_FIXTURE1413
    if(!usb_descriptors())return (int32_t)0xc000000du;
#endif
#ifdef GUID_FIXTURE1413
    if(!guid_from_string())return (int32_t)0xc000000du;
#endif
    static const uint16_t text[]=L"A\u03a9Z";
    wdm1413_unicode_string source;
    RtlInitUnicodeString(&source,text);
    if(source.buffer!=(uintptr_t)text||source.length!=6||source.maximum_length!=8)
        return (int32_t)0xc000000du;
    uint16_t buffer[3]={0,0,0xbeef};
    wdm1413_unicode_string destination={.maximum_length=4,.buffer=(uintptr_t)buffer};
    RtlCopyUnicodeString(&destination,&source);
    if(destination.length!=4||destination.maximum_length!=4||
       destination.buffer!=(uintptr_t)buffer||buffer[0]!=text[0]||
       buffer[1]!=text[1]||buffer[2]!=0xbeef)return (int32_t)0xc000000du;
    RtlCopyUnicodeString(&destination,0);
    RtlInitUnicodeString(&source,0);
    if(destination.length||destination.maximum_length!=4||destination.buffer!=(uintptr_t)buffer||
       source.length||source.maximum_length||source.buffer)return (int32_t)0xc000000du;
    static const uint16_t routine[]=L"RtlInitUnicodeStringX";
    wdm1413_unicode_string name={.length=sizeof(routine)-4,.maximum_length=sizeof(routine)-4,
                                 .buffer=(uintptr_t)routine};
    void (*initialize)(wdm1413_unicode_string *,const uint16_t *)=MmGetSystemRoutineAddress(&name);
    if(!initialize)return (int32_t)0xc000000du;
    initialize(&source,text);
    if(source.length!=6||source.buffer!=(uintptr_t)text)return (int32_t)0xc000000du;
    name.length--;
    if(MmGetSystemRoutineAddress(&name))return (int32_t)0xc000000du;
    RtlInitUnicodeString(&name,L"MmMapIoSpace");
    if(MmGetSystemRoutineAddress(&name))return (int32_t)0xc000000du;
    IoInitializeRemoveLockEx(&device_lifetime,0,0,0,sizeof(device_lifetime));
    driver->major_function[14]=(uintptr_t)control;
    driver->driver_unload=(uintptr_t)relocate_fixture;
    return 0;
}

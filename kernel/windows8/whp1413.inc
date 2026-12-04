/* Only the Windows worker enters this broker. Handles belong to its active process. */
#include <engine/windows/whp1413.h>
#include "../arch/x86_64/svm_partition1413.h"

typedef struct {
    uint64_t handle,storage;
    unsigned processors,vcpu_created;
} whp1413_partition;

static whp1413_partition whp1413_partitions[SPACES142];
static uint64_t whp1413_next_handle=UINT64_C(0x1413000000000000);

static void release_whp1413(void){
    whp1413_partition *partition=whp1413_partitions+active_space142;
    svm1413_partition_free(partition->storage);
    *partition=(whp1413_partition){0};
}

static int32_t whp1413_registers(const whp1413_partition *partition,unsigned write,
                                 uint64_t request,uint64_t count){
    whp1413_register_io io;
    uint32_t names[WHP1413_REG_LIMIT];
    whp1413_register_value values[WHP1413_REG_LIMIT]={0};
    unsigned offsets[WHP1413_REG_LIMIT];
    if(!partition->vcpu_created)return (int32_t)0x80370307u;
    if(!count||count>WHP1413_REG_LIMIT||user8(request,&io,sizeof(io),0)||
       user8(io.names,names,(unsigned)count*sizeof(*names),0))
        return (int32_t)0x80070057u;
    for(unsigned i=0;i<count;++i){
        switch(names[i]){
        case WHP1413_RAX:offsets[i]=0x5f8/8;break;
        case WHP1413_RIP:offsets[i]=0x578/8;break;
        case WHP1413_RFLAGS:offsets[i]=0x570/8;break;
        default:return (int32_t)0x80370309u;
        }
    }
    uint64_t *vmcb=(void *)(uintptr_t)(partition->storage+SVM1413_VMCB*SVM1413_PAGE_BYTES);
    unsigned bytes=(unsigned)count*sizeof(*values);
    if(write){
        if(user8(io.values,values,bytes,0))return (int32_t)0x80070057u;
        for(unsigned i=0;i<count;++i)vmcb[offsets[i]]=values[i].low;
    }else{
        for(unsigned i=0;i<count;++i)values[i].low=vmcb[offsets[i]];
        if(user8(io.values,values,bytes,1))return (int32_t)0x80070057u;
    }
    return 0;
}

static int32_t whp1413_call(unsigned operation,uint64_t handle,uint64_t code,
                            uint64_t buffer,uint64_t bytes){
    const int32_t invalid_argument=(int32_t)0x80070057u;
    const int32_t invalid_handle=(int32_t)0x80070006u;
    const int32_t invalid_config=(int32_t)0x80370304u;
    const int32_t not_supported=(int32_t)0x80370303u;
    const int32_t out_of_memory=(int32_t)0x8007000eu;
    whp1413_partition *partition=whp1413_partitions+active_space142;
    if(operation==W8_WHP_CREATE1413){
        if(handle||code||bytes||!buffer)return invalid_argument;
        if(partition->handle||whp1413_next_handle==UINT64_MAX)return out_of_memory;
        uint64_t token=++whp1413_next_handle;
        if(user8(buffer,&token,sizeof(token),1))return invalid_argument;
        partition->handle=token;
        return 0;
    }
    if(!handle||partition->handle!=handle)return invalid_handle;
    switch(operation){
    case W8_WHP_SET_PROPERTY1413:{
        if(partition->storage)return invalid_config;
        if(code!=WHP1413_PROCESSOR_COUNT)return (int32_t)0x80370302u;
        uint32_t count;
        if(bytes!=sizeof(count)||user8(buffer,&count,sizeof(count),0)||!count)
            return invalid_argument;
        if(count!=1)return not_supported;
        partition->processors=count;
        return 0;
    }
    case W8_WHP_SETUP1413:
        if(code||buffer||bytes)return invalid_argument;
        if(!partition->processors||partition->storage)return invalid_config;
        if(svm1413_unavailable())return not_supported;
        partition->storage=svm1413_partition_alloc();
        return partition->storage?0:out_of_memory;
    case W8_WHP_CREATE_VP1413:
    case W8_WHP_DELETE_VP1413: {
        if(buffer||bytes||code>=partition->processors)return invalid_argument;
        if(!partition->storage)return invalid_config;
        unsigned creating=operation==W8_WHP_CREATE_VP1413;
        if(creating==partition->vcpu_created)
            return (int32_t)(creating?0x80370306u:0x80370307u);
        uint64_t vmcb=partition->storage+SVM1413_VMCB*SVM1413_PAGE_BYTES;
        memset((void *)(uintptr_t)vmcb,0,SVM1413_PAGE_BYTES);
        if(creating)((uint64_t *)(uintptr_t)vmcb)[0x570/8]=2;
        partition->vcpu_created=creating;
        return 0;
    }
    case W8_WHP_GET_REGS1413:
    case W8_WHP_SET_REGS1413:
        if(code>=partition->processors)return invalid_argument;
        return whp1413_registers(partition,operation==W8_WHP_SET_REGS1413,buffer,bytes);
    case W8_WHP_DELETE1413:
        if(code||buffer||bytes)return invalid_argument;
        release_whp1413();
        return 0;
    default:return invalid_argument;
    }
}

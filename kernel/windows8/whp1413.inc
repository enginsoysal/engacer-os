/* Only the Windows worker enters this broker. Handles belong to its active process. */
#include <engine/windows/whp1413.h>
#include "../arch/x86_64/svm_partition1413.h"

typedef struct {
    uint64_t handle,storage,runner;
    unsigned processors,vcpu_created,canceled;
} whp1413_partition;

static whp1413_partition whp1413_partitions[SPACES142];
static uint64_t whp1413_next_handle=UINT64_C(0x1413000000000000);

enum { WHP1413_GPA_PAGES=512, WHP1413_GPA_BYTES=WHP1413_GPA_PAGES*SVM1413_PAGE_BYTES };
#define WHP1413_PAGE_ADDRESS UINT64_C(0x000ffffffffff000)

static uint64_t *whp1413_gpa_table(const whp1413_partition *partition){
    return (void *)(uintptr_t)(partition->storage+SVM1413_PT*SVM1413_PAGE_BYTES);
}

static unsigned whp1413_page_mapped(uint64_t physical){
    const whp1413_partition *partition=whp1413_partitions+active_space142;
    if(!partition->storage||!physical)return 0;
    const uint64_t *table=whp1413_gpa_table(partition);
    for(unsigned i=0;i<WHP1413_GPA_PAGES;++i)
        if((table[i]&WHP1413_PAGE_ADDRESS)==physical)return 1;
    return 0;
}

static void whp1413_release_page(uint64_t physical){
    const whp1413_partition *partition=whp1413_partitions+active_space142;
    if(!partition->storage)return;
    uint64_t *table=whp1413_gpa_table(partition);
    for(unsigned i=0;i<WHP1413_GPA_PAGES;++i)
        if((table[i]&WHP1413_PAGE_ADDRESS)==physical)table[i]=0;
}

static int32_t whp1413_gpa(const whp1413_partition *partition,unsigned map,
                           uint64_t guest,uint64_t request,uint64_t bytes){
    const int32_t invalid_argument=(int32_t)0x80070057u;
    if(!partition->storage)return (int32_t)0x80370304u;
    if(!bytes||guest>=WHP1413_GPA_BYTES||bytes>WHP1413_GPA_BYTES-guest||
       (guest|bytes)&(SVM1413_PAGE_BYTES-1))return invalid_argument;
    uint64_t *table=whp1413_gpa_table(partition)+guest/SVM1413_PAGE_BYTES;
    unsigned pages=(unsigned)(bytes/SVM1413_PAGE_BYTES);
    if(!map){
        if(request)return invalid_argument;
        for(unsigned i=0;i<pages;++i)if(!table[i])return (int32_t)0x80370305u;
        memset(table,0,pages*sizeof(*table));
        return 0;
    }
    whp1413_gpa_map input;
    if(user8(request,&input,sizeof(input),0)||(input.source&(SVM1413_PAGE_BYTES-1))||
       !user_range8(input.source,bytes)||!(input.flags&1)||(input.flags&~UINT64_C(7)))
        return invalid_argument;
    for(unsigned i=0;i<pages;++i){
        uint64_t *pte=pte8(input.source+(uint64_t)i*SVM1413_PAGE_BYTES,0);
        if(!pte||(*pte&5)!=5||(*pte&(MAP_SHARED146|WRITE_WATCH1411))||
           ((input.flags&2)&&!(*pte&2))||((input.flags&4)&&(*pte&NX)))
            return invalid_argument;
    }
    uint64_t flags=0x65|(input.flags&2)|((input.flags&4)?0:NX);
    for(unsigned i=0;i<pages;++i){
        uint64_t *pte=pte8(input.source+(uint64_t)i*SVM1413_PAGE_BYTES,0);
        table[i]=(*pte&WHP1413_PAGE_ADDRESS)|flags;
    }
    return 0;
}

static void release_whp1413(void){
    whp1413_partition *partition=whp1413_partitions+active_space142;
    svm1413_partition_free(partition->storage);
    *partition=(whp1413_partition){0};
}

static whp1413_segment whp1413_read_segment(const svm1413_page *vmcb,unsigned offset){
    unsigned amd=vmcb->words[(offset+2)/2];
    return (whp1413_segment){.base=vmcb->qwords[(offset+8)/8],
        .limit=vmcb->dwords[(offset+4)/4],.selector=vmcb->words[offset/2],
        .attributes=(amd&0xff)|((amd&0xf00)<<4)};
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
        case WHP1413_RAX:offsets[i]=SVM1413_RAX_SLOT;break;
        case WHP1413_RIP:offsets[i]=SVM1413_RIP_SLOT;break;
        case WHP1413_RFLAGS:offsets[i]=SVM1413_RFLAGS_SLOT;break;
        case WHP1413_CS:offsets[i]=0x410/8;break;
        case WHP1413_CR0:offsets[i]=0x558/8;break;
        case WHP1413_CR3:offsets[i]=0x550/8;break;
        case WHP1413_CR4:offsets[i]=0x548/8;break;
        case WHP1413_EFER:offsets[i]=0x4d0/8;break;
        default:return (int32_t)0x80370309u;
        }
    }
    svm1413_page *vmcb=(void *)(uintptr_t)partition->storage;
    unsigned bytes=(unsigned)count*sizeof(*values);
    if(write){
        if(user8(io.values,values,bytes,0))return (int32_t)0x80070057u;
        for(unsigned i=0;i<count;++i){
            uint64_t low=values[i].low,high=values[i].high;
            if(names[i]==WHP1413_CS){
                if(low||(high!=UINT64_C(0xa09b0008ffffffff)&&high!=UINT64_C(0x009b00000000ffff)))
                    return (int32_t)0x80070057u;
            }else if(high||
                     (names[i]==WHP1413_CR0&&low!=0x1c&&low!=0x8001001d)||
                     (names[i]==WHP1413_CR3&&(low>=WHP1413_GPA_BYTES||(low&4095)))||
                     (names[i]==WHP1413_CR4&&low!=0&&low!=0x20)||
                     (names[i]==WHP1413_EFER&&low!=0&&low!=0x500))
                return (int32_t)0x80070057u;
        }
        for(unsigned i=0;i<count;++i){
            if(names[i]==WHP1413_CS){
                uint64_t high=values[i].high;
                unsigned attributes=(unsigned)(high>>48);
                vmcb->qwords[0x418/8]=values[i].low;
                vmcb->dwords[0x414/4]=(uint32_t)high;
                vmcb->words[0x410/2]=(uint16_t)(high>>32);
                vmcb->words[0x412/2]=(attributes&0xff)|((attributes>>4)&0xf00);
            }else
                vmcb->qwords[offsets[i]]=values[i].low|(names[i]==WHP1413_EFER?SVM1413_SVME:0);
        }
    }else{
        for(unsigned i=0;i<count;++i){
            if(names[i]==WHP1413_CS){
                values[i].low=vmcb->qwords[0x418/8];
                values[i].high=vmcb->dwords[0x414/4]|((uint64_t)vmcb->words[0x410/2]<<32)|
                               ((uint64_t)whp1413_read_segment(vmcb,0x410).attributes<<48);
            }else{
                values[i].low=vmcb->qwords[offsets[i]];
                if(names[i]==WHP1413_EFER)values[i].low&=~(uint64_t)SVM1413_SVME;
            }
        }
        if(user8(io.values,values,bytes,1))return (int32_t)0x80070057u;
    }
    return 0;
}

static int32_t whp1413_run_vcpu(whp1413_partition *partition,uint64_t buffer,uint64_t bytes){
    if(!partition->vcpu_created)return (int32_t)0x80370307u;
    if(bytes<sizeof(whp1413_exit_context)||!user_range8(buffer,sizeof(whp1413_exit_context)))
        return (int32_t)0x80070057u;
    if(svm1413_unavailable())return (int32_t)0x80370303u;
    svm1413_page *vmcb=(void *)(uintptr_t)partition->storage;
    uint64_t rip=vmcb->qwords[SVM1413_RIP_SLOT],rflags=vmcb->qwords[SVM1413_RFLAGS_SLOT];
    uint64_t cr0=vmcb->qwords[0x558/8],cr4=vmcb->qwords[0x548/8],efer=vmcb->qwords[0x4d0/8];
    unsigned attributes=whp1413_read_segment(vmcb,0x410).attributes;
    unsigned long_mode=cr0==0x8001001d&&cr4==0x20&&efer==(SVM1413_SVME|0x500)&&attributes==0xa09b;
    unsigned real_mode=cr0==0x1c&&!cr4&&efer==SVM1413_SVME&&attributes==0x9b;
    if((!long_mode&&(!real_mode||rip>UINT16_MAX))||
       (long_mode&&rip>UINT64_C(0x7fffffffffff)&&rip<UINT64_C(0xffff800000000000))||
       !(rflags&2)||(rflags&~UINT64_C(0x0ed7)))
        return (int32_t)0x80370308u;

    whp1413_exit_context exit={0};
    if(partition->canceled)exit.reason=0x2001;
    else{
        timer_claim142(SVM1413_TIMER_OWNER,1);
        /* Drain a pending timer before entering with external interrupts masked. */
        __asm__ volatile("sti; nop; cli":::"memory");
        svm1413_enter(partition->storage,svm1413_msr(SVM1413_EFER),1);
        timer_claim142(SVM1413_TIMER_OWNER,0);
    }
    partition->runner=0;
    partition->canceled=0;
    if(!exit.reason)switch(vmcb->qwords[0x70/8]){
    case SVM1413_HLT:exit.reason=8;break;
    case SVM1413_NESTED_FAULT:{
        uint64_t info=vmcb->qwords[0x78/8];
        exit.reason=1;
        exit.memory_access=((info&16)?2u:(info&2)?1u:0u)|((info&1)?0u:4u);
        exit.gpa=vmcb->qwords[0x80/8];
        break;
    }
    case SVM1413_IO_EXIT:{
        uint64_t info=vmcb->qwords[0x78/8];
        unsigned width=(info>>4)&7;
        if(width!=1&&width!=2&&width!=4)return (int32_t)0x80370308u;
        uint64_t next=vmcb->qwords[0x80/8];
        uint64_t intercepted_rip=vmcb->qwords[SVM1413_RIP_SLOT];
        if(next>intercepted_rip&&next-intercepted_rip<=15)exit.instruction_length=(uint8_t)(next-intercepted_rip);
        const uint64_t *gprs=(const void *)(uintptr_t)
            (partition->storage+SVM1413_GPRS*SVM1413_PAGE_BYTES);
        exit.reason=2;
        exit.io_port.access=(info&1?0u:1u)|(width<<1)|((info&0x0c)<<2);
        exit.io_port.port=(uint16_t)(info>>16);
        exit.io_port.rax=vmcb->qwords[SVM1413_RAX_SLOT];
        exit.io_port.rcx=gprs[1];
        exit.io_port.rsi=gprs[4];
        exit.io_port.rdi=gprs[5];
        exit.io_port.ds=whp1413_read_segment(vmcb,0x430);
        exit.io_port.es=whp1413_read_segment(vmcb,0x400);
        unsigned decoded=vmcb->bytes[0xd0];
        if(decoded<=15){
            exit.io_port.instruction_count=decoded;
            memcpy(exit.io_port.instruction,vmcb->bytes+0xd1,decoded);
        }
        break;
    }
    case SVM1413_INTR:
        partition->runner=thread_token142(current142);
        return WHP1413_CONTINUE;
    default:return (int32_t)0x80370308u;
    }
    exit.cs_selector=vmcb->words[0x410/2];
    exit.cs_attributes=whp1413_read_segment(vmcb,0x410).attributes;
    if(long_mode)exit.execution_state|=(1u<<2)|(1u<<4);
    exit.cs_limit=vmcb->dwords[0x414/4];
    exit.cs_base=vmcb->qwords[0x418/8];
    exit.rip=vmcb->qwords[SVM1413_RIP_SLOT];
    exit.rflags=vmcb->qwords[SVM1413_RFLAGS_SLOT];
    uint64_t length=vmcb->qwords[0xc8/8]-exit.rip;
    if(!exit.instruction_length&&length<=15)exit.instruction_length=(uint8_t)length;
    return user8(buffer,&exit,sizeof(exit),1)?(int32_t)0x80070057u:0;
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
    if(partition->runner){
        unsigned slot=(unsigned)(partition->runner&255);
        if(!threads142[slot].state||threads142[slot].state==T142_EXITED||
           thread_token142(slot)!=partition->runner){
            partition->runner=0;
            partition->canceled=0;
        }
    }
    if(operation==W8_WHP_CANCEL_VP1413){
        if(code>=partition->processors||buffer||bytes)return invalid_argument;
        if(!partition->vcpu_created)return (int32_t)0x80370307u;
        if(!partition->runner)return (int32_t)0x80370308u;
        partition->canceled=1;
        return 0;
    }
    if(partition->runner&&(operation!=W8_WHP_RUN_VP1413||
                           partition->runner!=thread_token142(current142)))
        return (int32_t)0x80370308u;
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
        if(creating)svm1413_vcpu_reset(partition->storage);
        else memset((void *)(uintptr_t)vmcb,0,SVM1413_PAGE_BYTES);
        partition->vcpu_created=creating;
        return 0;
    }
    case W8_WHP_GET_REGS1413:
    case W8_WHP_SET_REGS1413:
        if(code>=partition->processors)return invalid_argument;
        return whp1413_registers(partition,operation==W8_WHP_SET_REGS1413,buffer,bytes);
    case W8_WHP_RUN_VP1413:
        if(code>=partition->processors)return invalid_argument;
        return whp1413_run_vcpu(partition,buffer,bytes);
    case W8_WHP_MAP_GPA1413:
    case W8_WHP_UNMAP_GPA1413:
        return whp1413_gpa(partition,operation==W8_WHP_MAP_GPA1413,code,buffer,bytes);
    case W8_WHP_DELETE1413:
        if(code||buffer||bytes)return invalid_argument;
        release_whp1413();
        return 0;
    default:return invalid_argument;
    }
}

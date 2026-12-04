#ifndef ENGINE_SVM_PARTITION1413_H
#define ENGINE_SVM_PARTITION1413_H

#include <engine/process.h>

enum {
    SVM1413_EFER = 0xc0000080u,
    SVM1413_VM_CR = 0xc0010114u,
    SVM1413_HSAVE = 0xc0010117u,
    SVM1413_SVME = 1u << 12,
    SVM1413_PAGE_BYTES = 4096
};
enum { SVM1413_VMCB,SVM1413_HOST_STATE,SVM1413_PML4,SVM1413_PDPT,
       SVM1413_PD,SVM1413_PT,SVM1413_GUEST_CODE,SVM1413_IOPM,
       SVM1413_MSRPM=SVM1413_IOPM+3,SVM1413_GPRS=SVM1413_MSRPM+2,
       SVM1413_PAGES=SVM1413_GPRS+1 };

enum { SVM1413_RAX_SLOT=0x5f8/8, SVM1413_RIP_SLOT=0x578/8,
       SVM1413_RFLAGS_SLOT=0x570/8 };

typedef union {
    uint8_t bytes[SVM1413_PAGE_BYTES];
    uint16_t words[2048];
    uint32_t dwords[1024];
    uint64_t qwords[512];
} svm1413_page;

static void svm1413_vcpu_reset(uint64_t base){
    svm1413_page *control=(void *)(uintptr_t)(base+SVM1413_VMCB*SVM1413_PAGE_BYTES);
    memset(control,0,sizeof(*control));
    memset((void *)(uintptr_t)(base+SVM1413_GPRS*SVM1413_PAGE_BYTES),0,SVM1413_PAGE_BYTES);
    control->dwords[0x0c/4]=UINT32_MAX;         /* Intercept every exception. */
    /* External interrupts, HLT, I/O ports and MSRs all exit to the host. */
    control->dwords[0x10/4]=(1u<<28)|(1u<<27)|(1u<<24)|15u;
    control->qwords[0x40/8]=base+SVM1413_IOPM*SVM1413_PAGE_BYTES;
    control->qwords[0x48/8]=base+SVM1413_MSRPM*SVM1413_PAGE_BYTES;
    control->dwords[0x14/4]=1;                /* Intercept VMRUN. */
    control->dwords[0x58/4]=1;                /* Guest ASID. */
    control->bytes[0x5c]=1;                   /* Flush translations at entry. */
    control->qwords[0x90/8]=1;                /* Enable nested paging. */
    control->qwords[0xb0/8]=base+SVM1413_PML4*4096; /* Nested page table root. */
    for(unsigned segment=0;segment<6;++segment){
        unsigned offset=0x400+segment*16;
        control->words[(offset+2)/2]=segment==1?0x9b:0x93;
        control->dwords[(offset+4)/4]=0xffff;
    }
    control->qwords[0x4d0/8]=SVM1413_SVME;
    control->qwords[0x558/8]=0x10;             /* CR0.ET, real mode. */
    control->qwords[0x560/8]=0x400;            /* DR7 reset value. */
    control->qwords[0x568/8]=0xffff0ff0;       /* DR6 reset value. */
    control->qwords[SVM1413_RFLAGS_SLOT]=2;                 /* Reserved-one RFLAGS bit. */
    control->qwords[0x668/8]=UINT64_C(0x0007040600070406); /* Guest PAT. */
}

static void svm1413_cpuid(uint32_t leaf,uint32_t out[4]){
    __asm__ volatile("cpuid":"=a"(out[0]),"=b"(out[1]),"=c"(out[2]),"=d"(out[3])
                     :"a"(leaf),"c"(0));
}

static uint64_t svm1413_msr(uint32_t index){
    uint32_t lo,hi;
    __asm__ volatile("rdmsr":"=a"(lo),"=d"(hi):"c"(index));
    return (uint64_t)hi<<32|lo;
}

static const char *svm1413_unavailable(void){
    uint32_t cpuid[4];
    svm1413_cpuid(0x80000000u,cpuid);
    if(cpuid[0]<0x8000000au)return "AMD SVM CPUID leaves are unavailable.\n";
    svm1413_cpuid(0x80000001u,cpuid);
    if(!(cpuid[2]&(1u<<2)))return "AMD SVM is unavailable.\n";
    svm1413_cpuid(0x8000000au,cpuid);
    if(!(cpuid[3]&1u)||cpuid[1]<2)return "SVM nested paging or guest ASIDs are unavailable.\n";
    if(svm1413_msr(SVM1413_VM_CR)&(1u<<4))return "Firmware has disabled SVM.\n";
    if(svm1413_msr(SVM1413_EFER)&SVM1413_SVME)return "SVM is already in use on this CPU.\n";
    return 0;
}

static void svm1413_partition_reset(uint64_t base){
    memset((void *)(uintptr_t)base,0,SVM1413_PAGES*SVM1413_PAGE_BYTES);
    /* The hardware permissions maps use one bits to request interception. */
    memset((void *)(uintptr_t)(base+SVM1413_IOPM*SVM1413_PAGE_BYTES),0xff,
           (SVM1413_PAGES-SVM1413_IOPM)*SVM1413_PAGE_BYTES);
    for(unsigned i=SVM1413_PML4;i<SVM1413_PT;++i){
        uint64_t *table=(void *)(uintptr_t)(base+i*SVM1413_PAGE_BYTES);
        table[0]=(base+(i+1)*SVM1413_PAGE_BYTES)|0x67;
    }
}

static uint64_t svm1413_partition_alloc(void){
    uint64_t base=pages_alloc_run(SVM1413_PAGES);
    if(base)svm1413_partition_reset(base);
    return base;
}

static void svm1413_partition_free(uint64_t base){
    if(base)for(unsigned i=0;i<SVM1413_PAGES;++i)page_free(base+i*SVM1413_PAGE_BYTES);
}

#endif

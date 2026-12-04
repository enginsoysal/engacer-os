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
       SVM1413_HOST_AUX=SVM1413_GPRS+1,SVM1413_PAGES=SVM1413_HOST_AUX+1 };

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
    control->words[0x02/2]=(1u<<0)|(1u<<3)|(1u<<4); /* Broker owns guest paging mode. */
    control->dwords[0x0c/4]=UINT32_MAX;         /* Intercept every exception. */
    /* External interrupts, HLT, I/O ports and MSRs all exit to the host. */
    control->dwords[0x10/4]=(1u<<29)|(1u<<28)|(1u<<27)|(1u<<24)|15u;
    control->qwords[0x40/8]=base+SVM1413_IOPM*SVM1413_PAGE_BYTES;
    control->qwords[0x48/8]=base+SVM1413_MSRPM*SVM1413_PAGE_BYTES;
    control->dwords[0x14/4]=0xffu|(1u<<9)|(1u<<10)|(1u<<11)|(1u<<12)|(1u<<13);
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
    control->qwords[0x558/8]=0x1c;             /* Real mode, intercept guest floating-point use. */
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

enum {
    SVM1413_INTR = 0x60,
    SVM1413_HLT = 0x78,
    SVM1413_IO_EXIT = 0x7b,
    SVM1413_MSR_EXIT = 0x7c,
    SVM1413_TIMER_OWNER = 8,
    SVM1413_NESTED_FAULT = 0x400
};

typedef struct {
    uint64_t reason,ax,fault_address,bx;
} svm1413_exit;

static void svm1413_set_msr(uint32_t index,uint64_t value){
    __asm__ volatile("wrmsr"::"c"(index),"a"((uint32_t)value),"d"((uint32_t)(value>>32)):"memory");
}

/* VMRUN switches RAX and RSP through the VMCB. Preserve the remaining GPRs
   in the partition's software state and let the compiler save host registers. */
static void svm1413_switch_gprs(uint64_t vmcb,uint64_t registers,unsigned preempt){
    __asm__ volatile(
        "pushq %%rdx\n"
        "pushq %%rax; clgi\n"
        "leaq %c[aux](%%rax),%%rax; vmsave\n"
        "movq (%%rsp),%%rax; vmload\n"
        "testl %%ecx,%%ecx\n"
        "jz 1f\n"
        "sti\n"
        "1:\n"
        "movq 0(%%rdx),%%rbx; movq 8(%%rdx),%%rcx\n"
        "movq 24(%%rdx),%%rbp; movq 32(%%rdx),%%rsi; movq 40(%%rdx),%%rdi\n"
        "movq 48(%%rdx),%%r8; movq 56(%%rdx),%%r9; movq 64(%%rdx),%%r10\n"
        "movq 72(%%rdx),%%r11; movq 80(%%rdx),%%r12; movq 88(%%rdx),%%r13\n"
        "movq 96(%%rdx),%%r14; movq 104(%%rdx),%%r15; movq 16(%%rdx),%%rdx\n"
        "vmrun; cli\n"
        "popq %%rax; vmsave\n"
        "leaq %c[aux](%%rax),%%rax; vmload\n"
        "popq %%rax\n"
        "movq %%rbx,0(%%rax); movq %%rcx,8(%%rax); movq %%rdx,16(%%rax)\n"
        "movq %%rbp,24(%%rax); movq %%rsi,32(%%rax); movq %%rdi,40(%%rax)\n"
        "movq %%r8,48(%%rax); movq %%r9,56(%%rax); movq %%r10,64(%%rax)\n"
        "movq %%r11,72(%%rax); movq %%r12,80(%%rax); movq %%r13,88(%%rax)\n"
        "movq %%r14,96(%%rax); movq %%r15,104(%%rax); stgi\n"
        :"+a"(vmcb),"+d"(registers),"+c"(preempt)
        :[aux]"i"(SVM1413_HOST_AUX*SVM1413_PAGE_BYTES)
        :"rbx","rbp","rsi","rdi","r8","r9","r10","r11","r12","r13","r14","r15","memory","cc");
}

static void svm1413_enter(uint64_t base,uint64_t original_efer,unsigned preempt){
    svm1413_page *control=(void *)(uintptr_t)base;
    if(preempt)control->dwords[0x60/4]|=1u<<24; /* Use host IF for external IRQs. */

    uint64_t flags;
    __asm__ volatile("pushfq; popq %0; cli":"=r"(flags)::"memory");
    uint64_t original_hsave=svm1413_msr(SVM1413_HSAVE);
    svm1413_set_msr(SVM1413_EFER,original_efer|SVM1413_SVME);
    svm1413_set_msr(SVM1413_HSAVE,base+SVM1413_HOST_STATE*4096);
    uint64_t vmcb=base+SVM1413_VMCB*4096;
    svm1413_switch_gprs(vmcb,base+SVM1413_GPRS*SVM1413_PAGE_BYTES,preempt);
    svm1413_set_msr(SVM1413_HSAVE,original_hsave);
    svm1413_set_msr(SVM1413_EFER,original_efer);
    if(flags&(1u<<9))__asm__ volatile("sti":::"memory");

}

#endif

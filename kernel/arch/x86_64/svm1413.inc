/* A bootstrapping test for the native SVM entry and exit path. */
#include <engine/process.h>

enum {
    SVM1413_EFER = 0xc0000080u,
    SVM1413_VM_CR = 0xc0010114u,
    SVM1413_HSAVE = 0xc0010117u,
    SVM1413_SVME = 1u << 12,
    SVM1413_HLT = 0x78,
    SVM1413_NESTED_FAULT = 0x400,
    SVM1413_PAGES = 7
};

typedef union {
    uint8_t bytes[4096];
    uint16_t words[2048];
    uint32_t dwords[1024];
    uint64_t qwords[512];
} svm1413_page;

typedef struct {
    uint64_t reason,ax,fault_address;
} svm1413_exit;

static void svm1413_cpuid(uint32_t leaf,uint32_t out[4]){
    __asm__ volatile("cpuid":"=a"(out[0]),"=b"(out[1]),"=c"(out[2]),"=d"(out[3])
                     :"a"(leaf),"c"(0));
}

static uint64_t svm1413_msr(uint32_t index){
    uint32_t lo,hi;
    __asm__ volatile("rdmsr":"=a"(lo),"=d"(hi):"c"(index));
    return (uint64_t)hi<<32|lo;
}

static void svm1413_set_msr(uint32_t index,uint64_t value){
    __asm__ volatile("wrmsr"::"c"(index),"a"((uint32_t)value),"d"((uint32_t)(value>>32)):"memory");
}

static svm1413_exit svm1413_run(uint64_t base,uint64_t original_efer,
                               const uint8_t *payload,unsigned bytes){
    svm1413_page *pages=(svm1413_page *)(uintptr_t)base;
    enum { vmcb,host_state,pml4,pdpt,pd,pt,guest_code };
    memset(pages,0,SVM1413_PAGES*4096);
    for(unsigned i=pml4;i<pt;++i)
        pages[i].qwords[0]=(base+(i+1)*4096)|0x67;
    pages[pt].qwords[0]=(base+guest_code*4096)|0x25;
    memcpy(pages[guest_code].bytes,payload,bytes);
    svm1413_page *control=pages+vmcb;
    control->dwords[0x0c/4]=UINT32_MAX;         /* Intercept every exception. */
    control->dwords[0x10/4]=(1u<<24)|15u;      /* HLT, INIT, SMI, NMI, INTR. */
    control->dwords[0x14/4]=1;                /* Intercept VMRUN. */
    control->dwords[0x58/4]=1;                /* Guest ASID. */
    control->bytes[0x5c]=1;                   /* Flush translations at entry. */
    control->qwords[0x90/8]=1;                /* Enable nested paging. */
    control->qwords[0xb0/8]=base+pml4*4096;   /* Nested page table root. */
    for(unsigned segment=0;segment<6;++segment){
        unsigned offset=0x400+segment*16;
        control->words[(offset+2)/2]=segment==1?0x9b:0x93;
        control->dwords[(offset+4)/4]=0xffff;
    }
    control->qwords[0x4d0/8]=SVM1413_SVME;
    control->qwords[0x558/8]=0x10;             /* CR0.ET, real mode. */
    control->qwords[0x560/8]=0x400;            /* DR7 reset value. */
    control->qwords[0x568/8]=0xffff0ff0;       /* DR6 reset value. */
    control->qwords[0x570/8]=2;                 /* Reserved-one RFLAGS bit. */
    control->qwords[0x668/8]=UINT64_C(0x0007040600070406); /* Guest PAT. */

    uint64_t flags;
    __asm__ volatile("pushfq; popq %0; cli":"=r"(flags)::"memory");
    uint64_t original_hsave=svm1413_msr(SVM1413_HSAVE);
    svm1413_set_msr(SVM1413_EFER,original_efer|SVM1413_SVME);
    svm1413_set_msr(SVM1413_HSAVE,base+host_state*4096);
    __asm__ volatile("vmrun; stgi"::"a"(base+vmcb*4096):"memory","cc");
    svm1413_set_msr(SVM1413_HSAVE,original_hsave);
    svm1413_set_msr(SVM1413_EFER,original_efer);
    if(flags&(1u<<9))__asm__ volatile("sti":::"memory");

    return (svm1413_exit){control->qwords[0x70/8],control->qwords[0x5f8/8],
                          control->qwords[0x80/8]};
}

static const char *svm1413_selftest(void){
    uint32_t cpuid[4];
    svm1413_cpuid(0x80000000u,cpuid);
    if(cpuid[0]<0x8000000au)return "AMD SVM CPUID leaves are unavailable.\n";
    svm1413_cpuid(0x80000001u,cpuid);
    if(!(cpuid[2]&(1u<<2)))return "AMD SVM is unavailable.\n";
    svm1413_cpuid(0x8000000au,cpuid);
    if(!(cpuid[3]&1u)||cpuid[1]<2)return "SVM nested paging or guest ASIDs are unavailable.\n";
    if(svm1413_msr(SVM1413_VM_CR)&(1u<<4))return "Firmware has disabled SVM.\n";
    uint64_t original_efer=svm1413_msr(SVM1413_EFER);
    if(original_efer&SVM1413_SVME)return "SVM is already in use on this CPU.\n";
    uint64_t base=pages_alloc_run(SVM1413_PAGES);
    if(!base)return "Unable to allocate the guest and control pages.\n";

    /* Trusted real-mode guests: compute a result, then test an unmapped read. */
    static const uint8_t calculate[]={0xb8,0x13,0x14,0x83,0xc0,0x07,0xf4};
    static const uint8_t read_unmapped[]={0xa1,0x00,0x10,0xf4};
    svm1413_exit result=svm1413_run(base,original_efer,calculate,sizeof(calculate));
    svm1413_exit fault=svm1413_run(base,original_efer,read_unmapped,sizeof(read_unmapped));
    for(unsigned i=0;i<SVM1413_PAGES;++i)page_free(base+i*4096);
    serial_text("M1413_SVM_TEST exit=");serial_hex(result.reason);
    serial_text(" result=");serial_hex(result.ax);serial_text("\n");
    serial_text("M1413_SVM_MEMORY_TEST exit=");serial_hex(fault.reason);
    serial_text(" address=");serial_hex(fault.fault_address);serial_text("\n");
    return result.reason==SVM1413_HLT&&result.ax==0x141a&&
           fault.reason==SVM1413_NESTED_FAULT&&fault.fault_address==4096?
        "SVM guest ran, returned the expected result and faulted on unmapped memory.\n":
        "SVM guest returned an unexpected result. See the serial log.\n";
}

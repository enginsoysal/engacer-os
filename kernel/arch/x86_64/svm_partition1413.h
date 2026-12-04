#ifndef ENGINE_SVM_PARTITION1413_H
#define ENGINE_SVM_PARTITION1413_H

#include <engine/process.h>

enum {
    SVM1413_EFER = 0xc0000080u,
    SVM1413_VM_CR = 0xc0010114u,
    SVM1413_HSAVE = 0xc0010117u,
    SVM1413_SVME = 1u << 12,
    SVM1413_PAGE_BYTES = 4096,
    SVM1413_PAGES = 7
};
enum { SVM1413_VMCB,SVM1413_HOST_STATE,SVM1413_PML4,SVM1413_PDPT,
       SVM1413_PD,SVM1413_PT,SVM1413_GUEST_CODE };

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

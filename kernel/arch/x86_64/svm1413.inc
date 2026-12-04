/* A bootstrapping test for the native SVM entry and exit path. */
#include "svm_partition1413.h"

enum {
    SVM1413_HLT = 0x78,
    SVM1413_NESTED_FAULT = 0x400
};

typedef struct {
    uint64_t reason,ax,fault_address;
} svm1413_exit;

static void svm1413_set_msr(uint32_t index,uint64_t value){
    __asm__ volatile("wrmsr"::"c"(index),"a"((uint32_t)value),"d"((uint32_t)(value>>32)):"memory");
}

static svm1413_exit svm1413_run(uint64_t base,uint64_t original_efer,
                               const uint8_t *payload,unsigned bytes){
    svm1413_page *pages=(svm1413_page *)(uintptr_t)base;
    svm1413_partition_reset(base);
    pages[SVM1413_PT].qwords[0]=(base+SVM1413_GUEST_CODE*4096)|0x25;
    memcpy(pages[SVM1413_GUEST_CODE].bytes,payload,bytes);
    svm1413_page *control=pages+SVM1413_VMCB;
    svm1413_vcpu_reset(base);

    uint64_t flags;
    __asm__ volatile("pushfq; popq %0; cli":"=r"(flags)::"memory");
    uint64_t original_hsave=svm1413_msr(SVM1413_HSAVE);
    svm1413_set_msr(SVM1413_EFER,original_efer|SVM1413_SVME);
    svm1413_set_msr(SVM1413_HSAVE,base+SVM1413_HOST_STATE*4096);
    __asm__ volatile("vmrun; stgi"::"a"(base+SVM1413_VMCB*4096):"memory","cc");
    svm1413_set_msr(SVM1413_HSAVE,original_hsave);
    svm1413_set_msr(SVM1413_EFER,original_efer);
    if(flags&(1u<<9))__asm__ volatile("sti":::"memory");

    return (svm1413_exit){control->qwords[0x70/8],control->qwords[SVM1413_RAX_SLOT],
                          control->qwords[0x80/8]};
}

static const char *svm1413_selftest(void){
    const char *unavailable=svm1413_unavailable();
    if(unavailable)return unavailable;
    uint64_t original_efer=svm1413_msr(SVM1413_EFER);
    uint64_t base=svm1413_partition_alloc();
    if(!base)return "Unable to allocate the guest and control pages.\n";

    /* Trusted real-mode guests: compute a result, then test an unmapped read. */
    static const uint8_t calculate[]={0xb8,0x13,0x14,0x83,0xc0,0x07,0xf4};
    static const uint8_t read_unmapped[]={0xa1,0x00,0x10,0xf4};
    svm1413_exit result=svm1413_run(base,original_efer,calculate,sizeof(calculate));
    svm1413_exit fault=svm1413_run(base,original_efer,read_unmapped,sizeof(read_unmapped));
    svm1413_partition_free(base);
    serial_text("M1413_SVM_TEST exit=");serial_hex(result.reason);
    serial_text(" result=");serial_hex(result.ax);serial_text("\n");
    serial_text("M1413_SVM_MEMORY_TEST exit=");serial_hex(fault.reason);
    serial_text(" address=");serial_hex(fault.fault_address);serial_text("\n");
    return result.reason==SVM1413_HLT&&result.ax==0x141a&&
           fault.reason==SVM1413_NESTED_FAULT&&fault.fault_address==4096?
        "SVM guest ran, returned the expected result and faulted on unmapped memory.\n":
        "SVM guest returned an unexpected result. See the serial log.\n";
}

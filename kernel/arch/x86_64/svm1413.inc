/* A bootstrapping test for the native SVM entry and exit path. */
#include "svm_partition1413.h"

static svm1413_exit svm1413_run(uint64_t base,uint64_t original_efer,
                               const uint8_t *payload,unsigned bytes,unsigned preempt){
    svm1413_page *pages=(svm1413_page *)(uintptr_t)base;
    svm1413_partition_reset(base);
    pages[SVM1413_PT].qwords[0]=(base+SVM1413_GUEST_CODE*4096)|0x25;
    memcpy(pages[SVM1413_GUEST_CODE].bytes,payload,bytes);
    svm1413_page *control=pages+SVM1413_VMCB;
    svm1413_vcpu_reset(base);
    svm1413_enter(base,original_efer,preempt);
    return (svm1413_exit){control->qwords[0x70/8],control->qwords[SVM1413_RAX_SLOT],
                          control->qwords[0x80/8],pages[SVM1413_GPRS].qwords[0]};
}

#ifndef ENGINE_SETUP_MEDIA75
extern void timer_claim142(unsigned,unsigned);

static const char *svm1413_preemption_selftest(void){
    const char *unavailable=svm1413_unavailable();
    if(unavailable)return unavailable;
    uint64_t base=svm1413_partition_alloc();
    if(!base)return "Unable to allocate the guest and control pages.\n";

    /* mov eax, 100000000; dec eax; jnz backwards; hlt if the IRQ never arrives. */
    static const uint8_t countdown[]={0x66,0xb8,0x00,0xe1,0xf5,0x05,0x66,0x48,0x75,0xfc,0xf4};
    timer_claim142(SVM1413_TIMER_OWNER,1);
    svm1413_exit exit=svm1413_run(base,svm1413_msr(SVM1413_EFER),countdown,sizeof(countdown),1);
    timer_claim142(SVM1413_TIMER_OWNER,0);
    svm1413_partition_free(base);
    serial_text("M1413_SVM_IRQ_TEST exit=");serial_hex(exit.reason);
    serial_text(" remaining=");serial_hex(exit.ax);serial_text("\n");
    return exit.reason==SVM1413_INTR&&exit.ax&&exit.ax<100000000?
        "SVM guest returned control on a host interrupt.\n":
        "SVM guest interruption was not verified.\n";
}

#endif

static const char *svm1413_selftest(void){
    const char *unavailable=svm1413_unavailable();
    if(unavailable)return unavailable;
    uint64_t original_efer=svm1413_msr(SVM1413_EFER);
    uint64_t base=svm1413_partition_alloc();
    if(!base)return "Unable to allocate the guest and control pages.\n";

    /* Trusted real-mode guests: compute a result, then test an unmapped read. */
    static const uint8_t calculate[]={0xbb,0x13,0x14,0x83,0xc3,0x07,0x89,0xd8,0xf4};
    static const uint8_t read_unmapped[]={0xa1,0x00,0x10,0xf4};
    svm1413_exit result=svm1413_run(base,original_efer,calculate,sizeof(calculate),0);
    svm1413_exit fault=svm1413_run(base,original_efer,read_unmapped,sizeof(read_unmapped),0);
    /* IN on the delay port and RDMSR on the timestamp counter must exit. */
    static const uint8_t read_port[]={0xe4,0x80,0xf4};
    static const uint8_t read_msr[]={0x66,0xb9,0x10,0x00,0x00,0x00,0x0f,0x32,0xf4};
    svm1413_exit port=svm1413_run(base,original_efer,read_port,sizeof(read_port),0);
    svm1413_exit msr=svm1413_run(base,original_efer,read_msr,sizeof(read_msr),0);
    svm1413_partition_free(base);
    serial_text("M1413_SVM_DEVICE_TEST port_exit=");serial_hex(port.reason);
    serial_text(" msr_exit=");serial_hex(msr.reason);serial_text("\n");
    serial_text("M1413_SVM_TEST exit=");serial_hex(result.reason);
    serial_text(" result=");serial_hex(result.ax);serial_text(" bx=");serial_hex(result.bx);serial_text("\n");
    serial_text("M1413_SVM_MEMORY_TEST exit=");serial_hex(fault.reason);
    serial_text(" address=");serial_hex(fault.fault_address);serial_text("\n");
    return result.reason==SVM1413_HLT&&result.ax==0x141a&&result.bx==0x141a&&
           fault.reason==SVM1413_NESTED_FAULT&&fault.fault_address==4096&&
           port.reason==SVM1413_IO_EXIT&&msr.reason==SVM1413_MSR_EXIT?
        "SVM guest ran, returned the expected result and faulted on unmapped memory.\n":
        "SVM guest returned an unexpected result. See the serial log.\n";
}

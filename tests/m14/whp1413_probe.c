/* Exercise the Windows Hypervisor Platform partition lifecycle. */
#include <stdint.h>

typedef uint64_t H;
typedef struct { uint64_t low,high; } register_value;
__declspec(dllimport) int32_t WHvCreatePartition(H *);
__declspec(dllimport) int32_t WHvSetPartitionProperty(H,unsigned,const void *,unsigned);
__declspec(dllimport) int32_t WHvSetupPartition(H);
__declspec(dllimport) int32_t WHvDeletePartition(H);
__declspec(dllimport) int32_t WHvCreateVirtualProcessor(H,unsigned,unsigned);
__declspec(dllimport) int32_t WHvDeleteVirtualProcessor(H,unsigned);
__declspec(dllimport) int32_t WHvGetVirtualProcessorRegisters(H,unsigned,const uint32_t *,unsigned,register_value *);
__declspec(dllimport) int32_t WHvSetVirtualProcessorRegisters(H,unsigned,const uint32_t *,unsigned,const register_value *);
__declspec(dllimport) int WriteFile(H,const void *,unsigned,unsigned *,void *);
__declspec(dllimport) H GetStdHandle(unsigned);
__declspec(dllimport) void ExitProcess(unsigned);

void entry(void);
void *volatile relocation1413=&entry;

void entry(void){
    H partition=0,stale=0;
    unsigned count=1,written=0;
    if(WHvCreatePartition(&partition)||!partition)ExitProcess(81);
    if(WHvSetupPartition(partition)!=(int32_t)0x80370304u)ExitProcess(82);
    if(WHvSetPartitionProperty(partition,0x1fff,&count,sizeof(count)))ExitProcess(83);
    int32_t setup=WHvSetupPartition(partition);
    if(setup&&setup!=(int32_t)0x80370303u)ExitProcess(84);
    stale=partition;
    if(WHvDeletePartition(partition)||WHvDeletePartition(stale)!=(int32_t)0x80070006u)ExitProcess(85);
    if(WHvCreatePartition(&partition)||!partition||partition==stale)ExitProcess(86);
    if(WHvSetPartitionProperty(partition,0x1fff,&count,sizeof(count))||
       WHvSetupPartition(partition)!=setup)ExitProcess(87);
    if(WHvCreateVirtualProcessor(stale,0,0)!=(int32_t)0x80070006u)ExitProcess(89);
    if(WHvCreateVirtualProcessor(partition,1,0)!=(int32_t)0x80070057u||
       WHvCreateVirtualProcessor(partition,0,1)!=(int32_t)0x80070057u)ExitProcess(90);
    if(setup){
        if(WHvCreateVirtualProcessor(partition,0,0)!=(int32_t)0x80370304u)ExitProcess(91);
    }else if(WHvDeleteVirtualProcessor(partition,0)!=(int32_t)0x80370307u||
             WHvCreateVirtualProcessor(partition,0,0)||
             WHvCreateVirtualProcessor(partition,0,0)!=(int32_t)0x80370306u||
             WHvDeleteVirtualProcessor(partition,0)||
             WHvCreateVirtualProcessor(partition,0,0))ExitProcess(92);
    if(!setup){
        uint32_t names[]={0,0x10,0x11};
        register_value initial[]={{0x1413,0},{0x200,0},{0x202,0}},observed[3];
        if(WHvSetVirtualProcessorRegisters(partition,0,names,3,initial)||
           WHvGetVirtualProcessorRegisters(partition,0,names,3,observed))ExitProcess(93);
        for(unsigned i=0;i<3;++i)
            if(observed[i].low!=initial[i].low||observed[i].high)ExitProcess(94);
        names[1]=0xffffffffu;
        initial[0].low=0;
        if(WHvSetVirtualProcessorRegisters(partition,0,names,3,initial)!=(int32_t)0x80370309u||
           WHvGetVirtualProcessorRegisters(partition,0,names,1,observed)||observed[0].low!=0x1413)
            ExitProcess(95);
    }
    static const char supported[]="M1413_WHP_VCPU_REGISTERS_PASS\n";
    static const char unsupported[]="M1413_WHP_NO_SVM_PASS\n";
    const char *message=setup?unsupported:supported;
    unsigned size=(setup?sizeof(unsupported):sizeof(supported))-1;
    if(!WriteFile(GetStdHandle((unsigned)-11),message,size,&written,0)||written!=size)ExitProcess(88);
    /* Exit owns the second teardown. */
    ExitProcess(0);
}

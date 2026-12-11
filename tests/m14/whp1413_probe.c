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
__declspec(dllimport) int32_t WHvMapGpaRange(H,void *,uint64_t,uint64_t,unsigned);
__declspec(dllimport) int32_t WHvUnmapGpaRange(H,uint64_t,uint64_t);
__declspec(dllimport) int32_t WHvRunVirtualProcessor(H,unsigned,void *,unsigned);
__declspec(dllimport) int32_t WHvCancelRunVirtualProcessor(H,unsigned,unsigned);
__declspec(dllimport) H CreateThread(void *,uint64_t,unsigned (*)(void *),void *,unsigned,unsigned *);
__declspec(dllimport) unsigned WaitForSingleObject(H,unsigned);
__declspec(dllimport) int GetExitCodeThread(H,unsigned *);
__declspec(dllimport) int CloseHandle(H);
__declspec(dllimport) void Sleep(unsigned);
__declspec(dllimport) void *VirtualAlloc(void *,uint64_t,unsigned,unsigned);
__declspec(dllimport) int VirtualFree(void *,uint64_t,unsigned);
__declspec(dllimport) int VirtualProtect(void *,uint64_t,unsigned,unsigned *);
__declspec(dllimport) int WriteFile(H,const void *,unsigned,unsigned *,void *);
__declspec(dllimport) H GetStdHandle(unsigned);
__declspec(dllimport) void ExitProcess(unsigned);

static unsigned cancel_vcpu(void *parameter){
    H partition=(uintptr_t)parameter;
    for(unsigned attempt=0;attempt<64;++attempt){
        int32_t result=WHvCancelRunVirtualProcessor(partition,0,0);
        if(!result)return 0;
        if(result!=(int32_t)0x80370308u)return 1;
        Sleep(0);
    }
    return 2;
}

#ifdef WHP_LONG_MODE1413
#ifndef WHP_AMD64_ADDEND
#define WHP_AMD64_ADDEND 0x21
#endif
static void io_mismatch(unsigned code,int32_t status,const uint64_t *result){
    const uint64_t words[]={ (uint32_t)status,result[0],result[1],result[4],
                             result[8],result[9],result[10] };
    static const char digits[]="0123456789abcdef";
    char line[sizeof(words)/sizeof(words[0])*17];
    unsigned at=0,written=0;
    for(unsigned i=0;i<sizeof(words)/sizeof(words[0]);++i){
        for(int shift=60;shift>=0;shift-=4)line[at++]=digits[(words[i]>>shift)&15];
        line[at++]=i+1==sizeof(words)/sizeof(words[0])?'\n':' ';
    }
    WriteFile(GetStdHandle((unsigned)-11),line,at,&written,0);
    ExitProcess(code);
}
static void run_long_mode(H partition){
    static const unsigned char instructions[]={
        0x48,0xb8,0x88,0x77,0x66,0x55,0x44,0x33,0x22,0x11,
        0x48,0x83,0xc0,WHP_AMD64_ADDEND,0xf4,
        0x48,0xa1,0x00,0x10,0x20,0x00,0x00,0x00,0x00,0x00,0xf4,
        0x66,0xba,0xf8,0x03,0xb0,0x5a,0xee,0xec,0xf4
    };
    unsigned char *code=VirtualAlloc(0,4096,0x3000,4);
    uint64_t *tables=VirtualAlloc(0,16384,0x3000,4);
    unsigned previous;
    if(!code||!tables)ExitProcess(110);
    for(unsigned i=0;i<sizeof(instructions);++i)code[i]=instructions[i];
    tables[0]=0x2003;
    tables[512]=0x3003;
    tables[1025]=0x4003;
    tables[1536]=1;
    tables[1537]=0x6003;
    if(!VirtualProtect(code,4096,0x20,&previous)||
       WHvMapGpaRange(partition,code,0,4096,5)||
       WHvMapGpaRange(partition,tables,0x1000,16384,3))ExitProcess(111);
    const uint32_t names[]={0x1c,0x1e,0x1f,0x2001,0x13,0x10,0x11};
    register_value initial[]={{0x8001001d,0},{0x1000,0},{0x20,0},{0x500,0},
                              {0,UINT64_C(0xa09b0008ffffffff)},{0x200000,0},{2,0}};
    register_value observed[7];
    if(WHvSetVirtualProcessorRegisters(partition,0,names,7,initial)||
       WHvGetVirtualProcessorRegisters(partition,0,names,7,observed))ExitProcess(112);
    for(unsigned i=0;i<7;++i)
        if(observed[i].low!=initial[i].low||observed[i].high!=initial[i].high)ExitProcess(113);
    uint64_t result[28]={0};
    uint32_t rax=0;
    register_value value;
    if(WHvRunVirtualProcessor(partition,0,result,sizeof(result))||
       result[0]!=8||(result[1]&0xffff)!=0x14||result[4]!=0x20000e||
       WHvGetVirtualProcessorRegisters(partition,0,&rax,1,&value)||
       value.low!=UINT64_C(0x1122334455667788)+WHP_AMD64_ADDEND)ExitProcess(114);
    initial[5].low=0x20000f;
    if(WHvSetVirtualProcessorRegisters(partition,0,names+5,1,initial+5)||
       WHvRunVirtualProcessor(partition,0,result,sizeof(result))||
       result[0]!=1||result[9]!=0x6000)ExitProcess(115);
    initial[5].low=0x20001a;
    if(WHvSetVirtualProcessorRegisters(partition,0,names+5,1,initial+5))ExitProcess(117);
    int32_t io_status=WHvRunVirtualProcessor(partition,0,result,sizeof(result));
    if(io_status||result[0]!=2||result[4]!=0x200020||((result[1]>>16)&15)!=1||
       result[9]!=0x3f8||(result[8]>>32)!=3||(result[10]&255)!=0x5a)
        io_mismatch(117,io_status,result);
    initial[5].low=result[4]+1;
    if(WHvSetVirtualProcessorRegisters(partition,0,names+5,1,initial+5))ExitProcess(118);
    io_status=WHvRunVirtualProcessor(partition,0,result,sizeof(result));
    if(io_status||result[0]!=2||result[4]!=0x200021||((result[1]>>16)&15)!=1||
       result[9]!=0x3f8||(result[8]>>32)!=2)
        io_mismatch(118,io_status,result);
    const uint32_t resume_names[]={0,0x10};
    register_value resume[]={{0x42,0},{result[4]+1,0}};
    if(WHvSetVirtualProcessorRegisters(partition,0,resume_names,2,resume)||
       WHvRunVirtualProcessor(partition,0,result,sizeof(result))||result[0]!=8||
       WHvGetVirtualProcessorRegisters(partition,0,&rax,1,&value)||value.low!=0x42)
        ExitProcess(119);
    if(!VirtualFree(code,0,0x8000)||!VirtualFree(tables,0,0x8000))ExitProcess(116);
}
#endif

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
        names[1]=0x10;
        if(WHvDeleteVirtualProcessor(partition,0)||
           WHvCreateVirtualProcessor(partition,0,0)||
           WHvGetVirtualProcessorRegisters(partition,0,names,3,observed)||
           observed[0].low||observed[1].low||observed[2].low!=2)ExitProcess(99);
    }
    if(!setup){
        volatile unsigned char *pages=VirtualAlloc(0,8192,0x3000,4);
        unsigned previous=0;
        if(!pages)ExitProcess(96);
        pages[0]=0x13;
        pages[4096]=0x14;
        if(WHvMapGpaRange(stale,(void *)pages,0,4096,1)!=(int32_t)0x80070006u||
           WHvMapGpaRange(partition,(void *)pages,0,8192,5)!=(int32_t)0x80070057u||
           WHvMapGpaRange(partition,(void *)pages,0,8192,3)||
           VirtualProtect((void *)pages,4096,2,&previous))ExitProcess(97);
        if(WHvUnmapGpaRange(partition,4096,8192)!=(int32_t)0x80370305u||
           WHvUnmapGpaRange(partition,4096,4096)||
           WHvMapGpaRange(partition,(void *)pages,4096,4096,1)||
           !VirtualFree((void *)pages,0,0x8000)||
           WHvUnmapGpaRange(partition,0,8192)!=(int32_t)0x80370305u||
           WHvUnmapGpaRange(partition,4096,4096)!=(int32_t)0x80370305u)ExitProcess(98);
    }
    if(!setup){
        volatile unsigned char *code=VirtualAlloc(0,4096,0x3000,4);
        static const unsigned char instructions[]={0xb8,0x13,0x14,0x83,0xc0,7,0xf4,
                                                    0xa1,0x00,0x10,0xf4,
             0x66,0xb8,0x00,0xe1,0xf5,0x05,0x66,0x48,0x75,0xfc,0xf4};
        unsigned previous=0;
        uint32_t names[]={0,0x10};
        register_value values[2];
        uint64_t result[28]={0};
        if(!code)ExitProcess(100);
        for(unsigned i=0;i<sizeof(instructions);++i)code[i]=instructions[i];
        if(!VirtualProtect((void *)code,4096,0x20,&previous)||
           WHvMapGpaRange(partition,(void *)code,0,4096,5))ExitProcess(101);
        if(WHvRunVirtualProcessor(partition,0,result,sizeof(result))||
           result[0]!=8||result[4]!=6||
           WHvGetVirtualProcessorRegisters(partition,0,names,2,values)||
           values[0].low!=0x141a||values[1].low!=6)ExitProcess(102);
        values[1].low=7;
        if(WHvSetVirtualProcessorRegisters(partition,0,names+1,1,values+1)||
           WHvRunVirtualProcessor(partition,0,result,sizeof(result))||
           result[0]!=1||result[9]!=4096)ExitProcess(103);
        values[1].low=11;
        if(WHvSetVirtualProcessorRegisters(partition,0,names+1,1,values+1)||
           WHvCancelRunVirtualProcessor(partition,0,1)!=(int32_t)0x80070057u)
            ExitProcess(104);
        H thread=CreateThread(0,0,cancel_vcpu,(void *)(uintptr_t)partition,0,0);
        unsigned exit_code=1;
        if(!thread||WHvRunVirtualProcessor(partition,0,result,sizeof(result))||
           result[0]!=0x2001||result[6]||WaitForSingleObject(thread,5000)||
           !GetExitCodeThread(thread,&exit_code)||exit_code||!CloseHandle(thread))
            ExitProcess(105);
        if(WHvGetVirtualProcessorRegisters(partition,0,names,2,values)||
           !values[0].low||values[0].low>=100000000||!VirtualFree((void *)code,0,0x8000))
            ExitProcess(106);
    }
#ifdef WHP_LONG_MODE1413
    if(!setup)run_long_mode(partition);
    static const char supported[]="M1413_WHP_LONG_MODE_PASS\n";
#else
    static const char supported[]="M1413_WHP_CANCEL_PASS\n";
#endif
    static const char unsupported[]="M1413_WHP_NO_SVM_PASS\n";
    const char *message=setup?unsupported:supported;
    unsigned size=(setup?sizeof(unsupported):sizeof(supported))-1;
    if(!WriteFile(GetStdHandle((unsigned)-11),message,size,&written,0)||written!=size)ExitProcess(88);
    /* Exit owns the second teardown. */
    ExitProcess(0);
}

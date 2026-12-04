/* Exercise the Windows Hypervisor Platform partition lifecycle. */
#include <stdint.h>

typedef uint64_t H;
__declspec(dllimport) int32_t WHvCreatePartition(H *);
__declspec(dllimport) int32_t WHvSetPartitionProperty(H,unsigned,const void *,unsigned);
__declspec(dllimport) int32_t WHvSetupPartition(H);
__declspec(dllimport) int32_t WHvDeletePartition(H);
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
    static const char supported[]="M1413_WHP_PARTITION_PASS\n";
    static const char unsupported[]="M1413_WHP_NO_SVM_PASS\n";
    const char *message=setup?unsupported:supported;
    unsigned size=(setup?sizeof(unsupported):sizeof(supported))-1;
    if(!WriteFile(GetStdHandle((unsigned)-11),message,size,&written,0)||written!=size)ExitProcess(88);
    /* Exit owns the second teardown. */
    ExitProcess(0);
}

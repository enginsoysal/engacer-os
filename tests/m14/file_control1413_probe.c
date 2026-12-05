/* Exercise file controls through kernel32 and a native installation. */
#include <stdint.h>

#ifndef FILE_CONTROL_BYTES
#define FILE_CONTROL_BYTES 100
#endif

typedef uint64_t H;
typedef struct {uint64_t internal,high;uint32_t offset,offset_high;H event;} overlapped;
typedef struct { int64_t offset,length; } file_range;
__declspec(dllimport) H CreateFileW(const uint16_t *,unsigned,unsigned,void *,unsigned,unsigned,H);
__declspec(dllimport) int DeviceIoControl(H,unsigned,void *,unsigned,void *,unsigned,unsigned *,void *);
__declspec(dllimport) int WriteFile(H,const void *,unsigned,unsigned *,void *);
__declspec(dllimport) int CloseHandle(H);
__declspec(dllimport) unsigned GetLastError(void);
__declspec(dllimport) H CreateEventW(void *,int,int,const uint16_t *);
__declspec(dllimport) unsigned WaitForSingleObject(H,unsigned);
__declspec(dllimport) int GetOverlappedResult(H,const overlapped *,unsigned *,int);
__declspec(dllimport) H GetStdHandle(unsigned);
__declspec(dllimport) void ExitProcess(unsigned);

void entry(void);
void *volatile relocation1413=&entry;

void entry(void){
    enum { query_ranges=0x940cf };
    const uint16_t *path=L"C:\\Users\\Owner\\Documents\\FileControl1413.bin";
    static const char data[FILE_CONTROL_BYTES]={1};
    unsigned bytes=0;
    H write=CreateFileW(path,0x40000000,3,0,2,128,0);
    if(write==UINT64_MAX||!WriteFile(write,data,sizeof(data),&bytes,0)||bytes!=sizeof(data))ExitProcess(71);
    file_range query={sizeof(data)-25,40},result={0};
    if(DeviceIoControl(write,query_ranges,&query,sizeof(query),&result,sizeof(result),&bytes,0)||
       bytes||GetLastError()!=5||!CloseHandle(write))ExitProcess(72);
    H read=CreateFileW(path,0x80000000,3,0,3,128,0);
    if(read==UINT64_MAX)ExitProcess(73);
    if(!DeviceIoControl(read,query_ranges,&query,sizeof(query),&result,sizeof(result),&bytes,0)||
       bytes!=sizeof(result)||result.offset!=sizeof(data)-25||result.length!=25)ExitProcess(74);
    if(DeviceIoControl(read,query_ranges,&query,sizeof(query),&result,8,&bytes,0)||
       bytes||GetLastError()!=122)ExitProcess(75);
    uint16_t compression=0xffff;
    if(!DeviceIoControl(read,0x9003c,0,0,&compression,sizeof(compression),&bytes,0)||
       bytes!=sizeof(compression)||compression)ExitProcess(80);
    compression=0xffff;
    if(DeviceIoControl(read,0x9003c,0,0,&compression,1,&bytes,0)||
       bytes||GetLastError()!=122||compression!=0xffff)ExitProcess(81);
    H event=CreateEventW(0,1,0,0);
    overlapped completion={.event=event};
    compression=0xffff;
    if(!event||!DeviceIoControl(read,0x9003c,0,0,&compression,sizeof(compression),0,&completion)||
       compression||WaitForSingleObject(event,0)||
       !GetOverlappedResult(read,&completion,&bytes,1)||bytes!=sizeof(compression))
        ExitProcess(82);
    if(DeviceIoControl(read,0x9003c,0,0,&compression,1,0,&completion)||GetLastError()!=122||
       WaitForSingleObject(event,0)||GetOverlappedResult(read,&completion,&bytes,1)||
       GetLastError()!=122||bytes||!CloseHandle(event))
        ExitProcess(83);
    query.offset=sizeof(data);
    if(!DeviceIoControl(read,query_ranges,&query,sizeof(query),0,0,&bytes,0)||bytes)ExitProcess(76);
    query.offset=INT64_MAX;
    if(DeviceIoControl(read,query_ranges,&query,sizeof(query),&result,sizeof(result),&bytes,0)||
       bytes||GetLastError()!=87)ExitProcess(77);
    if(!CloseHandle(read)||DeviceIoControl(read,query_ranges,&query,sizeof(query),&result,sizeof(result),&bytes,0)||
       bytes||GetLastError()!=6)ExitProcess(78);
    static const char message[]="M1413_FILE_CONTROL_PASS\n";
    if(!WriteFile(GetStdHandle((unsigned)-11),message,sizeof(message)-1,&bytes,0))ExitProcess(79);
    ExitProcess(0);
}

#include <stdint.h>

typedef uint64_t Handle;
typedef struct { uint64_t status, information; } IoStatus;
__declspec(dllimport) Handle CreateFileW(const unsigned short *,unsigned,unsigned,void *,unsigned,unsigned,Handle);
__declspec(dllimport) int CloseHandle(Handle);
__declspec(dllimport) int32_t NtQueryInformationFile(Handle,IoStatus *,unsigned *,unsigned,unsigned);
__declspec(dllimport) Handle GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(Handle,const void *,unsigned,unsigned *,void *);
__declspec(dllimport) __declspec(noreturn) void ExitProcess(unsigned);

static unsigned test(void) {
 const unsigned short *path=L"C:\\Program Files\\7-Zip\\7zFM.exe";
 Handle sync=CreateFileW(path,0x80000000u,1,0,3,128,0);
 if(sync==UINT64_MAX)return 1;
 Handle async=CreateFileW(path,0x80000000u,1,0,3,0x40000080u,0);
 if(async==UINT64_MAX)return 2;
 IoStatus ios={UINT64_MAX,UINT64_MAX};
 unsigned mode=UINT32_MAX;
 if(NtQueryInformationFile(sync,&ios,&mode,4,16)||mode!=0x20||ios.status||ios.information!=4)return 3;
 ios=(IoStatus){UINT64_MAX,UINT64_MAX};
 mode=UINT32_MAX;
 if(NtQueryInformationFile(async,&ios,&mode,4,16)||mode||ios.status||ios.information!=4)return 4;
 ios=(IoStatus){UINT64_MAX,UINT64_MAX};
 mode=UINT32_MAX;
 if((uint32_t)NtQueryInformationFile(async,&ios,&mode,3,16)!=0xc0000004u)return 5;
 if((uint32_t)NtQueryInformationFile(async,&ios,&mode,4,0)!=0xc0000003u)return 6;
 if((uint32_t)NtQueryInformationFile(async,&ios,0,4,16)!=0xc0000005u)return 7;
 if(!CloseHandle(async))return 8;
 if((uint32_t)NtQueryInformationFile(async,&ios,&mode,4,16)!=0xc0000008u)return 9;
 if(mode!=UINT32_MAX||ios.status!=UINT64_MAX||ios.information!=UINT64_MAX)return 10;
 if(!CloseHandle(sync))return 11;
 return 0;
}
void entry(void) {
 unsigned result=test();
 char line[]="FILE_MODE_RESULT=00\n";
 const char *digits="0123456789abcdef";
 line[17]=digits[result>>4];
 line[18]=digits[result&15];
 unsigned written;
 WriteFile(GetStdHandle((unsigned)-11),line,sizeof(line)-1,&written,0);
 ExitProcess(result);
}
void *volatile relocation_anchor=(void*)entry;

#include <stdint.h>
#include <stddef.h>

void *memcpy(void *destination,const void *source,size_t bytes) {
    unsigned char *out=destination;
    const unsigned char *in=source;
    for(size_t i=0;i<bytes;++i)out[i]=in[i];
    return destination;
}
void *memset(void *destination,int value,size_t bytes) {
    unsigned char *out=destination;
    for(size_t i=0;i<bytes;++i)out[i]=(unsigned char)value;
    return destination;
}

__declspec(dllimport) int CreateProcessA(const char*,char*,void*,void*,int,unsigned,void*,const char*,void*,void*);
__declspec(dllimport) unsigned GetLastError(void);
__declspec(dllimport) uint64_t GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(uint64_t,const void*,unsigned,unsigned*,void*);
__declspec(dllimport) void ExitProcess(unsigned);

static const char message[]="M1412_BOOTSTRAP_MSI_REQUEST_SAVED_PASS\n";
static const char *volatile relocated_message=message;

static unsigned request(char *line) {
    uint64_t startup[13]={104}, result[3]={0};
    if(CreateProcessA(0,line,0,0,0,0,0,0,startup,result))return 0;
    return GetLastError();
}
void entry(void) {
#ifdef BOOTSTRAP_LANGUAGE1412
    char local[]="msiexec /i queued.msi /qn /norestart NPP_LANG=french";
#else
    char local[]="msiexec /i queued.msi /qn /norestart INSTALLLEVEL=3";
#endif
    char foreign[]="msiexec /i C:\\Users\\Owner\\Downloads\\foreign.msi /qn";
    if(request(foreign)!=5)ExitProcess(2);
    if(request(local)!=997||request(local)!=997)ExitProcess(3);
    unsigned written=0;
    int success=WriteFile(GetStdHandle((unsigned)-11),relocated_message,sizeof(message)-1,&written,0);
    ExitProcess(success&&written==sizeof(message)-1?0:4);
}

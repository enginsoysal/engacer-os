#include <stdint.h>

typedef uint64_t Handle;
__declspec(dllimport) Handle LoadLibraryA(const char *);
__declspec(dllimport) unsigned GetLastError(void);
__declspec(dllimport) void ExitProcess(unsigned);
__declspec(dllimport) Handle GetStdHandle(int);
__declspec(dllimport) int WriteFile(Handle, const void *, unsigned, unsigned *, void *);

#ifndef TRACE_FRAMEWORK
static const char *volatile paths[] = {
    "Managed.dll",
    "C:\\Program Files\\7-Zip\\Managed.dll",
    "AbsentManagedProbe.dll"
};

void entry(void) {
    if (LoadLibraryA(paths[0]) || GetLastError() != 50) ExitProcess(91);
    if (LoadLibraryA(paths[1]) || GetLastError() != 50) ExitProcess(92);
    if (LoadLibraryA(paths[2]) || GetLastError() != 126) ExitProcess(93);
    static const char result[] = "M1411_OPTIONAL_CLR_PROBE_CONTINUED\n";
    unsigned written;
    if (!WriteFile(GetStdHandle(-11), result, sizeof(result) - 1, &written, 0) ||
        written != sizeof(result) - 1) ExitProcess(94);
    ExitProcess(0);
}
#else
static const char *volatile shim = "mscoree.dll";

#ifdef TRACE_PRIVATE_REGISTRY
__declspec(dllimport) int VirtualProtect(void *,uint64_t,unsigned,unsigned *);
__declspec(dllimport) void SetLastError(unsigned);
typedef unsigned (*FullPath)(const uint16_t *,unsigned,uint16_t *,uint16_t **);
typedef Handle (*FirstFile)(const uint16_t *,void *);
static FullPath original_full_path;
static FirstFile original_find_file;
static void trace_path(const char *api,unsigned prefix,const uint16_t *path,uint64_t result,
                       unsigned error){
    static const char hex[]="0123456789abcdef";
    char line[350];
    unsigned size=0;
    for(;size<prefix;++size)line[size]=api[size];
    for(unsigned i=0;path&&path[i]&&i<260;++i)line[size++]=path[i]<128?(char)path[i]:'?';
    line[size++]=' ';
    for(unsigned i=0;i<16;++i)line[size++]=hex[(result >> ((15-i)*4))&15];
    line[size++]=' ';
    for(unsigned i=0;i<8;++i)line[size++]=hex[(error >> ((7-i)*4))&15];
    line[size++]='\n';
    unsigned written;
    WriteFile(GetStdHandle(-11),line,size,&written,0);
    SetLastError(error);
}
static unsigned traced_full_path(const uint16_t *name,unsigned capacity,uint16_t *out,uint16_t **part){
    unsigned result=original_full_path(name,capacity,out,part);
    unsigned error=GetLastError();
    trace_path("FullPath: ",10, name,result,error);
    if(out&&result&&result<capacity)trace_path("FullPathResult: ",16,out,result,error);
    return result;
}
static Handle traced_find_file(const uint16_t *name,void *out){
    Handle result=original_find_file(name,out);
    trace_path("FindFirstFile: ",15,name,result,GetLastError());
    return result;
}
static void observe_shim_path_calls(Handle module){
    /* The observer checks the original shim SHA-256 before using these IAT RVAs. */
    FullPath *full_path=(FullPath *)(uintptr_t)(module+0x4dcd8);
    FirstFile *find_file=(FirstFile *)(uintptr_t)(module+0x4ddf0);
    unsigned old,ignored;
    if(!VirtualProtect(full_path,8,4,&old))ExitProcess(86);
    original_full_path=*full_path;
    original_find_file=*find_file;
    *full_path=traced_full_path;
    *find_file=traced_find_file;
    if(!VirtualProtect(full_path,8,old,&ignored))ExitProcess(87);
}
__declspec(dllimport) int RegOpenKeyExW(Handle,const uint16_t *,unsigned,unsigned,Handle *);
__declspec(dllimport) int RegQueryValueExW(Handle,const uint16_t *,void *,unsigned *,void *,unsigned *);
__declspec(dllimport) int RegCloseKey(Handle);
static void check_framework_registry(void) {
    const Handle machine = UINT64_C(0xffffffff80000002);
    static const uint16_t *key = (const uint16_t *)L"Software\\Microsoft\\.NETFramework";
    static const uint16_t *name = (const uint16_t *)L"InstallRoot";
    static const uint16_t root[] = L"C:\\Windows\\Microsoft.NET\\Framework64\\";
    Handle opened;
    if (RegOpenKeyExW(machine,key,0,0x101,&opened)) ExitProcess(82);
    unsigned bytes=sizeof(root),type=0;
    uint16_t actual[sizeof(root)/sizeof(root[0])];
    if (RegQueryValueExW(opened,name,0,&type,actual,&bytes) ||
        type!=1 || bytes!=sizeof(root) || RegCloseKey(opened)) ExitProcess(83);
    for (unsigned i=0;i<sizeof(root)/sizeof(root[0]);++i)
        if (actual[i]!=root[i]) ExitProcess(84);
    static const char pass[]="M1411_PRIVATE_FRAMEWORK_INSTALL_ROOT_PASS\n";
    unsigned written;
    if (!WriteFile(GetStdHandle(-11),pass,sizeof(pass)-1,&written,0)) ExitProcess(85);
}
#endif

void entry(void) {
#ifdef TRACE_FRAMEWORK_ENVIRONMENT
    __declspec(dllimport) int SetEnvironmentVariableW(const uint16_t *,const uint16_t *);
    if (!SetEnvironmentVariableW((const uint16_t *)L"COMPlus_InstallRoot",
           (const uint16_t *)L"C:\\Windows\\Microsoft.NET\\Framework64\\") ||
        !SetEnvironmentVariableW((const uint16_t *)L"COMPlus_Version",
           (const uint16_t *)L"v4.0.30319")) ExitProcess(89);
#endif
    Handle module = LoadLibraryA(shim);
    if (!module) ExitProcess(GetLastError());
#ifdef TRACE_HOSTING
    __declspec(dllimport) void *GetProcAddress(Handle,const char *);
    __declspec(dllimport) Handle CreateFileW(const uint16_t *,unsigned,unsigned,void *,
                                             unsigned,unsigned,Handle);
    __declspec(dllimport) int ReadFile(Handle,void *,unsigned,unsigned *,void *);
    __declspec(dllimport) int CloseHandle(Handle);
    typedef struct {uint32_t a;uint16_t b,c;uint8_t d[8];} Guid;
    typedef unsigned (*Create)(const Guid *,const Guid *,void **);
    static const Guid clsid = {0x9280188d,0x0e8e,0x4867,{0xb3,0x0c,0x7f,0xa8,0x38,0x84,0xe8,0xde}};
    static const Guid iid = {0xd332db9e,0xb9b3,0x4125,{0x82,0x07,0xa1,0x48,0x84,0xf5,0x32,0x16}};
    Create create = (Create)GetProcAddress(module,"CLRCreateInstance");
    if (!create) ExitProcess(92);
    Handle source = CreateFileW((const uint16_t *)L"C:\\Windows\\Microsoft.NET\\Framework64\\v4.0.30319\\mscoreei.dll",
                                0x80000000u,1,0,3,0,0);
    unsigned char magic[2];
    unsigned read;
    if (source == UINT64_MAX || !ReadFile(source,magic,2,&read,0) ||
        read != 2 || magic[0] != 'M' || magic[1] != 'Z' || !CloseHandle(source))
        ExitProcess(95);
    static const char private_path[] = "M1411_FRAMEWORK_PATH_READ_PASS\n";
    static const char begin[] = "M1411_CLR_CREATE_INSTANCE_ENTER\n";
    unsigned written;
    if (!WriteFile(GetStdHandle(-11),private_path,sizeof(private_path)-1,&written,0)) ExitProcess(96);
    if (!WriteFile(GetStdHandle(-11),begin,sizeof(begin)-1,&written,0)) ExitProcess(93);
    #ifdef TRACE_PRIVATE_REGISTRY
    check_framework_registry();
    observe_shim_path_calls(module);
    #endif
    void *meta_host = 0;
    unsigned result = create(&clsid,&iid,&meta_host);
    char report[] = "M1411_CLR_CREATE_INSTANCE_HRESULT=00000000\n";
    static const char hex[] = "0123456789abcdef";
    for (unsigned i=0;i<8;++i)
        report[sizeof(report)-3-i]=hex[(result>>(i*4))&15];
    if (!WriteFile(GetStdHandle(-11),report,sizeof(report)-1,&written,0)) ExitProcess(94);
    if (!(result&0x80000000u) && meta_host) {
        typedef unsigned (*Release)(void *);
        void **vtable = *(void ***)meta_host;
        ((Release)vtable[2])(meta_host);
    }
    ExitProcess(result);
#else
    ExitProcess(0);
#endif
}
#endif

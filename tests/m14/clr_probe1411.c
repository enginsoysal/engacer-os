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
#ifdef TRACE_SYSTEM_SHIM
static const char *volatile shim = "C:\\Windows\\System32\\mscoree.dll";
#else
static const char *volatile shim = "mscoree.dll";
#endif

#ifdef TRACE_HOSTING
typedef struct {uint32_t a;uint16_t b,c;uint8_t d[8];} Guid;
typedef unsigned (*Release)(void *);
static void report_hresult(char *report,unsigned length,unsigned result) {
    static const char hex[]="0123456789abcdef";
    for (unsigned i=0;i<8;++i) report[length-2-i]=hex[(result>>(i*4))&15];
    unsigned written;
    if (!WriteFile(GetStdHandle(-11),report,length,&written,0)) ExitProcess(94);
}
#ifdef TRACE_RUNTIME_START
typedef struct {
    unsigned code,flags;
    uint64_t next,address;
    unsigned count,pad;
    uint64_t arguments[15];
} RuntimeException;
typedef struct {const RuntimeException *record;const void *context;} RuntimeExceptionPointers;
__declspec(dllimport) void *AddVectoredExceptionHandler(unsigned,int (*)(RuntimeExceptionPointers *));
__declspec(dllimport) unsigned RemoveVectoredExceptionHandler(void *);
__declspec(dllimport) Handle GetModuleHandleW(const uint16_t *);
__declspec(dllimport) void *GetProcAddress(Handle,const char *);
static uint64_t observed_clr_base;
#ifdef TRACE_PRIVATE_REGISTRY
static void observe_clr_file_calls(uint64_t module);
static void trace_path(const char *,unsigned,const uint16_t *,uint64_t,unsigned);
#endif
__declspec(dllimport) Handle GetCurrentProcess(void);
__declspec(dllimport) int ReadProcessMemory(Handle,const void *,void *,uint64_t,uint64_t *);
static int read_throw_data(uint64_t address,void *out,uint64_t size){
    uint64_t read=0;
    return ReadProcessMemory(GetCurrentProcess(),(const void *)(uintptr_t)address,out,size,&read)
        && read==size;
}
#ifdef TRACE_MANAGED_METHOD
__declspec(dllimport) unsigned GetModuleFileNameW(Handle,uint16_t *,unsigned);
static unsigned execute_managed_method(void *host,void **vtable) {
    typedef unsigned (*Execute)(void *,const uint16_t *,const uint16_t *,const uint16_t *,
                                const uint16_t *,unsigned *);
    uint16_t assembly[260];
    unsigned length=GetModuleFileNameW(0,assembly,260);
    if(!length||length>=260) return 104;
    unsigned directory=length;
    while(directory&&assembly[directory-1]!=u'\\'&&assembly[directory-1]!=u'/')--directory;
    static const uint16_t leaf[]=u"Managed.dll";
    if(!directory||directory+sizeof(leaf)/sizeof(leaf[0])>260)return 104;
    for(unsigned i=0;i<sizeof(leaf)/sizeof(leaf[0]);++i)assembly[directory+i]=leaf[i];
#ifdef TRACE_PRIVATE_REGISTRY
    length=directory+sizeof(leaf)/sizeof(leaf[0])-1;
    trace_path("CLR Managed assembly: ",22,assembly,length,0);
#endif
    unsigned value=0;
    unsigned status=((Execute)vtable[11])(host,assembly,u"Program",u"Compute",u"Engacer",&value);
    char report[]="M1411_MANAGED_METHOD_HRESULT=00000000\n";
    report_hresult(report,sizeof(report)-1,status);
    if(status) return status;
    if(value!=107) return 105;
    static const char pass[]="M1411_MANAGED_METHOD_PASS\n";
    unsigned written;
    if(!WriteFile(GetStdHandle(-11),pass,sizeof(pass)-1,&written,0)||
       written!=sizeof(pass)-1) return 106;
    return 0;
}
#endif
static int probe_exception_filter(RuntimeExceptionPointers *pointers){
    (void)pointers;
    return 0;
}
static int observe_runtime_exception(RuntimeExceptionPointers *pointers) {
    const RuntimeException *record=pointers->record;
    if(record->code==0xc0000005u && record->count>=2) {
        char report[]="M1411_AV PC=0000000000000000 OP=0000000000000000 ADDR=0000000000000000 CLR=0000000000000000\n";
        const uint64_t values[]={record->address,record->arguments[0],record->arguments[1],observed_clr_base};
        static const unsigned offsets[]={12,32,54,75};
        static const char hex[]="0123456789abcdef";
        for(unsigned field=0;field<4;++field)
            for(unsigned i=0;i<16;++i)
                report[offsets[field]+15-i]=hex[(values[field]>>(i*4))&15];
        unsigned written;
        WriteFile(GetStdHandle(-11),report,sizeof(report)-1,&written,0);
        return 0;
    }
    if(record->code!=0xe06d7363u) return 0;
    if(record->count==4&&record->arguments[3]==observed_clr_base){
        uint64_t object=0;
        uint32_t data[6];
        if(read_throw_data(record->arguments[1],&object,sizeof(object))&&object&&
           read_throw_data(object,data,sizeof(data))){
            char status[]="M1411_CPP_OBJECT_WORD4=00000000\n";
            report_hresult(status,sizeof(status)-1,data[4]);
            if(record->arguments[2]-observed_clr_base==0x908a68){
                /* EEFileLoadException::GetHR in the recorded CLR image. */
                uint32_t hresult;
                if(read_throw_data(object+0x40,&hresult,sizeof(hresult))){
                    char file_status[]="M1411_FILE_LOAD_HRESULT=00000000\n";
                    report_hresult(file_status,sizeof(file_status)-1,hresult);
                }
            }
        }
    }
    char report[]="M1411_CPP_THROW_PC=0000000000000000 IMAGE=0000000000000000\n";
    static const char hex[]="0123456789abcdef";
    for(unsigned i=0;i<16;++i) {
        report[34-i]=hex[(record->address>>(i*4))&15];
        if(record->count==4) report[57-i]=hex[(record->arguments[3]>>(i*4))&15];
    }
    unsigned written;
    WriteFile(GetStdHandle(-11),report,sizeof(report)-1,&written,0);
    return 0;
}
static unsigned start_runtime(void *meta_host) {
    static const Guid iid_info={0xbd39d1d2,0xba2f,0x486a,{0x89,0xb0,0xb4,0xb0,0xcb,0x46,0x68,0x91}};
    static const Guid clsid_host={0x90f1a06e,0x7712,0x4762,{0x86,0xb5,0x7a,0x5e,0xba,0x6b,0xdb,0x02}};
    static const Guid iid_host={0x90f1a06c,0x7712,0x4762,{0x86,0xb5,0x7a,0x5e,0xba,0x6b,0xdb,0x02}};
    typedef unsigned (*GetRuntime)(void *,const uint16_t *,const Guid *,void **);
    typedef unsigned (*GetInterface)(void *,const Guid *,const Guid *,void **);
    typedef unsigned (*Start)(void *);
    void **vtable=*(void ***)meta_host;
    void *info=0,*host=0;
    static const char get_runtime[]="M1411_GET_RUNTIME_ENTER\n";
    static const char get_interface[]="M1411_GET_INTERFACE_ENTER\n";
    static const char start[]="M1411_RUNTIME_START_ENTER\n";
    unsigned written;
    WriteFile(GetStdHandle(-11),get_runtime,sizeof(get_runtime)-1,&written,0);
    void *observer=AddVectoredExceptionHandler(1,observe_runtime_exception);
    if(!observer) return 99;
    unsigned result=((GetRuntime)vtable[3])(meta_host,u"v4.0.30319",&iid_info,&info);
    if(!RemoveVectoredExceptionHandler(observer)) return 100;
    char runtime_report[]="M1411_GET_RUNTIME_HRESULT=00000000\n";
    report_hresult(runtime_report,sizeof(runtime_report)-1,result);
    if (result&0x80000000u) return result;
    if (!info) return 97;
    vtable=*(void ***)info;
    WriteFile(GetStdHandle(-11),get_interface,sizeof(get_interface)-1,&written,0);
    result=((GetInterface)vtable[9])(info,&clsid_host,&iid_host,&host);
    char interface_report[]="M1411_GET_INTERFACE_HRESULT=00000000\n";
    report_hresult(interface_report,sizeof(interface_report)-1,result);
    ((Release)vtable[2])(info);
    if (result&0x80000000u) return result;
    if (!host) return 98;
    vtable=*(void ***)host;
    observed_clr_base=(uint64_t)(uintptr_t)GetModuleHandleW(u"clr.dll");
#ifdef TRACE_PRIVATE_REGISTRY
    if(observed_clr_base) observe_clr_file_calls(observed_clr_base);
#endif
    Handle shim=GetModuleHandleW(u"mscoree.dll");
    static const char ordinal_found[]="M1411_SHIM_ORDINAL_24_PRESENT\n";
    static const char ordinal_missing[]="M1411_SHIM_ORDINAL_24_MISSING\n";
    typedef unsigned (*ShimQuery)(const Guid *,void **);
    ShimQuery shim_query=shim?(ShimQuery)GetProcAddress(shim,(const char *)(uintptr_t)24):0;
    if(shim_query)
        WriteFile(GetStdHandle(-11),ordinal_found,sizeof(ordinal_found)-1,&written,0);
    else
        WriteFile(GetStdHandle(-11),ordinal_missing,sizeof(ordinal_missing)-1,&written,0);
    observer=AddVectoredExceptionHandler(1,observe_runtime_exception);
    if(!observer) return 99;
    WriteFile(GetStdHandle(-11),start,sizeof(start)-1,&written,0);
    result=((Start)vtable[3])(host);
    char start_report[]="M1411_RUNTIME_START_HRESULT=00000000\n";
    report_hresult(start_report,sizeof(start_report)-1,result);
#ifdef TRACE_MANAGED_METHOD
    if(!result) result=execute_managed_method(host,vtable);
#endif
    if(!RemoveVectoredExceptionHandler(observer)) return 100;
    if(shim_query){
        static const Guid iid_filter={0xf4d25df3,0xe9b3,0x439c,{0x8b,0x2b,0xc8,0x14,0xe3,0x6f,0x94,0x04}};
        void *filter=0;
        unsigned status=shim_query(&iid_filter,&filter);
        char query_report[]="M1411_SHIM_ORDINAL_24_HRESULT=00000000\n";
        report_hresult(query_report,sizeof(query_report)-1,status);
        if(!(status&0x80000000u)&&filter){
            typedef unsigned (*RegisterFilter)(void *,int (*)(RuntimeExceptionPointers *),int);
            void **filter_methods=*(void ***)filter;
            unsigned registered=((RegisterFilter)filter_methods[3])(filter,probe_exception_filter,1);
            char register_report[]="M1411_SHIM_EXCEPTION_FILTER_RESULT=00000000\n";
            report_hresult(register_report,sizeof(register_report)-1,registered);
            ((Release)filter_methods[2])(filter);
        }
    }
    ((Release)vtable[2])(host);
    return result;
}
#endif
#endif

#ifdef TRACE_PRIVATE_REGISTRY
__declspec(dllimport) int VirtualProtect(void *,uint64_t,unsigned,unsigned *);
__declspec(dllimport) void SetLastError(unsigned);
typedef unsigned (*FullPath)(const uint16_t *,unsigned,uint16_t *,uint16_t **);
typedef Handle (*FirstFile)(const uint16_t *,void *);
#ifdef TRACE_RUNTIME_START
typedef unsigned (*ModuleFileName)(Handle,uint16_t *,unsigned);
#endif
static FullPath original_full_path;
static FirstFile original_find_file;
#ifdef TRACE_RUNTIME_START
static ModuleFileName original_module_filename;
#endif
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
#ifdef TRACE_RUNTIME_START
typedef Handle (*OpenClrFile)(const uint16_t *,unsigned,unsigned,void *,unsigned,unsigned,Handle);
typedef Handle (*CreateClrMapping)(Handle,void *,unsigned,unsigned,unsigned,const uint16_t *);
typedef void *(*MapClrView)(Handle,unsigned,unsigned,unsigned,uint64_t);
typedef unsigned (*ClrFileAttributes)(const uint16_t *);
typedef int (*ClrFileAttributesEx)(const uint16_t *,unsigned,void *);
static ClrFileAttributes original_clr_attributes;
static ClrFileAttributesEx original_clr_attributes_ex;
static OpenClrFile original_clr_open;
static CreateClrMapping original_clr_mapping;
static MapClrView original_clr_view;
static unsigned clr_file_calls;
typedef int (*ClrMkdir)(const uint16_t *,void *);
typedef int (*ClrMove)(const uint16_t *,const uint16_t *);
typedef int (*ClrMoveEx)(const uint16_t *,const uint16_t *,unsigned);
static ClrMkdir original_clr_mkdir;
static ClrMove original_clr_move;
static ClrMoveEx original_clr_move_ex;
static unsigned clr_directory_calls;
static int traced_clr_mkdir(const uint16_t *path,void *security){
    int result=original_clr_mkdir(path,security);
    if(__atomic_fetch_add(&clr_directory_calls,1,__ATOMIC_RELAXED)<16)
        trace_path("CLR CreateDirectory: ",21,path,result,GetLastError());
    return result;
}
static void trace_clr_move(const uint16_t *from,const uint16_t *to,unsigned flags,int result){
    unsigned error=GetLastError();
    if(__atomic_fetch_add(&clr_directory_calls,1,__ATOMIC_RELAXED)<16){
        trace_path("CLR Move source: ",17,from,result,error);
        trace_path("CLR Move target: ",17,to,flags,error);
    }
}
static int traced_clr_move(const uint16_t *from,const uint16_t *to){
    int result=original_clr_move(from,to);
    trace_clr_move(from,to,0,result);
    return result;
}
static int traced_clr_move_ex(const uint16_t *from,const uint16_t *to,unsigned flags){
    int result=original_clr_move_ex(from,to,flags);
    trace_clr_move(from,to,flags,result);
    return result;
}
typedef int (*ClrCryptAcquire)(Handle *,const void *,const void *,unsigned,unsigned);
typedef int (*ClrCryptCreateHash)(Handle,unsigned,Handle,unsigned,Handle *);
typedef int (*ClrCryptGetHash)(Handle,unsigned,void *,unsigned *,unsigned);
typedef int (*ClrCryptRandom)(Handle,unsigned,void *);
static ClrCryptAcquire original_crypt_acquire_a,original_crypt_acquire_w;
static ClrCryptCreateHash original_crypt_create_hash;
static ClrCryptGetHash original_crypt_get_hash;
static ClrCryptRandom original_crypt_random;
static unsigned clr_crypto_calls;
static int trace_clr_crypto(const char *api,unsigned length,uint64_t arguments,int result){
    unsigned error=GetLastError();
    if(__atomic_fetch_add(&clr_crypto_calls,1,__ATOMIC_RELAXED)<18)
        trace_path(api,length,0,arguments,result?0:error);
    SetLastError(error);
    return result;
}
static int traced_crypt_acquire_a(Handle *out,const void *container,const void *provider,
                                  unsigned type,unsigned flags){
    int result=original_crypt_acquire_a(out,container,provider,type,flags);
    return trace_clr_crypto("CLR CryptoAcquireA: ",20,((uint64_t)type<<32)|flags,result);
}
static int traced_crypt_acquire_w(Handle *out,const void *container,const void *provider,
                                  unsigned type,unsigned flags){
    int result=original_crypt_acquire_w(out,container,provider,type,flags);
    return trace_clr_crypto("CLR CryptoAcquireW: ",20,((uint64_t)type<<32)|flags,result);
}
static int traced_crypt_create_hash(Handle provider,unsigned algorithm,Handle key,unsigned flags,Handle *out){
    int result=original_crypt_create_hash(provider,algorithm,key,flags,out);
    return trace_clr_crypto("CLR CryptoCreateHash: ",22,((uint64_t)algorithm<<32)|flags,result);
}
static int traced_crypt_get_hash(Handle hash,unsigned param,void *out,unsigned *bytes,unsigned flags){
    int result=original_crypt_get_hash(hash,param,out,bytes,flags);
    return trace_clr_crypto("CLR CryptoGetHash: ",19,((uint64_t)param<<32)|flags,result);
}
static int traced_crypt_random(Handle provider,unsigned bytes,void *out){
    int result=original_crypt_random(provider,bytes,out);
    return trace_clr_crypto("CLR CryptoRandom: ",18,bytes,result);
}
static int trace_clr_file(void){
    return __atomic_fetch_add(&clr_file_calls,1,__ATOMIC_RELAXED)<24;
}
static Handle traced_clr_open(const uint16_t *path,unsigned access,unsigned share,void *security,
                              unsigned disposition,unsigned flags,Handle template){
    Handle result=original_clr_open(path,access,share,security,disposition,flags,template);
    unsigned error=GetLastError();
    if(trace_clr_file()){
        trace_path("CLR CreateFile: ",16,path,result,error);
        if(result==(Handle)-1&&error==50){
            trace_path("CLR Open access/share: ",23,0,((uint64_t)access<<32)|share,error);
            trace_path("CLR Open mode/flags: ",21,0,((uint64_t)disposition<<32)|flags,error);
            trace_path("CLR Open security/template: ",28,0,((uint64_t)(security!=0)<<32)|(template!=0),error);
        }
    }
    return result;
}
static Handle traced_clr_mapping(Handle file,void *security,unsigned protection,unsigned high,
                                 unsigned low,const uint16_t *name){
    Handle result=original_clr_mapping(file,security,protection,high,low,name);
    unsigned error=GetLastError();
    if(trace_clr_file()){
        trace_path("CLR Mapping flags: ",19,name,protection,error);
        trace_path("CLR Mapping file: ",18,0,file,error);
        trace_path("CLR Mapping result: ",20,0,result,error);
        trace_path("CLR Mapping bytes: ",19,0,((uint64_t)high<<32)|low,error);
        if(security){
            uint64_t layout[3];
            if(read_throw_data((uint64_t)(uintptr_t)security,layout,sizeof(layout))){
                trace_path("CLR Mapping security: ",22,0,layout[1],(unsigned)layout[0]);
                trace_path("CLR Mapping inherit: ",21,0,(unsigned)layout[2],error);
            }
        }
        SetLastError(error);
    }
    return result;
}
static void *traced_clr_view(Handle mapping,unsigned access,unsigned high,unsigned low,uint64_t bytes){
    void *result=original_clr_view(mapping,access,high,low,bytes);
    unsigned error=GetLastError();
    if(trace_clr_file()) trace_path("CLR View access: ",17,0,access,error);
    return result;
}
static unsigned traced_clr_attributes(const uint16_t *path){
    unsigned result=original_clr_attributes(path);
    unsigned error=GetLastError();
    if(trace_clr_file()) trace_path("CLR Attributes: ",16,path,result,error);
    return result;
}
static int traced_clr_attributes_ex(const uint16_t *path,unsigned level,void *data){
    int result=original_clr_attributes_ex(path,level,data);
    unsigned error=GetLastError();
    if(trace_clr_file()) trace_path("CLR AttributesEx: ",18,path,result,error);
    return result;
}
static void observe_clr_file_calls(uint64_t module){
    /* The runner checks the CLR image SHA-256 before using these IAT slots. */
    MapClrView *view=(MapClrView *)(uintptr_t)(module+0x7415c0);
    CreateClrMapping *mapping=(CreateClrMapping *)(uintptr_t)(module+0x741960);
    OpenClrFile *open=(OpenClrFile *)(uintptr_t)(module+0x741a38);
    unsigned old,ignored;
    ClrFileAttributes *attrs=(ClrFileAttributes *)(uintptr_t)(module+0x7418e0);
    ClrFileAttributesEx *attrs_ex=(ClrFileAttributesEx *)(uintptr_t)(module+0x741420);
    ClrMkdir *mkdir_slot=(ClrMkdir *)(uintptr_t)(module+0x7418e8);
    ClrMoveEx *move_ex=(ClrMoveEx *)(uintptr_t)(module+0x741318);
    ClrMove *move=(ClrMove *)(uintptr_t)(module+0x741320);
    if(!VirtualProtect(move_ex,0x728,4,&old)) ExitProcess(107);
    original_clr_attributes=*attrs;
    original_clr_attributes_ex=*attrs_ex;
    *attrs=traced_clr_attributes;
    *attrs_ex=traced_clr_attributes_ex;
    original_clr_open=*open;
    original_clr_mapping=*mapping;
    original_clr_view=*view;
    *open=traced_clr_open;
    *mapping=traced_clr_mapping;
    *view=traced_clr_view;
    original_clr_mkdir=*mkdir_slot;
    original_clr_move=*move;
    original_clr_move_ex=*move_ex;
    *mkdir_slot=traced_clr_mkdir;
    *move=traced_clr_move;
    *move_ex=traced_clr_move_ex;
    if(!VirtualProtect(move_ex,0x728,old,&ignored)) ExitProcess(108);
    ClrCryptAcquire *acquire_a=(ClrCryptAcquire *)(uintptr_t)(module+0x7410f0);
    ClrCryptCreateHash *create_hash=(ClrCryptCreateHash *)(uintptr_t)(module+0x741108);
    ClrCryptGetHash *get_hash=(ClrCryptGetHash *)(uintptr_t)(module+0x741120);
    ClrCryptRandom *random=(ClrCryptRandom *)(uintptr_t)(module+0x7411c0);
    ClrCryptAcquire *acquire_w=(ClrCryptAcquire *)(uintptr_t)(module+0x7411c8);
    if(!VirtualProtect(acquire_a,0xe0,4,&old))ExitProcess(109);
    original_crypt_acquire_a=*acquire_a;
    original_crypt_create_hash=*create_hash;
    original_crypt_get_hash=*get_hash;
    original_crypt_random=*random;
    original_crypt_acquire_w=*acquire_w;
    *acquire_a=traced_crypt_acquire_a;
    *create_hash=traced_crypt_create_hash;
    *get_hash=traced_crypt_get_hash;
    *random=traced_crypt_random;
    *acquire_w=traced_crypt_acquire_w;
    if(!VirtualProtect(acquire_a,0xe0,old,&ignored))ExitProcess(110);
}
static unsigned traced_module_filename(Handle module,uint16_t *out,unsigned capacity){
    unsigned result=original_module_filename(module,out,capacity);
    unsigned error=GetLastError();
    trace_path("EngineModuleHandle: ",20,0,module,error);
    trace_path("EngineModulePath: ",18,result&&result<capacity?out:0,result,error);
    return result;
}
static void observe_engine_path_calls(Handle module){
    ModuleFileName *filename=(ModuleFileName *)(uintptr_t)(module+0x64048);
    unsigned old,ignored;
    if(!VirtualProtect(filename,8,4,&old))ExitProcess(101);
    original_module_filename=*filename;
    *filename=traced_module_filename;
    if(!VirtualProtect(filename,8,old,&ignored))ExitProcess(102);
}
#endif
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
    report_hresult(report,sizeof(report)-1,result);
    if (!(result&0x80000000u) && meta_host) {
        void **vtable = *(void ***)meta_host;
#ifdef TRACE_RUNTIME_START
#ifdef TRACE_PRIVATE_REGISTRY
        __declspec(dllimport) Handle GetModuleHandleW(const uint16_t *);
        Handle engine=GetModuleHandleW(u"mscoreei.dll");
        if(!engine) ExitProcess(103);
        observe_engine_path_calls(engine);
#endif
        result=start_runtime(meta_host);
#endif
        ((Release)vtable[2])(meta_host);
    }
    ExitProcess(result);
#else
    ExitProcess(0);
#endif
}
#endif

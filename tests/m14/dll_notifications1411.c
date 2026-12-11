#include <stdint.h>
#include "../../include/engine/wincontext142.h"

#ifdef NOTIFICATION_DLL
static unsigned notifications;
static unsigned *volatile counter = &notifications;
int dll_entry(void *module, unsigned reason, void *reserved) {
    (void)module;
    (void)reserved;
    if (reason == 2) *counter += 1;
    if (reason == 3) *counter += 256;
    return 1;
}

__declspec(dllexport) unsigned callback_counts(void) {
    return *counter;
}
static unsigned com_refs;
static unsigned com_release(void *object){(void)object;return --com_refs;}
static unsigned com_value(void *object){(void)object;return 0x1411;}
static int com_read_payload(void *stream){
    const void *const *methods=*(const void *const **)stream;
    unsigned read=0;
    uint8_t payload[4];
    int status=((int (*)(void *,void *,unsigned,unsigned *))methods[3])(
        stream,payload,sizeof(payload),&read);
    if(status<0)return status;
    return read==4&&payload[0]==1&&payload[1]==4&&payload[2]==1&&payload[3]==1?
           0:(int)0x8001011du;
}
static int com_unmarshal(void *self,void *stream,const uint8_t *iid,void **out){
    (void)self;
    static const void *const methods[]={0,0,com_release,com_value};
    static const void *const *object=methods;
    *out=0;
    if(iid[0]!=0x13)return (int)0x80004002u;
    int status=com_read_payload(stream);
    if(status)return status;
    ++com_refs;
    *out=&object;
    return 0;
}
static int com_release_payload(void *self,void *stream){
    (void)self;
    return com_read_payload(stream);
}
static int com_create(void *factory,void *outer,const uint8_t *iid,void **out){
    (void)factory;
    static const void *const methods[]={0,0,com_release,com_value};
    static const void *const *object=methods;
    if(outer)return (int)0x80040110u;
    if(iid[0]==3){
        static const void *const marshal_methods[]={0,0,com_release,0,0,0,com_unmarshal,com_release_payload};
        static const void *const *marshal=marshal_methods;
        ++com_refs;
        *out=&marshal;
        return 0;
    }
    if(iid[0]!=0x13)return (int)0x80004002u;
    ++com_refs;
    *out=&object;
    return 0;
}
__declspec(dllexport) int DllGetClassObject(const uint8_t *clsid,const uint8_t *iid,void **out){
    static const void *const methods[]={0,0,com_release,com_create};
    static const void *const *factory=methods;
    *out=0;
    if(clsid[0]!=0x12||iid[0]!=1)return (int)0x80040111u;
    ++com_refs;
    *out=&factory;
    return 0;
}
static int winrt_activate(void *factory,void **out){
    (void)factory;
    static const void *const methods[]={0,0,com_release,0,0,0,com_value};
    static const void *const *instance=methods;
    ++com_refs;
    *out=&instance;
    return 0;
}
static int winrt_query(void *factory,const uint8_t *iid,void **out){
    *out=0;
    if(iid[0]!=0x35)return (int)0x80004002u;
    ++com_refs;
    *out=factory;
    return 0;
}
__declspec(dllexport) int DllGetActivationFactory(const void *class_id,void **out){
    static const void *const methods[]={winrt_query,0,com_release,0,0,0,winrt_activate};
    static const void *const *factory=methods;
    if(!class_id)return (int)0x80070057u;
    ++com_refs;
    *out=&factory;
    return 0;
}
#else
typedef uint64_t Handle;
typedef unsigned (*Count)(void);

__declspec(dllimport) unsigned GetSystemDefaultLCID(void);
__declspec(dllimport) unsigned GetUserDefaultLCID(void);
__declspec(dllimport) uint16_t GetSystemDefaultLangID(void);
__declspec(dllimport) uint16_t GetUserDefaultLangID(void);
__declspec(dllimport) unsigned GetWindowsDirectoryW(uint16_t *, unsigned);
__declspec(dllimport) unsigned GetSystemDirectoryW(uint16_t *, unsigned);
__declspec(dllimport) void SetLastError(unsigned);
__declspec(dllimport) Handle GetProcessHeap(void);
__declspec(dllimport) unsigned GetConsoleCP(void);
__declspec(dllimport) int UrlIsW(const uint16_t *,unsigned);
__declspec(dllimport) unsigned GetFullPathNameW(const uint16_t *,unsigned,uint16_t *,uint16_t **);
typedef struct {
    void *base, *allocation;
    unsigned allocation_protect, padding;
    uint64_t bytes;
    unsigned state, protect, type, reserved;
} MemoryBasic;
__declspec(dllimport) uint64_t VirtualQuery(const void *, MemoryBasic *, uint64_t);
__declspec(dllimport) void *VirtualAlloc(void *,uint64_t,unsigned,unsigned);
__declspec(dllimport) int VirtualProtect(void *,uint64_t,unsigned,unsigned *);
__declspec(dllimport) int VirtualFree(void *,uint64_t,unsigned);
__declspec(dllimport) int FlushInstructionCache(Handle,const void *,uint64_t);
__declspec(dllimport) void FlushProcessWriteBuffers(void);
__declspec(dllimport) Handle CreateMutexW(void *,int,const uint16_t *);
__declspec(dllimport) Handle OpenMutexW(unsigned,int,const uint16_t *);
__declspec(dllimport) int ReleaseMutex(Handle);
__declspec(dllimport) void *EncodePointer(const void *);
__declspec(dllimport) void *DecodePointer(const void *);
typedef struct {const unsigned *record;void *context;} ExceptionPointers;
__declspec(dllimport) void *AddVectoredExceptionHandler(unsigned,int (*)(ExceptionPointers *));
__declspec(dllimport) int SetThreadStackGuarantee(unsigned *);
__declspec(dllimport) unsigned GetConsoleOutputCP(void);
__declspec(dllimport) int GetConsoleMode(Handle, unsigned *);
__declspec(dllimport) int WriteConsoleW(Handle, const uint16_t *, unsigned, unsigned *, void *);
__declspec(dllimport) int ReadConsoleW(Handle, uint16_t *, unsigned, unsigned *, void *);
__declspec(dllimport) Handle HeapCreate(unsigned, uint64_t, uint64_t);
__declspec(dllimport) int HeapDestroy(Handle);
__declspec(dllimport) void *HeapAlloc(Handle, unsigned, uint64_t);
__declspec(dllimport) int HeapFree(Handle, unsigned, void *);
__declspec(dllimport) int HeapValidate(Handle, unsigned, const void *);
__declspec(dllimport) int HeapSetInformation(Handle, unsigned, const void *, uint64_t);
__declspec(dllimport) Handle GetModuleHandleW(const uint16_t *);
__declspec(dllimport) int QueryActCtxW(unsigned, Handle, const void *, unsigned, void *,
                                    uint64_t, uint64_t *);
__declspec(dllimport) Handle GetCurrentProcess(void);
__declspec(dllimport) unsigned GetCurrentProcessId(void);
__declspec(dllimport) unsigned GetLastError(void);
__declspec(dllimport) Handle OpenProcess(unsigned, int, unsigned);
__declspec(dllimport) int ReadProcessMemory(Handle, const void *, void *, uint64_t, uint64_t *);
__declspec(dllimport) Handle LoadLibraryA(const char *);
__declspec(dllimport) void *GetProcAddress(Handle, const char *);
__declspec(dllimport) int DisableThreadLibraryCalls(Handle);
__declspec(dllimport) Handle CreateThread(void *, uint64_t, unsigned (*)(void *), void *, unsigned, unsigned *);
__declspec(dllimport) unsigned WaitForSingleObject(Handle, unsigned);
__declspec(dllimport) int CloseHandle(Handle);
__declspec(dllimport) void ExitProcess(unsigned);
__declspec(dllimport) Handle GetStdHandle(int);
__declspec(dllimport) int WriteFile(Handle, const void *, unsigned, unsigned *, void *);

static const char *volatile modules[] = {"NoThreadCallbacks.dll", "ThreadCallbacks.dll"};
static void *encoded_main_pointer;
static unsigned worker(void *context) {
    if (EncodePointer(context) != encoded_main_pointer ||
        DecodePointer(encoded_main_pointer) != context) ExitProcess(19);
    unsigned bytes = 0;
    if (!SetThreadStackGuarantee(&bytes) || bytes) ExitProcess(21);
    bytes = 1;
    if (!SetThreadStackGuarantee(&bytes) || bytes) ExitProcess(22);
    if (!SetThreadStackGuarantee(&bytes) || bytes != 8192) ExitProcess(23);
    return 0;
}

static void check_process_memory(void) {
    typedef struct {uint32_t size,load;uint64_t physical[4],virtual_total,virtual_free,extended;} MemoryStatus;
    Handle memory_kernel=GetModuleHandleW(u"kernel32.dll");
    int (*memory_status)(MemoryStatus *)=GetProcAddress(memory_kernel,"GlobalMemoryStatusEx");
    MemoryStatus initial={.size=64},reserved={.size=64},restored={.size=64};
    if(!memory_status||!memory_status(&initial)||initial.virtual_total<initial.virtual_free||
       initial.virtual_free<=32u*1024*1024)ExitProcess(420);
    void *reservation=VirtualAlloc(0,65536,0x2000,1);
    if(!reservation||!memory_status(&reserved)||reserved.virtual_total!=initial.virtual_total||
       reserved.virtual_free+65536!=initial.virtual_free||
       !VirtualFree(reservation,0,0x8000)||!memory_status(&restored)||
       restored.virtual_free!=initial.virtual_free)ExitProcess(421);

    typedef struct {uint32_t size,faults;uint64_t values[9];} MemoryCounters;
    Handle module=GetModuleHandleW(u"kernel32.dll");
    int (*memory_info)(Handle,MemoryCounters *,unsigned)=GetProcAddress(module,"K32GetProcessMemoryInfo");
    MemoryCounters before,allocated,freed;
    if(!memory_info||!memory_info(GetCurrentProcess(),&before,sizeof(before))||
       !before.values[1]||before.values[0]<before.values[1])ExitProcess(346);
    volatile uint8_t *pages=VirtualAlloc(0,8192,0x3000,4);
    if(!pages)ExitProcess(347);
    pages[0]=1;
    pages[4096]=1;
    if(!memory_info(GetCurrentProcess(),&allocated,sizeof(allocated))||
       allocated.values[8]!=before.values[8]+8192||
       allocated.values[0]<allocated.values[1])ExitProcess(348);
    if(!VirtualFree((void *)pages,0,0x8000)||
       !memory_info(GetCurrentProcess(),&freed,sizeof(freed))||
       freed.values[8]!=before.values[8]||freed.values[0]<allocated.values[0])ExitProcess(349);

    Handle kernel=GetModuleHandleW(u"kernel32.dll");
    void *(*alloc_numa)(Handle,void *,uint64_t,unsigned,unsigned,unsigned)=
        GetProcAddress(kernel,"VirtualAllocExNuma");
    Handle vm=OpenProcess(8,0,GetCurrentProcessId());
    Handle no_vm=OpenProcess(0x400,0,GetCurrentProcessId());
    if(!alloc_numa||!vm||!no_vm||
       alloc_numa(no_vm,0,4096,0x3000,4,0)||GetLastError()!=5)ExitProcess(342);
    if(alloc_numa(vm,0,4096,0x3000,4,65535)||GetLastError()!=87)ExitProcess(343);
    volatile uint8_t *page=alloc_numa(vm,0,4096,0x3000,4,0);
    if(!page||*page)ExitProcess(344);
    *page=42;
    if(*page!=42||!VirtualFree((void *)page,0,0x8000)||
       !CloseHandle(vm)||!CloseHandle(no_vm))ExitProcess(345);

    uint64_t source = UINT64_C(0x6ed3ea663c7de3f2);
    uint64_t result = 0, bytes = 0;
    if (!ReadProcessMemory(GetCurrentProcess(), &source, &result, sizeof(source), &bytes) ||
        bytes != sizeof(source) || result != source) ExitProcess(71);
    Handle read_grant = OpenProcess(0x10, 0, GetCurrentProcessId());
    Handle query_grant = OpenProcess(0x400, 0, GetCurrentProcessId());
    if (!read_grant || !query_grant) ExitProcess(72);
    if (!ReadProcessMemory(read_grant, &source, &result, sizeof(source), 0)) ExitProcess(73);
    if (ReadProcessMemory(query_grant, &source, &result, sizeof(source), 0) || GetLastError() != 5)
        ExitProcess(74);
    if (ReadProcessMemory(read_grant, 0, &result, sizeof(source), &bytes) || bytes != 0)
        ExitProcess(75);
    if (!CloseHandle(read_grant) || !CloseHandle(query_grant)) ExitProcess(76);
}
__declspec(dllimport) Handle CreateActCtxW(const void *);
__declspec(dllimport) int ActivateActCtx(Handle,uint64_t *);
__declspec(dllimport) int DeactivateActCtx(unsigned,uint64_t);
__declspec(dllimport) void ReleaseActCtx(Handle);

static void check_activation_stack(void) {
    struct {
        unsigned size, flags;
        const uint16_t *source;
        uint16_t arch, language;
        const void *directory, *resource, *application;
        Handle module;
    } input = {sizeof(input), 0, 0, 0, 0, 0, 0, 0, 0};
    if (CreateActCtxW(&input)!=(Handle)(uintptr_t)-1 || GetLastError()!=87)
        ExitProcess(135);
    uint64_t first=0, second=0;
    if (!ActivateActCtx(0,&first) || !ActivateActCtx(0,&second) ||
        !first || !second || first==second ||
        !DeactivateActCtx(0,second) || !DeactivateActCtx(0,first))
        ExitProcess(136);
    ReleaseActCtx(0);
}

__declspec(dllimport) unsigned GetModuleFileNameA(Handle,char *,unsigned);
__declspec(dllimport) Handle FindFirstFileExA(const char *,unsigned,void *,unsigned,void *,unsigned);
__declspec(dllimport) int FindNextFileA(Handle,void *);
__declspec(dllimport) int FindClose(Handle);

static void check_ansi_file_search(void) {
    char path[260];
    unsigned size=GetModuleFileNameA(0,path,sizeof(path)), leaf=size;
    static const char pattern[]="*ThreadCallbacks.dll";
    if (!size || size>=sizeof(path)) ExitProcess(137);
    while (leaf && path[leaf-1]!='\\') --leaf;
    if (!leaf || leaf+sizeof(pattern)>sizeof(path)) ExitProcess(138);
    for (unsigned i=0;i<sizeof(pattern);++i) path[leaf+i]=pattern[i];
    struct { unsigned metadata[11]; char name[260], alternate[14], padding[2]; } data;
    Handle search=FindFirstFileExA(path,1,&data,0,0,2);
    if (search==(Handle)(uintptr_t)-1) ExitProcess(139);
    unsigned count=0;
    do {
        if ((data.metadata[0]&16) || !data.metadata[8] || data.alternate[0] ||
            (data.name[0]!='T' && data.name[0]!='N')) ExitProcess(140);
        count|=data.name[0]=='T'?1:2;
    } while (FindNextFileA(search,&data));
    if (count!=3 || GetLastError()!=18 || !FindClose(search)) ExitProcess(141);
}

static void check_activation_context(void) {
    check_activation_stack();
    uint64_t size = 0;
    unsigned char output[64];
    Handle image = GetModuleHandleW(0);
    if (!image || QueryActCtxW(4, 0, 0, 1, 0, 0, &size) ||
        GetLastError() != 122 || size != 16) ExitProcess(61);
    if (!QueryActCtxW(8, image, 0, 2, output, sizeof(output), &size) ||
        size != sizeof(output)) ExitProcess(62);
    for (unsigned j = 0; j < sizeof(output); ++j)
        if (output[j]) ExitProcess(63);
    if (!QueryActCtxW(16, (Handle)(uintptr_t)check_process_memory, 0, 5,
                     output, sizeof(output), &size) || size != 12) ExitProcess(64);
}
static void check_locale_and_directory(void) {
    __declspec(dllimport) unsigned GetWindowsDirectoryA(char *,unsigned);
    __declspec(dllimport) unsigned GetSystemDirectoryA(char *,unsigned);
    if ((GetSystemDefaultLCID() & 0xffff) != GetSystemDefaultLangID() ||
        (GetUserDefaultLCID() & 0xffff) != GetUserDefaultLangID()) ExitProcess(41);
    uint16_t windows[260], system[260], too_small = 0x1234;
    unsigned length = GetWindowsDirectoryW(windows, 260);
    unsigned system_length = GetSystemDirectoryW(system, 260);
    if (!length || length >= 260 || system_length != length + 9 ||
        GetWindowsDirectoryW(&too_small, 1) != length + 1 ||
        too_small != 0x1234 || windows[length] || system[system_length]) ExitProcess(42);
    for (unsigned i = 0; i < length; ++i)
        if (system[i] != windows[i]) ExitProcess(43);
    char ansi[260];
    if (GetSystemDirectoryA(ansi,1)!=system_length+1 ||
        GetSystemDirectoryA(ansi,260)!=system_length) ExitProcess(205);
    for (unsigned i=0;i<=system_length;++i) if ((uint8_t)ansi[i]!=system[i]) ExitProcess(206);
    if (GetWindowsDirectoryA(ansi,1)!=length+1 ||
        GetWindowsDirectoryA(ansi,260)!=length) ExitProcess(207);
    for (unsigned i=0;i<=length;++i) if ((uint8_t)ansi[i]!=windows[i]) ExitProcess(208);
}
static void check_heap(void) {
    if (!HeapSetInformation(0, 1, 0, 0)) ExitProcess(50);
    Handle process = GetProcessHeap();
    Handle private_heap = HeapCreate(0, 4096, 0);
    if (!process || !private_heap) ExitProcess(51);
    int (*query_heap)(Handle,unsigned,void *,uint64_t,uint64_t *)=
        GetProcAddress(GetModuleHandleW(u"kernel32.dll"),"HeapQueryInformation");
    uint64_t required=0;
    unsigned mode=~0u;
    if(!query_heap||query_heap(private_heap,0,0,0,&required)||GetLastError()!=122||required!=4||
       !query_heap(private_heap,0,&mode,sizeof(mode),&required)||mode||
       !query_heap(process,1,&mode,sizeof(mode),&required)||mode!=1)
        ExitProcess(339);
    void *a = HeapAlloc(process, 0, 64);
    void *b = HeapAlloc(private_heap, 0, 64);
    void *c = HeapAlloc(private_heap, 0, 8192);
    if (!a || !b || !c) ExitProcess(52);
    if (!HeapValidate(process, 0, a) || !HeapValidate(process, 0, 0) ||
        !HeapValidate(private_heap, 0, b) || !HeapValidate(private_heap, 0, c) ||
        !HeapValidate(private_heap, 0, 0)) ExitProcess(53);
    SetLastError(0xad25u);
    if (HeapValidate(private_heap, 0, a) || HeapValidate(process, 0, b) ||
        GetLastError() != 0xad25u) ExitProcess(54);
    if (!HeapFree(process, 0, a) || !HeapFree(private_heap, 0, b) ||
        !HeapFree(private_heap, 0, c) || !HeapValidate(private_heap, 0, 0) ||
        !HeapDestroy(private_heap)) ExitProcess(55);
}
static void check_console(void) {
    static const uint16_t message[] = {'C','P',':',' ',0x00e9,' ',0xd83d,0xde00,'\n'};
    Handle output = GetStdHandle(-11);
    unsigned mode, written = 0;
    if (GetConsoleMode(output, &mode)) {
        if (!GetConsoleCP() || !GetConsoleOutputCP() ||
            !WriteConsoleW(output, message, sizeof(message) / sizeof(message[0]), &written, 0) ||
            written != sizeof(message) / sizeof(message[0])) ExitProcess(31);
    } else if (WriteConsoleW(output, message, sizeof(message) / sizeof(message[0]), &written, 0) ||
               !GetLastError()) ExitProcess(32);
    uint16_t buffer;
    if (ReadConsoleW(output, &buffer, 1, &written, 0) || !GetLastError()) ExitProcess(33);
}
static int overflow_handler(ExceptionPointers *exception) {
    if (*exception->record != 0xc00000fdu) ExitProcess(25);
    volatile unsigned char reserve[8192];
    for (unsigned i = 0; i < sizeof(reserve); i += 4096) reserve[i] = (unsigned char)i;
    static const char success[] = "M1411_STACK_GUARANTEE_OVERFLOW_HANDLED\n";
    unsigned written;
    if (!WriteFile(GetStdHandle(-11), success, sizeof(success) - 1, &written, 0) ||
        written != sizeof(success) - 1) ExitProcess(26);
    ExitProcess(0);
    return 0;
}
static unsigned mutex_worker(void *context) {
    Handle mutex = (Handle)(uintptr_t)context;
    if (ReleaseMutex(mutex) || GetLastError() != 288 ||
        WaitForSingleObject(mutex, 0) != 258) ExitProcess(16);
    return 0;
}
static unsigned abandon_mutex(void *context) {
    Handle mutex = (Handle)(uintptr_t)context;
    if (WaitForSingleObject(mutex, 1000)) ExitProcess(17);
    return 0;
}
static void check_mutex(void) {
    static const uint16_t name[] = {'M','1','4','1','1','-','M','u','t','e','x',0};
    Handle original = CreateMutexW(0, 1, name);
    if (!original) ExitProcess(11);
    Handle reopened = CreateMutexW(0, 1, name);
    if (!reopened || GetLastError() != 183) ExitProcess(12);
    Handle wait_handle = OpenMutexW(0x100000, 0, name);
    if (!wait_handle || WaitForSingleObject(wait_handle, 0)) ExitProcess(13);
    Handle thread = CreateThread(0, 0, mutex_worker, (void *)(uintptr_t)wait_handle, 0, 0);
    if (!thread || WaitForSingleObject(thread, 10000) || !CloseHandle(thread)) ExitProcess(14);
    if (!ReleaseMutex(original) || !ReleaseMutex(reopened) || ReleaseMutex(original)) ExitProcess(15);
    thread = CreateThread(0, 0, abandon_mutex, (void *)(uintptr_t)wait_handle, 0, 0);
    if (!thread || WaitForSingleObject(thread, 10000) || !CloseHandle(thread) ||
        WaitForSingleObject(wait_handle, 0) != 128 || !ReleaseMutex(original) ||
        !CloseHandle(wait_handle) || !CloseHandle(reopened) || !CloseHandle(original))
        ExitProcess(10);
}
static void check_virtual_query(void) {
    MemoryBasic info;
    const void *code = (const void *)(uintptr_t)check_virtual_query;
    if (VirtualQuery(code,&info,sizeof(info)) != sizeof(info) ||
        (Handle)(uintptr_t)info.allocation != GetModuleHandleW(0) ||
        info.state != 0x1000 || info.protect != 0x20 || info.type != 0x1000000)
        ExitProcess(101);
    unsigned char *block = VirtualAlloc(0,8192,0x3000,4);
    unsigned old;
    if (!block || !VirtualProtect(block+4096,4096,2,&old) || old != 4)
        ExitProcess(102);
    if (VirtualQuery(block+17,&info,sizeof(info)) != sizeof(info) ||
        info.base != block || info.allocation != block || info.bytes != 4096 ||
        info.state != 0x1000 || info.type != 0x20000 ||
        info.allocation_protect != 4 || info.protect != 4)
        ExitProcess(103);
    if (VirtualQuery(block+4096,&info,sizeof(info)) != sizeof(info) ||
        info.base != block+4096 || info.allocation != block || info.bytes != 4096 ||
        info.protect != 2 || info.allocation_protect != 4)
        ExitProcess(104);
    if (!VirtualFree(block,0,0x8000) ||
        VirtualQuery(block,&info,sizeof(info)) != sizeof(info) ||
        info.state != 0x10000 || info.allocation)
        ExitProcess(105);
}
static void check_url_classification(void) {
    static const struct {
        const uint16_t *text;
        unsigned matches;
    } cases[] = {
        {0, 0},
        {(const uint16_t *)L"", 0},
        {(const uint16_t *)L"C:\\Windows\\Microsoft.NET\\Framework64", 0},
        {(const uint16_t *)L"C:relative", 0},
        {(const uint16_t *)L"FiLe:///C:/Framework/", 0x29},
        {(const uint16_t *)L"file://server", 0x29},
        {(const uint16_t *)L"file:///C:/Framework/clr.dll", 0x9},
        {(const uint16_t *)L"https://example.org/path?query", 0x41},
        {(const uint16_t *)L"mailto:user?subject=x", 0x3},
        {(const uint16_t *)L"javascript:example", 0x7},
        {(const uint16_t *)L"scheme+one:token", 0x1},
        {(const uint16_t *)L"https://example.org/path/", 0x21},
        {(const uint16_t *)L"https://example.org/?", 0x21},
    };
    for (unsigned i=0;i<sizeof(cases)/sizeof(cases[0]);++i)
        for (unsigned kind=0;kind<=6;++kind)
            if (!!UrlIsW(cases[i].text,kind) != ((cases[i].matches>>kind)&1))
                ExitProcess(110+i);
}
static void check_full_path(void) {
    static const uint16_t path[] = L"C:\\Windows\\Microsoft.NET\\Framework64\\";
    unsigned required = GetFullPathNameW(path,0,0,0);
    uint16_t buffer[260],*part=0;
    unsigned written = GetFullPathNameW(path,260,buffer,&part);
    if (required != sizeof(path)/sizeof(path[0]) || written+1 != required ||
        !written || written>=260 || part) ExitProcess(124);
    for (unsigned i=0;i<required;++i)
        if (buffer[i]!=path[i]) ExitProcess(125);
}
static void check_instruction_cache(void) {
    volatile unsigned char *code = VirtualAlloc(0,4096,0x3000,4);
    if (!code) ExitProcess(126);
    code[0]=0xb8;
    code[1]=17;
    code[2]=code[3]=code[4]=0;
    code[5]=0xc3;
    unsigned old;
    unsigned (*invoke)(void) = (unsigned (*)(void))(uintptr_t)code;
    if (!VirtualProtect((void *)(uintptr_t)code,4096,0x20,&old) ||
        !FlushInstructionCache(GetCurrentProcess(),(const void *)(uintptr_t)code,6) ||
        invoke()!=17 ||
        !VirtualProtect((void *)(uintptr_t)code,4096,4,&old)) ExitProcess(127);
    code[1]=37;
    Handle self = OpenProcess(0x400,0,GetCurrentProcessId());
    if (!self) ExitProcess(128);
    if (!VirtualProtect((void *)(uintptr_t)code,4096,0x20,&old)) ExitProcess(129);
    if (!FlushInstructionCache(self,0,0)) ExitProcess(130);
    if (invoke()!=37) ExitProcess(131);
    if (!CloseHandle(self)) ExitProcess(132);
    if (!VirtualFree((void *)(uintptr_t)code,0,0x8000)) ExitProcess(134);
    unsigned char *highest=VirtualAlloc(0,8192,0x102000,64);
    unsigned char *reserved=VirtualAlloc(0,8192,0x102000,64);
    MemoryBasic top_info;
    if(!highest||!reserved||(uintptr_t)highest<(uintptr_t)reserved+8192||
       ((uintptr_t)reserved&65535)||
       VirtualQuery(highest,&top_info,sizeof(top_info))!=sizeof(top_info)||
       top_info.state!=0x2000||top_info.allocation_protect!=64||
       !VirtualFree(highest,0,0x8000))
        ExitProcess(292);
    if(!reserved||VirtualAlloc(reserved+4096,4096,0x1000,64)!=reserved+4096)
        ExitProcess(286);
    static const unsigned char constant_function[]={0xb8,37,0,0,0,0xc3};
    for(unsigned i=0;i<sizeof(constant_function);++i)reserved[4096+i]=constant_function[i];
    invoke=(unsigned (*)(void))(uintptr_t)(reserved+4096);
    MemoryBasic info;
    if(VirtualQuery(reserved+4096,&info,sizeof(info))!=sizeof(info)||
       info.allocation!=reserved||info.protect!=64||
       !FlushInstructionCache(GetCurrentProcess(),reserved+4096,sizeof(constant_function))||
       invoke()!=37||!VirtualFree(reserved,0,0x8000))
        ExitProcess(287);
}
__declspec(dllimport) unsigned EventRegister(const void *,const void *,void *,uint64_t *);
__declspec(dllimport) unsigned EventUnregister(uint64_t);
__declspec(dllimport) unsigned EventWrite(uint64_t,const void *,unsigned,const void *);
__declspec(dllimport) unsigned EventWriteTransfer(uint64_t,const void *,const void *,
                                                  const void *,unsigned,const void *);

static void check_event_provider(void) {
    static const uint64_t provider[2]={0xe841a42dd931bb61ull,0x272cf577d09169aeull};
    static const uint64_t event[2]={1,0};
    uint64_t first=0,second=0;
    if (EventRegister(provider,0,0,&first) || !first ||
        EventWrite(first,event,0,0) || EventWriteTransfer(first,event,0,0,0,0))
        ExitProcess(142);
    if (EventUnregister(first) || EventWrite(first,event,0,0)!=6 ||
        EventUnregister(first)!=6 || EventRegister(provider,0,0,&second) ||
        !second || first==second || EventWrite(second,event,0,0) || EventUnregister(second))
        ExitProcess(143);
}

__declspec(dllimport) int GetModuleHandleExW(unsigned,const uint16_t *,Handle *);
__declspec(dllimport) void *RtlPcToFileHeader(const void *,void **);
__declspec(dllimport) int FreeLibrary(Handle);
static void check_module_reference(void) {
    static const uint16_t name[]=u"ThreadCallbacks";
    Handle main=0,handle=0;
    if (!GetModuleHandleExW(2,0,&main) || !main ||
        !GetModuleHandleExW(6,(const uint16_t *)(uintptr_t)check_module_reference,&handle) ||
        handle!=main)
        ExitProcess(144);
    void *image=0;
    if (RtlPcToFileHeader((const void *)(uintptr_t)check_module_reference,&image)!=(void *)(uintptr_t)main ||
        image!=(void *)(uintptr_t)main || RtlPcToFileHeader((const void *)(uintptr_t)1,&image) || image)
        ExitProcess(146);
    Handle dll=LoadLibraryA("ThreadCallbacks.dll");
    if (!dll || !GetModuleHandleExW(0,name,&handle) || handle!=dll ||
        !FreeLibrary(dll) || GetModuleHandleW(u"ThreadCallbacks.dll")!=handle ||
        !FreeLibrary(handle) || GetModuleHandleW(u"ThreadCallbacks.dll"))
        ExitProcess(145);
}
__declspec(dllimport) unsigned GetModuleFileNameW(Handle,uint16_t *,unsigned);
__declspec(dllimport) Handle CreateFileW(const uint16_t *,unsigned,unsigned,void *,unsigned,unsigned,Handle);
__declspec(dllimport) int ReadFile(Handle,void *,unsigned,unsigned *,void *);
static void check_file_metadata_open(void) {
    uint16_t image[260];
    unsigned length=GetModuleFileNameW(0,image,260);
    if (!length || length>=260) ExitProcess(147);
    Handle file=CreateFileW(image,0x20000,7,0,3,0x10000000,0);
    if (file==(Handle)(uintptr_t)-1) ExitProcess(148);
    char byte;
    unsigned read=1;
    if (ReadFile(file,&byte,1,&read,0) || GetLastError()!=5 || !CloseHandle(file))
        ExitProcess(149);
}
__declspec(dllimport) Handle GetCurrentThread(void);
__declspec(dllimport) int SetThreadGroupAffinity(Handle,const void *,void *);
__declspec(dllimport) unsigned SetThreadIdealProcessor(Handle,unsigned);
__declspec(dllimport) unsigned GetCurrentProcessorNumber(void);
__declspec(dllimport) int GetLogicalProcessorInformation(void *,unsigned *);
static void check_processor_topology(void) {
    unsigned bytes=0;
    if (GetLogicalProcessorInformation(0,&bytes) || GetLastError()!=122 || !bytes || bytes%32)
        ExitProcess(150);
    uint64_t *topology=VirtualAlloc(0,bytes,0x3000,4);
    if (!topology || !GetLogicalProcessorInformation(topology,&bytes)) ExitProcess(151);
    unsigned core=0;
    for (unsigned i=0;i<bytes/8;i+=4) if ((uint32_t)topology[i+1]==0 && topology[i]) ++core;
    if (!core || !VirtualFree(topology,0,0x8000)) ExitProcess(152);
    Handle thread=GetCurrentThread();
    struct { uint64_t mask; uint16_t group,reserved[3]; } affinity={.mask=1,.group=65535};
    if (SetThreadGroupAffinity(thread,&affinity,0) || GetLastError()!=87 ||
        SetThreadIdealProcessor(thread,64)>=64 || GetCurrentProcessorNumber()>=64)
        ExitProcess(153);
    affinity.mask=0;
    affinity.group=0;
    if (!SetThreadGroupAffinity(thread,&affinity,0)) ExitProcess(154);
    typedef struct {uint16_t group;uint8_t number,reserved;} ProcessorNumber;
    Handle kernel=GetModuleHandleW(u"kernel32.dll");
    int (*get_ideal)(Handle,ProcessorNumber *)=GetProcAddress(kernel,"GetThreadIdealProcessorEx");
    int (*set_ideal)(Handle,const ProcessorNumber *,ProcessorNumber *)=
        GetProcAddress(kernel,"SetThreadIdealProcessorEx");
    int (*numa_node)(const ProcessorNumber *,uint16_t *)=GetProcAddress(kernel,"GetNumaProcessorNodeEx");
    ProcessorNumber ideal,previous;
    uint16_t node=65535;
    if(!get_ideal||!set_ideal||!numa_node||!get_ideal(thread,&ideal)||
       !set_ideal(thread,&ideal,&previous)||!numa_node(&ideal,&node)||node==65535||
       ideal.group!=previous.group||ideal.number!=previous.number)ExitProcess(341);

}
__declspec(dllimport) unsigned GetWriteWatch(unsigned,void *,uint64_t,void **,uint64_t *,unsigned *);
__declspec(dllimport) unsigned ResetWriteWatch(void *,uint64_t);
static void check_write_watch(void) {
    char *base=VirtualAlloc(0,12288,0x203000,4);
    if (!base) ExitProcess(155);
    volatile char *data=base;
    void *pages[3];
    uint64_t count=3;
    unsigned granularity=0;
    if (GetWriteWatch(0,base,12288,pages,&count,&granularity) || count || granularity!=4096)
        ExitProcess(156);
    data[0]=1;
    data[8192]=2;
    count=1;
    if (GetWriteWatch(1,base,12288,pages,&count,&granularity) || count!=1 || pages[0]!=base)
        ExitProcess(157);
    count=3;
    if (GetWriteWatch(0,base,12288,pages,&count,&granularity) || count!=1 || pages[0]!=base+8192 ||
        ResetWriteWatch(base+8192,4096)) ExitProcess(158);
    count=3;
    if (GetWriteWatch(0,base,12288,pages,&count,&granularity) || count ||
        !VirtualFree(base,0,0x8000)) ExitProcess(159);
}
__declspec(dllimport) int SetConsoleTitleW(const uint16_t *);
__declspec(dllimport) unsigned GetConsoleTitleW(uint16_t *,unsigned);
static void check_console_title(void) {
    uint16_t saved[512],full[32],short_title[4];
    static const uint16_t title[]=u"Engacer \u00e9";
    unsigned original=GetConsoleTitleW(saved,512);
    if (original>=512 || !SetConsoleTitleW(title)) ExitProcess(160);
    unsigned length=sizeof(title)/sizeof(title[0])-1;
    int valid=GetConsoleTitleW(full,32)==length && GetConsoleTitleW(short_title,4)==length &&
              short_title[0]=='E' && short_title[1]=='n' && short_title[2]=='g' && !short_title[3];
    for (unsigned i=0;i<=length;++i) if (full[i]!=title[i]) valid=0;
    if (!SetConsoleTitleW(saved) || !valid) ExitProcess(161);
}
__declspec(dllimport) int FreeConsole(void);
__declspec(dllimport) int AllocConsole(void);
static void check_console_lifetime(void) {
    Handle old=GetStdHandle(-11);
    unsigned mode;
    if (!GetConsoleMode(old,&mode) || AllocConsole() || GetLastError()!=5) ExitProcess(162);
    if (!FreeConsole() || !FreeConsole() || GetConsoleMode(old,&mode) || GetLastError()!=6)
        ExitProcess(163);
    if (!AllocConsole() || !GetConsoleMode(GetStdHandle(-11),&mode)) ExitProcess(164);
}
__declspec(dllimport) int IsProcessInJob(Handle,Handle,int *);
__declspec(dllimport) int QueryInformationJobObject(Handle,unsigned,void *,unsigned,unsigned *);
static void check_job_query(void) {
    int member=-1;
    uint64_t limits[18];
    unsigned used=0;
    if (!IsProcessInJob(GetCurrentProcess(),0,&member) || (member!=0 && member!=1) ||
        !!QueryInformationJobObject(0,9,limits,sizeof(limits),&used)!=member ||
        (member && used!=sizeof(limits)))
        ExitProcess(165);
    Handle restricted=OpenProcess(0x10,0,GetCurrentProcessId());
    if (!restricted || IsProcessInJob(restricted,0,&member) || GetLastError()!=5 ||
        !CloseHandle(restricted)) ExitProcess(166);
    if (QueryInformationJobObject((Handle)1,9,limits,sizeof(limits),0) || GetLastError()!=6)
        ExitProcess(167);
}
__declspec(dllimport) int VirtualLock(void *,uint64_t);
__declspec(dllimport) int VirtualUnlock(void *,uint64_t);
static void check_virtual_lock(void) {
    char *pages=VirtualAlloc(0,8192,0x3000,4);
    if (!pages || VirtualUnlock(pages,4096) || GetLastError()!=158) ExitProcess(168);
    if (!VirtualLock(pages,4096) || !VirtualLock(pages,4096) ||
        VirtualUnlock(pages,8192) || GetLastError()!=158) ExitProcess(169);
    if (!VirtualUnlock(pages,4096) || !VirtualLock(pages+4095,2) ||
        !VirtualUnlock(pages,8192) || !VirtualFree(pages,0,0x8000)) ExitProcess(170);
}
__declspec(dllimport) int WaitNamedPipeW(const uint16_t *,unsigned);
__declspec(dllimport) int CreatePipe(Handle *,Handle *,void *,unsigned);
__declspec(dllimport) int PeekNamedPipe(Handle,void *,unsigned,unsigned *,unsigned *,unsigned *);
static void check_pipe_peek(void) {
    if (WaitNamedPipeW(u"\\\\.\\PIPE\\engacer-absent-c4fe9171",0xffffffffu) ||
        GetLastError()!=2 || WaitNamedPipeW(u"ordinary.txt",1) || GetLastError()!=161)
        ExitProcess(171);
    Handle read,write;
    unsigned copied,available;
    char peek[3],payload[4];
    if (!CreatePipe(&read,&write,0,0) || !WriteFile(write,"pipe",4,&copied,0) || copied!=4 ||
        !PeekNamedPipe(read,peek,3,&copied,&available,0) || copied!=3 || available!=4 ||
        peek[0]!='p' || peek[2]!='p' ||
        !ReadFile(read,payload,4,&copied,0) || copied!=4 || payload[3]!='e' ||
        !CloseHandle(write) || !CloseHandle(read)) ExitProcess(172);
}
__declspec(dllimport) Handle CreateNamedPipeW(const uint16_t *,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,const void *);
__declspec(dllimport) int ConnectNamedPipe(Handle,void *);
__declspec(dllimport) int DisconnectNamedPipe(Handle);
__declspec(dllimport) int SetNamedPipeHandleState(Handle,const unsigned *,const unsigned *,const unsigned *);
__declspec(dllimport) int TransactNamedPipe(Handle,const void *,unsigned,void *,unsigned,unsigned *,void *);
static unsigned transaction_server(void *context){
    Handle server=(Handle)(uintptr_t)context;
    char request[4];
    unsigned bytes;
    if(!ReadFile(server,request,sizeof(request),&bytes,0)||bytes!=4||
       request[0]!='p'||request[3]!='g'||
       !WriteFile(server,"reply",5,&bytes,0)||bytes!=5)
        ExitProcess(220);
    return 0;
}
static void check_pipe_transaction(void){
    static const uint16_t name[]=u"\\\\.\\pipe\\engacer-transaction-73efc2a5";
    Handle server=CreateNamedPipeW(name,3,6,1,512,512,50,0);
    if(server==(Handle)(uintptr_t)-1)ExitProcess(221);
    Handle client=CreateFileW(name,0xc0000000u,0,0,3,0,0);
    unsigned bytes,mode=2;
    char reply[3];
    if(client==(Handle)(uintptr_t)-1||!SetNamedPipeHandleState(client,&mode,0,0))
        ExitProcess(222);
    Handle thread=CreateThread(0,0,transaction_server,(void *)(uintptr_t)server,0,0);
    if(!thread||TransactNamedPipe(client,"ping",4,reply,2,&bytes,0)||
       GetLastError()!=234||bytes!=2||reply[0]!='r'||reply[1]!='e')
        ExitProcess(223);
    unsigned available,left;
    if(!PeekNamedPipe(client,reply,1,&bytes,&available,&left)||
       bytes!=1||available!=3||left!=2||reply[0]!='p'||
       !ReadFile(client,reply,sizeof(reply),&bytes,0)||bytes!=3||
       reply[0]!='p'||reply[1]!='l'||reply[2]!='y')
        ExitProcess(224);
    if(WaitForSingleObject(thread,4000)||!CloseHandle(thread)||
       !CloseHandle(client)||!DisconnectNamedPipe(server)||!CloseHandle(server))
        ExitProcess(225);
}
static void check_named_instances(void){
    static const char name[]="\\\\.\\pipe\\engacer-named-instances";
    static const uint16_t wide[]=u"\\\\.\\pipe\\engacer-named-instances";
    Handle kernel=GetModuleHandleW(u"kernel32.dll");
    Handle (*create)(const char *,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,const void *)=
        GetProcAddress(kernel,"CreateNamedPipeA");
    if(!create)ExitProcess(410);
    Handle first=create(name,0x80003,0,2,512,512,50,0);
    Handle second=create(name,3,0,2,512,512,50,0);
    if(first==UINT64_MAX||second==UINT64_MAX||
       create(name,0x80003,0,2,512,512,50,0)!=UINT64_MAX||GetLastError()!=5||
       create(name,3,0,2,512,512,50,0)!=UINT64_MAX||GetLastError()!=231)ExitProcess(411);
    Handle (*open_ansi)(const char *,unsigned,unsigned,void *,unsigned,unsigned,Handle)=
        GetProcAddress(kernel,"CreateFileA");
    if(!open_ansi)ExitProcess(419);
    Handle one=open_ansi(name,0xc0000000u,0,0,3,0,0);
    Handle two=CreateFileW(wide,0xc0000000u,0,0,3,0,0);
    if(one==UINT64_MAX||two==UINT64_MAX||CreateFileW(wide,0xc0000000u,0,0,3,0,0)!=UINT64_MAX||
       GetLastError()!=231)ExitProcess(412);
    unsigned bytes;
    char byte;
    if(!WriteFile(one,"a",1,&bytes,0)||!WriteFile(two,"b",1,&bytes,0)||
       !ReadFile(first,&byte,1,&bytes,0)||bytes!=1||byte!='a'||
       !ReadFile(second,&byte,1,&bytes,0)||bytes!=1||byte!='b')ExitProcess(413);
    if(!CloseHandle(one)||!CloseHandle(two)||!CloseHandle(first)||!CloseHandle(second))
        ExitProcess(414);
}
static void check_named_pipe(void) {
    static const uint16_t name[]=u"\\\\.\\pipe\\engacer-native-test-f0c11273";
    Handle server=CreateNamedPipeW(name,3,8,1,512,512,50,0);
    if (server==(Handle)(uintptr_t)-1 || !WaitNamedPipeW(name,10)) ExitProcess(173);
    Handle client=CreateFileW(name,0xc0000000u,0,0,3,0,0);
    if (client==(Handle)(uintptr_t)-1 || ConnectNamedPipe(server,0) || GetLastError()!=535)
        ExitProcess(174);
    unsigned amount=0;
    char byte=0;
    if (WaitNamedPipeW(name,5) || GetLastError()!=121) ExitProcess(175);
    if (!WriteFile(client,"x",1,&amount,0) || amount!=1 ||
        !ReadFile(server,&byte,1,&amount,0) || amount!=1 || byte!='x' ||
        !WriteFile(server,"y",1,&amount,0) || amount!=1 ||
        !ReadFile(client,&byte,1,&amount,0) || amount!=1 || byte!='y') ExitProcess(176);
    if (!CloseHandle(client) || !DisconnectNamedPipe(server)) ExitProcess(177);
    if (!CloseHandle(server)) ExitProcess(178);
}
__declspec(dllimport) Handle CreateEventW(void *,int,int,const uint16_t *);
__declspec(dllimport) int SetEvent(Handle);
static void check_overlapped_pipe_connect(void){
    static const uint16_t name[]=u"\\\\.\\pipe\\engacer-overlapped-connect";
    typedef struct {uint64_t internal,high;unsigned offset,offset_high;Handle event;} PipeRequest;
    Handle kernel=GetModuleHandleW(u"kernel32.dll");
    int (*result)(Handle,const void *,unsigned *,int)=GetProcAddress(kernel,"GetOverlappedResult");
    int (*cancel)(Handle,const void *)=GetProcAddress(kernel,"CancelIoEx");
    Handle server=CreateNamedPipeW(name,0x40080003u,0,255,512,512,50,0);
    PipeRequest request={.event=CreateEventW(0,1,0,0)};
    unsigned bytes=42;
    if(!result||!cancel||server==UINT64_MAX||!request.event||
       ConnectNamedPipe(server,&request)||GetLastError()!=997||
       result(server,&request,&bytes,0)||GetLastError()!=996)ExitProcess(415);
    Handle client=CreateFileW(name,0xc0000000u,0,0,3,0,0);
    if(client==UINT64_MAX||WaitForSingleObject(request.event,1000)||
       !result(server,&request,&bytes,1)||bytes)ExitProcess(416);
    if(!CloseHandle(client)||!DisconnectNamedPipe(server)||
       ConnectNamedPipe(server,&request)||GetLastError()!=997||
       !cancel(server,&request)||WaitForSingleObject(request.event,1000)||
       result(server,&request,&bytes,0)||GetLastError()!=995)ExitProcess(417);
    if(!CloseHandle(server)||!CloseHandle(request.event))ExitProcess(418);
}

__declspec(dllimport) Handle CreateThreadpoolTimer(void (*)(void *,void *,Handle),void *,void *);
__declspec(dllimport) void SetThreadpoolTimer(Handle,const int64_t *,unsigned,unsigned);
__declspec(dllimport) void CloseThreadpoolTimer(Handle);
static volatile unsigned timer_calls;
static void timer_callback(void *instance,void *event,Handle timer) {
    if (!instance || !timer) ExitProcess(179);
    __atomic_add_fetch(&timer_calls,1,__ATOMIC_RELEASE);
    if (!SetEvent((Handle)(uintptr_t)event)) ExitProcess(180);
}
static void check_threadpool_timer(void) {
    Handle event=CreateEventW(0,0,0,0);
    Handle timer=CreateThreadpoolTimer(timer_callback,(void *)(uintptr_t)event,0);
    if (!event || !timer) ExitProcess(181);
    int64_t due=-10000000;
    SetThreadpoolTimer(timer,&due,0,0);
    SetThreadpoolTimer(timer,0,0,0);
    if (WaitForSingleObject(event,30)!=258 || __atomic_load_n(&timer_calls,__ATOMIC_ACQUIRE))
        ExitProcess(182);
    due=-50000;
    SetThreadpoolTimer(timer,&due,0,0);
    if (WaitForSingleObject(event,4000) || __atomic_load_n(&timer_calls,__ATOMIC_ACQUIRE)!=1)
        ExitProcess(183);
    CloseThreadpoolTimer(timer);
    if (!CloseHandle(event)) ExitProcess(184);
}
__declspec(dllimport) Handle CreateMemoryResourceNotification(unsigned);
__declspec(dllimport) int QueryMemoryResourceNotification(Handle,int *);
static void check_memory_notification(void) {
    if (CreateMemoryResourceNotification(2) || GetLastError()!=87) ExitProcess(185);
    Handle low=CreateMemoryResourceNotification(0),high=CreateMemoryResourceNotification(1);
    if (!low || !high) ExitProcess(186);
    int low_state=-1,high_state=-1;
    if (!QueryMemoryResourceNotification(low,&low_state) ||
        !QueryMemoryResourceNotification(high,&high_state) ||
        (low_state!=0 && low_state!=1) || (high_state!=0 && high_state!=1))
        ExitProcess(187);
    if (WaitForSingleObject(low,0)!=(low_state?0u:258u) ||
        WaitForSingleObject(high,0)!=(high_state?0u:258u) ||
        !CloseHandle(low) || !CloseHandle(high)) ExitProcess(188);
}
__declspec(dllimport) void InitializeSListHead(void *);
__declspec(dllimport) void *InterlockedPushEntrySList(void *,void *);
__declspec(dllimport) void *InterlockedPopEntrySList(void *);
__declspec(dllimport) void *InterlockedFlushSList(void *);
static void check_slist(void) {
    _Alignas(16) uint64_t header[2], nodes[3][2];
    InitializeSListHead(header);
    if (InterlockedPopEntrySList(header) ||
        InterlockedPushEntrySList(header,nodes[0]) ||
        InterlockedPushEntrySList(header,nodes[1])!=nodes[0] ||
        InterlockedPopEntrySList(header)!=nodes[1] ||
        InterlockedPushEntrySList(header,nodes[2])!=nodes[0] ||
        InterlockedFlushSList(header)!=nodes[2] ||
        nodes[2][0]!=(uintptr_t)nodes[0] || nodes[0][0] ||
        InterlockedPopEntrySList(header))
        ExitProcess(189);
}
__declspec(dllimport) int SwitchToThread(void);
__declspec(dllimport) unsigned GetTickCount(void);
static volatile unsigned yield_observed;
static unsigned yield_worker(void *unused){
    (void)unused;
    uintptr_t top,sp;
    __asm__ volatile("movq %%gs:8, %0" : "=r"(top));
    __asm__ volatile("movq %%rsp, %0" : "=r"(sp));
    MemoryBasic info;
    if(VirtualQuery((const void *)sp,&info,sizeof(info))!=sizeof(info)||
       top-(uintptr_t)info.allocation!=0x80000||info.state!=0x1000)
        ExitProcess(290);
    __atomic_store_n(&yield_observed,1,__ATOMIC_RELEASE);
    return 0;
}
__declspec(dllimport) unsigned ResumeThread(Handle);
static void check_switch_to_thread(void){
    Handle thread=CreateThread(0,0x80000,yield_worker,0,0x10004,0);
    if (!thread || WaitForSingleObject(thread,0)!=258 ||
        __atomic_load_n(&yield_observed,__ATOMIC_ACQUIRE) ||
        ResumeThread(thread)!=1) ExitProcess(190);
    unsigned start=GetTickCount();
    while (!__atomic_load_n(&yield_observed,__ATOMIC_ACQUIRE)){
        SwitchToThread();
        if (GetTickCount()-start>=4000) ExitProcess(191);
    }
    if (WaitForSingleObject(thread,4000) || !CloseHandle(thread)) ExitProcess(192);
}
__declspec(dllimport) unsigned QueueUserAPC(void (*)(uintptr_t),Handle,uintptr_t);
__declspec(dllimport) unsigned SleepEx(unsigned,int);
static unsigned apc_value;
static void observe_apc(uintptr_t value){
    apc_value=apc_value*10+(unsigned)value;
}
static unsigned wait_for_apc(void *events){
    const Handle *gate=events;
    if(!SetEvent(gate[0])||WaitForSingleObject(gate[1],4000)||apc_value||
       SleepEx(4000,1)!=192||apc_value!=12) ExitProcess(305);
    return 0;
}
static void check_user_apc(void){
    Handle gate[]={CreateEventW(0,1,0,0),CreateEventW(0,1,0,0)};
    if(!gate[0]||!gate[1])ExitProcess(306);
    Handle thread=CreateThread(0,0,wait_for_apc,gate,0,0);
    if(!thread||WaitForSingleObject(gate[0],4000)||
       !QueueUserAPC(observe_apc,thread,1)||!QueueUserAPC(observe_apc,thread,2)||
       !SetEvent(gate[1])||WaitForSingleObject(thread,4000)||apc_value!=12||
       !CloseHandle(thread)||!CloseHandle(gate[0])||!CloseHandle(gate[1]))
        ExitProcess(306);
}
__declspec(dllimport) int EnumTimeFormatsW(int (*)(uint16_t *),unsigned,unsigned);
static unsigned time_format_count,time_format_mode;
static int check_time_format(uint16_t *format) {
    static const uint16_t expected[][12]={u"h:mm:ss tt",u"hh:mm:ss tt",u"H:mm:ss",u"HH:mm:ss"};
    const uint16_t *value=time_format_mode?u"HH:mm":expected[time_format_count];
    for(unsigned i=0;;++i){
        if(format[i]!=value[i]) ExitProcess(193);
        if(!value[i])break;
    }
    ++time_format_count;
    if(time_format_count>4) ExitProcess(194);
    return !time_format_mode;
}
static void check_time_enumeration(void){
    if (!EnumTimeFormatsW(check_time_format,0x409,0) || time_format_count!=4) ExitProcess(195);
    time_format_count=0;
    time_format_mode=1;
    if (!EnumTimeFormatsW(check_time_format,0x7f,2) || time_format_count!=1 ||
        EnumTimeFormatsW(check_time_format,0x409,1) || GetLastError()!=1004)
        ExitProcess(196);
}
__declspec(dllimport) int EnumCalendarInfoExW(int (*)(uint16_t *,unsigned),unsigned,unsigned,unsigned);
static unsigned calendar_calls,calendar_mode;
static int check_calendar_value(uint16_t *value,unsigned id){
    static const uint16_t iso_date[]=u"yyyy-MM-dd";
    if (calendar_mode){
        if(id!=1) ExitProcess(197);
        if(calendar_calls==1)
            for(unsigned i=0;i<sizeof(iso_date)/sizeof(iso_date[0]);++i)
                if(value[i]!=iso_date[i]) ExitProcess(198);
    }else if (id!=calendar_calls+1 || value[0]!='0'+id || value[1]) ExitProcess(199);
    ++calendar_calls;
    return 1;
}
static void check_calendar_enumeration(void){
    if (!EnumCalendarInfoExW(check_calendar_value,0x409,UINT32_MAX,1) || calendar_calls!=2)
        ExitProcess(200);
    calendar_mode=1;
    calendar_calls=0;
    if (!EnumCalendarInfoExW(check_calendar_value,0x7f,1,5) || calendar_calls!=2 ||
        EnumCalendarInfoExW(check_calendar_value,0x7f,2,1) || GetLastError()!=87)
        ExitProcess(201);
}
__declspec(dllimport) int GetCalendarInfoW(unsigned,unsigned,unsigned,uint16_t *,int,unsigned *);
static void check_calendar_query(void){
    Handle kernel=GetModuleHandleW(u"kernel32.dll");
    int (*to_file)(const uint16_t *,uint64_t *)=GetProcAddress(kernel,"SystemTimeToFileTime");
    int (*to_system)(const uint64_t *,uint16_t *)=GetProcAddress(kernel,"FileTimeToSystemTime");
    int (*to_local)(const void *,const uint16_t *,uint16_t *)=
        GetProcAddress(kernel,"SystemTimeToTzSpecificLocalTime");
    uint16_t date[]={2000,2,0,29,12,34,56,789},converted[8];
    uint64_t file=0;
    int32_t zone[43]={-120};
    if(!to_file||!to_system||!to_local||!to_file(date,&file)||!to_system(&file,converted)||
       converted[0]!=2000||converted[1]!=2||converted[3]!=29||converted[7]!=789||
       !to_local(zone,date,converted)||converted[4]!=14||converted[5]!=34)ExitProcess(340);
    date[0]=1900;
    if(to_file(date,&file)||GetLastError()!=87)ExitProcess(341);
    uint16_t text[16];
    unsigned number=0;
    static const uint16_t expected[]=u"MM/dd/yyyy";
    unsigned length=sizeof(expected)/sizeof(expected[0]);
    if (GetCalendarInfoW(0x7f,1,5,0,0,0)!=(int)length ||
        GetCalendarInfoW(0x7f,1,5,text,1,0) || GetLastError()!=122 ||
        GetCalendarInfoW(0x7f,1,5,text,16,0)!=(int)length)
        ExitProcess(202);
    for (unsigned i=0;i<length;++i) if (text[i]!=expected[i]) ExitProcess(203);
    if (GetCalendarInfoW(0x409,2,0x20000001,0,0,&number)!=2 || number!=2 ||
        GetCalendarInfoW(0x409,1,0x20000005,0,0,&number) || GetLastError()!=1004)
        ExitProcess(204);
}
__declspec(dllimport) int GetDiskFreeSpaceA(const char *,unsigned *,unsigned *,unsigned *,unsigned *);
__declspec(dllimport) int GetDiskFreeSpaceW(const uint16_t *,unsigned *,unsigned *,unsigned *,unsigned *);
static void check_disk_space(void){
    unsigned a[4],w[4];
    if (!GetDiskFreeSpaceA("C:\\",a,a+1,a+2,a+3) ||
        !GetDiskFreeSpaceW(u"C:\\",w,w+1,w+2,w+3) ||
        !a[0] || !a[1] || a[2]>a[3] || a[0]!=w[0] || a[1]!=w[1] || a[3]!=w[3] ||
        !GetDiskFreeSpaceA(0,a,a+1,a+2,a+3))
        ExitProcess(209);
}
__declspec(dllimport) Handle CreateFileMappingW(Handle,void *,unsigned,unsigned,unsigned,const uint16_t *);
__declspec(dllimport) void *MapViewOfFile(Handle,unsigned,unsigned,unsigned,uint64_t);
__declspec(dllimport) void *MapViewOfFileEx(Handle,unsigned,unsigned,unsigned,uint64_t,void *);
__declspec(dllimport) int FlushViewOfFile(const void *,uint64_t);
__declspec(dllimport) int UnmapViewOfFile(void *);
static void check_mapping_flush(void){
    struct {uint8_t revision,reserved; uint16_t bytes,count,padding;} acl={2,0,8,0,0};
    struct {uint8_t revision,reserved; uint16_t control; void *owner,*group,*sacl,*dacl;}
        descriptor={1,0,4,0,0,0,&acl};
    struct {unsigned length; void *descriptor; int inherit;}
        attributes={sizeof(attributes),&descriptor,0};
    Handle map=CreateFileMappingW((Handle)(uintptr_t)-1,&attributes,4,0,4096,0);
    if (!map) ExitProcess(210);
    char *writer=MapViewOfFile(map,2,0,0,4096);
    const char *reader=MapViewOfFile(map,4,0,0,4096);
    if (!writer || !reader) ExitProcess(211);
    if(MapViewOfFileEx(map,4,0,0,4096,writer)||GetLastError()!=487)
        ExitProcess(240);
    if(!UnmapViewOfFile((void *)reader)||
       MapViewOfFileEx(map,4,0,0,4096,(void *)reader)!=reader||!CloseHandle(map))
        ExitProcess(241);
    writer[17]='z';
    if (!FlushViewOfFile(writer+17,0) || reader[17]!='z' ||
        FlushViewOfFile(writer,4097) || GetLastError()!=487) ExitProcess(212);
    if (!UnmapViewOfFile(writer) || FlushViewOfFile(writer,1) || GetLastError()!=487 ||
        !UnmapViewOfFile((void *)reader)) ExitProcess(213);
}
typedef struct {
    const void *const *vtable;
    unsigned progress, data, result, error;
    int status;
} FileProtocolSink;

static int bind_progress(FileProtocolSink *sink,unsigned status,const uint16_t *path){
    if(status!=14||!path||path[0]!=u'C'||path[1]!=u':') ExitProcess(295);
    ++sink->progress;
    return 0;
}
static int bind_data(FileProtocolSink *sink,unsigned flags,unsigned done,unsigned total){
    if((flags&5)!=5||!done||done!=total) ExitProcess(296);
    ++sink->data;
    return 0;
}
static int bind_result(FileProtocolSink *sink,int status,unsigned error,const uint16_t *text){
    if(text) ExitProcess(297);
    sink->status=status;
    sink->error=error;
    ++sink->result;
    return 0;
}
static void check_url_escape(void){
    typedef int (*Escape)(const uint16_t *,uint16_t *,unsigned *,unsigned);
    Handle shlwapi=GetModuleHandleW(u"shlwapi.dll");
    Escape escape=(Escape)GetProcAddress(shlwapi,"UrlEscapeW");
    static const uint16_t path[]=u"file:/C:/Program Files/a%20&.dll";
    static const uint16_t expected[]=u"file:///C:/Program%20Files/a%2520%26.dll";
    const unsigned needed=sizeof(expected)/sizeof(expected[0]);
    uint16_t output[80];
    unsigned capacity=4;
    if(!escape||escape(path,output,&capacity,0x1000)!=(int)0x80004003u||capacity!=needed)
        ExitProcess(308);
    capacity=sizeof(output)/sizeof(output[0]);
    if(escape(path,output,&capacity,0x1000)||capacity!=needed-1)ExitProcess(309);
    for(unsigned i=0;i<needed;++i)if(output[i]!=expected[i])ExitProcess(310);
}
typedef struct {
    uint64_t condition,lock;
    void (*acquire)(uint64_t *);
    void (*release)(uint64_t *);
    void (*wake)(uint64_t *);
    unsigned ready;
} ConditionProbe;
static unsigned condition_worker(void *argument){
    ConditionProbe *probe=argument;
    probe->acquire(&probe->lock);
    probe->ready=1;
    probe->wake(&probe->condition);
    probe->release(&probe->lock);
    return 0;
}
static void check_condition_variable(void){
    Handle kernel=GetModuleHandleW(u"kernel32.dll");
    ConditionProbe probe={0};
    probe.acquire=GetProcAddress(kernel,"AcquireSRWLockExclusive");
    probe.release=GetProcAddress(kernel,"ReleaseSRWLockExclusive");
    probe.wake=GetProcAddress(kernel,"WakeAllConditionVariable");
    int (*sleep)(uint64_t *,uint64_t *,unsigned,unsigned)=
        GetProcAddress(kernel,"SleepConditionVariableSRW");
    if(!probe.acquire||!probe.release||!probe.wake||!sleep)ExitProcess(343);
    probe.acquire(&probe.lock);
    if(sleep(&probe.condition,&probe.lock,0,0)||GetLastError()!=1460)ExitProcess(344);
    Handle worker=CreateThread(0,0,condition_worker,&probe,0,0);
    if(!worker)ExitProcess(345);
    while(!probe.ready)if(!sleep(&probe.condition,&probe.lock,4000,0))ExitProcess(346);
    probe.release(&probe.lock);
    if(WaitForSingleObject(worker,4000)||!CloseHandle(worker))ExitProcess(347);
}
static void check_automation_variant(void){
    typedef struct {uint16_t type,reserved[3];uint64_t value,extra;} Variant;
    Handle ole=LoadLibraryA("oleaut32.dll");
    int (*change)(Variant *,const Variant *,unsigned,uint16_t,uint16_t)=
        GetProcAddress(ole,(const char *)(uintptr_t)147);
    Variant source={.type=3,.value=128},target={.type=3,.value=777};
    if(!change||change(&target,&source,0x409,0,16)!=(int)0x8002000au||
       target.type!=3||target.value!=777)ExitProcess(365);
    if(change(&target,&source,0x409,0,11)||target.type!=11||
       (uint16_t)target.value!=65535)ExitProcess(366);
    if(change(&target,&target,0x409,0,21)||target.type!=21||target.value!=UINT64_MAX)
        ExitProcess(367);
    source.value=0xffffffffu;
    if(change(&target,&source,0x409,0,20)||target.type!=20||target.value!=UINT64_MAX)
        ExitProcess(368);
}
static void check_automation_array(void){
    typedef struct {
        uint16_t dimensions,features;
        uint32_t element_bytes,locks;
        uint32_t *data;
        struct {uint32_t count;int32_t lower;} bounds[2];
    } SafeArray;
    Handle ole=LoadLibraryA("oleaut32.dll");
    int (*descriptor)(uint16_t,unsigned,SafeArray **)=GetProcAddress(ole,(const char *)(uintptr_t)41);
    int (*allocate)(SafeArray *)=GetProcAddress(ole,(const char *)(uintptr_t)37);
    int (*get_type)(SafeArray *,uint16_t *)=GetProcAddress(ole,(const char *)(uintptr_t)77);
    int (*destroy)(SafeArray *)=GetProcAddress(ole,(const char *)(uintptr_t)16);
    SafeArray *array=0;
    uint16_t type=0;
    if(!descriptor||!allocate||!get_type||!destroy||
       descriptor(19,2,&array)||!array||array->dimensions!=2||array->data||
       get_type(array,&type)||type!=19)ExitProcess(356);
    array->element_bytes=4;
    array->bounds[0].count=4;
    array->bounds[0].lower=-2;
    array->bounds[1].count=3;
    if(allocate(array)||!array->data)ExitProcess(357);
    for(unsigned i=0;i<12;++i)if(array->data[i])ExitProcess(358);
    array->data[11]=0x1411;
    array->locks=1;
    if(destroy(array)!=(int)0x8002000du||array->data[11]!=0x1411)ExitProcess(359);
    array->locks=0;
    if(destroy(array))ExitProcess(360);
    SafeArray *(*vector)(uint16_t,int32_t,unsigned)=GetProcAddress(ole,(const char *)(uintptr_t)411);
    int (*put)(SafeArray *,const int32_t *,const void *)=GetProcAddress(ole,(const char *)(uintptr_t)26);
    int32_t index=-1;
    uint32_t value=0x1411;
    if(!vector||!put||!(array=vector(19,-2,3))||put(array,&index,&value)||
       array->data[1]!=value)ExitProcess(371);
    index=1;
    if(put(array,&index,&value)!=(int)0x8002000bu||destroy(array))ExitProcess(372);

}
static void check_automation_error_info(void){
    static const uint8_t iid[16]={0x20,0xb1,0xf2,0x1c,0x7d,0x54,0x1b,0x10,0x8e,0x65,8,0,0x2b,0x2b,0xd1,0x19};
    Handle ole=LoadLibraryA("oleaut32.dll");
    int (*create)(void **)=GetProcAddress(ole,(const char *)(uintptr_t)202);
    int (*set)(unsigned,void *)=GetProcAddress(ole,(const char *)(uintptr_t)201);
    int (*get)(unsigned,void **)=GetProcAddress(ole,(const char *)(uintptr_t)200);
    void (*free_string)(void *)=GetProcAddress(ole,"SysFreeString");
    void *builder=0,*published=0,*received=0;
    if(!create||!set||!get||!free_string||get(0,&received)!=1||received||
       create(&builder)||!builder)ExitProcess(352);
    const void *const *methods=*(const void *const **)builder;
    if(((int (*)(void *,const uint16_t *))methods[5])(builder,u"CoreCLR")||
       ((int (*)(void *,const void *,void **))methods[0])(builder,iid,&published)||
       !published||set(0,published))ExitProcess(353);
    ((unsigned (*)(void *))methods[2])(builder);
    methods=*(const void *const **)published;
    ((unsigned (*)(void *))methods[2])(published);
    uint16_t *description=0;
    if(get(0,&received)||received!=published||
       ((int (*)(void *,uint16_t **))methods[5])(received,&description)||
       !description||description[0]!='C'||description[6]!='R'||description[7])
        ExitProcess(354);
    free_string(description);
    ((unsigned (*)(void *))methods[2])(received);
    if(get(0,&received)!=1||received)ExitProcess(355);
}
static void check_decimal_currency(void){
    typedef struct {uint16_t reserved;uint8_t scale,sign;uint32_t high;uint64_t low;} Decimal;
    Handle ole=LoadLibraryA("oleaut32.dll");
    int (*convert)(const Decimal *,int64_t *)=GetProcAddress(ole,"VarCyFromDec");
    if(!convert||GetProcAddress(ole,(const char *)(uintptr_t)228)!=(void *)convert)ExitProcess(350);
    static const struct {Decimal value;int result;int64_t currency;} cases[]={
        {{0,5,0,0,25},0,2},{{0,5,0,0,35},0,4},{{0,5,128,0,35},0,-4},
        {{0,6,0,0,251},0,3},{{0,4,128,0,UINT64_C(0x8000000000000000)},0,INT64_MIN},
        {{0,4,0,0,UINT64_C(0x8000000000000000)},(int)0x8002000au,999},
        {{0,0,0,1,0},(int)0x8002000au,999},{{0,31,0,0,1},(int)0x80070057u,999}
    };
    for(unsigned i=0;i<sizeof(cases)/sizeof(*cases);++i){
        int64_t currency=999;
        if(convert(&cases[i].value,&currency)!=cases[i].result||currency!=cases[i].currency)
            ExitProcess(351);
    }
}
typedef struct {const void *const *methods;unsigned refs,seen;} TestInitializeSpy;
static unsigned spy_add(TestInitializeSpy *spy){return ++spy->refs;}
static unsigned spy_drop(TestInitializeSpy *spy){return --spy->refs;}
static int spy_query(TestInitializeSpy *spy,const uint8_t *iid,void **out){
    *out=0;
    if(iid[0]!=0x34||iid[8]!=0xc0||iid[15]!=0x46)return (int)0x80004002u;
    spy_add(spy);
    *out=spy;
    return 0;
}
static int spy_before_init(TestInitializeSpy *spy,unsigned flags,unsigned refs){
    if(flags||refs||spy->seen!=0)ExitProcess(373);
    ++spy->seen;
    return 0;
}
static int spy_after_init(TestInitializeSpy *spy,int status,unsigned flags,unsigned refs){
    if(status||flags||refs!=1||spy->seen!=1)ExitProcess(374);
    ++spy->seen;
    return status;
}
static int spy_before_uninit(TestInitializeSpy *spy,unsigned refs){
    if(refs!=1||spy->seen!=2)ExitProcess(375);
    ++spy->seen;
    return 0;
}
static int spy_after_uninit(TestInitializeSpy *spy,unsigned refs){
    if(refs||spy->seen!=3)ExitProcess(376);
    ++spy->seen;
    return 0;
}
static void check_initialize_spy(Handle ole,int (*initialize)(void *,unsigned),
                                 void (*uninitialize)(void)){
    static const void *const methods[]={spy_query,spy_add,spy_drop,spy_before_init,
        spy_after_init,spy_before_uninit,spy_after_uninit};
    int (*register_spy)(void *,uint64_t *)=GetProcAddress(ole,"CoRegisterInitializeSpy");
    int (*revoke_spy)(uint64_t)=GetProcAddress(ole,"CoRevokeInitializeSpy");
    TestInitializeSpy spy={methods,1,0};
    uint64_t cookie=0;
    if(!register_spy||!revoke_spy||register_spy(&spy,&cookie)||!cookie||
       spy.refs!=2||initialize(0,0))ExitProcess(377);
    uninitialize();
    if(spy.seen!=4||revoke_spy(cookie)||spy.refs!=1||
       revoke_spy(cookie)!=(int)0x80070057u)ExitProcess(378);
}
typedef struct {const void *const *methods;unsigned refs;} TestMarshaler;
typedef struct {const void *const *methods;unsigned used,cursor;uint8_t bytes[64];} TestMarshalStream;
static int test_marshal_query(TestMarshaler *self,const uint8_t *iid,void **out){
    *out=0;
    if(iid[0]!=3||iid[8]!=0xc0||iid[15]!=0x46)return (int)0x80004002u;
    ++self->refs;
    *out=self;
    return 0;
}
static unsigned test_marshal_release(TestMarshaler *self){return --self->refs;}
static int test_marshal_class(TestMarshaler *self,const void *iid,void *object,
                             unsigned destination,void *reserved,unsigned flags,uint8_t *out){
    if(self!=object||!iid||(destination!=3&&destination!=0)||reserved||flags)return (int)0x80070057u;
    for(unsigned i=0;i<16;++i)out[i]=i?0:0x12;
    return 0;
}
static int test_marshal_size(TestMarshaler *self,const void *iid,void *object,
                            unsigned destination,void *reserved,unsigned flags,unsigned *out){
    if(self!=object||!iid||(destination!=3&&destination!=0)||reserved||flags)return (int)0x80070057u;
    *out=4;
    return 0;
}
static int test_marshal_read(TestMarshalStream *stream,uint8_t *data,unsigned count,unsigned *read){
    unsigned available=stream->used-stream->cursor;
    unsigned bytes=count<available?count:available;
    for(unsigned i=0;i<bytes;++i)data[i]=stream->bytes[stream->cursor+i];
    stream->cursor+=bytes;
    *read=bytes;
    return bytes==count?0:1;
}
static int test_marshal_write(TestMarshalStream *stream,const uint8_t *data,
                             unsigned count,unsigned *written){
    if(count>sizeof(stream->bytes)-stream->used)return (int)0x80030070u;
    for(unsigned i=0;i<count;++i)stream->bytes[stream->used+i]=data[i];
    stream->used+=count;
    *written=count;
    return 0;
}
static int test_marshal_payload(TestMarshaler *self,TestMarshalStream *stream,const void *iid,
                               void *object,unsigned destination,void *reserved,unsigned flags){
    unsigned bytes=0,written=0;
    int status=test_marshal_size(self,iid,object,destination,reserved,flags,&bytes);
    if(status)return status;
    static const uint8_t payload[]={1,4,1,1};
    return ((int (*)(void *,const uint8_t *,unsigned,unsigned *))stream->methods[4])(stream,payload,bytes,&written);
}
static void check_custom_marshal(Handle ole){
    static const void *const marshal_methods[]={test_marshal_query,0,test_marshal_release,
        test_marshal_class,test_marshal_size,test_marshal_payload};
    static const void *const stream_methods[]={0,0,0,test_marshal_read,test_marshal_write};
    static const uint8_t iid[16]={0x13},unknown[16]={0,0,0,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
    TestMarshaler object={marshal_methods,1};
    TestMarshalStream stream={.methods=stream_methods};
    int (*size)(unsigned *,const void *,void *,unsigned,void *,unsigned)=
        GetProcAddress(ole,"CoGetMarshalSizeMax");
    int (*marshal)(void *,const void *,void *,unsigned,void *,unsigned)=
        GetProcAddress(ole,"CoMarshalInterface");
    unsigned bytes=0;
    if(!size||!marshal||size(&bytes,iid,&object,3,0,0)||bytes!=52||
       marshal(&stream,iid,&object,3,0,0)||stream.used!=bytes||object.refs!=1||
       stream.bytes[0]!=0x4d||stream.bytes[3]!=0x57||stream.bytes[4]!=4||
       stream.bytes[8]!=0x13||stream.bytes[24]!=0x12||stream.bytes[39]!=0||
       stream.bytes[48]!=1||stream.bytes[49]!=4)ExitProcess(389);
    int (*unmarshal)(void *,const void *,void **)=GetProcAddress(ole,"CoUnmarshalInterface");
    int (*release_data)(void *)=GetProcAddress(ole,"CoReleaseMarshalData");
    void *result=0;
    if(!unmarshal||!release_data||unmarshal(&stream,unknown,&result)||!result||
       stream.cursor!=stream.used)ExitProcess(390);
    const void *const *result_methods=*(const void *const **)result;
    if(((unsigned (*)(void *))result_methods[3])(result)!=0x1411||
       ((unsigned (*)(void *))result_methods[2])(result))ExitProcess(393);
    stream.cursor=0;
    if(release_data(&stream)||stream.cursor!=stream.used)ExitProcess(394);
    stream.cursor=0;
    stream.bytes[24]=0x91;
    if(unmarshal(&stream,unknown,&result)!=(int)0x80040154u||result)ExitProcess(395);

    stream.cursor=0;
    stream.bytes[0]=0;
    if(release_data(&stream)!=(int)0x8001011du)ExitProcess(391);
    stream.cursor=0;
    stream.used=8;
    if(unmarshal(&stream,iid,&result)!=(int)0x8001011du||result)ExitProcess(392);

}
static const uint8_t ftm_unknown[16]={0,0,0,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
typedef struct {const void *const *methods;unsigned refs;void *marshaler;} TestFreeObject;
typedef struct {
    int (*initialize)(void *,unsigned);
    void (*uninitialize)(void);
    int (*unmarshal)(void *,const void *,void **);
    TestMarshalStream *stream;
    TestFreeObject *expected;
} FreeTransfer;
static unsigned ftm_add(TestFreeObject *object){return ++object->refs;}
static unsigned ftm_drop(TestFreeObject *object){return --object->refs;}
static int ftm_query(TestFreeObject *object,const uint8_t *iid,void **out){
    *out=0;
    if(iid[0]==3){
        const void *const *methods=*(const void *const **)object->marshaler;
        return ((int (*)(void *,const void *,void **))methods[0])(object->marshaler,iid,out);
    }
    for(unsigned i=0;i<16;++i)if(iid[i]!=ftm_unknown[i])return (int)0x80004002u;
    ftm_add(object);
    *out=object;
    return 0;
}
static unsigned ftm_receive(void *argument){
    FreeTransfer *transfer=argument;
    void *received=0;
    if(transfer->initialize(0,0)||transfer->unmarshal(transfer->stream,ftm_unknown,&received)||
       received!=transfer->expected||ftm_drop(received)!=1)ExitProcess(396);
    transfer->uninitialize();
    return 0;
}
static void check_free_marshal(Handle ole,int (*initialize)(void *,unsigned),
                               void (*uninitialize)(void)){
    static const void *const object_methods[]={ftm_query,ftm_add,ftm_drop};
    static const void *const stream_methods[]={0,0,0,test_marshal_read,test_marshal_write};
    int (*create)(void *,void **)=GetProcAddress(ole,"CoCreateFreeThreadedMarshaler");
    int (*marshal)(void *,const void *,void *,unsigned,void *,unsigned)=
        GetProcAddress(ole,"CoMarshalInterface");
    int (*unmarshal)(void *,const void *,void **)=GetProcAddress(ole,"CoUnmarshalInterface");
    int (*release_data)(void *)=GetProcAddress(ole,"CoReleaseMarshalData");
    TestFreeObject object={object_methods,1,0};
    TestMarshalStream stream={.methods=stream_methods};
    if(!create||!marshal||!unmarshal||!release_data||create(&object,&object.marshaler)||
       !object.marshaler||marshal(&stream,ftm_unknown,&object,3,0,0)||object.refs!=2)
        ExitProcess(397);
    FreeTransfer transfer={initialize,uninitialize,unmarshal,&stream,&object};
    Handle thread=CreateThread(0,0,ftm_receive,&transfer,0,0);
    if(!thread||WaitForSingleObject(thread,1000)||!CloseHandle(thread)||object.refs!=1)
        ExitProcess(398);
    stream.cursor=0;
    void *result=0;
    if(unmarshal(&stream,ftm_unknown,&result)!=(int)0x800401fdu||result)ExitProcess(399);
    stream.cursor=stream.used=0;
    if(marshal(&stream,ftm_unknown,&object,3,0,0)||object.refs!=2||
       release_data(&stream)||object.refs!=1)ExitProcess(400);
    const void *const *methods=*(const void *const **)object.marshaler;
    if(((unsigned (*)(void *))methods[2])(object.marshaler))ExitProcess(401);
}
static void check_dependency_graph(void){
    static const struct {const char *dll;unsigned error;} cases[]={
        {"DependencyBadVersion.dll",1150},
        {"DependencyBadArch.dll",216},
        {"DependencyCycle.dll",1059},
        {"DependencyMissing.dll",126},
        {"DependencyOptional.dll",0},
        {"DependencyGood.dll",0},
    };
    for(unsigned i=0;i<sizeof(cases)/sizeof(*cases);++i){
        Handle module=LoadLibraryA(cases[i].dll);
        if(cases[i].error){
            if(module||GetLastError()!=cases[i].error)ExitProcess(481+i);
        }else if(!module||!GetProcAddress(module,"callback_counts")||!FreeLibrary(module))
            ExitProcess(481+i);
    }
    static const char pass[]="M1411_PRIVATE_DEPENDENCY_GRAPH_PASS\n";
    unsigned bytes=0;
    if(!WriteFile(GetStdHandle(-11),pass,sizeof(pass)-1,&bytes,0)||bytes!=sizeof(pass)-1)
        ExitProcess(487);
}

typedef int64_t (*dependency_window_proc)(Handle,unsigned,Handle,int64_t);
static dependency_window_proc dependency_default_proc;
static void (*dependency_quit)(int);
static int64_t dependency_window_message(Handle window,unsigned message,Handle wp,int64_t lp){
    if(message==0x202||(message==0x100&&wp==13)){
        check_dependency_graph();
        dependency_quit(0);
        return 0;
    }
    return dependency_default_proc(window,message,wp,lp);
}
static void run_dependency_window(void){
    typedef struct {
        unsigned style;
        dependency_window_proc proc;
        int class_extra,window_extra;
        Handle instance,icon,cursor,background;
        const uint16_t *menu,*name;
    } window_class;
    typedef struct {Handle window;unsigned message,pad;Handle wp;int64_t lp;unsigned time;int x,y;unsigned reserved;} window_message;
    Handle ui=LoadLibraryA("user32.dll");
    Handle (*register_class)(const window_class *)=GetProcAddress(ui,"RegisterClassW");
    Handle (*create_window)(unsigned,const uint16_t *,const uint16_t *,unsigned,
        int,int,int,int,Handle,Handle,Handle,void *)=GetProcAddress(ui,"CreateWindowExW");
    int (*get_message)(window_message *,Handle,unsigned,unsigned)=GetProcAddress(ui,"GetMessageW");
    int64_t (*dispatch)(const window_message *)=GetProcAddress(ui,"DispatchMessageW");
    int (*destroy)(Handle)=GetProcAddress(ui,"DestroyWindow");
    dependency_default_proc=GetProcAddress(ui,"DefWindowProcW");
    dependency_quit=GetProcAddress(ui,"PostQuitMessage");
    window_class cls={.proc=dependency_window_message,.name=u"DependencyActivationFixture"};
    if(!register_class||!create_window||!get_message||!dispatch||!destroy||
       !dependency_default_proc||!dependency_quit||!register_class(&cls))ExitProcess(488);
    Handle window=create_window(0,cls.name,u"Dependency activation fixture",0x10cf0000,
        180,100,560,360,0,0,0,0);
    if(!window)ExitProcess(489);
    static const char ready[]="M1411_DEPENDENCY_WINDOW_READY\n";
    unsigned bytes=0;
    if(!WriteFile(GetStdHandle(-11),ready,sizeof(ready)-1,&bytes,0)||bytes!=sizeof(ready)-1)
        ExitProcess(490);
    window_message message;
    int status;
    while((status=get_message(&message,0,0,0))>0)dispatch(&message);
    if(status<0||!destroy(window))ExitProcess(491);
    ExitProcess(0);
}

static void check_flat_file_mapping(void){
    static const uint16_t name[]=u"C:\\Program Files\\7-Zip\\ComFixture.tlb";
    Handle execute_only=CreateFileW(name,0x20000000u,5,0,3,0x80,0);
    unsigned bytes=0;
    char byte=0;
    if(execute_only==UINT64_MAX||ReadFile(execute_only,&byte,1,&bytes,0)||
       GetLastError()!=5||CreateFileW(name,0x80000000u,0,0,3,0,0)!=UINT64_MAX||
       GetLastError()!=32||!CloseHandle(execute_only))ExitProcess(424);
    Handle file=CreateFileW(name,0xa0000000u,5,0,3,0x80,0);
    Handle read_only=CreateFileW(name,0x80000000u,5,0,3,0x80,0);
    if(read_only==UINT64_MAX||CreateFileMappingW(read_only,0,0x20,0,0,0)||
       GetLastError()!=5||!CloseHandle(read_only))ExitProcess(425);
    Handle section=CreateFileMappingW(file,0,0x20,0,0,0);
    if(file==UINT64_MAX||!section||!CloseHandle(file))ExitProcess(422);
    const uint8_t *view=MapViewOfFile(section,4,0,0,0);
    if(!view||!CloseHandle(section)||view[0]!='M'||view[1]!='S'||
       view[2]!='F'||view[3]!='T'||!UnmapViewOfFile((void *)view))ExitProcess(423);
}
typedef struct {unsigned type,state,accepted,exit_code,service_exit,checkpoint,wait_hint;} probe_service_status;
static const uint16_t service_pipe[]=u"\\\\.\\pipe\\EngacerServiceFixture";
static unsigned service_owner_signature(void){
    uint16_t path[260];
    unsigned length=GetModuleFileNameW(0,path,260);
    if(!length||length>=260)ExitProcess(462);
    while(length&&path[length-1]!=92)--length;
    unsigned hash=2166136261u;
    for(unsigned i=0;i<length;++i)hash=(hash^path[i])*16777619u;
    return hash;
}
static void exchange_service_pipe(void){
    Handle pipe=CreateFileW(service_pipe,0xc0000000u,0,0,3,0,0);
    if(pipe==(Handle)-1)ExitProcess(463);
    unsigned signature=0,count=0;
    if(!WriteFile(pipe,"?",1,&count,0)||count!=1||
       !ReadFile(pipe,&signature,sizeof(signature),&count,0)||count!=sizeof(signature)||
       signature!=service_owner_signature()||!CloseHandle(pipe))ExitProcess(464);
}

static Handle service_stop_event;
#ifdef GPU_SERVICE_COLOR1413
__declspec(dllimport) Handle EngacerGpuCreateContext(void);
__declspec(dllimport) int EngacerGpuClear(Handle,unsigned);
__declspec(dllimport) int EngacerGpuReadPixels(Handle,unsigned *,unsigned);
__declspec(dllimport) int EngacerGpuDeleteContext(Handle);

static void check_service_gpu1413(Handle gpu){
    unsigned pixels[16];
    if(!EngacerGpuReadPixels(gpu,pixels,16))ExitProcess(493);
    for(unsigned i=0;i<16;++i)if(pixels[i]!=GPU_SERVICE_COLOR1413)ExitProcess(494);
}
#endif
#ifdef AUDIO_SERVICE_OWNER1413
__declspec(dllimport) int PlaySoundW(const uint16_t *,Handle,unsigned);
#endif
static void service_probe_handler(unsigned control){
    if(control==1)SetEvent(service_stop_event);
}
static void service_probe_main(unsigned argc,uint16_t **args){
    if(argc!=1||!args[0]||args[0][0]!='E')ExitProcess(442);
    Handle advapi=LoadLibraryA("advapi32.dll");
    Handle (*register_handler)(const uint16_t *,void (*)(unsigned))=
        GetProcAddress(advapi,"RegisterServiceCtrlHandlerW");
    int (*report)(Handle,const probe_service_status *)=GetProcAddress(advapi,"SetServiceStatus");
    if(!register_handler||!report)ExitProcess(449);
    service_stop_event=CreateEventW(0,1,0,0);
    if(!service_stop_event)ExitProcess(454);
    Handle pipe=CreateNamedPipeW(service_pipe,3,8,1,512,512,50,0);
    if(pipe==(Handle)-1)ExitProcess(465);
    Handle status_handle=register_handler(args[0],service_probe_handler);
#ifdef GPU_SERVICE_COLOR1413
    Handle gpu=EngacerGpuCreateContext();
    if(!gpu||!EngacerGpuClear(gpu,GPU_SERVICE_COLOR1413))ExitProcess(495);
    check_service_gpu1413(gpu);
#endif
#ifdef AUDIO_SERVICE_OWNER1413
    if(!PlaySoundW(u"C:\\Program Files\\7-Zip\\Arbitration1413.wav",0,0x20003))ExitProcess(497);
#endif
    probe_service_status status={.type=16,.state=4,.accepted=1};
    if(!status_handle||!report(status_handle,&status))ExitProcess(450);
    if(!ConnectNamedPipe(pipe,0)&&GetLastError()!=535)ExitProcess(466);
    unsigned count=0,signature=service_owner_signature();
    char request=0;
    if(!ReadFile(pipe,&request,1,&count,0)||count!=1||request!='?')ExitProcess(467);
#ifdef GPU_SERVICE_COLOR1413
    check_service_gpu1413(gpu);
#endif
    if(!WriteFile(pipe,&signature,sizeof(signature),&count,0)||count!=sizeof(signature))
        ExitProcess(467);
    static const char pass[]="M1411_PRIVATE_SCM_DISPATCH_PASS\n";
    unsigned bytes=0;
    if(!WriteFile(GetStdHandle(-11),pass,sizeof(pass)-1,&bytes,0))ExitProcess(443);
    if(WaitForSingleObject(service_stop_event,10000)!=0)ExitProcess(455);
#ifdef GPU_SERVICE_COLOR1413
    if(!EngacerGpuDeleteContext(gpu))ExitProcess(496);
#endif
    CloseHandle(service_stop_event);
    CloseHandle(pipe);
    status.state=1;
    status.accepted=0;
    if(!report(status_handle,&status))ExitProcess(451);
}
static void service_probe_dispatch(void){
    static const uint16_t leaf[]=u"service-probe.exe";
    uint16_t module[260];
    unsigned length=GetModuleFileNameW(0,module,260),units=sizeof(leaf)/sizeof(*leaf)-1;
    if(length<units||length>=260)return;
    for(unsigned i=0;i<units;++i)if(module[length-units+i]!=leaf[i])return;
    typedef struct {const uint16_t *name;void (*entry)(unsigned,uint16_t **);} service;
    const service table[]={{u"EngacerServiceFixture",service_probe_main},{0,0}};
    int (*dispatch)(const service *)=GetProcAddress(LoadLibraryA("advapi32.dll"),"StartServiceCtrlDispatcherW");
    ExitProcess(dispatch&&dispatch(table)?0:445);
}

static void check_service_registration(int mode){
    Handle advapi=LoadLibraryA("advapi32.dll");
    Handle (*manager)(const uint16_t *,const uint16_t *,unsigned)=
        GetProcAddress(advapi,"OpenSCManagerW");
    Handle (*open)(Handle,const uint16_t *,unsigned)=GetProcAddress(advapi,"OpenServiceW");
    Handle (*create)(Handle,const uint16_t *,const uint16_t *,unsigned,unsigned,unsigned,
                     unsigned,const uint16_t *,const uint16_t *,unsigned *,const uint16_t *,
                     const uint16_t *,const uint16_t *)=GetProcAddress(advapi,"CreateServiceW");
    int (*start)(Handle,unsigned,const uint16_t *const *)=GetProcAddress(advapi,"StartServiceW");
    int (*query)(Handle,probe_service_status *)=GetProcAddress(advapi,"QueryServiceStatus");
    int (*control)(Handle,unsigned,probe_service_status *)=GetProcAddress(advapi,"ControlService");
    int (*close)(Handle)=GetProcAddress(advapi,"CloseServiceHandle");
    if(!manager||!open||!create||!start||!query||!control||!close)ExitProcess(431);
    static const uint16_t name[]=u"EngacerServiceFixture";
    static const uint16_t service_leaf[]=u"service-probe.exe";
    uint16_t path[260];
    unsigned length=GetModuleFileNameW(0,path,260);
    if(!length||length>=260)ExitProcess(461);
    while(length&&path[length-1]!=92)--length;
    if(!length||length+sizeof(service_leaf)/sizeof(*service_leaf)>260)ExitProcess(461);
    for(unsigned i=0;i<sizeof(service_leaf)/sizeof(*service_leaf);++i)path[length+i]=service_leaf[i];
    static const uint16_t foreign[]=u"C:\\Users\\Owner\\Downloads\\foreign.exe";
    Handle read_only=manager(0,0,1),writer=manager(0,0,3);
    if(!read_only||!writer)ExitProcess(432);
    if(!mode){
        if(open(read_only,name,1)||GetLastError()!=1060)ExitProcess(436);
        if(create(read_only,name,0,1,16,3,1,path,0,0,0,0,0)||GetLastError()!=5)
            ExitProcess(437);
        if(create(writer,name,0,1,16,3,1,foreign,0,0,0,0,0)||GetLastError()!=5)
            ExitProcess(438);
        Handle service=create(writer,name,0,1,16,3,1,path,0,0,0,0,0);
        if(!service)ExitProcess(439);
        if(!close(service)||close(service)||GetLastError()!=6)ExitProcess(440);
        if(create(writer,name,0,1,16,3,1,path,0,0,0,0,0)||GetLastError()!=1073)
            ExitProcess(441);
    }
    Handle reopened=open(read_only,name,1);
    if(!reopened||start(reopened,0,0)||GetLastError()!=5||!close(reopened))ExitProcess(434);
    reopened=open(writer,name,52);
    probe_service_status status;
    if(!reopened||!query(reopened,&status))ExitProcess(446);
    if(mode==3){
        if(status.state!=4||!status.accepted)ExitProcess(492);
    }else if(status.state!=1||!start(reopened,0,0))ExitProcess(446);
    void (*sleep)(unsigned)=GetProcAddress(LoadLibraryA("kernel32.dll"),"Sleep");
    if(!sleep)ExitProcess(444);
    for(unsigned i=0;i<50;++i){
        if(!query(reopened,&status))ExitProcess(452);
        if(status.state==4)break;
        sleep(10);
    }
    if(status.state!=4)ExitProcess(453);
    if(start(reopened,0,0)||GetLastError()!=1056)ExitProcess(447);
    unsigned cycles=mode==2?0:mode==3?1:2;
    for(unsigned cycle=0;cycle<cycles;++cycle){
        exchange_service_pipe();
        if(!control(reopened,1,&status)||status.state!=4)ExitProcess(456);
        for(unsigned i=0;i<100;++i){
            if(!query(reopened,&status))ExitProcess(457);
            if(status.state==1)break;
            sleep(10);
        }
        if(status.state!=1)ExitProcess(458);
        if(cycle+1<cycles){
            unsigned started=0;
            for(unsigned i=0;i<100&&!started;++i){
                started=start(reopened,0,0);
                if(!started&&GetLastError()!=1056)ExitProcess(459);
                if(!started)sleep(10);
            }
            if(!started)ExitProcess(460);
            for(unsigned i=0;i<100;++i){
                if(!query(reopened,&status))ExitProcess(457);
                if(status.state==4)break;
                sleep(10);
            }
            if(status.state!=4)ExitProcess(453);
        }
    }
    if(!close(reopened)||!close(read_only)||!close(writer))ExitProcess(448);
    static const char normal[]="M1411_PRIVATE_SCM_REGISTRATION_PASS\n";
    static const char started[]="M1411_BACKGROUND_SERVICE_STARTED\n";
    static const char stopped[]="M1411_BACKGROUND_SERVICE_STOPPED\n";
    const char *pass=mode==2?started:mode==3?stopped:normal;
    unsigned bytes=0,n=0;
    while(pass[n])++n;
    if(!WriteFile(GetStdHandle(-11),pass,n,&bytes,0)||bytes!=n)
        ExitProcess(435);
}

static int service_client_mode(void){
    static const uint16_t *const names[]={
        u"service-client.exe",u"service-reopen.exe",u"service-start.exe",u"service-stop.exe"
    };
    uint16_t path[260];
    unsigned length=GetModuleFileNameW(0,path,260),start=length;
    if(!length||length>=260)return 0;
    while(start&&path[start-1]!=92)--start;
    unsigned units=length-start+1;
    for(unsigned i=0;i<sizeof(names)/sizeof(*names);++i){
        unsigned n=0;
        while(n<units&&path[start+n]==names[i][n]&&names[i][n])++n;
        if(n+1==units&&!names[i][n])return i+1;
    }
    return 0;
}

typedef struct {const void *const *methods;unsigned refs;} local_probe_factory;
static unsigned local_probe_add(local_probe_factory *object){return ++object->refs;}
static unsigned local_probe_release(local_probe_factory *object){return --object->refs;}
static int local_probe_query(local_probe_factory *object,const uint8_t *id,void **out){
    *out=0;
    if(id[0]!=1)return (int)0x80004002u;
    *out=object;
    local_probe_add(object);
    return 0;
}
static int broker_probe_create(void *factory,void *outer,const uint8_t *iid,void **out){
    (void)factory;
    static const void *const methods[]={test_marshal_query,0,test_marshal_release,
        test_marshal_class,test_marshal_size,test_marshal_payload};
    static TestMarshaler object={methods,0};
    *out=0;
    if(outer||iid[0]!=0x13)return (int)0x80004002u;
    ++object.refs;
    *out=&object;
    return 0;
}
static void broker_probe_dispatch(void){
    static const uint16_t leaf[]=u"com-server.exe";
    uint16_t path[260];
    unsigned length=GetModuleFileNameW(0,path,260),units=sizeof(leaf)/sizeof(*leaf)-1;
    if(length<units||length>=260)return;
    for(unsigned i=0;i<units;++i)if(path[length-units+i]!=leaf[i])return;
    Handle ole=LoadLibraryA("ole32.dll");
    int (*initialize)(void *,unsigned)=GetProcAddress(ole,"CoInitializeEx");
    int (*registration)(const void *,void *,unsigned,unsigned,unsigned *)=
        GetProcAddress(ole,"CoRegisterClassObject");
    int (*revoke)(unsigned)=GetProcAddress(ole,"CoRevokeClassObject");
    static const uint8_t clsid[16]={0x88};
    static const void *const methods[]={local_probe_query,local_probe_add,local_probe_release,broker_probe_create};
    local_probe_factory factory={methods,1};
    unsigned cookie=0;
    if(!initialize||!registration||!revoke||initialize(0,0)<0||
       registration(clsid,&factory,4,1,&cookie)||!cookie||revoke(cookie))ExitProcess(472);
    ExitProcess(0);
}

static void check_local_com_registration(Handle ole){
    int (*register_class)(const void *,void *,unsigned,unsigned,unsigned *)=
        GetProcAddress(ole,"CoRegisterClassObject");
    int (*revoke)(unsigned)=GetProcAddress(ole,"CoRevokeClassObject");
    int (*get)(const void *,unsigned,const void *,const void *,void **)=
        GetProcAddress(ole,"CoGetClassObject");
    static const uint8_t clsid[16]={0x88},iid[16]={1,0,0,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
    static const void *const methods[]={local_probe_query,local_probe_add,local_probe_release};
    local_probe_factory factory={methods,1};
    void *object=0;
    unsigned cookie=0;
    if(!register_class||!revoke||!get||get(clsid,4,0,iid,&object)!=(int)0x80040154u||object)
        ExitProcess(468);
    if(register_class(clsid,&factory,4,1,&cookie)||!cookie||factory.refs!=2||
       get(clsid,4,0,iid,&object)||object!=&factory||factory.refs!=3)
        ExitProcess(469);
    if(local_probe_release(object)!=2||revoke(cookie)||factory.refs!=1||
       get(clsid,4,0,iid,&object)!=(int)0x80040154u||object||
       revoke(cookie)!=(int)0x80070057u)ExitProcess(470);
    static const char pass[]="M1411_LOCAL_COM_CLASS_REGISTRATION_PASS\n";
    unsigned bytes=0;
    if(!WriteFile(GetStdHandle(-11),pass,sizeof(pass)-1,&bytes,0)||bytes!=sizeof(pass)-1)
        ExitProcess(471);
}

static void check_broker_pair(int persisted,int owns_apartment){
    Handle ole=LoadLibraryA("ole32.dll"),advapi=LoadLibraryA("advapi32.dll"),key=0;
    int (*initialize)(void *,unsigned)=GetProcAddress(ole,"CoInitializeEx");
    void (*uninitialize)(void)=GetProcAddress(ole,"CoUninitialize");
    int (*create)(const void *,void *,unsigned,const void *,void **)=GetProcAddress(ole,"CoCreateInstance");
    int (*reg_create)(Handle,const uint16_t *,unsigned,void *,unsigned,unsigned,void *,Handle *,unsigned *)=
        GetProcAddress(advapi,"RegCreateKeyExW");
    int (*reg_set)(Handle,const uint16_t *,unsigned,unsigned,const void *,unsigned)=
        GetProcAddress(advapi,"RegSetValueExW");
    int (*reg_close)(Handle)=GetProcAddress(advapi,"RegCloseKey");
    static const uint8_t iid[16]={0x13},other_iid[16]={0x14};
    static const uint16_t server[]=u"com-server.exe",dll[]=u"ComFixture.dll",both[]=u"Both";
    static const uint16_t marshal_key[]=u"Software\\Classes\\CLSID\\{00000012-0000-0000-0000-000000000000}\\InprocServer32";
    void *object=0;
    if(!initialize||!uninitialize||!create||!reg_create||!reg_set||!reg_close||(owns_apartment&&initialize(0,2)<0))
        ExitProcess(478);
    uint16_t directory[260],command[264],marshal_path[260];
    unsigned length=GetModuleFileNameW(0,directory,260);
    if(!length||length>=260)ExitProcess(479);
    while(length&&directory[length-1]!=92)--length;
    if(!length||length+16>=260)ExitProcess(479);
    command[0]=34;
    for(unsigned n=0;n<length;++n){
        command[n+1]=directory[n];
        marshal_path[n]=directory[n];
    }
    unsigned units=sizeof(server)/sizeof(*server)-1;
    for(unsigned n=0;n<units;++n)command[length+n+1]=server[n];
    command[length+units+1]=34;
    command[length+units+2]=0;
    for(unsigned n=0;n<sizeof(dll)/sizeof(*dll);++n)marshal_path[length+n]=dll[n];
    if(!persisted&&(reg_create(0x80000001u,marshal_key,0,0,0,2,0,&key,0)||
       reg_set(key,u"",0,1,marshal_path,(length+sizeof(dll)/sizeof(*dll))*2)||
       reg_set(key,u"ThreadingModel",0,1,both,sizeof(both))||reg_close(key)))ExitProcess(480);
    static const uint16_t local_key[]=u"Software\\Classes\\CLSID\\{00000088-0000-0000-0000-000000000000}\\LocalServer32";
    static const uint8_t local_clsid[16]={0x88};
    if(!persisted&&(create(local_clsid,0,4,iid,&object)!=(int)0x80040154u||object||
       reg_create(0x80000001u,local_key,0,0,0,2,0,&key,0)))ExitProcess(473);
    if(!persisted){
        static const uint16_t foreign[]=u"\"C:\\Users\\Owner\\Downloads\\foreign.exe\"";
        command[length+1]='x';
        if(reg_set(key,u"",0,1,command,(length+units+3)*2)||
           create(local_clsid,0,4,iid,&object)!=(int)0x80070002u||object||
           reg_set(key,u"",0,1,foreign,sizeof(foreign))||
           create(local_clsid,0,4,iid,&object)!=(int)0x80070005u||object)ExitProcess(477);
        command[length+1]=server[0];
        if(reg_set(key,u"",0,1,command,(length+units+3)*2)||reg_close(key))ExitProcess(473);
    }
    if(create(local_clsid,0,4,other_iid,&object)!=(int)0x80004002u||object)
        ExitProcess(477);
    for(unsigned attempt=0;attempt<2;++attempt){
        if(create(local_clsid,0,4,iid,&object)||!object)ExitProcess(474);
        const void *const *methods=*(const void *const **)object;
        if(((unsigned (*)(void *))methods[3])(object)!=0x1411||
           ((unsigned (*)(void *))methods[2])(object))ExitProcess(475);
    }
    static const char broker_pass[]="M1411_LOCAL_COM_BROKER_PASS\n";
    unsigned broker_bytes=0;
    if(!WriteFile(GetStdHandle(-11),broker_pass,sizeof(broker_pass)-1,&broker_bytes,0)||
       broker_bytes!=sizeof(broker_pass)-1)ExitProcess(476);
    if(owns_apartment)uninitialize();
}

static void check_progid_guid(void){
    static const uint16_t key_name[]=u"Software\\Classes\\Engacer.Fixture.1\\CLSID";
    static const uint16_t text[]=u"{00112233-4455-6677-8899-AABBCCDDEEFF}";
    static const uint8_t expected[]={0x33,0x22,0x11,0,0x55,0x44,0x77,0x66,
                                    0x88,0x99,0xaa,0xbb,0xcc,0xdd,0xee,0xff};
    Handle ole=LoadLibraryA("ole32.dll"),advapi=LoadLibraryA("advapi32.dll"),key=0;
    int (*resolve)(const uint16_t *,void *)=GetProcAddress(ole,"CLSIDFromProgID");
    int (*create)(Handle,const uint16_t *,unsigned,void *,unsigned,unsigned,void *,Handle *,unsigned *)=
        GetProcAddress(advapi,"RegCreateKeyExW");
    int (*set)(Handle,const uint16_t *,unsigned,unsigned,const void *,unsigned)=
        GetProcAddress(advapi,"RegSetValueExW");
    int (*close)(Handle)=GetProcAddress(advapi,"RegCloseKey");
    uint8_t actual[16];
    if(!resolve||!create||!set||!close||create(0x80000001u,key_name,0,0,0,2,0,&key,0)||
       set(key,u"",0,1,text,sizeof(text))||close(key)||resolve(u"Engacer.Fixture.1",actual))ExitProcess(381);
    for(unsigned i=0;i<16;++i)if(actual[i]!=expected[i])ExitProcess(382);
    static const char pass[]="M1411_PRIVATE_PROGID_GUID_PASS\n";
    unsigned count=0;
    if(!WriteFile(GetStdHandle(-11),pass,sizeof(pass)-1,&count,0)||count!=sizeof(pass)-1)ExitProcess(382);
}

static void check_private_com(void){
    static const uint8_t clsid[16]={0x12},iid[16]={0x13},other_iid[16]={0x14};
    static const uint16_t key_name[]=u"Software\\Classes\\CLSID\\{00000012-0000-0000-0000-000000000000}\\InprocServer32";
    static const uint16_t path[]=u"C:\\Program Files\\7-Zip\\ComFixture.dll", both[]=u"Both";
    Handle ole=LoadLibraryA("ole32.dll"),advapi=LoadLibraryA("advapi32.dll"),key=0;
    int (*initialize)(void *,unsigned)=GetProcAddress(ole,"CoInitializeEx");
    int (*create)(const void *,void *,unsigned,const void *,void **)=GetProcAddress(ole,"CoCreateInstance");
    int (*class_object)(const void *,unsigned,const void *,const void *,void **)=
        GetProcAddress(ole,"CoGetClassObject");
    void (*uninitialize)(void)=GetProcAddress(ole,"CoUninitialize");
    int (*reg_create)(Handle,const uint16_t *,unsigned,void *,unsigned,unsigned,void *,Handle *,unsigned *)=
        GetProcAddress(advapi,"RegCreateKeyExW");
    int (*reg_set)(Handle,const uint16_t *,unsigned,unsigned,const void *,unsigned)=
        GetProcAddress(advapi,"RegSetValueExW");
    int (*reg_close)(Handle)=GetProcAddress(advapi,"RegCloseKey");
    if(!initialize||!create||!class_object||!uninitialize||!reg_create||!reg_set||!reg_close||initialize(0,2)<0)
        ExitProcess(332);
    check_local_com_registration(ole);
    void *object=0;
    if(create(clsid,0,1,iid,&object)!=(int)0x80040154u||object)ExitProcess(333);
    if(reg_create(0x80000001u,key_name,0,0,0,2,0,&key,0)||
       reg_set(key,u"",0,1,path,sizeof(path))||
       reg_set(key,u"ThreadingModel",0,1,both,sizeof(both))||reg_close(key))ExitProcess(334);
    static const uint8_t factory_iid[16]={1,0,0,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
    void *factory=0;
    if(class_object(clsid,1,0,factory_iid,&factory)||!factory)ExitProcess(338);
    const void *const *factory_methods=*(const void *const **)factory;
    if(((int (*)(void *,void *,const void *,void **))factory_methods[3])(factory,0,iid,&object)||
       !object||((unsigned (*)(void *))factory_methods[2])(factory)!=1)ExitProcess(339);
    const void *const *direct_methods=*(const void *const **)object;
    if(((unsigned (*)(void *))direct_methods[3])(object)!=0x1411||
       ((unsigned (*)(void *))direct_methods[2])(object))ExitProcess(340);
    if(create(clsid,0,1,other_iid,&object)!=(int)0x80004002u||object||
       create(clsid,0,1,iid,&object)||!object)ExitProcess(335);
    const void *const *methods=*(const void *const **)object;
    if(((unsigned (*)(void *))methods[3])(object)!=0x1411||
       ((unsigned (*)(void *))methods[2])(object))ExitProcess(336);
    Handle combase=LoadLibraryA("combase.dll");
    int (*make_string)(const uint16_t *,unsigned,void **)=GetProcAddress(combase,"WindowsCreateString");
    int (*delete_string)(void *)=GetProcAddress(combase,"WindowsDeleteString");
    const uint16_t *(*raw_string)(const void *,unsigned *)=GetProcAddress(combase,"WindowsGetStringRawBuffer");
    int (*activate)(void *,void **)=GetProcAddress(combase,"RoActivateInstance");
    static const uint16_t runtime_key[]=u"Software\\Microsoft\\WindowsRuntime\\ActivatableClassId\\Engacer.Fixture";
    void *class_id=0;
    unsigned length=0;
    if(!make_string||!delete_string||!raw_string||!activate||
       make_string(u"Engacer.Fixture",15,&class_id)||!class_id||
       raw_string(class_id,&length)[14]!='e'||length!=15)ExitProcess(426);
    if(activate(class_id,&object)!=(int)0x80040154u||object)ExitProcess(427);
    static const uint16_t mta[]=u"MTA";
    if(reg_create(0x80000001u,runtime_key,0,0,0,2,0,&key,0)||
       reg_set(key,u"DllPath",0,1,path,sizeof(path))||
       reg_set(key,u"ThreadingModel",0,1,mta,sizeof(mta))||
       activate(class_id,&object)!=(int)0x8001010eu||object||
       reg_set(key,u"ThreadingModel",0,1,both,sizeof(both))||reg_close(key)||
       activate(class_id,&object)||!object)ExitProcess(428);
    methods=*(const void *const **)object;
    if(((unsigned (*)(void *))methods[6])(object)!=0x1411||
       ((unsigned (*)(void *))methods[2])(object)||delete_string(class_id))ExitProcess(429);
    static const char winrt_pass[]="M1411_PRIVATE_WINRT_ACTIVATION_PASS\n";
    unsigned winrt_bytes=0;
    if(!WriteFile(GetStdHandle(-11),winrt_pass,sizeof(winrt_pass)-1,&winrt_bytes,0)||
       winrt_bytes!=sizeof(winrt_pass)-1)ExitProcess(430);
    check_progid_guid();
    static const uint16_t typelib_key[]=u"Software\\Classes\\TypeLib\\{00000012-0000-0000-0000-000000000000}\\a.b\\0\\win64";
    Handle automation=LoadLibraryA("oleaut32.dll");
    int (*typelib)(const void *,uint16_t,uint16_t,unsigned,uint16_t **)=
        GetProcAddress(automation,(const char *)(uintptr_t)164);
    void (*free_string)(void *)=GetProcAddress(automation,"SysFreeString");
    uint16_t *registered=0;
    if(!typelib||!free_string||typelib(clsid,10,11,0x409,&registered)!=(int)0x8002801du||
       registered)ExitProcess(361);
    static const uint16_t typelib_file[]=u"C:\\Program Files\\7-Zip\\ComFixture.tlb";
    if(reg_create(0x80000001u,typelib_key,0,0,0,2,0,&key,0)||
       reg_set(key,u"",0,1,typelib_file,sizeof(typelib_file))||reg_close(key))ExitProcess(362);
    if(typelib(clsid,10,11,0x409,&registered)||!registered)ExitProcess(363);
    for(unsigned i=0;i<sizeof(typelib_file)/sizeof(*typelib_file);++i)
        if(typelib_file[i]!=registered[i])ExitProcess(364);
    free_string(registered);
    int (*load_reg)(const void *,uint16_t,uint16_t,unsigned,void **)=
        GetProcAddress(automation,(const char *)(uintptr_t)162);
    int (*load_file)(const uint16_t *,unsigned,void **)=
        GetProcAddress(automation,(const char *)(uintptr_t)183);
    void *direct=0,*from_registry=0;
    if(!load_reg||!load_file||load_file(typelib_file,2,&direct)||!direct||
       load_reg(clsid,10,11,0x409,&from_registry)||!from_registry)ExitProcess(402);
    const void *const *library_methods=*(const void *const **)from_registry;
    unsigned kind=0;
    if(((unsigned (*)(void *))library_methods[3])(from_registry)!=1||
       ((int (*)(void *,unsigned,unsigned *))library_methods[5])(from_registry,0,&kind)||
       kind!=1)ExitProcess(403);
    void *info=0,*attributes=0,*parent=0;
    unsigned type_index=UINT32_MAX;
    if(((int (*)(void *,unsigned,void **))library_methods[4])(from_registry,0,&info)||
       !info)ExitProcess(405);
    const void *const *info_methods=*(const void *const **)info;
    if(((int (*)(void *,void **))info_methods[3])(info,&attributes)||!attributes||
       *(const uint32_t *)((const uint8_t *)attributes+44)!=1||
       ((int (*)(void *,void **,unsigned *))info_methods[18])(info,&parent,&type_index)||
       parent!=from_registry||type_index)ExitProcess(406);
    ((void (*)(void *,void *))info_methods[19])(info,attributes);
    ((unsigned (*)(void *))library_methods[2])(parent);
    int (*get_record)(void *,void **)=GetProcAddress(automation,(const char *)(uintptr_t)323);
    void *record=0;
    if(!get_record||get_record(info,&record)||!record)ExitProcess(408);
    const void *const *record_methods=*(const void *const **)record;
    void *value=((void *(*)(void *))record_methods[16])(record),*copy=0;
    if(!value||((int (*)(void *,const void *,void **))record_methods[17])(record,value,&copy)||
       !copy||copy==value||((int (*)(void *,void *))record_methods[18])(record,value)||
       ((int (*)(void *,void *))record_methods[18])(record,copy)||
       ((unsigned (*)(void *))record_methods[2])(record))ExitProcess(409);

    if(((unsigned (*)(void *))info_methods[2])(info))ExitProcess(407);
    if(((unsigned (*)(void *))library_methods[2])(from_registry)||
       ((unsigned (*)(void *))(*(const void *const **)direct)[2])(direct))ExitProcess(404);

    uninitialize();
    int (*wait)(unsigned,unsigned,unsigned,const Handle *,unsigned *)=
        GetProcAddress(ole,"CoWaitForMultipleHandles");
    Handle events[]={CreateEventW(0,1,0,0),CreateEventW(0,1,1,0)};
    unsigned index=0;
    if(!wait||!events[0]||!events[1]||initialize(0,0)<0||
       wait(0,0,2,events,&index)||index!=1)ExitProcess(369);
    if(wait(1,0,2,events,&index)!=(int)0x80010115u||index!=258||
       !CloseHandle(events[0])||!CloseHandle(events[1]))ExitProcess(370);
    uninitialize();
    check_initialize_spy(ole,initialize,uninitialize);
    static const uint8_t threading_iid[16]={0xce,1,0,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
    int (*get_context)(const void *,void **)=GetProcAddress(ole,"CoGetObjectContext");
    void *context=0,*again=0;
    if(!get_context||get_context(threading_iid,&context)!=(int)0x800401f0u||
       context||initialize(0,0)||get_context(threading_iid,&context)||!context||
       get_context(threading_iid,&again)||again!=context)ExitProcess(383);
    const void *const *context_methods=*(const void *const **)context;
    int (*get_type)(void *,unsigned *)=(void *)context_methods[3];
    unsigned apartment_type=0;
    uint8_t logical_id[16]={0x14,0x11},returned_id[16];
    if(get_type(context,&apartment_type)||apartment_type!=1||
       ((int (*)(void *,const void *))context_methods[6])(context,logical_id)||
       ((int (*)(void *,void *))context_methods[5])(context,returned_id)||
       returned_id[0]!=0x14||returned_id[1]!=0x11)ExitProcess(384);
    int (*get_token)(void **)=GetProcAddress(ole,"CoGetContextToken");
    void *token=0,*token_again=0,*enumerator=0;
    if(!get_token||get_token(&token)||!token||get_token(&token_again)||token_again!=token)
        ExitProcess(386);
    const void *const *token_methods=*(const void *const **)token;
    void *thread_interface=0;
    if(((int (*)(void *,const void *,void **))token_methods[0])(token,threading_iid,&thread_interface)||
       thread_interface!=context||
       ((int (*)(void *,void **))token_methods[6])(token,&enumerator)||!enumerator)
        ExitProcess(387);
    const void *const *enum_methods=*(const void *const **)enumerator;
    unsigned properties=1;
    if(((int (*)(void *,unsigned *))enum_methods[7])(enumerator,&properties)||properties||
       ((unsigned (*)(void *))enum_methods[2])(enumerator))ExitProcess(388);
    ((unsigned (*)(void *))context_methods[2])(thread_interface);
    ((unsigned (*)(void *))context_methods[2])(again);
    check_broker_pair(0,0);
    check_custom_marshal(ole);
    check_free_marshal(ole,initialize,uninitialize);
    uninitialize();
    if(get_type(context,&apartment_type)!=(int)0x80010108u||
       ((unsigned (*)(void *))context_methods[2])(context))ExitProcess(385);

    int (*create_guid)(void *)=GetProcAddress(ole,"CoCreateGuid");
    uint8_t guid[16];
    if(!create_guid||create_guid(0)!=(int)0x80070057u)ExitProcess(379);
    int guid_status=create_guid(guid);
    if((guid_status==0&&((guid[7]&0xf0)!=0x40||(guid[8]&0xc0)!=0x80))||
       (guid_status!=0&&guid_status!=(int)0x80004005u))ExitProcess(380);

    static const char pass[]="M1411_PRIVATE_COM_ACTIVATION_PASS\n";
    unsigned written;
    if(!WriteFile(GetStdHandle(-11),pass,sizeof(pass)-1,&written,0)||written!=sizeof(pass)-1)
        ExitProcess(337);
}
static void check_profile_registry(void){
    Handle advapi=LoadLibraryA("advapi32.dll");
    Handle kernel=GetModuleHandleW(u"kernel32.dll");
    int (*open_token)(Handle,unsigned,Handle *)=GetProcAddress(advapi,"OpenProcessToken");
    int (*token_info)(Handle,unsigned,void *,unsigned,unsigned *)=GetProcAddress(advapi,"GetTokenInformation");
    int (*sid_string)(const void *,uint16_t **)=GetProcAddress(advapi,"ConvertSidToStringSidW");
    int (*open_key)(Handle,const uint16_t *,unsigned,unsigned,Handle *)=GetProcAddress(advapi,"RegOpenKeyExW");
    int (*query_value)(Handle,const uint16_t *,void *,unsigned *,void *,unsigned *)=GetProcAddress(advapi,"RegQueryValueExW");
    int (*close_key)(Handle)=GetProcAddress(advapi,"RegCloseKey");
    void *(*free_local)(void *)=GetProcAddress(kernel,"LocalFree");
    unsigned (*environment)(const uint16_t *,uint16_t *,unsigned)=GetProcAddress(kernel,"GetEnvironmentVariableW");
    if(!open_token||!token_info||!sid_string||!open_key||!query_value||!close_key||!free_local||!environment)
        ExitProcess(316);
    Handle token=0,key=0;
    unsigned required=0;
    struct { void *sid; unsigned attributes; unsigned padding; unsigned char bytes[48]; } info;
    if(!open_token((Handle)-1,8,&token)||token_info(token,1,0,0,&required)||
       GetLastError()!=122||required>sizeof(info)||!token_info(token,1,&info,sizeof(info),&required))
        ExitProcess(317);
    uint16_t *sid=0;
    if(!sid_string(info.sid,&sid)||!sid||!CloseHandle(token))ExitProcess(318);
    static const uint16_t prefix[]=u"Software\\Microsoft\\Windows NT\\CurrentVersion\\ProfileList\\";
    uint16_t key_name[160];
    unsigned length=0,tail=0;
    while(prefix[length]){key_name[length]=prefix[length];++length;}
    while(sid[tail]&&length+1<sizeof(key_name)/sizeof(key_name[0]))key_name[length++]=sid[tail++];
    if(sid[tail]||free_local(sid))ExitProcess(319);
    key_name[length]=0;
    Handle machine=(Handle)0x80000002u;
    if(open_key(machine,key_name,0,0x20019u,&key)||!key)ExitProcess(320);
    uint16_t path[260],expected[260];
    unsigned size=sizeof(path),type=0;
    unsigned units=environment(u"USERPROFILE",expected,260);
    if(!units||units>=260||query_value(key,u"ProfileImagePath",0,&type,path,&size)||
       type!=1||size!=(units+1)*sizeof(*path)||close_key(key))ExitProcess(321);
    for(unsigned i=0;i<=units;++i)if(path[i]!=expected[i])ExitProcess(322);
    key_name[length-1]=key_name[length-1]=='1'?'2':'1';
    if(open_key(machine,key_name,0,0x20019u,&key)!=2)ExitProcess(323);
}
static void check_file_url_binding(void){
    typedef int (*GetSession)(unsigned,void **,unsigned);
    typedef int (*Create)(void *,void *,const uint16_t *,void *,void **,void **,unsigned);
    typedef int (*Start)(void *,const uint16_t *,FileProtocolSink *,void *,unsigned,uintptr_t);
    typedef int (*Read)(void *,void *,unsigned,unsigned *);
    typedef int (*Terminate)(void *,unsigned);
    typedef unsigned (*Release)(void *);
    typedef int (*SecurityManager)(void *,void **,unsigned);
    typedef int (*MapZone)(void *,const uint16_t *,unsigned *,unsigned);
    typedef int (*SecurityId)(void *,const uint16_t *,unsigned char *,unsigned *,uintptr_t);
    static const void *const sink_methods[]={0,0,0,0,bind_progress,bind_data,bind_result};
    static const uint16_t url[]=u"file://localhost/C:/Program%20Files/7-Zip/ThreadCallbacks.dll";
    static const uint16_t path[]=u"c:/Program Files/7-Zip/ThreadCallbacks.dll";
    FileProtocolSink sink={.vtable=sink_methods};
    Handle library=GetModuleHandleW(u"urlmon.dll");
    SecurityManager security=(SecurityManager)GetProcAddress(library,"CoInternetCreateSecurityManager");
    void *manager=0;
    if(!security||security(0,&manager,0)||!manager)ExitProcess(311);
    const void *const *security_methods=*(const void *const **)manager;
    MapZone map_zone=(MapZone)security_methods[5];
    SecurityId security_id=(SecurityId)security_methods[6];
    unsigned zone=~0u;
    static const uint16_t escaped_dll[]=u"C:%5CProgram%20Files%5C7-Zip%5CThreadCallbacks.dll";
    if(map_zone(manager,u"C:%5CProgram%20Files%5C7-Zip%5CThreadCallbacks.dll",&zone,0)||zone!=0||
       map_zone(manager,u"https://example.invalid/Managed.dll",&zone,0)>=0||zone!=~0u)
        ExitProcess(312);
    unsigned char id[16];
    static const unsigned char local_id[]={'f','i','l','e',':',0,0,0,0};
    unsigned id_size=3;
    if(security_id(manager,escaped_dll,id,&id_size,0)!=(int)0x8007007au||
       id_size!=sizeof(local_id)||security_id(manager,escaped_dll,id,&id_size,0)||
       id_size!=sizeof(local_id))ExitProcess(313);
    for(unsigned i=0;i<sizeof(local_id);++i)if(id[i]!=local_id[i])ExitProcess(314);
    if(((Release)security_methods[2])(manager))ExitProcess(315);
    GetSession get=(GetSession)GetProcAddress(library,"CoInternetGetSession");
    void *session=0,*protocol=0;
    if(!get||get(0,&session,0)||!session) ExitProcess(298);
    const void *const *methods=*(const void *const **)session;
    Create create=(Create)methods[7];
    if(create(session,0,u"https://example.invalid/Managed.dll",0,0,&protocol,0)>=0||protocol||
       create(session,0,path,0,0,&protocol,0)||!protocol) ExitProcess(299);
    const void *const *session_methods=methods;
    methods=*(const void *const **)protocol;
    unsigned char bytes[2];
    unsigned count=0;
    if(((Start)methods[3])(protocol,url,&sink,0,0,0)||
       sink.progress!=1||sink.data!=1||sink.result!=1||sink.status||sink.error||
       ((Read)methods[9])(protocol,bytes,2,&count)||count!=2||bytes[0]!='M'||bytes[1]!='Z'||
       ((Terminate)methods[6])(protocol,0)||((Release)methods[2])(protocol))
        ExitProcess(300);
    static const uint16_t absent[]=u"file:///C:/Program%20Files/7-Zip/EngacerAbsentConfig-1c74";
    static const uint16_t escaped_absent[]=u"C:%5CProgram%20Files%5C7-Zip%5CEngacerAbsentConfig-1c74";
    protocol=0;
    if(create(session,0,escaped_absent,0,0,&protocol,0)||!protocol)ExitProcess(303);
    ((Release)session_methods[2])(session);
    methods=*(const void *const **)protocol;
    if(((Start)methods[3])(protocol,absent,&sink,0,0,0)!=(int)0x800c0005u||
       sink.result!=2||sink.status!=(int)0x800c0005u||sink.error!=2||
       sink.progress!=1||sink.data!=1||((Release)methods[2])(protocol))
        ExitProcess(304);
}

static void check_image_mapping(void){
    static const uint16_t path[]=u"C:\\Windows\\Microsoft.NET\\assembly\\GAC_64\\mscorlib\\"
        u"v4.0_4.0.0.0__b77a5c561934e089\\mscorlib.dll";
    Handle source=CreateFileW(path,0x80000000u,1,0,3,0x80,0);
    if(source==(Handle)-1){
        if(GetLastError()==2) return; /* CLR-start runs provision the original GAC file. */
        ExitProcess(281);
    }
    Handle section=CreateFileMappingW(source,0,0x01000002u,0,0,0);
    if(!section||!CloseHandle(source)) ExitProcess(282);
    const unsigned char *image=MapViewOfFile(section,4,0,0,0);
    if(!image||!CloseHandle(section)||image[0]!='M'||image[1]!='Z') ExitProcess(283);
    MemoryBasic info;
    if(VirtualQuery(image,&info,sizeof(info))!=sizeof(info)||
       info.allocation!=image||info.type!=0x1000000u||info.protect!=2)
        ExitProcess(284);
    unsigned pe=(unsigned)image[60]|((unsigned)image[61]<<8);
    if(pe>4092||image[pe]!='P'||image[pe+1]!='E'||!UnmapViewOfFile((void *)image))
        ExitProcess(285);
}
__declspec(dllimport) unsigned SearchPathW(const uint16_t *,const uint16_t *,const uint16_t *,
                                          unsigned,uint16_t *,uint16_t **);
static void check_search_path(void){
    uint16_t result[512],*part=0;
    static const uint16_t leaf[]=u"ThreadCallbacks.dll";
    unsigned length=SearchPathW(0,u"ThreadCallbacks",u".dll",512,result,&part);
    if (!length || length>=512 || !part ||
        SearchPathW(0,leaf,0,1,result,0)!=length+1)
        ExitProcess(214);
    for(unsigned i=0;i<sizeof(leaf)/sizeof(leaf[0]);++i)
        if(part[i]!=leaf[i]) ExitProcess(215);
    if (SearchPathW(0,u"EngacerMissingFixture-c5f4aa",u".dll",512,result,0) ||
        GetLastError()!=2) ExitProcess(216);
}
__declspec(dllimport) int GetNLSVersionEx(unsigned,const uint16_t *,void *);
__declspec(dllimport) unsigned GetSystemDefaultLCID(void);
static void check_nls_version(void){
    unsigned full[8]={sizeof(full)},legacy[4]={12,0,0,0xbeef};
    if(!GetNLSVersionEx(1,u"",full)||!full[1]||!full[2]||full[3]!=0x7f||
       !GetNLSVersionEx(1,u"",legacy)||legacy[1]!=full[1]||
       legacy[2]!=full[2]||legacy[3]!=0xbeef)
        ExitProcess(217);
    if(!GetNLSVersionEx(1,u"!x-sys-default-locale",full)||full[3]!=GetSystemDefaultLCID())
        ExitProcess(218);
    legacy[0]=16;
    if(GetNLSVersionEx(1,0,legacy)||GetLastError()!=122||
       GetNLSVersionEx(0,0,full)||GetLastError()!=1004||
       GetNLSVersionEx(1,0,0)||GetLastError()!=87)
        ExitProcess(219);
}
__declspec(dllimport) Handle CreateIoCompletionPort(Handle,Handle,uintptr_t,unsigned);
__declspec(dllimport) int PostQueuedCompletionStatus(Handle,unsigned,uintptr_t,void *);
__declspec(dllimport) int GetQueuedCompletionStatus(Handle,unsigned *,uintptr_t *,void **,unsigned);
static unsigned completion_sender(void *context){
    Handle port=(Handle)(uintptr_t)context;
    if(!PostQueuedCompletionStatus(port,19,UINT64_C(0x1234567887654321),(void *)1)||
       !PostQueuedCompletionStatus(port,23,41,0))ExitProcess(226);
    return 0;
}
static void check_completion_port(void){
    Handle port=CreateIoCompletionPort((Handle)(uintptr_t)-1,0,0,0);
    unsigned bytes;
    uintptr_t key;
    void *overlapped=(void *)1;
    if(!port||GetQueuedCompletionStatus(port,&bytes,&key,&overlapped,0)||
       GetLastError()!=258||overlapped)ExitProcess(227);
    Handle thread=CreateThread(0,0,completion_sender,(void *)(uintptr_t)port,0,0);
    if(!thread||!GetQueuedCompletionStatus(port,&bytes,&key,&overlapped,4000)||
       bytes!=19||key!=UINT64_C(0x1234567887654321)||overlapped!=(void *)1||
       !GetQueuedCompletionStatus(port,&bytes,&key,&overlapped,4000)||
       bytes!=23||key!=41||overlapped)ExitProcess(228);
    if(WaitForSingleObject(thread,4000)||!CloseHandle(thread)||!CloseHandle(port)||
       PostQueuedCompletionStatus(port,0,0,0)||GetLastError()!=6)ExitProcess(229);
}
__declspec(dllimport) unsigned GetThreadLocale(void);
__declspec(dllimport) int SetThreadLocale(unsigned);
static unsigned locale_worker(void *unused){
    (void)unused;
    if(GetThreadLocale()!=GetUserDefaultLCID()||!SetThreadLocale(0x409)||GetThreadLocale()!=0x409)
        ExitProcess(230);
    return 0;
}
__declspec(dllimport) int GetLocaleInfoW(unsigned,unsigned,uint16_t *,int);
static void check_thread_locale(void){
    uint16_t language[5];
    unsigned numeric=0;
    if(GetLocaleInfoW(0x7f,1,0,0)!=5||
       GetLocaleInfoW(0x7f,1,language,4)||GetLastError()!=122||
       GetLocaleInfoW(0x7f,1,language,5)!=5||
       language[0]!=u'0'||language[1]!=u'0'||language[2]!=u'7'||
       language[3]!=u'f'||language[4]||
       GetLocaleInfoW(0x7f,0x20000001u,(uint16_t *)&numeric,2)!=2||numeric!=0x7f)
        ExitProcess(293);
    __declspec(dllimport) int ResolveLocaleName(const uint16_t *,uint16_t *,int);
    __declspec(dllimport) int GetUserDefaultLocaleName(uint16_t *,int);
    __declspec(dllimport) int GetUserPreferredUILanguages(unsigned,unsigned *,uint16_t *,unsigned *);
    uint16_t name[7];
    unsigned count=0,units=0;
    if(ResolveLocaleName(u"en",name,7)!=6||name[3]!=u'U'||name[4]!=u'S'||
       GetUserDefaultLocaleName(name,7)!=6||
       !GetUserPreferredUILanguages(8,&count,0,&units)||count!=1||units!=7||
       !GetUserPreferredUILanguages(8,&count,name,&units)||name[5]||name[6])
        ExitProcess(294);
    unsigned initial=GetThreadLocale();
    if(initial!=GetUserDefaultLCID()||!SetThreadLocale(0x7f)||GetThreadLocale()!=0x7f)
        ExitProcess(231);
    Handle thread=CreateThread(0,0,locale_worker,0,0,0);
    if(!thread||WaitForSingleObject(thread,4000)||!CloseHandle(thread)||
       GetThreadLocale()!=0x7f||SetThreadLocale(0xffffffffu)||GetLastError()!=87||
       !SetThreadLocale(initial))
        ExitProcess(232);
}
__declspec(dllimport) int ProcessIdToSessionId(unsigned,unsigned *);
static void check_process_session(void){
    unsigned session=0xffffffffu;
    if(!ProcessIdToSessionId(GetCurrentProcessId(),&session)||session==0xffffffffu)
        ExitProcess(233);
    if(ProcessIdToSessionId(0xffffffffu,&session)||GetLastError()!=87)
        ExitProcess(234);
}
typedef struct {uintptr_t status,bytes;unsigned offset,offset_high;Handle event;} FileOverlapped;
__declspec(dllimport) int GetOverlappedResult(Handle,FileOverlapped *,unsigned *,int);
__declspec(dllimport) int DeleteFileW(const uint16_t *);
static void check_sequential_file(void){
    static const uint16_t path[]=u"sequential-fixture-5d0e.bin";
    struct {unsigned size;void *descriptor;int inherit;} attributes={sizeof(attributes),0,1};
    Handle file=CreateFileW(path,0x40000000u,0,&attributes,1,0x08000000u,0);
    Handle kernel=GetModuleHandleW(u"kernel32.dll");
    int (*get_flags)(Handle,unsigned *)=GetProcAddress(kernel,"GetHandleInformation");
    int (*set_flags)(Handle,unsigned,unsigned)=GetProcAddress(kernel,"SetHandleInformation");
    unsigned flags=0;
    if(file==(Handle)-1||!get_flags||!set_flags||!get_flags(file,&flags)||flags!=1||
       !set_flags(file,1,0)||!get_flags(file,&flags)||flags)ExitProcess(342);
    unsigned written=0;
    if(file==(Handle)-1||!WriteFile(file,"ABC",3,&written,0)||written!=3||!CloseHandle(file))
        ExitProcess(324);
    char buffer[3];
    unsigned read=0;
    file=CreateFileW(path,0x80000000u,1,0,3,0x08000000u,0);
    if(file==(Handle)-1||!ReadFile(file,buffer,sizeof(buffer),&read,0)||read!=3||
       buffer[0]!='A'||buffer[1]!='B'||buffer[2]!='C'||!CloseHandle(file)||!DeleteFileW(path))
        ExitProcess(325);
    file=CreateFileW(path,0x40000000u,0,0,2,0x04000104u,0);
    if(file==(Handle)-1||!CloseHandle(file))ExitProcess(326);
    if(CreateFileW(path,0x80000000u,1,0,3,0x80,0)!=(Handle)-1||GetLastError()!=2)
        ExitProcess(327);
}
static void check_overlapped_file(void){
    static const uint16_t path[]=u"overlapped-fixture-5d0e.bin";
    Handle file=CreateFileW(path,0xc0000000u,0,0,2,0x40000080u,0);
    Handle event=CreateEventW(0,1,0,0);
    if(file==(Handle)(uintptr_t)-1||!event)ExitProcess(235);
    FileOverlapped write={.offset=5,.event=event};
    unsigned bytes=0;
    if(!WriteFile(file,"ABC",3,0,&write)&&GetLastError()!=997)ExitProcess(236);
    if(!GetOverlappedResult(file,&write,&bytes,1)||bytes!=3||
       WaitForSingleObject(event,0))ExitProcess(237);
    FileOverlapped read={.offset=6,.event=event};
    char buffer[4]={0};
    if(!ReadFile(file,buffer,sizeof(buffer),0,&read)&&GetLastError()!=997)ExitProcess(238);
    if(!GetOverlappedResult(file,&read,&bytes,1)||bytes!=2||
       buffer[0]!='B'||buffer[1]!='C'||!CloseHandle(file)||!CloseHandle(event)||
       !DeleteFileW(path))ExitProcess(239);
}
__declspec(dllimport) int SetThreadContext(Handle,const w8_context142 *);
__declspec(dllimport) int GetThreadContext(Handle,w8_context142 *);
__declspec(dllimport) uint64_t GetEnabledXStateFeatures(void);
__declspec(dllimport) int InitializeContext(void *,unsigned,w8_context142 **,unsigned *);
__declspec(dllimport) int SetXStateFeaturesMask(w8_context142 *,uint64_t);
__declspec(dllimport) int GetXStateFeaturesMask(const w8_context142 *,uint64_t *);
__declspec(dllimport) int CopyContext(w8_context142 *,unsigned,const w8_context142 *);
static unsigned context_worker(void *unused){
    (void)unused;
    return 0;
}
static void check_thread_context(void){
    Handle thread=CreateThread(0,0,context_worker,0,4,0);
    static unsigned char buffer[1400];
    w8_context142 *ctx=0;
    unsigned length=0;
    if(InitializeContext(0,0x100003,0,&length)||GetLastError()!=122||
       length<sizeof(*ctx)||length>=sizeof(buffer))ExitProcess(246);
    if(!InitializeContext(buffer+1,0x100003,&ctx,&length)||
       !ctx||((uintptr_t)ctx&15)||ctx->flags!=0x100003)ExitProcess(247);
    uint64_t features;
    if(!GetXStateFeaturesMask(ctx,&features)||features||
       !SetXStateFeaturesMask(ctx,1)||!GetXStateFeaturesMask(ctx,&features)||features!=3||
       SetXStateFeaturesMask(ctx,4)||GetLastError()!=87)
        ExitProcess(248);
    ctx->flags=0x100003;
    if(!thread||!GetThreadContext(thread,ctx)||!ctx->rip||!ctx->rsp)ExitProcess(242);
    ctx->flags=0x100002;
    ctx->rax=UINT64_C(0xaabbccddeeff0011);
    static unsigned char copy_buffer[1400];
    w8_context142 *copy;
    length=sizeof(copy_buffer);
    if(!InitializeContext(copy_buffer,0x100003,&copy,&length))ExitProcess(249);
    copy->rsp=42;
    if(!CopyContext(copy,0x100003,ctx)||copy->rax!=ctx->rax||copy->rsp!=42)
        ExitProcess(250);
    if(!SetThreadContext(thread,ctx))ExitProcess(243);
    ctx->rax=0;
    if(!GetThreadContext(thread,ctx)||ctx->rax!=UINT64_C(0xaabbccddeeff0011)||
       ResumeThread(thread)!=1||WaitForSingleObject(thread,4000)||!CloseHandle(thread))
        ExitProcess(244);
}
__declspec(dllimport) int GetThreadPriority(Handle);
__declspec(dllimport) int SetThreadPriority(Handle,int);
static void check_thread_priority(void){
    Handle thread=CreateThread(0,0,context_worker,0,4,0);
    if(!thread||GetThreadPriority(thread)!=0||
       !SetThreadPriority(thread,-2)||GetThreadPriority(thread)!=-2||
       !SetThreadPriority(thread,2)||GetThreadPriority(thread)!=2)
        ExitProcess(251);
    if(ResumeThread(thread)!=1||WaitForSingleObject(thread,4000)||!CloseHandle(thread)||
       GetThreadPriority(0)!=INT32_MAX||GetLastError()!=6)
        ExitProcess(252);
}
__declspec(dllimport) unsigned SignalObjectAndWait(Handle,Handle,unsigned,int);
static void check_signal_wait(void){
    Handle event=CreateEventW(0,0,0,0),other=CreateEventW(0,0,0,0);
    if(!event||!other||SignalObjectAndWait(event,other,0,0)!=258||
       WaitForSingleObject(event,0)||SignalObjectAndWait(other,other,0,0)||
       WaitForSingleObject(other,0)!=258)
        ExitProcess(253);
    typedef unsigned (*MsgWait)(unsigned,const Handle *,unsigned,unsigned,unsigned);
    Handle user=GetModuleHandleW(u"user32.dll");
    MsgWait wait=(MsgWait)GetProcAddress(user,"MsgWaitForMultipleObjectsEx");
    if(!wait||!QueueUserAPC(observe_apc,GetCurrentThread(),1)||
       SignalObjectAndWait(event,other,0,1)!=192||apc_value!=1||
       WaitForSingleObject(event,0)!=0||
       !QueueUserAPC(observe_apc,GetCurrentThread(),2)||
       wait(1,&other,0,0,2)!=192||apc_value!=12||
       !CloseHandle(other)||!CloseHandle(event))
        ExitProcess(307);
    apc_value=0;
}
__declspec(dllimport) int IsThreadAFiber(void);
__declspec(dllimport) int Beep(unsigned,unsigned);
__declspec(dllimport) int GetThreadTimes(Handle,void *,void *,void *,void *);
__declspec(dllimport) int QueryThreadCycleTime(Handle,uint64_t *);
__declspec(dllimport) int CryptGetDefaultProviderW(unsigned,void *,unsigned,uint16_t *,unsigned *);
__declspec(dllimport) int CryptAcquireContextW(Handle *,const uint16_t *,const uint16_t *,unsigned,unsigned);
__declspec(dllimport) int CryptImportKey(Handle,const void *,unsigned,Handle,unsigned,Handle *);
__declspec(dllimport) int CryptEncrypt(Handle,Handle,int,unsigned,void *,unsigned *,unsigned);
__declspec(dllimport) int CryptDecrypt(Handle,Handle,int,unsigned,void *,unsigned *);
__declspec(dllimport) int CryptDestroyKey(Handle);
__declspec(dllimport) int CryptReleaseContext(Handle,unsigned);
__declspec(dllimport) int CryptCreateHash(Handle,unsigned,Handle,unsigned,Handle *);
__declspec(dllimport) int CryptHashData(Handle,const void *,unsigned,unsigned);
__declspec(dllimport) int CryptDeriveKey(Handle,unsigned,Handle,unsigned,Handle *);
__declspec(dllimport) int CryptDestroyHash(Handle);
__declspec(dllimport) int CryptSetKeyParam(Handle,unsigned,const void *,unsigned);
__declspec(dllimport) int CryptGetKeyParam(Handle,unsigned,void *,unsigned *,unsigned);
static void check_crypto_aes(void){
    static const uint8_t blob[28]={8,2,0,0,0x0e,0x66,0,0,16};
    static const uint8_t encrypted[16]={
        0x66,0xe9,0x4b,0xd4,0xef,0x8a,0x2c,0x3b,0x88,0x4c,0xfa,0x59,0xca,0x34,0x2b,0x2e
    };
    uint16_t name[128];
    unsigned bytes=0;
    Handle provider=0,key=0;
    if(!CryptGetDefaultProviderW(24,0,2,0,&bytes)||bytes>sizeof(name)||
       !CryptGetDefaultProviderW(24,0,2,name,&bytes)||
       !CryptAcquireContextW(&provider,0,name,24,0xf0000000u)||
       !CryptImportKey(provider,blob,sizeof(blob),0,0,&key))
        ExitProcess(259);
    uint8_t data[32]={0};
    bytes=16;
    if(!CryptEncrypt(key,0,1,0,data,&bytes,sizeof(data))||bytes!=32)
        ExitProcess(260);
    for(unsigned i=0;i<16;++i)if(data[i]!=encrypted[i])ExitProcess(261);
    if(!CryptDecrypt(key,0,1,0,data,&bytes)||bytes!=16)ExitProcess(262);
    for(unsigned i=0;i<16;++i)if(data[i])ExitProcess(263);
    static const uint8_t iv[16]={1};
    static const uint8_t with_iv[16]={
        0x47,0x71,0x18,0x16,0xe9,0x1d,0x6f,0xf0,0x59,0xbb,0xbf,0x2b,0xf5,0x8e,0x0f,0xd3
    };
    unsigned bits=0;
    bytes=sizeof(bits);
    if(!CryptGetKeyParam(key,9,&bits,&bytes,0)||bits!=128||
       !CryptSetKeyParam(key,1,iv,0))ExitProcess(268);
    bytes=16;
    if(!CryptEncrypt(key,0,1,0,data,&bytes,sizeof(data))||bytes!=32)ExitProcess(269);
    for(unsigned i=0;i<16;++i)if(data[i]!=with_iv[i])ExitProcess(270);
    if(!CryptDecrypt(key,0,1,0,data,&bytes)||bytes!=16)ExitProcess(271);
    if(!CryptDestroyKey(key))ExitProcess(264);
    static const uint8_t derived[16]={
        0x5f,0x69,0x9e,0xd0,0xc9,0xb3,0x82,0x57,0x76,0x15,0xa0,0xb2,0x8c,0x1d,0x05,0x84
    };
    Handle hash=0;
    bytes=16;
    if(!CryptCreateHash(provider,0x800c,0,0,&hash)||
       !CryptHashData(hash,"abc",3,0)||!CryptDeriveKey(provider,0x660e,hash,0,&key)||
       CryptHashData(hash,"d",1,0)||!CryptDestroyHash(hash)||
       !CryptEncrypt(key,0,1,0,data,&bytes,sizeof(data))||bytes!=32)
        ExitProcess(265);
    for(unsigned i=0;i<16;++i)if(data[i]!=derived[i])ExitProcess(266);
    if(!CryptDestroyKey(key)||!CryptReleaseContext(provider,0))ExitProcess(267);
}
static void check_crypto_sha1(void){
    static const uint8_t expected[]={0xa9,0x99,0x3e,0x36,0x47,0x06,0x81,0x6a,0xba,0x3e,
                                     0x25,0x71,0x78,0x50,0xc2,0x6c,0x9c,0xd0,0xd8,0x9d};
    Handle provider=0,hash=0;
    int (*get_hash)(Handle,unsigned,void *,unsigned *,unsigned)=
        GetProcAddress(LoadLibraryA("advapi32.dll"),"CryptGetHashParam");
    if(!get_hash||!CryptAcquireContextW(&provider,0,0,1,0xf0000000u)||
       !CryptCreateHash(provider,0x8004u,0,0,&hash)||
       !CryptHashData(hash,"a",1,0)||!CryptHashData(hash,"bc",2,0))ExitProcess(328);
    unsigned size=0,bytes=sizeof(size);
    if(!get_hash(hash,4,&size,&bytes,0)||size!=sizeof(expected))ExitProcess(329);
    uint8_t digest[sizeof(expected)];
    if(!get_hash(hash,2,digest,&size,0)||size!=sizeof(expected)||
       !CryptDestroyHash(hash)||!CryptReleaseContext(provider,0))ExitProcess(330);
    for(unsigned i=0;i<sizeof(expected);++i)if(digest[i]!=expected[i])ExitProcess(331);
}
static void check_dynamic_tls(void) {
    __declspec(dllimport) unsigned TlsAlloc(void);
    __declspec(dllimport) int TlsFree(unsigned);
    __declspec(dllimport) void *TlsGetValue(unsigned);
    __declspec(dllimport) int TlsSetValue(unsigned, void *);
    unsigned slot = TlsAlloc();
    if (slot >= 64) ExitProcess(272);
    uintptr_t offset = 0x1480 + slot * sizeof(void *);
    void *value = &slot;
    void *direct;
    if (!TlsSetValue(slot, value) || TlsGetValue(slot) != value) ExitProcess(273);
    __asm__ volatile("movq %%gs:(%1), %0" : "=r"(direct) : "r"(offset) : "memory");
    if (direct != value || !TlsFree(slot)) ExitProcess(274);
    __asm__ volatile("movq %%gs:(%1), %0" : "=r"(direct) : "r"(offset) : "memory");
    if (direct) ExitProcess(275);
}
static void check_amd64_stack_probes(void) {
    uintptr_t before, after, deepest;
    __asm__ volatile("movq %%gs:0x10, %0" : "=r"(before) : : "memory");
    /* Probe beyond 64 KiB with RSP fixed, as AMD64 stack probing code does. */
    __asm__ volatile(
        "movq %%rsp, %%rax\n\t"
        "movl $24, %%ecx\n"
        "1: subq $4096, %%rax\n\t"
        "testb $0, (%%rax)\n\t"
        "decl %%ecx\n\t"
        "jnz 1b"
        : "=a"(deepest) : : "rcx", "cc", "memory");
    __asm__ volatile("movq %%gs:0x10, %0" : "=r"(after) : : "memory");
    if (after >= before || after != (deepest & ~(uintptr_t)4095)) ExitProcess(276);
    MemoryBasic active, reserved;
    if (VirtualQuery((const void *)after, &active, sizeof(active)) != sizeof(active) ||
        active.state != 0x1000 || active.type != 0x20000 || !active.allocation ||
        (uintptr_t)active.allocation >= after ||
        VirtualQuery(active.allocation, &reserved, sizeof(reserved)) != sizeof(reserved) ||
        reserved.allocation != active.allocation || reserved.state != 0x2000 ||
        reserved.type != 0x20000 || reserved.protect != 0)
        ExitProcess(277);
    volatile unsigned char *pages = (volatile unsigned char *)(after - 8192);
    if (VirtualAlloc((void *)pages, 8192, 0x1000, 4) != (void *)pages ||
        VirtualQuery((const void *)pages, &active, sizeof(active)) != sizeof(active) ||
        active.allocation != reserved.allocation || active.state != 0x1000 ||
        pages[0] || pages[4096])
        ExitProcess(278);
    uintptr_t committed;
    __asm__ volatile("movq %%gs:0x10, %0" : "=r"(committed) : : "memory");
    if (committed != (uintptr_t)pages) ExitProcess(279);
    pages[0] = 0x5a;
    pages[4096] = 0xa5;
    if (pages[0] != 0x5a || pages[4096] != 0xa5) ExitProcess(280);
}
static const uint32_t test_runtime_entry[]={0,16,16};

static const void *test_unwind_callback(uint64_t pc,void *context){
    if(pc!=(uintptr_t)context+1) return 0;
    return test_runtime_entry;
}

static void check_unwind_callback(void){
    typedef const void *(*Callback)(uint64_t,void *);
    typedef uint8_t (*Install)(uint64_t,uint64_t,unsigned,Callback,void *,const uint16_t *);
    typedef uint8_t (*Delete)(const void *);
    typedef const void *(*Lookup)(uint64_t,uint64_t *,void *);
    Handle ntdll=GetModuleHandleW(u"ntdll.dll");
    Handle kernel=GetModuleHandleW(u"kernel32.dll");
    Install install=(Install)GetProcAddress(ntdll,"RtlInstallFunctionTableCallback");
    Delete remove=(Delete)GetProcAddress(ntdll,"RtlDeleteFunctionTable");
    Lookup lookup=(Lookup)GetProcAddress(kernel,"RtlLookupFunctionEntry");
    void *code=VirtualAlloc(0,4096,0x2000,1);
    uint64_t address=(uintptr_t)code,found=0;
    if(!install||!remove||!lookup||!code||
       !install(address|3,address,4096,test_unwind_callback,code,u"ExampleDebugger.dll"))
        ExitProcess(288);
    if(lookup(address+1,&found,0)!=test_runtime_entry||found!=address||
       !remove((const void *)(uintptr_t)(address|3))||
       lookup(address+1,&found,0)||!VirtualFree(code,0,0x8000))
        ExitProcess(289);
}

static int test_top_level_filter(w8_exception_pointers142 *pointers){
    const w8_exception_record142 *record=(const w8_exception_record142 *)(uintptr_t)pointers->record;
    return record->code==0xe1234567u?-1:0;
}
static void check_top_level_filter(void){
    typedef int (*Filter)(w8_exception_pointers142 *);
    typedef Filter (*SetFilter)(Filter);
    Handle kernel=GetModuleHandleW(u"kernel32.dll");
    Filter dispatch=(Filter)GetProcAddress(kernel,"UnhandledExceptionFilter");
    SetFilter set=(SetFilter)GetProcAddress(kernel,"SetUnhandledExceptionFilter");
    if(!dispatch||!set) ExitProcess(301);
    Filter previous=set(test_top_level_filter);
    static w8_exception_record142 record={0};
    static w8_context142 context={0};
    w8_exception_pointers142 pointers={(uintptr_t)&record,(uintptr_t)&context};
    record.code=0xe1234567u;
    if(dispatch(&pointers)!=-1||set(0)!=test_top_level_filter||dispatch(&pointers)!=1)
        ExitProcess(302);
    set(previous);
}

void entry(void) {
    static const uint16_t dependency_leaf[]=u"dependency-window.exe";
    uint16_t image[260];
    unsigned length=GetModuleFileNameW(0,image,260),units=sizeof(dependency_leaf)/sizeof(*dependency_leaf)-1;
    if(length>=units&&length<260){
        unsigned n=0;
        while(n<units&&image[length-units+n]==dependency_leaf[n])++n;
        if(n==units)run_dependency_window();
    }
    broker_probe_dispatch();
    service_probe_dispatch();
    int service_mode=service_client_mode();
    if(service_mode){
        check_service_registration(service_mode-1);
        if(service_mode<=2){
            check_broker_pair(service_mode==2,1);
            check_progid_guid();
        }
        ExitProcess(0);
    }
    check_top_level_filter();
    check_unwind_callback();
    check_amd64_stack_probes();
    check_dynamic_tls();
    check_crypto_aes();
    check_crypto_sha1();
    __declspec(dllimport) void RtlCaptureContext(w8_context142 *);
    __declspec(dllimport) void RtlRestoreContext(w8_context142 *,void *);
    static w8_context142 captured;
    static volatile unsigned restored;
    RtlCaptureContext(&captured);
    if(!captured.rsp||!captured.rip||(captured.flags&0x10000b)!=0x10000b)ExitProcess(257);
    if(!restored){
        restored=1;
        RtlRestoreContext(&captured,0);
        ExitProcess(258);
    }
    if(!Beep(1,1)&&GetLastError()!=87)ExitProcess(256);
    Handle timed=CreateThread(0,0,context_worker,0,0,0);
    uint64_t created,exited,kernel,user;
    if(!timed||WaitForSingleObject(timed,4000)||
       !GetThreadTimes(timed,&created,&exited,&kernel,&user)||
       !created||exited<created)
        ExitProcess(255);
    uint64_t cycles,before,after;
    if(!QueryThreadCycleTime(timed,&cycles)||!cycles||!CloseHandle(timed)||
       QueryThreadCycleTime(timed,&cycles)||GetLastError()!=6||
       !QueryThreadCycleTime(GetCurrentThread(),&before)||
       !QueryThreadCycleTime(GetCurrentThread(),&after)||after<=before)
        ExitProcess(291);
    if(IsThreadAFiber())ExitProcess(254);
    check_signal_wait();
    check_thread_priority();
    if((GetEnabledXStateFeatures()&3)!=3)ExitProcess(245);
    check_thread_context();
    check_overlapped_file();
    check_sequential_file();
    check_process_session();
    int (*wow64)(Handle,int *)=GetProcAddress(GetModuleHandleW(u"kernel32.dll"),"IsWow64Process");
    int compat=1;
    if(!wow64||!wow64(GetCurrentProcess(),&compat)||compat||wow64(0,&compat)||GetLastError()!=6)
        ExitProcess(338);
    FlushProcessWriteBuffers();
    check_thread_locale();
    check_completion_port();
    check_nls_version();
    check_search_path();
    check_mapping_flush();
    check_image_mapping();
    check_file_url_binding();
    check_profile_registry();
    check_url_escape();
    check_disk_space();
    check_calendar_query();
    check_calendar_enumeration();
    check_time_enumeration();
    check_switch_to_thread();
    check_user_apc();
    check_slist();
    check_memory_notification();
    check_threadpool_timer();
    check_named_pipe();
    check_named_instances();
    check_overlapped_pipe_connect();
    check_pipe_transaction();
    check_pipe_peek();
    check_virtual_lock();
    check_job_query();
    check_console_title();
    check_write_watch();
    check_processor_topology();
    check_file_metadata_open();
    check_module_reference();
    check_event_provider();
    check_ansi_file_search();
    check_instruction_cache();
    check_full_path();
    check_url_classification();
    check_virtual_query();
    check_mutex();
    unsigned guarantee = 24577;
    if (!SetThreadStackGuarantee(&guarantee) || guarantee ||
        !SetThreadStackGuarantee(&guarantee) || guarantee != 28672) ExitProcess(24);
    check_console();
    check_locale_and_directory();
    check_heap();
    check_process_memory();
    check_activation_context();
    Handle muted = LoadLibraryA(modules[0]);
    Handle enabled = LoadLibraryA(modules[1]);
    if (!muted || !enabled || !DisableThreadLibraryCalls(muted) || DisableThreadLibraryCalls(0))
        ExitProcess(81);
    Count muted_calls = (Count)GetProcAddress(muted, "callback_counts");
    Count enabled_calls = (Count)GetProcAddress(enabled, "callback_counts");
    if (!muted_calls || !enabled_calls || muted_calls() || enabled_calls()) ExitProcess(82);
    void *value = (void *)(uintptr_t)UINT64_C(0xfedcba9876543210);
    encoded_main_pointer = EncodePointer(value);
    if (encoded_main_pointer == value || DecodePointer(encoded_main_pointer) != value ||
        DecodePointer(EncodePointer(0)) != 0) ExitProcess(18);
    Handle thread = CreateThread(0, 0, worker, value, 0, 0);
    if (!thread || WaitForSingleObject(thread, 10000) || !CloseHandle(thread)) ExitProcess(83);
    if (muted_calls() || enabled_calls() != 257) ExitProcess(84);
    check_decimal_currency();
    check_automation_error_info();
    check_automation_array();
    check_automation_variant();
    check_flat_file_mapping();
    check_dependency_graph();
    check_service_registration(0);
    check_private_com();
    check_condition_variable();
    static const char success[] = "M1411_INSTRUCTION_CACHE_AND_PROCESS_APIS_PASS\n";
    unsigned written;
    if (!WriteFile(GetStdHandle(-11), success, sizeof(success) - 1, &written, 0) ||
        written != sizeof(success) - 1) ExitProcess(85);
    check_console_lifetime();
    if (!AddVectoredExceptionHandler(1, overflow_handler)) ExitProcess(27);
    __asm__ volatile("1: subq $4096, %%rsp\n\tmovb $0, (%%rsp)\n\tjmp 1b" ::: "memory");
    ExitProcess(28);
}
#endif

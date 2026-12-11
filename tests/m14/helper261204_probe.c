#define W8_USER
#include <engine/windows8.h>

static uint64_t install_generation(void){
    register uint64_t r8 __asm__("r8")=0,r10 __asm__("r10")=0;
    uint64_t operation=W8_SYS_INFO;
    __asm__ volatile("int $0x80":"+a"(operation):
                     "D"((uint64_t)W8_INFO_INSTALL_GENERATION1412),
                     "S"(UINT64_C(0)),"d"(UINT64_C(0)),"r"(r8),"r"(r10):
                     "memory","rcx","r11");
    return operation;
}

/* Keep file and registry handles open across a reinstall, then use both again. */
typedef unsigned long DWORD;
typedef unsigned long BOOL;
typedef unsigned short WCHAR;
typedef unsigned long long HANDLE;
typedef HANDLE HKEY;

__declspec(dllimport) HANDLE GetStdHandle(DWORD);
__declspec(dllimport) DWORD GetLastError(void);
__declspec(dllimport) DWORD GetEnvironmentVariableW(const WCHAR*,WCHAR*,DWORD);
__declspec(dllimport) BOOL ReadFile(HANDLE,void*,DWORD,DWORD*,void*);
__declspec(dllimport) BOOL WriteFile(HANDLE,const void*,DWORD,DWORD*,void*);
__declspec(dllimport) HANDLE CreateFileW(const WCHAR*,DWORD,DWORD,void*,DWORD,DWORD,HANDLE);
__declspec(dllimport) BOOL CloseHandle(HANDLE);
__declspec(dllimport) unsigned GetModuleFileNameW(HANDLE,WCHAR*,unsigned);
__declspec(dllimport) WCHAR*GetCommandLineW(void);
__declspec(dllimport) BOOL CreateProcessW(const WCHAR*,WCHAR*,void*,void*,BOOL,unsigned,void*,const WCHAR*,void*,void*);
__declspec(dllimport) unsigned WaitForSingleObject(HANDLE,unsigned);
__declspec(dllimport) BOOL GetExitCodeProcess(HANDLE,unsigned*);
__declspec(dllimport) void Sleep(unsigned);
__declspec(dllimport) void ExitProcess(unsigned);
__declspec(dllimport) long RegCreateKeyExW(HKEY,const WCHAR*,DWORD,WCHAR*,DWORD,DWORD,void*,HKEY*,DWORD*);
__declspec(dllimport) long RegQueryValueExW(HKEY,const WCHAR*,DWORD*,DWORD*,void*,DWORD*);

static void require(int ok,unsigned code){if(!ok)ExitProcess(code);}

static int child_mode(void){
    static const WCHAR marker[]=L"--generation-child";
    WCHAR *command=GetCommandLineW();
    if(!command)return 0;
    for(unsigned i=0;command[i];++i){unsigned j=0;while(marker[j]&&command[i+j]==marker[j])++j;if(!marker[j])return 1;}
    return 0;
}

void entry(void){
    static const WCHAR fixture_name[]=L"helper-owner-data.bin";
    static const WCHAR key_path[]=L"Software\\EngacerGenerationProbe";
    static const WCHAR value_name[]=L"Marker";
    static const char ready[]="M2612_03_BASELINE_HANDLES_VERIFIED\n";
    static const char done[]="M2612_03_OLD_HANDLES_REJECTED\n";
    static const char failed_file[]="M2612_03_STALE_FILE_HANDLE_NOT_ACCESS_DENIED\n";
    static const char failed_registry[]="M2612_03_STALE_REGISTRY_HANDLE_NOT_ACCESS_DENIED\n";
    unsigned long written=0,bytes=0;
#ifdef HELPER_CONTROL_B
    const uint64_t expected_generation=1;
#else
#ifdef HELPER_BAD_GENERATION_CONTROL
    const uint64_t expected_generation=3;
#else
    const uint64_t expected_generation=2;
#endif
#endif
    require(install_generation()==expected_generation,85);
    if(!child_mode()){
        WCHAR image[512],command[1024];
        unsigned length=GetModuleFileNameW(0,image,512);require(length&&length<512,70);
        unsigned at=0;command[at++]='"';for(unsigned i=0;i<length;++i)command[at++]=image[i];command[at++]='"';
        static const WCHAR suffix[]=L" --generation-child";for(unsigned i=0;suffix[i];++i)command[at++]=suffix[i];command[at]=0;
        struct {unsigned size,pad;unsigned long long reserved,desktop,title;unsigned x,y,width,height,columns,rows,fill,flags;WCHAR show,reserved_bytes;unsigned pad2;unsigned long long reserved_data,input,output,error;} startup={0};
        struct {HANDLE process,thread;DWORD pid,tid;} process={0};startup.size=104;
        startup.flags=0x100;startup.input=GetStdHandle((DWORD)-10);startup.output=GetStdHandle((DWORD)-11);startup.error=GetStdHandle((DWORD)-12);
        static WCHAR environment[]=L"ENGACER_TEST_OWNER={A23B657D-838B-4C9B-8F9D-386E50C1A76B}\0";
        require(CreateProcessW(image,command,0,0,1,0x08000400u,environment,0,&startup,&process),75);
        ExitProcess(0);
    }
    static const WCHAR expected_owner[]=L"{A23B657D-838B-4C9B-8F9D-386E50C1A76B}";
    WCHAR supplied_owner[48];
    require(GetEnvironmentVariableW(L"ENGACER_TEST_OWNER",supplied_owner,48)==38,88);
    for(unsigned i=0;i<39;++i)require(supplied_owner[i]==expected_owner[i],89);

#ifndef HELPER_CONTROL_B
    static const WCHAR peer_file[]=L"C:\\Applications\\Windows\\{A23B657D-838B-4C9B-8F9D-386E50C1A76B}\\helper-owner-data.bin";
    HANDLE peer=CreateFileW(peer_file,0x80000000u,1,0,3,128,0);
    require(peer==~(HANDLE)0&&GetLastError()==5,90);
#endif

    WCHAR file_path[512];
    unsigned end=GetModuleFileNameW(0,file_path,512);
    require(end&&end<512,86);
    while(end&&file_path[end-1]!=92&&file_path[end-1]!='/')--end;
    require(end&&end+sizeof(fixture_name)/sizeof(*fixture_name)<=512,87);
    for(unsigned i=0;i<sizeof(fixture_name)/sizeof(*fixture_name);++i)
        file_path[end+i]=fixture_name[i];
    HANDLE file=CreateFileW(file_path,0x80000000u,1,0,3,128,0);
    if(file==~(HANDLE)0)ExitProcess(100+GetLastError());
    HKEY key=0;DWORD disposition=0;
    require(!RegCreateKeyExW((HKEY)0xffffffff80000001ull,key_path,0,0,0,3,0,&key,&disposition),72);
    DWORD initial=0x4f4c4420u+(DWORD)expected_generation;
    __declspec(dllimport) long RegSetValueExW(HKEY,const WCHAR*,DWORD,DWORD,const void*,DWORD);
    require(!RegSetValueExW(key,value_name,0,4,&initial,sizeof(initial)),73);
    DWORD baseline=0, baseline_type=0, baseline_size=sizeof(baseline);
    require(!RegQueryValueExW(key,value_name,0,&baseline_type,&baseline,&baseline_size) &&
            baseline_type==4 && baseline_size==sizeof(baseline) && baseline==initial,79);
    unsigned char first=0;
    require(ReadFile(file,&first,1,&bytes,0)&&bytes==1&&first==
#ifdef HELPER_CONTROL_B
            'B'
#else
            'h'
#endif
            ,80);
    HANDLE output=GetStdHandle((DWORD)-11);
    require(WriteFile(output,ready,sizeof(ready)-1,&written,0)&&written==sizeof(ready)-1,76);
#ifdef GENERATION_UNCHANGED_CONTROL
    Sleep(1000);
#else
    Sleep(180000);
#endif
    const DWORD untouched=0xa57319c2u;
    DWORD file_bytes=untouched;
    BOOL file_result=ReadFile(file,&file_bytes,sizeof(file_bytes),&bytes,0);
    DWORD file_error=file_result?0:GetLastError();
    DWORD type=untouched,size=sizeof(DWORD),value=untouched;
    long registry_result=RegQueryValueExW(key,value_name,0,&type,&value,&size);
#ifdef GENERATION_UNCHANGED_CONTROL
    static const char unchanged[]="M2612_04_HELPER_ACCESS_VERIFIED\n";
    require(file_result&&bytes==sizeof(file_bytes)&&file_bytes==0x20646c65u,81);
    require(!registry_result&&type==4&&size==sizeof(value)&&value==initial,82);
    require(WriteFile(output,unchanged,sizeof(unchanged)-1,&written,0)&&
            written==sizeof(unchanged)-1,83);
    ExitProcess(0);
#endif
    if(file_result||file_error!=5||bytes!=0||file_bytes!=untouched) {
        WriteFile(output,failed_file,sizeof(failed_file)-1,&written,0);
        ExitProcess(77);
    }
    if(registry_result!=5||value!=untouched||type!=untouched||size!=sizeof(value)) {
        WriteFile(output,failed_registry,sizeof(failed_registry)-1,&written,0);
        ExitProcess(78);
    }
    require(WriteFile(output,done,sizeof(done)-1,&written,0)&&written==sizeof(done)-1,84);
    CloseHandle(file);
    ExitProcess(0);
}

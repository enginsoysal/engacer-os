/* Keep file and registry handles open across a reinstall, then use both again. */
typedef unsigned long DWORD;
typedef unsigned long BOOL;
typedef unsigned short WCHAR;
typedef unsigned long long HANDLE;
typedef HANDLE HKEY;

__declspec(dllimport) HANDLE GetStdHandle(DWORD);
__declspec(dllimport) DWORD GetLastError(void);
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
__declspec(dllimport) long RegCloseKey(HKEY);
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
    static const WCHAR file_path[]=L"C:\\Users\\Owner\\Documents\\generation-stale-handle.bin";
    static const WCHAR key_path[]=L"Software\\EngacerGenerationProbe";
    static const WCHAR value_name[]=L"Marker";
    static const char ready[]="M2612_03_BASELINE_HANDLES_VERIFIED\n";
    static const char done[]="M2612_03_OLD_HANDLES_REJECTED\n";
    static const char failed_file[]="M2612_03_STALE_FILE_HANDLE_NOT_ACCESS_DENIED\n";
    static const char failed_registry[]="M2612_03_STALE_REGISTRY_HANDLE_NOT_ACCESS_DENIED\n";
    unsigned long written=0,bytes=0;
    if(!child_mode()){
        WCHAR image[512],command[1024];
        unsigned length=GetModuleFileNameW(0,image,512);require(length&&length<512,70);
        unsigned at=0;command[at++]='"';for(unsigned i=0;i<length;++i)command[at++]=image[i];command[at++]='"';
        static const WCHAR suffix[]=L" --generation-child";for(unsigned i=0;suffix[i];++i)command[at++]=suffix[i];command[at]=0;
        struct {unsigned size,pad;unsigned long long reserved,desktop,title;unsigned x,y,width,height,columns,rows,fill,flags;WCHAR show,reserved_bytes;unsigned pad2;unsigned long long reserved_data,input,output,error;} startup={0};
        struct {HANDLE process,thread;DWORD pid,tid;} process={0};startup.size=104;
        startup.flags=0x100;startup.input=GetStdHandle((DWORD)-10);startup.output=GetStdHandle((DWORD)-11);startup.error=GetStdHandle((DWORD)-12);
        require(CreateProcessW(image,command,0,0,1,0x08000000u,0,0,&startup,&process),75);
        ExitProcess(0);
    }
    HANDLE file=CreateFileW(file_path,0x80000000u,1,0,3,128,0);
    require(file!=~(HANDLE)0,71);
    HKEY key=0;DWORD disposition=0;
    require(!RegCreateKeyExW((HKEY)0xffffffff80000001ull,key_path,0,0,0,3,0,&key,&disposition),72);
    DWORD initial=0x4f4c4421u;
    __declspec(dllimport) long RegSetValueExW(HKEY,const WCHAR*,DWORD,DWORD,const void*,DWORD);
    require(!RegSetValueExW(key,value_name,0,4,&initial,sizeof(initial)),73);
    DWORD baseline=0, baseline_type=0, baseline_size=sizeof(baseline);
    require(!RegQueryValueExW(key,value_name,0,&baseline_type,&baseline,&baseline_size) &&
            baseline_type==4 && baseline_size==sizeof(baseline) && baseline==initial,79);
    unsigned char first=0;
    require(ReadFile(file,&first,1,&bytes,0)&&bytes==1&&first=='h',80);
    HANDLE output=GetStdHandle((DWORD)-11);
    require(WriteFile(output,ready,sizeof(ready)-1,&written,0)&&written==sizeof(ready)-1,76);
#ifdef REMOVAL_HANDLE_CONTROL
    Sleep(60000);
    DWORD live=0,live_type=0,live_size=sizeof(live);
    require(!RegQueryValueExW(key,value_name,0,&live_type,&live,&live_size) &&
            live_type==4 && live_size==sizeof(live) && live==initial,85);
    require(ReadFile(file,&first,1,&bytes,0)&&bytes==1&&first=='e',86);
    require(CloseHandle(file)&&!RegCloseKey(key),87);
    require(!ReadFile(file,&first,1,&bytes,0)&&GetLastError()==6,88);
    require(RegQueryValueExW(key,value_name,0,&live_type,&live,&live_size)==6,89);
    static const char closed[]="M261211_CLOSED_HANDLES_INVALID_HANDLE\n";
    require(WriteFile(output,closed,sizeof(closed)-1,&written,0)&&written==sizeof(closed)-1,90);
    ExitProcess(0);
#elif defined(GENERATION_UNCHANGED_CONTROL)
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
    static const char unchanged[]="M2612_03_UNCHANGED_HANDLES_VERIFIED\n";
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

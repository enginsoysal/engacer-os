/* Independent X30 readers. Neither executable contains the expected value bytes. */
typedef unsigned U;
typedef unsigned char B;
typedef unsigned short W;
typedef void *H;
#define API __declspec(dllimport) __stdcall
API void ExitProcess(U);
API U GetCurrentProcessId(void);
API H CreateFileW(const W*,U,U,void*,U,U,H);
API int WriteFile(H,const void*,U,U*,void*);
API int CloseHandle(H);
API H GetStdHandle(int);
API int RegOpenKeyExW(H,const W*,U,U,H*);
API int RegQueryValueExW(H,const W*,U*,U*,B*,U*);
API int RegCreateKeyExW(H,const W*,U,W*,U,U,void*,H*,U*);
API int RegSetValueExW(H,const W*,U,U,const B*,U);
API int RegCloseKey(H);
#define MACHINE ((H)(__INTPTR_TYPE__)(int)0x80000002u)
#define BASE L"Software\\Field"
#define FULL BASE L"\\Branch"
#define DOCS L"C:\\Users\\Owner\\Documents\\"
#ifdef METER
#define ID L"a"
#else
#define ID L"b"
#endif
#ifdef _WIN64
#define WIDTH L"64"
#else
#define WIDTH L"32"
#endif
typedef struct {U status,type,size;B value[16];} Reply;
typedef struct {U parent,opened,write,closed,parentClosed;Reply target,control;} View;
static struct {U bits,pid,invalid,invalidHandle,write32,write64,create32,create64;View row[7];} record;
static void ask(H key,const W *name,Reply *result){
    result->size=16;
    result->status=RegQueryValueExW(key,name,0,&result->type,result->value,&result->size);
}
static void sample(U i,U parent,U choice){
    H root=MACHINE,key=0;
    View *v=record.row+i;
    if(parent){
        v->parent=RegOpenKeyExW(MACHINE,BASE,0,0x20019|parent,&root);
        if(v->parent)return;
    }
    v->opened=RegOpenKeyExW(root,parent?L"Branch":FULL,0,1|choice,&key);
    if(!v->opened){
        ask(key,L"Target",&v->target);
        ask(key,L"Control",&v->control);
        B byte=0xa7;
        v->write=RegSetValueExW(key,L"Target",0,3,&byte,1);
        v->closed=RegCloseKey(key);
    }
    if(parent)v->parentClosed=RegCloseKey(root);
}
static U request(U choice,U create){
    H key=0;U disposition=0;
    U status=create?RegCreateKeyExW(MACHINE,FULL L"\\Ordinary",0,0,0,2|choice,0,&key,&disposition):
        RegOpenKeyExW(MACHINE,FULL,0,2|choice,&key);
    if(!status)RegCloseKey(key);
    return status;
}
void entry(void){
    record.bits=8*sizeof(H);record.pid=GetCurrentProcessId();
    sample(0,0,0);sample(1,0,0x200);sample(2,0,0x100);
    sample(3,0x200,0);sample(4,0x100,0);
    sample(5,0x200,0x100);sample(6,0x100,0x200);
    H key=(H)(__UINTPTR_TYPE__)42;
    record.invalid=RegOpenKeyExW(MACHINE,FULL,0,0x301,&key);
    record.invalidHandle=!!key;
    if(!record.invalid)RegCloseKey(key);
    record.write32=request(0x200,0);record.write64=request(0x100,0);
    record.create32=request(0x200,1);record.create64=request(0x100,1);
    H f=CreateFileW(DOCS L"record" ID WIDTH L".bin",0x40000000u,0,0,1,128,0);
    if(f==(H)-1) ExitProcess(201);
    U n;
    if(!WriteFile(f,&record,sizeof(record),&n,0)||n!=sizeof(record))ExitProcess(202);
    if(!CloseHandle(f))ExitProcess(203);
    char msg[]="Target 00 00 00 00 00 00 00 Control 00 00 00 00 00 00 00\r\n";
    for(U i=0;i<7;i++){
        for(U j=0;j<2;j++){
            msg[7+3*i+j]="0123456789abcdef"[(record.row[i].target.value[0]>>(4-4*j))&15];
            msg[36+3*i+j]="0123456789abcdef"[(record.row[i].control.value[0]>>(4-4*j))&15];
        }
    }
    if(!WriteFile(GetStdHandle(-11),msg,sizeof(msg)-1,&n,0)||n!=sizeof(msg)-1)ExitProcess(204);
    ExitProcess(0);
}

/* Native console program. No expected values are carried in the executable. */
typedef unsigned long long Handle;
typedef unsigned short W;
__declspec(dllimport) Handle LoadLibraryW(const W*);
__declspec(dllimport) void *GetProcAddress(Handle,const char*);
__declspec(dllimport) unsigned GetLastError(void);
__declspec(dllimport) Handle GetStdHandle(unsigned);
__declspec(dllimport) unsigned WriteFile(Handle,const void*,unsigned,unsigned*,void*);
__declspec(dllimport) void ExitProcess(unsigned);
static void observe(char which,const W *name) {
    Handle h=LoadLibraryW(name);
    unsigned value=0;
    char line[]="READ ? ? 00000000\n";
    line[5]=which;
    if(h){
        unsigned (*f)(void)=(unsigned (*)(void))GetProcAddress(h,"BundleIdentity");
        if(!f)ExitProcess(73);
        value=f();
        line[7]='V';
    }else{
        value=GetLastError();
        line[7]='E';
    }
    for(unsigned i=0;i<8;i++)line[9+i]="0123456789abcdef"[(value>>(28-4*i))&15];
    unsigned n=0;
    if(!WriteFile(GetStdHandle((unsigned)-11),line,sizeof(line)-1,&n,0)||n!=sizeof(line)-1)ExitProcess(74);
}
void entry(void) {
    observe('T',L"token.dll");
    observe('C',L"choice.dll");
    ExitProcess(0);
}

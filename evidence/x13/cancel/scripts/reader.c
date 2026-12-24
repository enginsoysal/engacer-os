/* One import is either optional or mandatory. No expected result in the code. */
typedef unsigned long long Handle;
typedef unsigned short W;
__declspec(dllimport) Handle LoadLibraryW(const W*);
__declspec(dllimport) void *GetProcAddress(Handle,const char*);
__declspec(dllimport) unsigned GetLastError(void);
__declspec(dllimport) Handle GetStdHandle(unsigned);
__declspec(dllimport) unsigned WriteFile(Handle,const void*,unsigned,unsigned*,void*);
__declspec(dllimport) void ExitProcess(unsigned);
__declspec(dllimport) unsigned BundleIdentity(void);
void entry(void) {
    char text[]="READ ? 00000000\n";
    unsigned value=0;
#ifdef STATIC_IMPORT
    value=BundleIdentity();
    text[5]='S';
#else
    Handle h=LoadLibraryW(DLLNAME);
    if(h){
        unsigned (*f)(void)=(unsigned (*)(void))GetProcAddress(h,"BundleIdentity");
        if(!f)ExitProcess(73);
        value=f();
        text[5]='V';
    }else{
        value=GetLastError();
        text[5]='E';
    }
#endif
    for(unsigned i=0;i<8;i++)text[7+i]="0123456789abcdef"[(value>>(28-4*i))&15];
    unsigned n=0;
    Handle stdout=GetStdHandle((unsigned)-11);
    if(!WriteFile(stdout,text,sizeof(text)-1,&n,0)||n!=sizeof(text)-1)ExitProcess(74);
    const char continued[]="ENTERED AND COMPLETED\n";
    if(!WriteFile(stdout,continued,sizeof(continued)-1,&n,0)||n!=sizeof(continued)-1)ExitProcess(75);
    ExitProcess(0);
}

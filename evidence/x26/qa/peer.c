__declspec(dllimport) void *GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(void*,const void*,unsigned,unsigned*,void*);
__declspec(dllimport) void ExitProcess(unsigned);
#define STR2(x) #x
#define STR(x) STR2(x)
void entry(void) {
    char const* msg="Peer " STR(SEED) "\r\n";
    unsigned n=sizeof("Peer " STR(SEED) "\r\n")-1,written=0;
    int ok=WriteFile(GetStdHandle((unsigned)-11),msg,n,&written,0);
    ExitProcess(ok&&written==n ? 0 : 7);
}

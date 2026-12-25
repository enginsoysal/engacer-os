/* Freestanding Windows x64 probe. No Engacer libraries or OS identifiers. */
typedef unsigned DWORD;
typedef void *HANDLE;
#define IMPORT __declspec(dllimport)
IMPORT char *GetCommandLineA(void);
IMPORT HANDLE GetStdHandle(DWORD);
IMPORT int WriteFile(HANDLE,const void *,DWORD,DWORD *,void *);
IMPORT void Sleep(DWORD);
IMPORT __declspec(noreturn) void ExitProcess(DWORD);
static char *next(char *s) {
    unsigned quote=0;
    while (*s) {
        if(*s=='"')quote=!quote;
        if(!quote&&*s==' ')break;
        ++s;
    }
    while(*s==' ')++s;
    return s;
}
void entry(void) {
    char *args=next(GetCommandLineA());
    char op=*args;
    if((op!='0'&&op!='7'&&op!='w')||args[1]!=' ')ExitProcess(81);
    char *input=next(args);
    unsigned n=0;
    while(input[n]&&n<96)++n;
    if(!n||n==96)ExitProcess(82);
    unsigned char out[96];
    const char symbols[]="0123456789abcdef";
    for(unsigned i=0;i<n;++i){
        char ch=input[n-1-i];
        unsigned v=0;
        while(v<16&&symbols[v]!=ch)++v;
        if(v==16)ExitProcess(83);
        out[i]=symbols[(v+5*i+3)%16];
    }
    DWORD bytes=0;
    if(!WriteFile(GetStdHandle((DWORD)-11),out,n,&bytes,0)||bytes!=n)ExitProcess(84);
    if(op=='w')Sleep(15000);
    ExitProcess(op=='7'?7:0);
}

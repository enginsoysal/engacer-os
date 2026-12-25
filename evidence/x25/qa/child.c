typedef unsigned U;
typedef unsigned short Wide;
#define API __declspec(dllimport) __stdcall
API void ExitProcess(U);
API U GetCurrentProcessId(void);
API const Wide* GetCommandLineW(void);
API U GetStdHandle(int);
API U WriteFile(U,const void*,U,U*,void*);
API U LoadLibraryW(const Wide*);
API U GetProcAddress(U,const char*);
API U FreeLibrary(U);
API U GetLastError(void);
API void SetLastError(U);
typedef U (__cdecl *Fn)(U,volatile U*);
static void emit(char tag,const volatile U *v,U size){
    char text[256];
    U n=0;
    text[n++]=tag;
    for(U i=0;i<size;i++){
        text[n++]=' ';
        U x=v[i];
        for(U j=0;j<8;j++)text[n++]="0123456789abcdef"[(x>>(28-4*j))&15];
    }
    text[n++]='\n';
    U written=0;
    if(!WriteFile(GetStdHandle(-11),text,n,&written,0)||written!=n)ExitProcess(201);
}
static U input(void){
    const Wide *p=GetCommandLineW();
    while(*p&&*p!=' ')++p;
    if(!*p)ExitProcess(203);
    U x=0;
    for(U i=0;i<8;i++){
        U c=*++p;
        if(c>='0'&&c<='9')c-='0';
        else if(c>='a'&&c<='f')c=c-'a'+10;
        else ExitProcess(204);
        x=x*16+c;
    }
    return x;
}
#define CHECK(x,n) do{if(!(x)){U err=GetLastError();U e[]={GetCurrentProcessId(),n,err};emit('Q',e,3);ExitProcess(n);}}while(0)
static U test(U index,U x){
    volatile U obs[9]={0};
    U first=LoadLibraryW(L"orbit.dll");
    CHECK(first,10);
    Fn fold=(Fn)GetProcAddress(first,"Fold");
    CHECK(fold,11);
    U one=fold(x,obs);
    U twice=LoadLibraryW(L"orbit.dll");
    CHECK(twice==first,12);
    U wheel=LoadLibraryW(L"wheel.dll");
    CHECK(wheel&&wheel!=first,13);
    Fn mix=(Fn)GetProcAddress(wheel,"Mix");
    CHECK(mix,14);
    U two=mix(x+1,obs);
    U a[]={index,x,first,twice,wheel,(U)fold,(U)mix,one,two};
    emit('L',a,9);
    emit('A',obs,9);
    SetLastError(0);
    U absent=GetProcAddress(first,"Absent");
    U error=GetLastError();
    U neg[]={absent,error};emit('N',neg,2);
    CHECK(FreeLibrary(wheel),15);
    CHECK(FreeLibrary(first),16);
    CHECK(!obs[0],17);
    Fn remains=(Fn)GetProcAddress(twice,"Fold");
    CHECK(remains==fold,18);
    U three=remains(x+2,obs);
    U b[]={(U)remains,three};emit('V',b,2);
    emit('K',obs,9);
    CHECK(FreeLibrary(twice),19);
    emit('U',obs,9);
    SetLastError(0);
    U stale=GetProcAddress(first,"Fold");
    U staleErr=GetLastError();
    SetLastError(0);
    U gone=GetProcAddress(wheel,"Mix");
    U goneErr=GetLastError();
    U c[]={stale,staleErr,gone,goneErr};emit('G',c,4);
    return one^two^three;
}
void entry(void){
    U x=input();
    U p[]={GetCurrentProcessId(),x};
    emit('P',p,2);
    U a=test(0,x);
    SetLastError(0);
    U wrong=LoadLibraryW(L"wide.dll");
    U error=GetLastError();
    U w[]={wrong,error};emit('W',w,2);
    SetLastError(0);
    U bad=LoadLibraryW(L"reject.dll");
    U status=GetLastError();
    U y[]={bad,status};emit('Y',y,2);
    U b=test(1,x+3571);
    ExitProcess(a*17u+b);
}

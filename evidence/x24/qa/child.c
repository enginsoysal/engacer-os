typedef unsigned U;
typedef unsigned short Wide;
#define API __declspec(dllimport) __stdcall
API void ExitProcess(U);
API U GetCurrentProcessId(void);
API const Wide* GetCommandLineW(void);
API U GetStdHandle(int);
API U WriteFile(U,const void*,U,U*,void*);
API U GetCurrentThreadId(void); API U GetTickCount(void);
typedef U (__stdcall *Proc)(U);
API U CreateThread(void*,U,Proc,U,U,U*);
API void ExitThread(U);
API U GetExitCodeThread(U,U*);
API U WaitForSingleObject(U,U);
API U CreateEventW(void*,U,U,const Wide*);
API U SetEvent(U);
API U ResetEvent(U);
API U CloseHandle(U);
API U TlsAlloc(void);
API U TlsSetValue(U,U);
API U TlsGetValue(U);
API U TlsFree(U);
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
#define CHECK(x,n) do{if(!(x)){U e[]={GetCurrentThreadId(),n};emit('Q',e,2);ExitProcess(n);}}while(0)
static U slot,gate[2],ready[2],threads[2],ids[2],seed;
static volatile U steps;
static U teb(void){U x;__asm__ volatile("movl %%fs:0x18,%0":"=r"(x));return x;}
static U fsid(void){U x;__asm__ volatile("movl %%fs:0x24,%0":"=r"(x));return x;}
volatile U entry_sp[2];
U __stdcall routine(U who);
__declspec(naked) static U __stdcall start(U who){
    __asm__ volatile("movl 4(%esp),%eax\nmovl %esp,_entry_sp-4(,%eax,4)\njmp _routine@4");
}
U __stdcall routine(U who){
    U i=who-1;
    CHECK(i<2,10);
    U tid=GetCurrentThreadId();
    U v=seed^(i?0xb5c18d73u:0x3562a417u);
    CHECK(TlsGetValue(slot)==0,11);
    CHECK(TlsSetValue(slot,v),12);
    CHECK(SetEvent(ready[i]),13);
    for(U round=0;round<12;round++){
        CHECK(WaitForSingleObject(gate[i],5000)==0,14);
        if(i&&round==11)CHECK(WaitForSingleObject(ready[0],5000)==0,15);
        U old=TlsGetValue(slot);
        U next=(old*1664525u+1013904223u)^(round+who*73);
        U row[]={steps,i,round,GetCurrentThreadId(),fsid(),teb(),old,next,entry_sp[i]};
        emit('T',row,9);
        CHECK(steps==2*round+i&&old==v&&tid==fsid(),16);
        CHECK(WaitForSingleObject(gate[i],0)==258,17);
        v=next;
        CHECK(TlsSetValue(slot,v),18);
        ++steps;
        if(!i||round<11)CHECK(SetEvent(gate[1-i]),19);
    }
    if(i)ExitThread(TlsGetValue(slot));
    return TlsGetValue(slot);
}
void entry(void){
    seed=input();
    slot=TlsAlloc();
    CHECK(slot!=~0u&&TlsSetValue(slot,seed),20);
    for(U i=0;i<2;++i){
        gate[i]=CreateEventW(0,0,0,0);
        ready[i]=CreateEventW(0,1,0,0);
        CHECK(gate[i]&&ready[i],21);
    }
    for(U i=0;i<2;++i){
        threads[i]=CreateThread(0,0,start,i+1,0,ids+i);
        CHECK(threads[i],22);
        CHECK(!WaitForSingleObject(ready[i],5000),23);
    }
    U p[]={GetCurrentProcessId(),GetCurrentThreadId(),fsid(),teb(),seed,slot,ids[0],ids[1]};
    emit('P',p,8);
    CHECK(!WaitForSingleObject(ready[0],0)&&ResetEvent(ready[0]),24);
    U stamp=GetTickCount(); U t=WaitForSingleObject(ready[0],75); U elapsed=GetTickCount()-stamp;
    U a=0,b=0;
    CHECK(GetExitCodeThread(threads[0],&a)&&GetExitCodeThread(threads[1],&b),25);
    U q[]={t,WaitForSingleObject(threads[0],0),WaitForSingleObject(threads[1],0),a,b,TlsGetValue(slot),steps,elapsed};
    emit('W',q,8);
    CHECK(t==258&&!steps&&TlsGetValue(slot)==seed,26);
    CHECK(SetEvent(gate[0]),27);
    for(U i=0;i<2;++i){
        U wait=WaitForSingleObject(threads[i],10000);
        U result=0;
        CHECK(GetExitCodeThread(threads[i],&result),28);
        U row[]={i,ids[i],wait,result,steps,TlsGetValue(slot),fsid(),teb()};
        emit('J',row,8);
        CHECK(!wait&&steps==23+i&&TlsGetValue(slot)==seed,29);
        CHECK(CloseHandle(threads[i]),30);
        if(!i)CHECK(SetEvent(ready[0]),31);
    }
    for(U i=0;i<2;++i)CHECK(CloseHandle(gate[i])&&CloseHandle(ready[i]),32);
    CHECK(TlsFree(slot),33);
    U stale=TlsSetValue(slot,seed);
    U fresh=TlsAlloc();
    CHECK(fresh!=~0u,34);
    U first=TlsGetValue(fresh);
    CHECK(TlsFree(fresh),35);
    U z[]={steps,GetCurrentThreadId(),fsid(),teb(),stale,fresh,first};emit('D',z,7);
    ExitProcess(0);
}




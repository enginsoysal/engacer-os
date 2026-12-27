/* Synthetic i386 Windows delay-loader fixture. No CRT startup. */
typedef unsigned U;
typedef unsigned char B;
typedef unsigned short W;
#define API __declspec(dllimport) __stdcall
API void ExitProcess(U);
API U GetCurrentProcessId(void);
API U GetStdHandle(int);
API U WriteFile(U,const void*,U,U*,void*);
API U ReadFile(U,void*,U,U*,void*);
API U CreateFileW(const W*,U,U,void*,U,U,U);
API U CloseHandle(U);
API U LoadLibraryA(const char*);
API U FreeLibrary(U);
API U GetProcAddress(U,const char*);
API U GetLastError(void);
API void SetLastError(U);
__declspec(dllimport) void * __cdecl malloc(U);
__declspec(dllimport) void __cdecl free(void*);
__declspec(dllimport) void __cdecl checkAbsentExport36(void);
extern B __ImageBase;
#define DOC L"C:\\Users\\Owner\\Documents\\"
#define VA(r) ((U)&__ImageBase+(r))
static volatile U out[32];
static B key[32],proof[512];
static void check(U ok,U err){if(!ok)ExitProcess(err);}
static void finish(U code){
    U n,h=CreateFileW(DOC L"report.bin",0x40000000u,0,0,1,0,0);
    check(h!=0xffffffffu&&WriteFile(h,(const void*)out,sizeof(out),&n,0)&&n==sizeof(out),80);
    if(!code)check(WriteFile(h,proof,sizeof(proof),&n,0)&&n==sizeof(proof),81);
    check(CloseHandle(h),82);
    ExitProcess(code);
}
/* LLD supplies the descriptor, lookup entries, initial IAT and resolver thunks. */
U __stdcall __delayLoadHelper2(const U *d,volatile U *slot){
    U event=out[1]++;
    check(event<2&&d[0]==1,83);
    U i=((U)slot-VA(d[3]))/4;
    check(i<2,84);
    U rva=((const U*)VA(d[4]))[i];
    check(rva&&!(rva&0x80000000u),85);
    volatile U *m=(volatile U*)VA(d[2]);
    volatile U *row=out+8+event*8;
    row[0]=(U)d;
    row[1]=(U)slot;
    row[2]=*slot;
    row[3]=*m;
    row[4]=VA(rva)+2;
    if(!*m){
        *m=LoadLibraryA((const char*)VA(d[1]));
        out[2]++;
    }
    check(*m!=0,86);
    row[5]=*m;
    SetLastError(0);
    U target=GetProcAddress(*m,(const char*)row[4]);
    row[6]=target;
    if(!target){
        row[7]=GetLastError();
        out[3]=FreeLibrary(*m);
        out[4]=*slot;
        finish(row[7]);
    }
    *slot=target;
    row[7]=*slot;
    return target;
}
void entry(void){
    out[0]=GetCurrentProcessId();
    out[5]=out[1];
#ifdef MISSING
    checkAbsentExport36();
    ExitProcess(87);
#else
    U n,h=CreateFileW(DOC L"challenge.bin",0x80000000u,1,0,3,0,0);
    check(h!=0xffffffffu&&ReadFile(h,key,sizeof(key),&n,0)&&n==sizeof(key)&&CloseHandle(h),88);
    for(U round=0;round<8;round++){
        volatile B *p=malloc(64);
        check(p!=0,89);
        if(!round)out[6]=out[1];
        for(U i=0;i<64;i++)p[i]=(B)(key[(i+round)&31]^(round*43+i*7));
        for(U i=0;i<64;i++)proof[round*64+i]=p[i];
        out[24+round]=(U)p;
        free((void*)p);
        if(!round)out[7]=out[1];
        check(out[1]==2,90);
    }
    out[3]=FreeLibrary(out[13]);
    out[4]=*(volatile U*)out[9];
    check(out[3]&&out[4]==out[14]&&*(volatile U*)out[17]==out[22],91);
    finish(0);
#endif
}


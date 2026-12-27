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
extern volatile B * __cdecl take(U);
extern void __cdecl drop(volatile B *);
volatile U saved,calls,unbalanced;
#define DOC L"C:\\Users\\Owner\\Documents\\"
#define BIG (2097152u+73u)
#define N 4097u
static U out[20+N];
static B key[32];
static U digest=2166136261u;
static void check(U ok,U err){if(!ok)ExitProcess(err);}
static void progress(const char *msg,U n){
    U wrote;
    check(WriteFile(GetStdHandle(-11),msg,n,&wrote,0)&&wrote==n,72);
}
static volatile B *get(U n){
    volatile B *p=take(n);
    check(p&&((U)p&7)==0,73);
    return p;
}
static B val(U k,U i){return (B)(key[(k+i)&31]^(i*71+k*17)^(i>>8));}
static void fill(volatile B *p,U n,U tag){
    for(U i=0;i<n;++i)p[i]=val(tag,i);
}
static void verify(volatile B *p,U n,U tag){
    for(U i=0;i<n;++i){
        B v=p[i];
        check(v==val(tag,i),74);
        digest=(digest^v)*16777619u;
    }
}
void entry(void){
    U h=CreateFileW(DOC L"challenge.bin",0x80000000u,1,0,3,0,0),n;
    check(h!=0xffffffffu&&ReadFile(h,key,sizeof(key),&n,0)&&n==sizeof(key)&&CloseHandle(h),71);
    out[0]=GetCurrentProcessId();
    drop(0);
    out[1]=calls;
    volatile B *a=get(23),*b=get(4099),*c=get(65537);
    out[2]=(U)a;out[3]=(U)b;out[4]=(U)c;
    fill(a,23,1);fill(b,4099,2);fill(c,65537,3);
    check(!unbalanced,75);
    for(U i=0;i<N;++i){
        U len=1+((key[i&31]+i*13)%129);
        volatile B *x=get(len);
        out[20+i]=(U)x;
        fill(x,len,10+i);
#ifdef MISMATCH
        if(i==2039)x[len-1]^=1;
#endif
        verify(x,len,10+i);
        check(a[i%23]==val(1,i%23)&&b[i%4099]==val(2,i%4099)&&c[i*11%65537]==val(3,i*11%65537),76);
        drop(x);
        check(!unbalanced,77);
    }
    out[5]=calls;out[6]=digest;
    progress("cycles\n",7);
    verify(a,23,1);verify(b,4099,2);verify(c,65537,3);
    out[7]=digest;
    drop(b);
    volatile B *big=get(BIG);
    out[8]=(U)big;
    fill(big,BIG,4);
    out[9]=big[0];out[10]=big[BIG-1];
    volatile B *impossible=take(0xfffffff0u);
    out[11]=(U)impossible;check(!impossible,78);
    verify(big,BIG,4);out[12]=digest;
    verify(a,23,1);verify(c,65537,3);
    drop(big);drop(a);drop(c);drop(0);
    out[13]=digest;out[14]=calls;out[15]=unbalanced;out[16]=saved;
    check(!unbalanced,79);
    out[17]=N;out[18]=BIG;out[19]=key[31];
    h=CreateFileW(DOC L"report.bin",0x40000000u,0,0,1,0,0);
    check(h!=0xffffffffu&&WriteFile(h,out,sizeof(out),&n,0)&&n==sizeof(out)&&CloseHandle(h),80);
    progress("reported\n",9);
    ExitProcess(0);
}



/* Identical application source and runtime input on i386 and x86-64. */
typedef unsigned U;
typedef unsigned char B;
typedef unsigned short W;
typedef __UINTPTR_TYPE__ H;
#define API __declspec(dllimport) __stdcall
API void ExitProcess(U);
API U GetCurrentProcessId(void);
API H GetStdHandle(int);
API U GetTickCount(void);
API U WriteFile(H,const void*,U,U*,void*);
API U ReadFile(H,void*,U,U*,void*);
API H CreateFileW(const W*,U,U,void*,U,U,H);
API U CloseHandle(H);
API U GetLastError(void);
API void SetLastError(U);
API int MultiByteToWideChar(U,U,const char*,int,W*,int);
API int WideCharToMultiByte(U,U,const W*,int,char*,int,const char*,int*);
API W *lstrcpyW(W*,const W*);
API W *lstrcatW(W*,const W*);
API int lstrcmpW(const W*,const W*);
API int CompareFileTime(const void*,const void*);
#define DOC L"C:\\Users\\Owner\\Documents\\"
typedef struct {U kind,cp,flags;int units,capacity;U opt;B data[128];} Input;
typedef struct {int result;U error;int substitute;B data[80];} Row;
static struct {U pid,bits,count;Row rows[256];} out;
static U * volatile anchor=&out.pid;
static Input vectors[256];
static void check(U ok,U err){if(!ok)ExitProcess(err);}
void entry(void){
    check(anchor==&out.pid,70);
    out.pid=GetCurrentProcessId();
    out.bits=sizeof(H)*8;
    U n=0;
    H h=CreateFileW(DOC L"challenge.bin",0x80000000u,1,0,3,0,0);
    check(h!=(H)-1&&ReadFile(h,vectors,sizeof(vectors),&n,0)&&n&&!(n%sizeof(Input))&&CloseHandle(h),71);
    out.count=n/sizeof(Input);
    for(U i=0;i<out.count;++i){
        Input *x=vectors+i;
        Row *r=out.rows+i;
        for(U j=0;j<80;j++)r->data[j]=(B)(j^0xb7);
        void *src=(x->opt&8)?0:x->data;
        void *dst=(x->opt&4)||!x->capacity?0:r->data+4;
        W *left=(W*)x->data,*right=(W*)(x->data+64),*wide=(W*)(r->data+4);
        r->substitute=0x5c563213;
        SetLastError(0);
        switch(x->kind){
        case 0:r->result=MultiByteToWideChar(x->cp,x->flags,src,x->units,dst,x->capacity);break;
        case 1:r->result=WideCharToMultiByte(x->cp,x->flags,src,x->units,dst,x->capacity,(x->opt&2)?"!":0,(x->opt&1)?&r->substitute:0);break;
        case 2:r->result=lstrcpyW(wide,left)==wide;break;
        case 3:for(U j=0;j<32;j++){wide[j]=left[j];if(!left[j])break;}
               r->result=lstrcatW(wide,right)==wide;break;
        case 4:r->result=lstrcmpW(left,right);break;
        case 5:r->result=CompareFileTime(left,x->data+8);break;
        default:ExitProcess(72);
        }
        r->error=GetLastError();
    }
    U want=12+sizeof(Row)*out.count;
    h=CreateFileW(DOC L"report.bin",0x40000000u,0,0,1,0,0);
    check(h!=(H)-1&&WriteFile(h,&out,want,&n,0)&&n==want&&CloseHandle(h),74);
    char progress[]="report 00000000 bytes 00000000 pid 00000000\n";
    for(U i=0;i<8;i++){
        progress[7+i]="0123456789abcdef"[(out.count>>(28-4*i))&15];
        progress[22+i]="0123456789abcdef"[(want>>(28-4*i))&15];
        progress[35+i]="0123456789abcdef"[(out.pid>>(28-4*i))&15];
    }
    check(WriteFile(GetStdHandle(-11),progress,sizeof(progress)-1,&n,0)&&n==sizeof(progress)-1,75);
    U start=GetTickCount();
    do{for(volatile U spin=0;spin<100000u;++spin){}}while((U)(GetTickCount()-start)<3500);
    ExitProcess(0);
}




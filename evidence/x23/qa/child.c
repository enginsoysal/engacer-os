typedef unsigned U;
typedef unsigned short Wide;
#define API __declspec(dllimport) __stdcall
API void ExitProcess(U);
API U GetCurrentProcessId(void);
API const Wide* GetCommandLineW(void);
API U GetStdHandle(int);
API U WriteFile(U,const void*,U,U*,void*);
typedef int (__stdcall *Filter)(U**);
API Filter SetUnhandledExceptionFilter(Filter);

volatile U snap[24];
extern void divide(void);
extern unsigned char fault_site, resume_site;
/* Capture the actual stack, selector and registers. Carry is set before
 * DIV and used by ADC, the first instruction after the expected fault. */
__asm__(
 ".text\n"
 ".globl _divide,_fault_site,_resume_site\n"
 "_divide:\n"
 "pushal\n"
 "movl %esp,_snap+4\n"
 "movw %fs,_snap+8\n"
 "movl _snap,%eax\n"
 "movl $0x1234abcd,%ebx\n"
 "xorl %ecx,%ecx\n"
 "movl $0x13572468,%edx\n"
 "movl $0x7d8f4931,%esi\n"
 "movl $0x23944115,%edi\n"
 "movl $0x3da909c5,%ebp\n"
 "stc\n"
 "pushfl\n"
 "popl _snap+12\n"
 "_fault_site:\n"
 "divl %ecx\n"
 "_resume_site:\n"
 "adcl $0x56781234,%eax\n"
 "movl %eax,_snap+16\n"
 "movl %ebx,_snap+20\n"
 "movl %ecx,_snap+24\n"
 "movl %edx,_snap+28\n"
 "movl %esi,_snap+32\n"
 "movl %edi,_snap+36\n"
 "movl %ebp,_snap+40\n"
 "movl %esp,_snap+44\n"
 "movw %fs,_snap+48\n"
 "popal\n"
 "retl\n");
static volatile U record[24];
static int __stdcall handler(U **p){
    U *r=p[0],*ctx=p[1];
    ++record[0];
    record[1]=r[0];record[2]=r[1];record[3]=r[3];record[4]=r[4];
    record[5]=ctx[0];
    for(U i=0;i<16;++i)record[6+i]=ctx[35+i];
    if(record[0]!=1||r[0]!=0xc0000094u||r[3]!=(U)&fault_site||
       ctx[46]!=(U)&fault_site||ctx[49]!=snap[1])return 0;
    ctx[44]=ctx[44]*263u+931u;
    ctx[46]=(U)&resume_site;
    return -1;
}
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
void entry(void){
    U x=input(),pid=GetCurrentProcessId();
    if(!(x&1)&&SetUnhandledExceptionFilter(handler)!=0)ExitProcess(205);
    U args[]={pid,x,(U)&fault_site,(U)&resume_site,(x&1)?0:(U)handler};
    emit('P',args,5);
    snap[0]=x;
    divide();
    emit('H',record,22);
    emit('R',snap,13);
    if(SetUnhandledExceptionFilter(0)!=handler)ExitProcess(206);
    ExitProcess(snap[4]);
}


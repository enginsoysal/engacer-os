/* Freestanding Windows caller. COMCTL32 InitCommonControls is linked by ordinal only. */
typedef unsigned U;typedef __UINTPTR_TYPE__ H;typedef unsigned short W;typedef unsigned char B;
#define API __declspec(dllimport) __stdcall
#define DOC L"C:\\Users\\Owner\\Documents\\"
#define PROGRESS L"msctls_progress32"
#define UNKNOWN L"ProgressClassAbsentQA"
API void ExitProcess(U);
API U GetCurrentProcessId(void);
API U WriteFile(H,const void*,U,U*,void*);
API U ReadFile(H,void*,U,U*,void*);
API H CreateFileW(const W*,U,U,void*,U,U,H);
API U CloseHandle(H);
API H GetStdHandle(int);
API U GetLastError(void);
API void SetLastError(U);
API H LoadLibraryA(const char*);
API H GetProcAddress(H,const char*);
API void Sleep(U);
API void InitCommonControls(void);
typedef struct {U style;H proc;int clsExtra,winExtra;H instance,icon,cursor,background;const W *menu,*name;} Class;
_Static_assert(sizeof(Class)==(sizeof(H)==4?40:72),"WNDCLASSW");
typedef U (__stdcall *Init)(U*);
typedef U (__stdcall *Info)(H,const W*,Class*);
typedef H (__stdcall *Create)(U,const W*,const W*,U,int,int,int,int,H,H,H,void*);
typedef U (__stdcall *Window)(H);
typedef H (__stdcall *Send)(H,U,H,H);

typedef struct {H window;U id;H wp,lp;U time;int x,y;} Message;
_Static_assert(sizeof(Message)==(sizeof(H)==4?28:48),"message");
typedef U (__stdcall *Post)(H,U,H,H);
typedef U (__stdcall *Peek)(Message*,H,U,U,U);
typedef H (__stdcall *Dispatch)(const Message*);
typedef void (__stdcall *Quit)(int);
typedef int (__stdcall *Get)(Message*,H,U,U);
typedef U (__stdcall *Pos)(void);

typedef U (__stdcall *Translate)(const Message*);
static U out[640];static U *volatile anchor=out;static B seed[128];

typedef U (__stdcall *Alloc)(B*,B,U,U,U,U,U,U,U,U,B**);
typedef U (__stdcall *Verify)(B*);
typedef U (__stdcall *Equal)(B*,B*);
typedef U (__stdcall *Copy)(U,B*,B*);
typedef U (__stdcall *ToText)(B*,W**);
typedef U (__stdcall *FromText)(const W*,B**);
typedef B *(__stdcall *Field)(B*);
typedef U *(__stdcall *At)(B*,U);
typedef void *(__stdcall *Release)(void*);
static B auth[4][6]={{0,0,0,0,0,5},{0xfe,0xdc,0xba,0x98,0x76,0x54},{255,255,255,255,255,255},{0,1,0,0,0,0}};
static B raw[68],buf[88],bad[76];
static U val[15];
static const W *invalid[]={L"S-1-5",L"S-1-5-",L"S-1-281474976710656-7",L"S-1-0x1000000000000-1",L"S-2-5-3",L"S-1-5-1-2-3-4-5-6-7-8-9-10-11-12-13-14-15-16"};
static U same(B*a,B*b,U length){for(U i=0;i<length;i++)if(a[i]!=b[i])return 0;return 1;}
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);

 H user=LoadLibraryA("USER32.dll");
 InitCommonControls();
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(user,"DefinitelyAbsentQA")==0;out[4]=GetLastError();

 H dll=LoadLibraryA("ADVAPI32.dll");
 Alloc alloc=(Alloc)GetProcAddress(dll,"AllocateAndInitializeSid");
 Verify valid=(Verify)GetProcAddress(dll,"IsValidSid"),length=(Verify)GetProcAddress(dll,"GetLengthSid");
 Equal equal=(Equal)GetProcAddress(dll,"EqualSid");
 Copy copy=(Copy)GetProcAddress(dll,"CopySid");
 ToText to=(ToText)GetProcAddress(dll,"ConvertSidToStringSidW");
 FromText from=(FromText)GetProcAddress(dll,"ConvertStringSidToSidW");
 Field authority=(Field)GetProcAddress(dll,"GetSidIdentifierAuthority"),number=(Field)GetProcAddress(dll,"GetSidSubAuthorityCount");
 At sub=(At)GetProcAddress(dll,"GetSidSubAuthority");
 Release release=(Release)GetProcAddress(dll,"FreeSid"),drop=(Release)GetProcAddress(LoadLibraryA("KERNEL32.dll"),"LocalFree");
 if(!alloc||!valid||!length||!equal||!copy||!to||!from||!authority||!number||!sub||!release||!drop)goto report;
 out[5]=1;
 B *pt=(B*)1;
 SetLastError(0);out[6]=!!alloc(auth[0],9,0,0,0,0,0,0,0,0,&pt);out[7]=GetLastError();out[8]=pt==0;
 SetLastError(0);out[9]=!!alloc(0,1,0,0,0,0,0,0,0,0,&pt);out[10]=GetLastError();
 bad[0]=1;bad[1]=16;out[11]=valid(bad);
 SetLastError(0);out[12]=length(bad);out[13]=GetLastError();
 bad[0]=2;bad[1]=1;out[14]=valid(bad);
 SetLastError(0);out[15]=!!copy(80,buf,bad);out[16]=GetLastError();
 SetLastError(0);out[17]=!!equal(bad,bad);out[18]=GetLastError();
 W* text=(W*)1;
 SetLastError(0);out[19]=!!to(bad,&text);out[20]=GetLastError();out[21]=text==0;
 out[22]=release(0)==0;
 for(U i=0;i<6;i++){
   pt=(B*)1;SetLastError(0);out[24+i*3]=!!from(invalid[i],&pt);out[25+i*3]=GetLastError();out[26+i*3]=pt==0;
 }
 for(U k=0;k<4;k++){
   U *r=out+64+k*144;
   unsigned count=k==0?8:k==1?4:k==2?15:1;
   unsigned bytes=8+4*count;
   if(k==0)for(U i=0;i<8;i++){U p=32*fresh+4*i;val[i]=seed[p]|((U)seed[p+1]<<8)|((U)seed[p+2]<<16)|((U)seed[p+3]<<24);}
   if(k==1){val[0]=0;val[1]=0xffffffffu;val[2]=0x80000000u;val[3]=seed[64+fresh];}
   if(k==2)for(U i=0;i<15;i++)val[i]=0xffffffffu;
   if(k==3)val[0]=17;
   raw[0]=1;raw[1]=count;
   for(U j=0;j<6;j++)raw[j+2]=auth[k][j];
   for(U j=0;j<4*count;j++)raw[j+8]=((B*)val)[j];
   B *s=raw;
   if(k!=2){r[0]=!!alloc(auth[k],count,val[0],val[1],val[2],val[3],val[4],val[5],val[6],val[7],&s);if(!s)goto report;}
   r[1]=!!valid(s);r[2]=length(s);r[3]=!!equal(raw,s);
   r[4]=authority(s)==s+2;r[5]=number(s)==s+1;
   for(U i=0;i<count;i++){U *p=sub(s,i);if((B*)p==s+8+4*i&&*p==val[i])r[6]++;}
   SetLastError(0);r[7]=!!sub(s,count);r[8]=GetLastError();
   for(U i=0;i<88;i++)buf[i]=0xab;
   SetLastError(0);r[9]=!!copy(bytes-1,buf+4,s);r[10]=GetLastError();
   for(U i=0;i<88;i++)if(buf[i]!=0xab)r[11]++;
   r[12]=!!copy(bytes,buf+4,s);r[13]=same(buf+4,s,bytes)&&buf[3]==0xab&&buf[4+bytes]==0xab;
   for(U i=0;i<bytes;i++)((B*)(r+20))[i]=buf[4+i];
   buf[3+bytes]^=1;r[14]=!!equal(s,buf+4);
   text=0;r[15]=!!to(s,&text);if(!text)goto report;
   U n=0;while(n<192&&text[n]){((W*)(r+40))[n]=text[n];n++;}
   r[37]=n;
   B *back=0;r[16]=!!from(text,&back);if(back){r[17]=!!equal(back,s)&&same(back,s,bytes);r[18]=!drop(back);}
   r[19]=!drop(text);
   if(k!=2)r[38]=!release(s);
   SetLastError(0);r[136]=!!copy(bytes,0,raw);r[137]=GetLastError();
   if(copy(bytes,buf,raw)&&copy(bytes,buf+4,buf))r[138]=same(buf+4,raw,bytes);
 }
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}

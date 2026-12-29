/* Independent IIDFromString caller. */
typedef unsigned U;typedef __UINTPTR_TYPE__ H;typedef unsigned short W;typedef unsigned char B;
#define API __declspec(dllimport) __stdcall
#define DOC L"C:\\Users\\Owner\\Documents\\"
API void ExitProcess(U);
API U GetCurrentProcessId(void);
API U WriteFile(H,const void*,U,U*,void*);
API U ReadFile(H,void*,U,U*,void*);
API H CreateFileW(const W*,U,U,void*,U,U,H);
API U CloseHandle(H);
API H GetStdHandle(int);
API U GetLastError(void);
API H LoadLibraryA(const char*);
API H GetProcAddress(H,const char*);
typedef U (__stdcall *Parse)(const W*,void*);
static struct {U head[8];struct {W text[40];U hr,pre;B guid[16];U post;} row[16];} out;
static U* volatile anchor=out.head;
static B seed[128];
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);
 H dll=LoadLibraryA("ole32.dll");
 Parse parse=(Parse)GetProcAddress(dll,"IIDFromString");
 if(!parse)ExitProcess(82);
 anchor[0]=sizeof(H)*8;out.head[1]=GetCurrentProcessId();out.head[2]=fresh;
 out.head[3]=GetProcAddress(dll,"IIDDefinitelyAbsent")==0;out.head[4]=GetLastError();out.head[5]=sizeof(out.row[0]);
 for(U i=0;i<16;i++){
  W *s=out.row[i].text;
  if(i<8){
   U pos=0;s[pos++]='{';
   for(U j=0;j<32;j++){
    if(j==8||j==12||j==16||j==20)s[pos++]='-';
    U v=(seed[16*i+j/2]>>((j&1)?0:4))&15;
    s[pos]=(pos+fresh)%2?L"0123456789ABCDEF"[v]:L"0123456789abcdef"[v];pos++;
   }
   s[pos]='}';
  }else if(i>9){
   for(U j=0;j<38;j++)s[j]=out.row[0].text[j];
   if(i==10){for(U j=0;j<36;j++)s[j]=s[j+1];s[36]=s[37]=0;}
   if(i==11)s[37]=0;
   if(i==12)s[38]='a';
   if(i==13)s[2]='z';
   if(i==14)s[9]='_';
   if(i==15)s[16]=0xe9;
  }
  out.row[i].pre=0x9ea71c3a;out.row[i].post=0x40b27ff2;
  for(U j=0;j<16;j++)out.row[i].guid[j]=0x6a;
  out.row[i].hr=parse(i==8?0:s,out.row[i].guid);
 }
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,&out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}

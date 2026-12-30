#include "prefix.h"
API int strcmp(const char*,const char*);API int _stricmp(const char*,const char*);
API int isxdigit(int);API H strlen(const char*);API H strnlen(const char*,H);
API char*strncpy(char*,const char*,H);API int wcscmp(const W*,const W*);
API W*wcscpy(W*,const W*);API H wcslen(const W*);API W*wcsncpy(W*,const W*,H);
API W*wcspbrk(const W*,const W*);API int _wcsupr_s(W*,H);API int wcscat_s(W*,H,const W*);
API int *_errno(void);
static const B seed[128]={
#include "seed.h"
};
static U row[670],n;
static U sign(int x){return (x>0)-(x<0);}
static void both(const char*a,const char*b){row[n++]=sign(strcmp(a,b));row[n++]=sign(_stricmp(a,b));}
static const W wide[]={65,98,233,937,0xd83d,0xde00,0};
static void hit(const W*key){W*p=wcspbrk(wide,key);row[n++]=p?(U)(p-wide):0xffffffff;}
static W buf[10];
static B rawbuf[10];static void emit(void){for(U i=0;i<10;i++)row[n++]=buf[i];}
void entry(void){
 InitCommonControls();
 const char raw[]={65,98,(char)233,(char)128,(char)(seed[1]|1),0};
 for(int i=-1;i<256;i++)row[n++]=isxdigit(i);
 both("Ab","aB");both("abc","ab");both("","abc");both("\xff","\x01");both("\xe9","\xc9");both(raw,raw);both("Z","a");
 row[n++]=sign(wcscmp(L"A",L"a"));row[n++]=sign(wcscmp(L"\xffff",L"\x1234"));
 row[n++]=sign(wcscmp(L"",L"b"));row[n++]=sign(wcscmp(wide,wide));row[n++]=sign(wcscmp(wide,L"Ab\xe9\x3a9"));
 row[n++]=strlen(raw);row[n++]=wcslen(wide);
 hit(L"");hit(L"bA");hit(L"\x3a9");hit(L"\xd83d\xde00");hit(L"z");hit(L"\xe9");
 for(U k=0;k<9;k++){
  for(U i=0;i<10;i++){rawbuf[i]=167;buf[i]=0x4141;}
  row[n++]=strnlen(raw,k);row[n++]=strncpy((char*)rawbuf+1,raw,k)==(char*)rawbuf+1;
  for(U i=0;i<10;i++)row[n++]=rawbuf[i];
  row[n++]=wcsncpy(buf+1,wide,k)==buf+1;emit();
 }
 for(U i=0;i<10;i++)buf[i]=0x4141;
 row[n++]=wcscpy(buf+1,wide)==buf+1;emit();
 for(U i=0;i<5;i++){
  static const U sizes[]={7,6,3,1,0};
  static const W data[]={0x4141,97,233,969,0xd83d,0xde00,122,0,0x4141,0x4141};
  for(U j=0;j<10;j++)buf[j]=data[j];
  *_errno()=0;row[n++]=_wcsupr_s(buf+1,sizes[i]);row[n++]=*_errno();emit();
 }
 for(int i=8;i>=0;i--){
  for(U j=0;j<10;j++)buf[j]=0x4141;
  buf[1]=65;buf[2]=66;buf[3]=0;*_errno()=0;
  row[n++]=wcscat_s(buf+1,i,L"\x3a9\xd83d\xde00z");row[n++]=*_errno();emit();
 }
 if(n!=670)ExitProcess(74);
 U amt=0;H file=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,row,sizeof row,&amt,0)||amt!=sizeof row||!CloseHandle(file))ExitProcess(83);
 ExitProcess(0);
}

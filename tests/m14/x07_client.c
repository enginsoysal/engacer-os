/* Independent Win64 file client. Read every fixture and create the last 32
 * files through the guest. The current length determines the next operation. */
#include <stdint.h>
#include "seed.h"
typedef uint64_t H;
typedef unsigned short W;
#define API __declspec(dllimport)
API H CreateFileW(const W*,unsigned,unsigned,void*,unsigned,unsigned,H);
API int ReadFile(H,void*,unsigned,unsigned*,void*);
API int WriteFile(H,const void*,unsigned,unsigned*,void*);
API unsigned GetTempPathW(unsigned,W*);
API int CloseHandle(H);
API H GetStdHandle(int);
API unsigned GetLastError(void);
API unsigned GetFileSize(H,unsigned*);
API __declspec(noreturn) void ExitProcess(unsigned);
static W path[256];
static unsigned char page[4096];
static unsigned index;
static void check(int ok,unsigned line){
 if(!ok)ExitProcess((line<<24)|(index<<12)|(GetLastError()&4095));
}
#define CHECK(x) check(!!(x),__LINE__)
static void say(const char*s){
 unsigned n=0,sent=0;
 while(s[n])n++;
 CHECK(WriteFile(GetStdHandle(-11),s,n,&sent,0)&&sent==n);
}
static void filename(unsigned i){
 unsigned n=0;
 if(i<1000){
  const W *p=L"C:\\Program Files\\7-Zip\\bulk\\";
  while(*p)path[n++]=*p++;
 }else{
  n=GetTempPathW(230,path);
  CHECK(n&&n<230);
 }
 const W *suffix=L"batch0000.dat";
 while(*suffix)path[n++]=*suffix++;
 path[n]=0;
 for(unsigned j=0;j<4;j++){path[n-5-j]='0'+i%10;i/=10;}
}
static H open_file(unsigned access,unsigned disposition){
 return CreateFileW(path,access,1,0,disposition,128,0);
}
static unsigned char value(unsigned offset){
 return (unsigned char)((SEED>>((offset%4)*8))+(index>>((offset%2)*8))+offset*37+(offset>>12));
}
static void write_data(H file,unsigned size){
 for(unsigned base=0;base<size;base+=sizeof page){
  unsigned n=size-base<sizeof page?size-base:sizeof page,done=0;
  for(unsigned k=0;k<n;k++)page[k]=value(base+k)^(size>32?255:0);
  CHECK(WriteFile(file,page,n,&done,0)&&done==n);
 }
 CHECK(CloseHandle(file));
}
void entry(void){
 unsigned created=0,large=0;
 for(index=0;index<1032;index++){
  filename(index);
  H h=open_file(0x80000000u,3);
  if(h==~0ull&&index>=1000&&GetLastError()==2){
   H w=open_file(0x40000000u,1);
   CHECK(w!=~0ull);
   write_data(w,32);
   created++;
   h=open_file(0x80000000u,3);
  }
  CHECK(h!=~0ull);
  unsigned high=0,n=GetFileSize(h,&high);
  CHECK(!high&&(n==32||(index==1031&&n==4194304)));
  for(unsigned base=0;base<n;base+=sizeof page){
   unsigned amount=n-base<sizeof page?n-base:sizeof page,got=0;
   CHECK(ReadFile(h,page,amount,&got,0)&&got==amount);
   for(unsigned k=0;k<amount;k++)CHECK(page[k]==(value(base+k)^(n>32?255:0)));
  }
  CHECK(CloseHandle(h));
  large=n>32;
 }
 say("verified 1032 files\n");
 if(created){CHECK(created==32);say("created 32 files\n");}
 else if(!large){
  index=1031;
  H file=open_file(0x40000000u,3);
  CHECK(file!=~0ull);
  say("replacing 32 bytes\n");
  write_data(file,4194304);
  say("closed replacement\n");
 }else say("verified replacement\n");
 ExitProcess(0);
}

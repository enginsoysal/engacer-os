#include <stdint.h>
#include <string.h>
#include <assert.h>
#define MS
typedef uint16_t WCHAR;
static unsigned error;
static void last8(unsigned value){error=value;}
/* Simulate the access syscall, including refusal before any write. */
#define W8_SYS_ACCESS 1
static unsigned writable,checked;
static int sys8(unsigned op,uintptr_t out,unsigned n,unsigned perm,unsigned d,unsigned e){
 assert(op==W8_SYS_ACCESS&&out&&perm==2&&!d&&!e);
 checked=n;
 return n>writable;
}
#include "../../user/windows8/system-directory148.inc"
int main(void){
 const WCHAR expected[]=u"C:\\Windows\\System32";
 for(unsigned cap=0;cap<=40;++cap){
  WCHAR output[42];for(unsigned i=0;i<42;++i)output[i]=0x9b9b;
  writable=sizeof(output);checked=0;error=123;unsigned n=f_GetSystemDirectoryW(output,cap);
  assert(n==(cap<=19?20u:19u)&&error==123);
  assert(checked==(cap<=19?0:40));
  if(cap<=19){for(unsigned i=0;i<42;++i)assert(output[i]==0x9b9b);}
  else{assert(!memcmp(output,expected,sizeof(expected)));for(unsigned i=20;i<42;++i)assert(output[i]==0x9b9b);}
 }
 assert(f_GetSystemDirectoryW(0,0)==20);error=0;
 assert(!f_GetSystemDirectoryW(0,20)&&error==87);
 WCHAR w[24]={55};char a[24]={55};
 writable=39;
 assert(!f_GetSystemDirectoryW(w,24)&&error==998&&w[0]==55);
 writable=19;
 assert(!f_GetSystemDirectoryA(a,24)&&error==998&&a[0]==55);
 writable=48;
 assert(f_GetSystemDirectoryA(a,24)==19&&!strcmp(a,"C:\\Windows\\System32"));
 assert(f_GetWindowsDirectoryA(a,24)==10&&!strcmp(a,"C:\\Windows"));
 assert(f_GetSystemWindowsDirectoryA(a,24)==10&&!strcmp(a,"C:\\Windows"));
 assert(f_GetWindowsDirectoryW(w,24)==10&&!memcmp(w,u"C:\\Windows",22));
 assert(f_GetSystemWindowsDirectoryW(w,24)==10&&!memcmp(w,u"C:\\Windows",22));
 return 0;
}

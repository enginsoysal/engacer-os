/* Win32 V6 volumes have no short aliases. Only return names that exist. */
#include <engine/winshared36.h>
static unsigned WINAPI f_GetShortPathNameW(const u16 *name,u16 *out,unsigned capacity){
 if(!name||(capacity&&!out))return fail(87);
 if(bridge.attributes(name)==UINT32_MAX)return 0;
 u16 path[1024];unsigned n=0;
 while(n<1024&&name[n]){path[n]=name[n];n++;}
 if(n==1024)return fail(206);
 if(capacity<=n)return n+1;
 path[n]=0;for(unsigned i=0;i<=n;i++)out[i]=path[i];
 return n;
}
static int search_regular36(const u16 *name){
 unsigned flags=bridge.attributes(name);
 return flags!=UINT32_MAX&&!(flags&16);
}
static unsigned search_len36(const u16 *s){unsigned n=0;while(s[n])n++;return n;}
static void search_copy36(u16 *to,const u16 *from,unsigned bytes){
 for(unsigned i=0;i<bytes/2;i++)to[i]=from[i];
}
static int search_output36(void *out,unsigned bytes){
 return out&&bytes&&((uintptr_t)out<=UINT32_MAX-(bytes-1));
}
#define WCHAR u16
#define MS WINAPI
#define last8 bridge.error
#define wlen8 search_len36
#define memcpy search_copy36
#define f_GetFullPathNameW bridge.fullpath
#define f_GetModuleFileNameW bridge.modulepath
#define f_GetEnvironmentVariableW env_get36
#include "search-path1411.inc"
#undef f_GetEnvironmentVariableW
#undef f_GetModuleFileNameW
#undef f_GetFullPathNameW
#undef memcpy
#undef wlen8
#undef last8
#undef MS
#undef WCHAR

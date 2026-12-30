/* Local query subset. Registry keys remain in the application HKCU view.
 * The kernel answers status requests from its installation-scoped process list. */
typedef struct {uint32_t fields[7];} scm_result36;
static int scm_local36(void){return bridge.service(0,0)>0;}
static int64_t scm_query36(const WCHAR *name,scm_result36 *output){
 return bridge.service(name,output);
}
static int scm_open_key1411(const WCHAR *path,u32 *key){
 return bridge.regopen(0x80000001u,path,0,1,key);
}
static void scm_copy36(WCHAR *dst,const WCHAR *src,unsigned size){
 unsigned n=0;while(n+1<size&&src[n]){dst[n]=src[n];++n;}dst[n]=0;
}
#define SCM_TAG1411 0x53000000u
#define SCM_LAST36 0xfffffu
#define MS WINAPI
#define HANDLE u32
#define lock142 global_mutex36
#define lock_enter142 global_enter36
#define lock_leave142 global_leave36
#define last8 bridge.error
#define f_RegQueryValueExW bridge.regquery
#define f_RegCloseKey bridge.regclose
#define memcpy copy_clip36
#define widecopy8 scm_copy36
static unsigned shell_access148(const void *p,unsigned bytes,unsigned write){
 return p&&bridge.buffer((uintptr_t)p,bytes,write?2u:1u);
}
#define w8_service_status1411 scm_result36
#include "registry-text36.inc"
#include "scm-read36.inc"
#undef w8_service_status1411
#undef widecopy8
#undef memcpy
#undef f_RegCloseKey
#undef f_RegQueryValueExW
#undef last8
#undef lock_leave142
#undef lock_enter142
#undef lock142
#undef HANDLE
#undef MS

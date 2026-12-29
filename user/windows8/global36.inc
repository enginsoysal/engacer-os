/* i386 storage and synchronization for the shared native HGLOBAL model.
 * Reserve/release with the existing process allocator. The allocation
 * prefix records the bytes available to a caller, not page padding. */
#include <stddef.h>
typedef struct {unsigned owner,nesting;} global_mutex36;
static void global_enter36(global_mutex36 *m){
 unsigned me=bridge.tid();
 for(;;){
  if(__atomic_load_n(&m->owner,__ATOMIC_ACQUIRE)==me)break;
  unsigned empty=0;
  if(__atomic_compare_exchange_n(&m->owner,&empty,me,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED))break;
  __asm__ volatile("pause");
 }
 m->nesting++;
}
static void global_leave36(global_mutex36 *m){
 if(!--m->nesting)__atomic_store_n(&m->owner,0,__ATOMIC_RELEASE);
}
static void *global_alloc36(unsigned n){
 if(n>UINT32_MAX-16){fail(8);return 0;}
 unsigned *p=bridge.allocate(0,n+16,0x3000,4);
 if(!p)return 0;
 p[0]=n;return p+4;
}
static void *global_calloc36(unsigned count,unsigned unit){
 if(unit&&count>UINT32_MAX/unit)return 0;
 void *p=global_alloc36(count*unit);
 if(p)memset(p,0,count*unit);
 return p;
}
static unsigned global_size36(void *p){return ((unsigned*)p)[-4];}
static void global_release36(void *p){if(p)bridge.release((unsigned*)p-4,0,0x8000);}
#define MS WINAPI
#define lock142 global_mutex36
#define lock_enter142 global_enter36
#define lock_leave142 global_leave36
#define alloc8 global_alloc36
#define calloc8 global_calloc36
#define allocation_size8 global_size36
#define free8 global_release36
#define last8 bridge.error
#include "global-memory146.inc"
#include "clip36.inc"
#undef last8
#undef free8
#undef allocation_size8
#undef calloc8
#undef alloc8
#undef lock_leave142
#undef lock_enter142
#undef lock142
#undef MS

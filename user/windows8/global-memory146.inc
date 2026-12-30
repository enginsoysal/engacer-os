/* Process-private global memory, distinct from LocalAlloc and raw heap objects. */
static unsigned global_capacity146;
#if UINTPTR_MAX == UINT32_MAX
/* Movable handles occupy a tagged, non-page-aligned range. */
#define GLOBAL_TAG146 0xe0000000u
#define GLOBAL_MAX_GEN146 0x7ffffffu
#else
#define GLOBAL_TAG146 UINT64_C(0x474d000000000000)
#define GLOBAL_MAX_GEN146 UINT32_MAX
#endif
#define GLOBAL_SYSTEM146 0x80000000u
typedef struct {void*pointer;size_t bytes;uintptr_t handle;unsigned locks,flags;} global_object146;
_Static_assert(sizeof(global_object146)==3*sizeof(uintptr_t)+8,"Bounded global-memory metadata");
static global_object146 *global_objects146;
static unsigned global_count146,global_generation146;
static lock142 global_lock146;
static global_object146 *global_find146(uintptr_t handle){
 if(!handle||!global_objects146)return 0;
 for(unsigned i=0;i<global_capacity146;++i)if(global_objects146[i].handle==handle)return global_objects146+i;
 return 0;
}
static uintptr_t MS f_GlobalAlloc(unsigned flags,size_t bytes){
 /* DISCARDABLE and DDESHARE are obsolete allocation hints, not sharing grants. */
 if(flags&~0x2142u){last8(50);return 0;}
 lock_enter142(&global_lock146);
 if((flags&2)&&global_generation146==GLOBAL_MAX_GEN146){lock_leave142(&global_lock146);last8(1816);return 0;}
 /* Grow only the index, preserving every live allocation and lock. */
 if(!global_objects146||global_count146==global_capacity146){
  unsigned n=global_objects146?global_capacity146*2u:32u;
  if(!n){lock_leave142(&global_lock146);last8(8);return 0;}
  global_object146 *next=calloc8(n,sizeof(*next));
  if(!next){lock_leave142(&global_lock146);last8(8);return 0;}
  for(unsigned i=0;i<global_count146;++i)next[i]=global_objects146[i];
  if(global_objects146)free8(global_objects146);
  global_objects146=next;global_capacity146=n;
 }
 unsigned slot=0;while(global_objects146[slot].handle)++slot;
 void*pointer=0;size_t actual=0;if(bytes||!(flags&2)){pointer=alloc8(bytes?bytes:1);if(!pointer){if(!global_count146){free8(global_objects146);global_objects146=0;}lock_leave142(&global_lock146);last8(8);return 0;}actual=allocation_size8(pointer);if(flags&0x40)memset(pointer,0,actual);}
 /* Opaque odd values never alias aligned fixed pointers or recycled slots. */
 uintptr_t handle=flags&2?GLOBAL_TAG146|((uintptr_t)++global_generation146<<1)|1u:(uintptr_t)pointer;
 global_objects146[slot]=(global_object146){pointer,actual,handle,0,flags&2};++global_count146;
 lock_leave142(&global_lock146);return handle;
}
static uintptr_t MS f_GlobalFree(uintptr_t handle){
 if(!handle)return 0;lock_enter142(&global_lock146);global_object146*object=global_find146(handle);
 if(!object||(object->flags&GLOBAL_SYSTEM146)){lock_leave142(&global_lock146);last8(object?5:6);return handle;}
 /* Windows permits freeing a locked object; callers must not retain its pointer. */
 free8(object->pointer);memset(object,0,sizeof(*object));if(!--global_count146){free8(global_objects146);global_objects146=0;}
 lock_leave142(&global_lock146);return 0;
}
static void *MS f_GlobalLock(uintptr_t handle){
 lock_enter142(&global_lock146);global_object146*object=global_find146(handle);
 if(!object||!object->pointer){unsigned error=object?157:6;lock_leave142(&global_lock146);last8(error);return 0;}
 if((object->flags&2)&&object->locks==255){lock_leave142(&global_lock146);last8(1816);return 0;}
 if(object->flags&2)++object->locks;void*pointer=object->pointer;lock_leave142(&global_lock146);return pointer;
}
static int MS f_GlobalUnlock(uintptr_t handle){
 lock_enter142(&global_lock146);global_object146*object=global_find146(handle);
 if(!object){lock_leave142(&global_lock146);last8(6);return 0;}
 if(!(object->flags&2)){lock_leave142(&global_lock146);return 1;}
 if(!object->locks){lock_leave142(&global_lock146);last8(158);return 0;}
 unsigned remaining=--object->locks;lock_leave142(&global_lock146);if(!remaining)last8(0);return remaining!=0;
}
static size_t MS f_GlobalSize(uintptr_t handle){
 lock_enter142(&global_lock146);global_object146*object=global_find146(handle);size_t bytes=object?object->bytes:0;
 lock_leave142(&global_lock146);if(!object)last8(6);return bytes;
}
static unsigned MS f_GlobalFlags(uintptr_t handle){
 lock_enter142(&global_lock146);global_object146*object=global_find146(handle);
 unsigned flags=object?(object->pointer?object->locks:0x4000):0x8000;lock_leave142(&global_lock146);if(!object)last8(6);return flags;
}
static uintptr_t MS f_GlobalHandle(const void*pointer){
 uintptr_t handle=0;lock_enter142(&global_lock146);
 if(pointer&&global_objects146)for(unsigned i=0;i<global_capacity146;++i)if(global_objects146[i].handle&&global_objects146[i].pointer==pointer){handle=global_objects146[i].handle;break;}
 lock_leave142(&global_lock146);if(!handle)last8(6);return handle;
}
#if UINTPTR_MAX > UINT32_MAX
static unsigned global_contains146(const void*pointer){
 unsigned found=0;lock_enter142(&global_lock146);
 if(pointer&&global_objects146)for(unsigned i=0;i<global_capacity146;++i){global_object146*object=global_objects146+i;if(object->handle&&(object->pointer==pointer||object->handle==(uintptr_t)(uintptr_t)pointer)){found=1;break;}}
 lock_leave142(&global_lock146);return found;
}
#endif

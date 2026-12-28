/* Per-process i386 C heap. A metadata page covers 64 arena slots.
 * Small objects share a page by size class. Larger objects occupy a
 * dedicated allocation. Metadata never lives in caller-writable memory.
 * Calls are serialized by the Windows worker. */
typedef struct crt_slab36 {
 uint32_t stride,live,local;
 uint64_t used[4];
} crt_slab36;
_Static_assert(sizeof(crt_slab36)*64<=4096,"heap metadata page");
_Static_assert(PE32_BLOCKS22==32*64,"heap index coverage");
static crt_slab36 *crt_owner36(uint32_t address){
 unsigned slot=(address-PE32_ARENA22)>>16;
 if(slot>=PE32_BLOCKS22)return 0;
 crt_slab36 *group=spaces142[active_space142]->crt36[slot/64];
 return group&&group[slot%64].live?group+slot%64:0;
}
static uint32_t slab_alloc36(uint32_t size,unsigned local){
 private_space142 *space=spaces142[active_space142];
 uint32_t stride=16;
 if(size<=2048){
  while(stride<size)stride*=2;
  for(unsigned g=0;g<32;++g){
   crt_slab36 *group=space->crt36[g];
   if(!group)continue;
   for(unsigned k=0;k<64;++k){
    crt_slab36 *s=group+k;
    if(s->local!=local||s->stride!=stride||s->live>=4096/stride)continue;
    for(unsigned n=0;n<4096/stride;++n){
     uint64_t bit=UINT64_C(1)<<(n%64);
     if(s->used[n/64]&bit)continue;
     s->used[n/64]|=bit;
     ++s->live;
     return PE32_ARENA22+((g*64+k)<<16)+n*stride;
    }
   }
  }
 }else stride=size;
 uint32_t base=pe32_alloc22((uint32_t[]){0,stride,0x3000,4});
 if(!base)return 0;
 unsigned slot=(base-PE32_ARENA22)>>16;
 crt_slab36 **group=space->crt36+slot/64;
 if(!*group){
  *group=(crt_slab36*)(uintptr_t)allocate8();
  if(!*group){
   pe32_free22((uint32_t[]){base,0,0x8000});
   return pe32_error1410(8,0);
  }
  memset(*group,0,4096);
 }
 crt_slab36 *s=*group+slot%64;
 s->local=local;s->stride=stride;s->live=1;s->used[0]=1;
 return base;
}
static uint32_t crt_malloc36(uint32_t size){return slab_alloc36(size,0);}
static unsigned slab_release36(uint32_t address,unsigned local){
 if(!address)return 1;
 crt_slab36 *s=crt_owner36(address);
 uint32_t offset=address&65535u;
 if(!s||s->local!=local||offset>=4096||offset%s->stride)return 0;
 unsigned n=offset/s->stride;
 uint64_t bit=UINT64_C(1)<<(n%64);
 if(!(s->used[n/64]&bit))return 0;
 if(s->live==1){
  if(!pe32_free22((uint32_t[]){address-offset,0,0x8000}))return 0;
  memset(s,0,sizeof(*s));
 }else{
  s->used[n/64]&=~bit;
  --s->live;
 }
 return 1;
}
static uint32_t crt_free36(uint32_t address){
 if(!slab_release36(address,0))return pe32_error1410(487,0);
 return 0;
}
/* Fixed LocalAlloc blocks have distinct ownership. Movable handles require
 * locking and relocation semantics and are not represented by raw pointers. */
static uint32_t local_free36(uint32_t address){
 return slab_release36(address,1)?0:pe32_error1410(6,address);
}
static uint32_t local_alloc36(uint32_t flags,uint32_t bytes){
 if(flags&~0x40u)return pe32_error1410(50,0);
 uint32_t p=slab_alloc36(bytes,1);
 if(!p)return pe32_error1410(8,0);
 if(flags&0x40u){
  static uint8_t zeros[1024];
  for(unsigned at=0;at<bytes;){
   unsigned n=bytes-at;
   if(n>sizeof(zeros))n=sizeof(zeros);
   if(user8(p+at,zeros,n,1)){
    local_free36(p);
    return pe32_error1410(998,0);
   }
   at+=n;
  }
 }
 return p;
}

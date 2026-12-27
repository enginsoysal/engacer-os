/* Per-process i386 C heap. A metadata page covers 64 arena slots.
 * Small objects share a page by size class. Larger objects occupy a
 * dedicated allocation. Metadata never lives in caller-writable memory.
 * Calls are serialized by the Windows worker. */
typedef struct crt_slab36 {
 uint32_t stride,live;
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
static uint32_t crt_malloc36(uint32_t size){
 private_space142 *space=spaces142[active_space142];
 uint32_t stride=16;
 if(size<=2048){
  while(stride<size)stride*=2;
  for(unsigned g=0;g<32;++g){
   crt_slab36 *group=space->crt36[g];
   if(!group)continue;
   for(unsigned k=0;k<64;++k){
    crt_slab36 *s=group+k;
    if(s->stride!=stride||s->live>=4096/stride)continue;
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
 s->stride=stride;s->live=1;s->used[0]=1;
 return base;
}
static uint32_t crt_free36(uint32_t address){
 if(!address)return 0;
 crt_slab36 *s=crt_owner36(address);
 uint32_t offset=address&65535u;
 if(!s||offset>=4096||offset%s->stride)return pe32_error1410(487,0);
 unsigned n=offset/s->stride;
 uint64_t bit=UINT64_C(1)<<(n%64);
 if(!(s->used[n/64]&bit))return pe32_error1410(487,0);
 if(s->live==1){
  if(!pe32_free22((uint32_t[]){address-offset,0,0x8000}))return 0;
  memset(s,0,sizeof(*s));
 }else{
  s->used[n/64]&=~bit;
  --s->live;
 }
 return 0; /* void result */
}

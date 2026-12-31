/* Real process-private page permissions. Unsupported modes fail explicitly. */
static lock142 virtual_lock145;
#ifdef ENGINE_M14
static unsigned virtual_alloc_reports1411;
static void virtual_alloc_failure1411(uintptr_t base,size_t bytes,unsigned flags,
                                       unsigned protection,unsigned error){
 unsigned seen=__atomic_load_n(&virtual_alloc_reports1411,__ATOMIC_RELAXED);
 if(seen>=16||!__atomic_compare_exchange_n(&virtual_alloc_reports1411,&seen,seen+1,
                                          0,__ATOMIC_RELAXED,__ATOMIC_RELAXED))return;
 print8("VirtualAlloc failed: base=");number8(base);
 print8(" bytes=");number8(bytes);print8(" flags=");number8(flags);
 print8(" protect=");number8(protection);print8(" error=");number8(error);print8("\n");
}
#endif
static void *virtual_alloc_error145(void *base,size_t bytes,unsigned flags,
                                    unsigned protection,unsigned error){
#ifdef ENGINE_M14
 virtual_alloc_failure1411((uintptr_t)base,bytes,flags,protection,error);
#else
 (void)base;(void)bytes;(void)flags;(void)protection;
#endif
 last8(error);
 return 0;
}
static void *virtual_allocate145(void*requested,size_t size,unsigned flags,unsigned protect,
                                 unsigned executable_heap){
 unsigned watch=(flags&0x200000u)!=0,top_down=(flags&0x100000u)!=0;
 unsigned reserve_only=(flags&0x3000u)==0x2000u;
 if(!size||size>(reserve_only?W8_LARGE_VM_MAX1411:24u*1024u*1024u)||(flags&~0x303000u)||!(flags&0x3000u)||(top_down&&(!reserve_only||requested))||
    (watch&&!(flags&0x2000u))||
    (protect!=4&&protect!=2&&(protect!=1||(flags&0x3000u)!=0x2000u)&&
     !(protect==64&&((executable_heap&&!requested&&flags==0x3000u)||
                     (requested&&flags==0x1000u)||reserve_only)))){
  return virtual_alloc_error145(requested,size,flags,protect,50);
 }
 uint64_t base=requested?(uint64_t)(uintptr_t)requested:0;
 if(requested){
  unsigned alignment=flags&0x2000u?65536:4096;
  size+=base&(alignment-1);
  base&=~(uint64_t)(alignment-1);
 }
 uint64_t bytes=(size+4095)&~UINT64_C(4095);
 if(requested&&flags==0x1000u&&protect==4&&base>=W8_BASE&&base<UINT64_C(0x128000000)){
  int64_t result=(int64_t)sys8(W8_SYS_RESERVE,base,bytes,3,3,0);
  if(result<0)return virtual_alloc_error145(requested,size,flags,protect,(unsigned)-result);
  return (void *)(uintptr_t)base;
 }
 lock_enter142(&virtual_lock145);
 if(!requested)base=bytes>24u*1024u*1024u?W8_LARGE_VM_BASE1411:next_virtual8;
#ifdef ENGINE_M14
 if(!requested){int64_t skipped=(int64_t)sys8(W8_SYS_MAPPING146,WMAP_SKIP146,base,bytes,top_down,0);if(skipped<0){lock_leave142(&virtual_lock145);last8((unsigned)-skipped);return 0;}base=(uint64_t)skipped;}
#endif
 unsigned large=base>=W8_LARGE_VM_BASE1411;
 uint64_t limit=large?W8_LIMIT:UINT64_C(0x138000000);
 if(base<UINT64_C(0x128000000)||base>=limit||bytes>limit-base||(base&4095)||
    (large&&!reserve_only&&(!requested||(flags&0x2000u)))){
#ifdef ENGINE_M14
  /* Count high address hints independently of the bounded text log. */
  if(requested&&reserve_only&&base>=W8_LIMIT)
   (void)sys8(W8_SYS_VM_REJECTED,base,bytes,0,0,0);
#endif
  lock_leave142(&virtual_lock145);return virtual_alloc_error145(requested,size,flags,protect,487);
 }
 if(requested&&!(flags&0x2000u)){
  for(unsigned i=0;i<128;++i){
   const virtual8 *block=virtual_blocks8+i;
   if(!block->live||base<block->base||base-block->base>=block->size||
      bytes>block->size-(base-block->base))continue;
   int64_t result=(int64_t)sys8(W8_SYS_RESERVE,base,bytes,protect==64?7:protect==4?3:1,2,0);
   lock_leave142(&virtual_lock145);
   if(result<0)return virtual_alloc_error145(requested,size,flags,protect,(unsigned)-result);
   return (void *)(uintptr_t)base;
  }
  lock_leave142(&virtual_lock145);return virtual_alloc_error145(requested,size,flags,protect,487);
 }
 unsigned slot=0;while(slot<128&&virtual_blocks8[slot].live)++slot;
 if(slot==128||((flags&0x1000u)?sys8(W8_SYS_MAP,base,bytes,protect==64?7:protect==4?3:1,watch,0):
    sys8(W8_SYS_RESERVE,base,bytes,protect==64?7:protect==4?3:1,1,watch))){
  lock_leave142(&virtual_lock145);return virtual_alloc_error145(requested,size,flags,protect,8);
 }
 virtual_blocks8[slot]=(virtual8){base,bytes,1,protect};if(!requested&&!large&&!top_down)next_virtual8=base+((bytes+65535)&~UINT64_C(65535));lock_leave142(&virtual_lock145);return (void*)(uintptr_t)base;
}
static void *MS f_VirtualAlloc(void *requested,size_t size,unsigned flags,unsigned protect){
 return virtual_allocate145(requested,size,flags,protect,0);
}
#ifdef ENGINE_M14
static void *MS f_VirtualAllocExNuma(HANDLE process,void *requested,size_t size,
                                     unsigned flags,unsigned protect,unsigned node){
 if(node){last8(87);return 0;}
 int64_t status=(int64_t)sys8(W8_SYS_PROCESSES148,process,18,0,0,0);
 if(status<0){last8((unsigned)-status);return 0;}
 return f_VirtualAlloc(requested,size,flags,protect);
}
#endif
static unsigned MS f_GetWriteWatch(unsigned flags,void *base,size_t bytes,
                                   void **pages,size_t *count,unsigned *granularity){
 if(flags>1||!count||!granularity||
    sys8(W8_SYS_ACCESS,(uintptr_t)count,sizeof(*count),3,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)granularity,sizeof(*granularity),2,0,0)){
  last8(87);return UINT32_MAX;
 }
 int64_t result=(int64_t)sys8(W8_SYS_WRITE_WATCH1411,(uintptr_t)base,bytes,
                               (uintptr_t)pages,*count,flags);
 if(result<0){last8((unsigned)-result);return UINT32_MAX;}
 *count=(size_t)result;
 *granularity=4096;
 return 0;
}
static unsigned MS f_ResetWriteWatch(void *base,size_t bytes){
 int64_t result=(int64_t)sys8(W8_SYS_WRITE_WATCH1411,(uintptr_t)base,bytes,0,0,2);
 if(result<0){last8((unsigned)-result);return UINT32_MAX;}
 return 0;
}
static int virtual_lock_call1411(void *base,size_t bytes,unsigned unlock){
 int64_t status=(int64_t)sys8(W8_SYS_VM_LOCK1411,(uintptr_t)base,bytes,unlock,0,0);
 if(status<0){last8((unsigned)-status);return 0;}
 return 1;
}
static int MS f_VirtualLock(void *base,size_t bytes){return virtual_lock_call1411(base,bytes,0);}
static int MS f_VirtualUnlock(void *base,size_t bytes){return virtual_lock_call1411(base,bytes,1);}
static size_t MS f_VirtualQuery(const void *pointer,void *info,size_t bytes){
 if(bytes<sizeof(w8_memory_basic1411)){last8(24);return 0;}
 uint64_t address=(uint64_t)(uintptr_t)pointer;
 if(!w8_user_range1410(0,address,1)){last8(87);return 0;}
 uint64_t output=(uint64_t)(uintptr_t)info;
 int64_t status=0;
 unsigned found=0;
 lock_enter142(&virtual_lock145);
 for(unsigned i=0;i<128;++i){
  const virtual8 *block=virtual_blocks8+i;
  if(!block->live||address<block->base||address-block->base>=block->size)continue;
  found=1;
  status=(int64_t)sys8(W8_SYS_VM_QUERY1411,address,block->base,block->base+block->size,
                        output,0x20000u|block->protect);
  break;
 }
 lock_leave142(&virtual_lock145);
 if(!found)status=pe8_query_memory1411(address,output);
 if(status<0){last8((unsigned)-status);return 0;}
 return sizeof(w8_memory_basic1411);
}
static int MS f_VirtualFree(void*p,size_t size,unsigned type){
 uint64_t base=(uint64_t)(uintptr_t)p;lock_enter142(&virtual_lock145);
 if(type==0x4000){
  int64_t result=-487;
  for(unsigned i=0;i<128;++i){
   const virtual8 *v=virtual_blocks8+i;
   if(!v->live||base<v->base||base-v->base>=v->size)continue;
   if(!size&&base!=v->base){result=-87;break;}
   if(size>v->size-(base-v->base))break;
   uint64_t first=base&~UINT64_C(4095);
   uint64_t bytes=size?((base+size+4095)&~UINT64_C(4095))-first:v->size;
   result=(int64_t)sys8(W8_SYS_RESERVE,first,bytes,0,4,0);
   break;
  }
  lock_leave142(&virtual_lock145);
  if(result<0){last8((unsigned)-result);return 0;}
  return 1;
 }
 for(unsigned i=0;i<128;++i)if(virtual_blocks8[i].live&&virtual_blocks8[i].base==base){virtual8*v=virtual_blocks8+i;if(type!=0x8000||size){lock_leave142(&virtual_lock145);last8(87);return 0;}
  if(sys8(W8_SYS_UNMAP,v->base,v->size,0,0,0)){lock_leave142(&virtual_lock145);last8(487);return 0;}v->live=0;lock_leave142(&virtual_lock145);return 1;}
 lock_leave142(&virtual_lock145);last8(487);return 0;
}
static int MS f_VirtualProtect(void*pointer,size_t size,unsigned protection,unsigned*old){
 uint64_t address=(uint64_t)(uintptr_t)pointer;if(!size||!w8_user_range1410(0,address,size)||!old){last8(87);return 0;}
 uint64_t first=address&~UINT64_C(4095),end=(address+size+4095)&~UINT64_C(4095),bytes=end-first;
#ifdef ENGINE_M14
 if(protection==64){
  /* Legacy runtimes patch private image code and read-only image data. */
  int64_t status=pe8_protect145(first,bytes,11,(uint64_t)(uintptr_t)old);
  if(status<0){last8((unsigned)-status);return 0;}
  return 1;
 }
#endif
 unsigned permissions=protection==2?1:protection==4?3:protection==32?5:0;
 if(!permissions){last8(50);return 0;}
 int64_t result=-487;unsigned matched=0;lock_enter142(&virtual_lock145);
 for(unsigned n=0;n<128;++n){virtual8*v=virtual_blocks8+n;if(v->live&&first>=v->base&&first-v->base<v->size&&bytes<=v->size-(first-v->base)){matched=1;result=(int64_t)sys8(W8_SYS_PAGE145,first,bytes,permissions,(uint64_t)(uintptr_t)old,0);break;}}

#ifdef ENGINE_M14
 if(!matched&&(int64_t)sys8(W8_SYS_MAPPING146,WMAP_QUERY146,first,bytes,0,0)>0){matched=1;result=(int64_t)sys8(W8_SYS_PAGE145,first,bytes,permissions,(uint64_t)(uintptr_t)old,0);}
#endif
 lock_leave142(&virtual_lock145);if(!matched)result=pe8_protect145(first,bytes,permissions,(uint64_t)(uintptr_t)old);
 if(result<0){last8((unsigned)-result);return 0;}return 1;
}

#ifdef ENGINE_M14
/* The existing VM operations act on this address space. Resolve a real
 * grant before using them. Other processes are explicitly unsupported. */
static size_t MS f_VirtualQueryEx(HANDLE process,const void*addr,void*info,size_t bytes){
 int64_t status=(int64_t)sys8(W8_SYS_PROCESSES148,process,W8_PROCESS_QUERY_SELF36,0,0,0);
 if(status<0){last8((unsigned)-status);return 0;}
 return f_VirtualQuery(addr,info,bytes);
}
static int MS f_VirtualProtectEx(HANDLE process,void*addr,size_t bytes,unsigned protection,unsigned*old){
 int64_t status=(int64_t)sys8(W8_SYS_PROCESSES148,process,18,0,0,0);
 if(status<0){last8((unsigned)-status);return 0;}
 return f_VirtualProtect(addr,bytes,protection,old);
}
#endif

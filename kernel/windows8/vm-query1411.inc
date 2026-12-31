/* Only query the current private address space. Never expose physical addresses. */
#ifdef ENGINE_M14
/* Walk only the calling AMD64 process. A missing page table covers the
 * rest of that two MiB region. Never put physical frame numbers in PSAPI. */
static int64_t resident_list36(uint64_t output,uint64_t capacity){
 uint64_t count=0,block[128];unsigned used=0;
 for(unsigned range=0;range<2;range++){
  uint64_t base=range?W8_BASE:W8_FIXED_PE_BASE1412;
  uint64_t limit=range?W8_LIMIT:W8_FIXED_PE_LIMIT1412;
  while(base<limit){
   uint64_t end=(base|UINT64_C(0x1fffff))+1;if(end>limit)end=limit;
   const uint64_t *p=pte8(base,0);
   if(!p){base=end;continue;}
   for(;base<end;base+=4096,p++){
    if((*p&5)!=5)continue;
    if(output){
     if(count>=capacity)return -24;
     unsigned protection=(*p&NX)?((*p&2)?4:1):((*p&2)?6:3);
     block[used++]=base|protection;
     if(used==128){
      if(user8(output,block,sizeof(block),1))return -998;
      output+=sizeof(block);used=0;
     }
    }
    count++;
   }
  }
 }
 if(used&&user8(output,block,used*8,1))return -998;
 return (int64_t)count;
}
static int64_t working_set36(uint64_t handle,uint64_t output,uint64_t bytes){
 int64_t error=process_self_access1411(handle,0x410);if(error)return error;
 if(spaces142[active_space142]->compat_x86)return -50;
 if(bytes<8)return -24;
 if(!user_access142(output,8,2))return -998;
 /* Fault in just the needed output pages before the snapshot. Including a
  * newly resident buffer page can itself grow the answer by another word. */
 uint64_t touched=0;
 for(;;){
  uint64_t count=(uint64_t)resident_list36(0,0),need=(count+1)*8;
  if(need>bytes)return user8(output,&count,8,1)?-998:-24;
  if(!user_access142(output,need,2))return -998;
  uint64_t end=(output+need+4095)&~UINT64_C(4095);
  if(touched==end){
   int64_t written=resident_list36(output+8,count);
   if(written<0)return written;
   if((uint64_t)written!=count)return -24;
   return user8(output,&count,8,1)?-998:0;
  }
  for(uint64_t at=touched?touched:output&~UINT64_C(4095);at<end;at+=4096){
   uint64_t *p=pte8(at,0);
   if(!p)return -998;
   if(!(*p&1)&&commit141(at,1,0))return -8;
  }
  touched=end;
 }
}

#endif
static unsigned vm_page_protection1411(uint64_t address){
 const uint64_t *entry=pte8(address,0);
 if(!entry||!(*entry&(1|RESERVED141)))return 0;
 if(*entry&PAGE_UNCOMMITTED1411)return 256;
 return (*entry&NX)?((*entry&2)?4:2):((*entry&2)?64:32);
}

static int64_t vm_query1411(uint64_t address,uint64_t allocation,uint64_t end,
                            uint64_t output,uint64_t descriptor){
 if(!user_range8(address,1))return -87;
 uint64_t base=address&~UINT64_C(4095);
 unsigned type=(unsigned)descriptor&~255u,initial=(unsigned)descriptor&255u;
 if(allocation){
  if((allocation&4095)||(end&4095)||allocation>base||end<=base||
     !user_range8(allocation,end-allocation)||
     (descriptor!=0x1000080u&&descriptor!=0x20001u&&
      descriptor!=0x20002u&&descriptor!=0x20004u&&descriptor!=0x20040u))return -87;
 }else{
  if(end||descriptor)return -87;
  end=W8_LIMIT;
#ifdef ENGINE_M14
  if(w8_fixed_pe_range1412(address,1))end=W8_FIXED_PE_LIMIT1412;
  mapping_process146 *process=mapping_process_get146(0);
  for(unsigned i=0;process&&i<MAP_VIEWS146;++i){
   const mapping_view146 *view=process->views+i;
   if(!view->live||base<view->base||base-view->base>=view->bytes)continue;
   allocation=view->base;end=allocation+view->bytes;type=mapping_objects146[view->object]->image?0x1000000u:0x40000u;
   initial=mapping_objects146[view->object]->protection;
   break;
  }
#endif
 }
 unsigned stack=0;
 if(!allocation){
  for(unsigned i=0;i<THREADS142;++i){
   const thread142 *thread=threads142+i;
   if(!thread->teb)continue;
   if(base>=thread->low&&base<thread->top){
    allocation=thread->low;
    end=thread->top;
   }else if(thread->exception_stack&&base>=thread->exception_stack&&base<EXCEPTION_TOP142(i)){
    allocation=thread->exception_stack;
    end=EXCEPTION_TOP142(i);
   }else continue;
   type=0x20000u;
   initial=4;
   stack=1;
   break;
  }
 }
 unsigned protection=vm_page_protection1411(base);
 if(stack&&!protection)protection=256;
 if(!protection&&allocation)return -487;
 if(protection&&!allocation){allocation=base;initial=protection;type=0x20000u;}
 uint64_t limit=base+4096;
 while(limit<end){
  unsigned next=vm_page_protection1411(limit);
  if(stack&&!next)next=256;
  if(next!=protection)break;
  limit+=4096;
 }
 w8_memory_basic1411 info={.base=base,.allocation=allocation,.allocation_protect=initial,
  .bytes=limit-base,.state=protection==256?0x2000u:protection?0x1000u:0x10000u,
  .protect=protection==256?0:protection,.type=type};
 return user8(output,&info,sizeof(info),1)?-998:0;
}

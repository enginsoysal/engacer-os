/* Only query the current private address space. Never expose physical addresses. */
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

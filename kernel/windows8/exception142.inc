/* Checked fault packets on lazy, private exception stacks. */
#define EXCEPTION_DEFAULT142 32768u
#define EXCEPTION_OVERHEAD1411 16384u
static unsigned ensure_exception_stack1411(thread142 *thread,unsigned bytes,unsigned commit){
 uint64_t top=EXCEPTION_TOP142(current142),low=top-bytes;
 uint64_t existing=thread->exception_stack?thread->exception_stack:top;
 if(low<existing){
  if(reserve141(low,existing-low,3,!commit))return 0;
  thread->exception_stack=low;
 }
 if(commit)for(uint64_t page=low;page<top;page+=4096){
  uint64_t *entry=pte8(page,0);
  if(!entry||(!(*entry&1)&&commit141(page,1,0)))return 0;
 }
 return 1;
}
static int64_t set_stack_guarantee1411(uint64_t pointer){
 unsigned requested;
 if(user8(pointer,&requested,sizeof(requested),0))return -998;
 thread142 *thread=threads142+current142;
 unsigned previous=thread->stack_guarantee;
 if(user8(pointer,&previous,sizeof(previous),1))return -998;
 if(!requested||requested<=previous)return 0;
 uint64_t rounded=((uint64_t)requested+4095)&~UINT64_C(4095);
 if(rounded<8192)rounded=8192;
 if(rounded>thread->top-thread->low||rounded>0x200000-EXCEPTION_OVERHEAD1411)return -87;
 unsigned backing=(unsigned)rounded+EXCEPTION_OVERHEAD1411;
 if(backing<EXCEPTION_DEFAULT142)backing=EXCEPTION_DEFAULT142;
 if(!ensure_exception_stack1411(thread,backing,1))return -8;
 thread->stack_guarantee=(unsigned)rounded;
 return 0;
}
/* Keep NT_TIB.StackLimit at the committed frontier used by AMD64 stack probes. */
static void update_stack_limit142(thread142 *thread,uint64_t rsp){
 uint64_t low=thread->committed_stack_low;
 while(low>thread->low){
  uint64_t *page=pte8(low-4096,0);
  if(!page||!(*page&(1|RESERVED141))||(*page&PAGE_UNCOMMITTED1411))break;
  low-=4096;
 }
 thread->committed_stack_low=low;
 uint64_t bounds[]={thread->top,low};
 uint64_t emergency_top=EXCEPTION_TOP142((unsigned)(thread-threads142));
 if(thread->exception_stack&&rsp>=thread->exception_stack&&rsp<emergency_top){
  bounds[0]=emergency_top;
  bounds[1]=thread->exception_stack;
 }
 (void)user8(thread->teb+8,bounds,sizeof(bounds),1);
}
static int64_t commit_stack1411(uint64_t base,uint64_t bytes,uint64_t rsp){
 if(!bytes||(base&4095)||(bytes&4095)||!user_range8(base,bytes))return -87;
 thread142 *thread=0;
 for(unsigned i=0;i<THREADS142;++i){
  thread142 *candidate=threads142+i;
  if(candidate->teb&&base>=candidate->low&&base<candidate->top&&bytes<=candidate->top-base){
   thread=candidate;
   break;
  }
 }
 if(!thread)return -487;
 unsigned pages=0;
 for(uint64_t page=base;page<base+bytes;page+=4096){
  uint64_t *entry=pte8(page,1);
  if(!entry)return -8;
  if(!*entry)++pages;
 }
 if(pages>VIRTUAL141_PAGES-virtual_pages141)return -8;
 for(uint64_t page=base;page<base+bytes;page+=4096){
  uint64_t *entry=pte8(page,0);
  if(!*entry)*entry=RESERVED141|6|NX;
 }
 virtual_pages141+=pages;
 account_memory1411(0,(int)pages);
 update_stack_limit142(thread,thread==threads142+current142?rsp:thread->frame.rsp);
 return 0;
}
static unsigned exception_code1411(const trap_frame *frame,uint64_t address){
 if(frame->vector==14){
  const thread142 *thread=threads142+current142;
  if(frame->cs!=0x3b&&thread->stack_guarantee&&!(frame->error&1)&&
     frame->rsp>=thread->low-4096&&frame->rsp<thread->top&&
     address>=thread->low-4096&&address<thread->low)return 0xc00000fdu;
  return 0xc0000005u;
 }
 return frame->vector==6?0xc000001du:frame->vector==0?0xc0000094u:0xc0000001u;
}
static unsigned access_exception142(uint64_t address,unsigned permissions){uint64_t*p=pte8(address,0);return address>=W8_BASE&&address<W8_LIMIT&&p&&(*p&(1|RESERVED141))&&(!(permissions&2)||(*p&2))&&(!(permissions&4)||!(*p&NX));}
static unsigned enter_exception142(trap_frame*f,uint64_t address){
 thread142*t=threads142+current142;uint64_t entry=spaces142[active_space142]->exception_entry;if(!entry||t->exception_depth==4||!access_exception142(entry,4))return 0;
 uint64_t ceiling=f->rsp,low=t->low;
 const unsigned code=exception_code1411(f,address);
 const unsigned ordinary=code!=0xc00000fdu&&ceiling>=low+8192&&ceiling<=t->top;
 if(!ordinary){
  uint64_t top=EXCEPTION_TOP142(current142);
  if(!ensure_exception_stack1411(t,EXCEPTION_DEFAULT142,0))return 0;
  low=t->exception_stack;
  if(!t->exception_depth||(ceiling>=t->low&&ceiling<=t->top))ceiling=top;
  if(ceiling>top||ceiling<low+8192)return 0;
 }
 uint64_t packet=(ceiling-sizeof(w8_exception_packet142)-256)&~UINT64_C(15);
 if(packet<low+4096)return 0;
 if(ordinary){
  /* The normal stack can still be growing when the dispatch frame crosses a page. */
  for(uint64_t page=(packet-8)&~UINT64_C(4095);page<packet+sizeof(w8_exception_packet142);page+=4096){
   uint64_t *entry=pte8(page,0);
   if((!entry||!*entry)&&map8(page,4096,3))return 0;
  }
 }
 w8_exception_packet142 value={0};w8_context142*c=&value.context;
 c->flags=0x10000f;c->cs=0x1b;c->ss=0x23;c->eflags=(uint32_t)f->rflags;
#define SAVE142(name) c->name=f->name
 SAVE142(rax);SAVE142(rcx);SAVE142(rdx);SAVE142(rbx);SAVE142(rsp);SAVE142(rbp);SAVE142(rsi);SAVE142(rdi);SAVE142(r8);SAVE142(r9);SAVE142(r10);SAVE142(r11);SAVE142(r12);SAVE142(r13);SAVE142(r14);SAVE142(r15);SAVE142(rip);
#undef SAVE142
 __asm__ volatile("fxsave64 %0":"=m"(c->fx)::"memory");memcpy(&c->mxcsr,c->fx+24,4);
 value.record.code=code;value.record.address=f->rip;
 if(value.record.code==0xc0000005u){value.record.count=2;value.record.arguments[0]=(f->error&16)?8:(f->error&2)?1:0;value.record.arguments[1]=address;}
 value.pointers.record=packet+offsetof(w8_exception_packet142,record);value.pointers.context=packet+offsetof(w8_exception_packet142,context);
 if(user8(packet,&value,sizeof(value),1))return 0;uint64_t zero=0;if(user8(packet-8,&zero,8,1))return 0;
 update_stack_limit142(t,packet-8);
 t->exception_packets[t->exception_depth++]=packet;f->rip=entry;f->rsp=packet-8;f->rdi=packet;f->rflags=0x202;return 1;
}
static int64_t restore_context1411(trap_frame*f,uint64_t address,unsigned pop_exception){
 thread142*t=threads142+current142;
 w8_context142 c;if(user8(address,&c,sizeof(c),0)||!access_exception142(c.rip,4)||!c.rsp||!access_exception142(c.rsp-1,2)){finish8(0xc0000028u);return -1;}
 _Alignas(16) uint8_t trusted_fx[512];__asm__ volatile("fxsave64 %0":"=m"(trusted_fx));uint32_t mask;memcpy(&mask,trusted_fx+28,4);if(!mask)mask=0xffbf;if(c.mxcsr&~mask){finish8(0xc0000028u);return -1;}memcpy(c.fx+24,&c.mxcsr,4);
#define RESTORE142(name) f->name=c.name
 RESTORE142(rax);RESTORE142(rcx);RESTORE142(rdx);RESTORE142(rbx);RESTORE142(rsp);RESTORE142(rbp);RESTORE142(rsi);RESTORE142(rdi);RESTORE142(r8);RESTORE142(r9);RESTORE142(r10);RESTORE142(r11);RESTORE142(r12);RESTORE142(r13);RESTORE142(r14);RESTORE142(r15);RESTORE142(rip);
#undef RESTORE142
 f->cs=0x1b;f->ss=0x23;f->rflags=(c.eflags&0x240dd5u)|0x202u;
 if(pop_exception)--t->exception_depth;
 /* A nested handler can transfer past older dispatch frames on the exception stack. */
 while(t->exception_depth){
  uint64_t packet=t->exception_packets[t->exception_depth-1];
  const unsigned normal=packet>=t->low&&packet<t->top;
  uint64_t low=normal?t->low:t->exception_stack;
  if(c.rsp>=low&&c.rsp<packet)break;
  --t->exception_depth;
 }
 update_stack_limit142(t,c.rsp);
 __asm__ volatile("fxrstor64 %0"::"m"(c.fx):"memory");return (int64_t)c.rax;
}
static int64_t return_exception142(trap_frame*f,uint64_t packet){
 thread142*t=threads142+current142;
 if(!t->exception_depth||t->exception_packets[t->exception_depth-1]!=packet){finish8(0xc0000028u);return -1;}
 return restore_context1411(f,packet+offsetof(w8_exception_packet142,context),1);
}

/* Software raises start at the original PE caller, outside the ELF API thunk. */
static int64_t software_exception148(trap_frame*f,uint64_t code,uint64_t flags,uint64_t count,uint64_t arguments){
 if(code>UINT32_MAX||(flags&~UINT64_C(1))||count>15)return -87;
 if(!arguments)count=0;
 uint64_t saved[3],values[15]={0};
 if(user8(f->rsp,saved,sizeof(saved),0)||(count&&user8(arguments,values,count*8,0)))return -998;
 if(!access_exception142(saved[2],4)||f->rsp>UINT64_MAX-24||!access_exception142(f->rsp+23,2))return -998;
 trap_frame origin=*f;if(!enter_exception142(f,0))return -8;
 thread142*t=threads142+current142;uint64_t address=t->exception_packets[t->exception_depth-1];w8_exception_packet142 packet;
 if(user8(address,&packet,sizeof(packet),0)){--t->exception_depth;*f=origin;return -998;}
 packet.record.code=(uint32_t)code&~0x10000000u;packet.record.flags=(unsigned)flags;packet.record.count=(unsigned)count;packet.record.address=saved[2];
 memcpy(packet.record.arguments,values,sizeof(values));packet.context.rip=saved[2];packet.context.rsp=origin.rsp+24;packet.context.rsi=saved[0];packet.context.rdi=saved[1];packet.software148=1;
 if(user8(address,&packet,sizeof(packet),1)){--t->exception_depth;*f=origin;return -998;}
 return (int64_t)f->rax;
}

static int64_t thread_context1411(uint64_t handle,uint64_t address,unsigned write){
 int slot=thread_slot142(handle);
 if(slot<0)return -6;
 thread142 *thread=threads142+slot;
 if(thread->state!=T142_SUSPENDED||thread->frame.cs!=0x1b)return -50;
 if(address&15)return -87;
 w8_context142 ctx;
 if(user8(address,&ctx,sizeof(ctx),0))return -998;
 unsigned flags=ctx.flags&15;
 if(ctx.flags!=(0x100000u|flags)||!flags)return -87;
 trap_frame *frame=&thread->frame;
 if(write&&(flags&1)&&(!access_exception142(ctx.rip,4)||!ctx.rsp||
                      !access_exception142(ctx.rsp-1,2)))return -487;
 if(write&&(flags&8)){
  _Alignas(16) uint8_t current_fx[512];
  __asm__ volatile("fxsave64 %0":"=m"(current_fx));
  uint32_t mask;
  memcpy(&mask,current_fx+28,4);
  if(ctx.mxcsr&~(mask?mask:0xffbfu))return -87;
 }
 if(write){
#define SET_CONTEXT1411(reg) frame->reg=ctx.reg
  if(flags&1){
   SET_CONTEXT1411(rip);SET_CONTEXT1411(rsp);
   frame->rflags=(ctx.eflags&0x240cd5u)|0x202u;
  }
  if(flags&2){
   SET_CONTEXT1411(rax);SET_CONTEXT1411(rcx);SET_CONTEXT1411(rdx);SET_CONTEXT1411(rbx);
   SET_CONTEXT1411(rbp);SET_CONTEXT1411(rsi);SET_CONTEXT1411(rdi);
   SET_CONTEXT1411(r8);SET_CONTEXT1411(r9);SET_CONTEXT1411(r10);SET_CONTEXT1411(r11);
   SET_CONTEXT1411(r12);SET_CONTEXT1411(r13);SET_CONTEXT1411(r14);SET_CONTEXT1411(r15);
  }
#undef SET_CONTEXT1411
  if(flags&8){
   memcpy(thread->fx,ctx.fx,sizeof(ctx.fx));
   memcpy(thread->fx+24,&ctx.mxcsr,4);
  }
  return 0;
 }
#define GET_CONTEXT1411(reg) ctx.reg=frame->reg
 if(flags&1){
  GET_CONTEXT1411(rip);GET_CONTEXT1411(rsp);
  ctx.eflags=(uint32_t)frame->rflags;ctx.cs=0x1b;ctx.ss=0x23;
 }
 if(flags&2){
  GET_CONTEXT1411(rax);GET_CONTEXT1411(rcx);GET_CONTEXT1411(rdx);GET_CONTEXT1411(rbx);
  GET_CONTEXT1411(rbp);GET_CONTEXT1411(rsi);GET_CONTEXT1411(rdi);
  GET_CONTEXT1411(r8);GET_CONTEXT1411(r9);GET_CONTEXT1411(r10);GET_CONTEXT1411(r11);
  GET_CONTEXT1411(r12);GET_CONTEXT1411(r13);GET_CONTEXT1411(r14);GET_CONTEXT1411(r15);
 }
#undef GET_CONTEXT1411
 if(flags&4){ctx.ds=ctx.es=0x23;ctx.fs=ctx.gs=0;}
 if(flags&8){
  memcpy(ctx.fx,thread->fx,sizeof(ctx.fx));
  memcpy(&ctx.mxcsr,thread->fx+24,4);
 }
 return user8(address,&ctx,sizeof(ctx),1)?-998:0;
}

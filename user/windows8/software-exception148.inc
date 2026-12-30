/* Preserve Win64 nonvolatile registers while entering the PE exception caller. */
__attribute__((used,noinline)) static NORETURN void MS software_raise_failed148(void){fail8("The software exception request could not be dispatched.");}
__attribute__((naked)) void MS f_RaiseException(unsigned code,unsigned flags,unsigned count,const uint64_t*arguments){
 __asm__ volatile("push %%rdi; push %%rsi; mov %%rcx,%%rdi; mov %%rdx,%%rsi; mov %%r8,%%rdx; mov %%r9,%%r10; mov %0,%%eax; int $0x80; pop %%rsi; pop %%rdi; jmp software_raise_failed148"::"i"(W8_SYS_SOFTWARE148));
}

NORETURN void exception_resume148(w8_context142*context){
 uint64_t packet=(uint64_t)(uintptr_t)context-offsetof(w8_exception_packet142,context);
 sys8(W8_SYS_EXCEPTION_RETURN,packet,0,0,0,0);exit8(0xc0000028u);
}
static NORETURN void MS f_RtlUnwindEx(uint64_t target,uint64_t ip,w8_exception_record142*record,uint64_t value,w8_context142*context,uint64_t history){pe8_rtl_unwind148(target,ip,record,value,context,history);}
#ifdef ENGINE_M14
__attribute__((naked)) static NORETURN void MS f__CxxThrowException(void *object,const void *info)
{
 /* Put the record arguments in PE caller home slots and discard helper frames before raising. */
 __asm__ volatile("sub $40,%rsp; lea 48(%rsp),%r8; call pe8_cxx_prepare148;"
                  "add $40,%rsp; lea 8(%rsp),%r9; mov $4,%r8d;"
                  "mov $1,%edx; mov $0xe06d7363,%ecx; jmp f_RaiseException");
}

static int MS f___CxxFrameHandler3(w8_exception_record142 *record,uint64_t frame,
                                   w8_context142 *context,void *dispatcher)
{
 return seh_cpp3_148(record,frame,context,dispatcher);
}

static NORETURN void MS f_RaiseFailFastException(const w8_exception_record142 *record,
                                                 const w8_context142 *context,unsigned flags){
 (void)context;(void)flags;
 unsigned code=0xc0000602u;
 if(record&&!sys8(W8_SYS_ACCESS,(uintptr_t)record,sizeof(*record),1,0,0))code=record->code;
 exit8(code);
}
static void MS f_DebugBreak(void){__asm__ volatile("int3");}
static NORETURN void MS f_RtlUnwind(uint64_t target,uint64_t ip,w8_exception_record142 *record,
                                    uint64_t value){
 _Alignas(16) w8_context142 context;
 pe8_rtl_unwind148(target,ip,record,value,&context,0);
}
static NORETURN void MS f_RtlRestoreContext(w8_context142 *context,const w8_exception_record142 *record){
 if(record){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)record,sizeof(*record),1,0,0))
   exit8(0xc0000028u);
  if(record->code==0x80000026u||record->code==0x80000029u)
   fail8("This exception-specific context restore is unavailable.");
 }
 sys8(W8_SYS_PROCESSES148,(uintptr_t)context,12,0,0,0);
 exit8(0xc0000028u);
}
__attribute__((naked,used)) static void MS f_RtlCaptureContext(w8_context142 *context){
 __asm__ volatile(
  "mov %rax,120(%rcx); mov %rcx,128(%rcx); mov %rdx,136(%rcx); mov %rbx,144(%rcx);"
  "lea 8(%rsp),%rax; mov %rax,152(%rcx); mov %rbp,160(%rcx);"
  "mov %rsi,168(%rcx); mov %rdi,176(%rcx);"
  "mov %r8,184(%rcx); mov %r9,192(%rcx); mov %r10,200(%rcx); mov %r11,208(%rcx);"
  "mov %r12,216(%rcx); mov %r13,224(%rcx); mov %r14,232(%rcx); mov %r15,240(%rcx);"
  "mov (%rsp),%rax; mov %rax,248(%rcx); pushfq; pop %rax; mov %eax,68(%rcx);"
  "mov %cs,56(%rcx); mov %ds,58(%rcx); mov %es,60(%rcx);"
  "mov %fs,62(%rcx); mov %gs,64(%rcx); mov %ss,66(%rcx);"
  "fxsave64 256(%rcx); stmxcsr 52(%rcx); movl $0x10000f,48(%rcx); ret");
}
static uint64_t MS f_RtlVirtualUnwind(unsigned type,uint64_t base,uint64_t pc,const void *function,
                                      w8_context142 *context,uint64_t *data,uint64_t *frame,
                                      void *pointers){
 return pe8_virtual_unwind1411(type,base,pc,function,context,data,frame,pointers);
}
// Enter at the caller's return address. The system PE export tail-jumps
// here, so it contributes no artificial frame. Stop at non-PE boundaries.
_Static_assert(sizeof(w8_context142)<=1232,"backtrace context");
__attribute__((used,noinline)) static uint16_t MS capture_frames36(unsigned skip,unsigned count,
                         uint64_t *frames,unsigned *hash,w8_context142 *walk){
 if(count>65535||(count&&(!frames||sys8(W8_SYS_ACCESS,(uintptr_t)frames,count*8,2,0,0)))||
    (hash&&sys8(W8_SYS_ACCESS,(uintptr_t)hash,4,2,0,0)))return 0;
 unsigned written=0,sum=0;
 uint64_t top=*(const uint64_t *)(uintptr_t)(teb142()+8);
 uint64_t bottom=*(const uint64_t *)(uintptr_t)(teb142()+16);
 while(written<count&&walk->rip&&walk->rsp>=bottom&&walk->rsp<top){
  uint64_t pc=walk->rip-1,base=0,previous=walk->rsp;
  const void *function=pe8_lookup_function1411(pc,&base);
  if(!function&&pe8_module_handle1411(0,pc,6,0,&base))break;
  if(skip)--skip;
  else{
   frames[written++]=walk->rip;sum+=(uint32_t)walk->rip;
   if(written==count)break;
  }
  if(function){
   uint64_t data=0,frame=0;
   pe8_virtual_unwind1411(0,base,pc,function,walk,&data,&frame,0);
  }else{
   if(top-previous<8||sys8(W8_SYS_ACCESS,previous,8,1,0,0))break;
   memcpy(&walk->rip,(void *)(uintptr_t)previous,8);
   walk->rsp+=8;
  }
  if(walk->rsp<=previous)break;
 }
 if(hash)*hash=sum;
 return (uint16_t)written;
}
__attribute__((naked)) static uint16_t MS f_RtlCaptureStackBackTrace(unsigned skip,unsigned count,
                                                    uint64_t *frames,unsigned *hash){
 __asm__ volatile(
  "mov %rcx,8(%rsp); mov %rdx,16(%rsp); mov %r8,24(%rsp); mov %r9,32(%rsp);"
  "sub $1288,%rsp; lea 48(%rsp),%rcx; call f_RtlCaptureContext;"
  "lea 1296(%rsp),%rax; mov %rax,200(%rsp); mov 1288(%rsp),%rax; mov %rax,296(%rsp);"
  "mov 1296(%rsp),%rcx; mov 1304(%rsp),%rdx; mov 1312(%rsp),%r8; mov 1320(%rsp),%r9;"
  "lea 48(%rsp),%rax; mov %rax,32(%rsp); call capture_frames36; add $1288,%rsp; ret");
}
static const void *MS f_RtlLookupFunctionEntry(uint64_t pc,uint64_t *base,void *history){
 (void)history;
 return pe8_lookup_function1411(pc,base);
}
static uint8_t MS f_RtlInstallFunctionTableCallback(uint64_t id,uint64_t base,unsigned bytes,
                                                    const void *(MS *callback)(uint64_t,void *),
                                                    void *context,const WCHAR *external){
 /* The optional DLL name describes an out-of-process debugger callback.
    In-process unwinding uses the registered function directly. */
 if(external){
  unsigned length=0;
  for(;length<260;++length){
   uintptr_t at=(uintptr_t)(external+length);
   if(sys8(W8_SYS_ACCESS,at,sizeof(*external),1,0,0))return 0;
   if(!external[length])break;
  }
  if(length==260)return 0;
 }
 return pe8_register_unwind1411(id,base,bytes,callback,context);
}
static uint8_t MS f_RtlDeleteFunctionTable(const void *id){
 return pe8_delete_unwind1411((uintptr_t)id);
}
static unsigned MS nt_add_grow36(uint64_t *out,const uint8_t *table,unsigned n,unsigned maximum,
                                uint64_t base,uint64_t limit){
 return pe8_register_grow36(out,table,n,maximum,base,limit);
}
static void MS nt_grow36(uint64_t handle,unsigned n){pe8_update_grow36(handle,n,0);}
static void MS nt_drop_grow36(uint64_t handle){pe8_update_grow36(handle,0,1);}
static uint8_t MS f_RtlAddFunctionTable(const uint8_t *table,unsigned count,uint64_t base){
 return pe8_add_unwind_table1411(table,count,base);
}
#endif

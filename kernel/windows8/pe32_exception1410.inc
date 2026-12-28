/* One outstanding top-level filter frame per native i386 thread. */
#include <engine/winexception32_1410.h>
#define PE32_EXCEPTION1410 (UINT32_C(0x5fd00000)+current142*8192u)

typedef struct {
 win_exception_pointers321410 pointers;
 win_exception_record321410 exception;
 win_context321410 context;
} pe32_exception1410;

static unsigned pe32_executable1410(uint32_t address){
 uint64_t *entry=pte8(address,0);
 return entry&&(*entry&5)==5&&!(*entry&NX);
}
static unsigned pe32_set_filter1410(uint32_t filter){
 private_space142 *space=spaces142[active_space142];
 if(filter&&!pe32_executable1410(filter))return pe32_error1410(998,0);
 uint64_t *page=pte8(PE32_EXCEPTION1410,0);
 if(filter&&(!page||!(*page&1))&&map8(PE32_EXCEPTION1410,8192,3))
  return pe32_error1410(8,0);
 uint32_t replaced=space->compat_filter;
 space->compat_filter=filter;
 return replaced;
}
static unsigned pe32_fault_status1410(const trap_frame *frame){
 switch(frame->vector){
 case 0:return 0xc0000094u;
 case 6:return 0xc000001du;
 case 14:return 0xc0000005u;
 default:return 0;
 }
}
static unsigned pe32_dispatch_record36(trap_frame *frame,uint64_t address,
                                        const win_exception_record321410 *record){
 private_space142 *space=spaces142[active_space142];
 unsigned status=record?record->code:pe32_fault_status1410(frame);
 if((!record&&!status)||space->compat_exception[current142])return 0;
 uint32_t head=UINT32_MAX;
 uint64_t teb=threads142[current142].teb;
 if(teb&&user8(teb,&head,4,0))return 0;
 unsigned chain=head!=UINT32_MAX&&head!=0;
 uint32_t target=chain?PE32_SEH36+16:space->compat_filter;
 if(!target||!pe32_executable1410(target))return 0;
 pe32_exception1410 packet;
 memset(&packet,0,sizeof(packet));
 uint64_t *mapped=pte8(PE32_EXCEPTION1410,0);
 if((!mapped||!(*mapped&1))&&map8(PE32_EXCEPTION1410,8192,3))return 0;
 packet.pointers.record=PE32_EXCEPTION1410+offsetof(pe32_exception1410,exception);
 packet.pointers.context=PE32_EXCEPTION1410+offsetof(pe32_exception1410,context);
 packet.exception.code=status;packet.exception.address=(uint32_t)frame->rip;
 if(record)packet.exception=*record;
 else if(frame->vector==14){
  packet.exception.count=2;
  packet.exception.arguments[0]=(frame->error&16)?8:(frame->error&2)?1:0;
  packet.exception.arguments[1]=(uint32_t)address;
 }
 packet.context=(win_context321410){.flags=WIN32_FULL_CONTEXT1410,
  .ds=0x23,.es=0x23,.fs=0x43,.cs=0x3b,.ss=0x23,
  .edi=(uint32_t)frame->rdi,.esi=(uint32_t)frame->rsi,.ebx=(uint32_t)frame->rbx,
  .edx=(uint32_t)frame->rdx,.ecx=(uint32_t)frame->rcx,.eax=(uint32_t)frame->rax,
  .ebp=(uint32_t)frame->rbp,.eip=(uint32_t)frame->rip,
  .eflags=(uint32_t)frame->rflags,.esp=(uint32_t)frame->rsp};
 /* The handler receives a stdcall return PC and one pointer. Keep ESP+4
  * 16-byte aligned, independent of the interrupted stack alignment. */
 uint32_t stack=PE32_EXCEPTION1410+8192-20;
 uint32_t arguments[]={PE32_EXCEPTION_RETURN1410,PE32_EXCEPTION1410,space->compat_filter};
 if(user8(PE32_EXCEPTION1410,&packet,sizeof(packet),1)||user8(stack,arguments,sizeof(arguments),1))return 0;
 /* Record presence and noncontinuable status outside the user packet.
  * A software exception can legitimately carry code zero. */
 space->compat_exception[current142]=status|((uint64_t)(1u+packet.exception.flags)<<32);
 serial_text("PE32_FILTER pid=");serial_hex(input8.process_id);
 serial_text(" code=");serial_hex(status);serial_text(" eip=");serial_hex(frame->rip);
 serial_text(" handler=");serial_hex(target);serial_text("\n");
 frame->rip=target;frame->rsp=stack;
 frame->rflags=(frame->rflags&~UINT64_C(0x500))|UINT64_C(0x202);
 return 1;
}
static unsigned pe32_deliver_exception1410(trap_frame *frame,uint64_t address){
 return pe32_dispatch_record36(frame,address,0);
}
static uint32_t pe32_raise36(trap_frame *frame,const uint32_t *args){
 win_exception_record321410 record={.code=args[0]&~0x10000000u,.flags=args[1],
                                    .count=args[3]?args[2]:0};
 if(args[1]>1||args[2]>15){finish8(0xc000000du);return 0;}
 if(frame->rsp>UINT32_MAX-20||user8(frame->rsp,&record.address,4,0)||
    !pe32_executable1410(record.address)||
    (record.count&&user8(args[3],record.arguments,record.count*4,0))){
  finish8(0xc0000005u);return 0;
 }
 /* Resume at the caller after stdcall has removed the return PC and arguments. */
 frame->rip=record.address;frame->rsp+=20;
 if(!pe32_dispatch_record36(frame,0,&record))finish8(record.code);
 return 0;
}
/* i386 C++ throws carry absolute object and ThrowInfo pointers. Unlike
 * Win64 no image-base parameter is present. The top-level filter gets
 * the caller context, with both pointers still referencing its own space. */
static uint32_t pe32_throw36(trap_frame *frame,const uint32_t *args){
 win_exception_record321410 record={.code=0xe06d7363u,.flags=1,.count=3,
                                    .arguments={0x19930520u,args[0],args[1]}};
 if(!args[0]&&!args[1]){
  /* There is no active i386 catch context to rethrow. */
  finish8(0xc0000026u);return 0;
 }
 if(frame->rsp>UINT32_MAX-12||user8(frame->rsp,&record.address,4,0)||
    !pe32_executable1410(record.address)||!user_access142(args[0],1,1)||
    !user_access142(args[1],16,1)){
  finish8(0xc0000005u);return 0;
 }
 frame->rip=record.address;frame->rsp+=12;
 if(!pe32_dispatch_record36(frame,0,&record))finish8(record.code);
 return 0;
}
static uint32_t pe32_finish_filter1410(trap_frame *frame,uint32_t disposition){
 private_space142 *space=spaces142[active_space142];
 uint64_t pending=space->compat_exception[current142];
 unsigned status=(unsigned)pending;
 if(!pending){finish8(0xc000001du);return 0;}
 if((pending>>32)>1||disposition!=UINT32_MAX){finish8(status);return 0;}
 const thread142 *thread=threads142+current142;
 win_context321410 saved;
 if(user8(PE32_EXCEPTION1410+offsetof(pe32_exception1410,context),&saved,sizeof(saved),0)||
    saved.flags!=WIN32_FULL_CONTEXT1410||saved.cs!=0x3b||saved.ss!=0x23||
    saved.fs!=0x43||saved.es!=0x23||saved.ds!=0x23||saved.gs||
    !pe32_executable1410(saved.eip)||saved.esp<thread->committed_stack_low||
    saved.esp>=thread->top||!user_access142(saved.esp,1,2)){
  finish8(status);return 0;
 }
 space->compat_exception[current142]=0;
 serial_text("PE32_RESUME pid=");serial_hex(input8.process_id);
 serial_text(" eip=");serial_hex(saved.eip);serial_text(" esp=");serial_hex(saved.esp);serial_text("\n");
 frame->rdi=saved.edi;frame->rsi=saved.esi;frame->rbx=saved.ebx;
 frame->rdx=saved.edx;frame->rcx=saved.ecx;frame->rbp=saved.ebp;
 frame->rip=saved.eip;frame->rsp=saved.esp;
 /* Keep privilege, virtualisation and interrupt-control bits kernel-owned. */
 frame->rflags=(saved.eflags&0x8d5u)|0x202u;
 return saved.eax;
}

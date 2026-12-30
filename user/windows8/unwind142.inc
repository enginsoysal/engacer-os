/* Checked version-1 AMD64 virtual unwinding and C scope dispatch. */
typedef struct {uint64_t control_pc,image_base,function,establisher,target_ip,context,handler,handler_data,history;uint32_t scope_index,pad;} dispatcher_context142;
_Static_assert(sizeof(dispatcher_context142)==80,"Windows dispatcher context ABI");
typedef struct {module141*module;uint8_t*function;uint64_t pc,establisher,handler,data;unsigned handler_flags;} unwind_frame142;
typedef struct seh_state142 {struct seh_state142*previous;w8_context142*original;uint64_t target,frame,function;w8_context142 selected;unsigned chosen,software148,unwinding148;
#ifdef ENGINE_M14
 uint64_t cpp_parent,cpp_info,cpp_object,cpp_destroy;
 int32_t cpp_stop;
#endif
} seh_state142;
static seh_state142*seh_states142[16];
typedef struct consolidation1411 {
 struct consolidation1411 *previous;
 w8_context142 caller;
} consolidation1411;
static consolidation1411 *consolidations1411[16];
extern const char consolidation_return1411[];
__attribute__((naked)) static uint64_t MS consolidation_call1411(uint64_t callback,w8_exception_record142 *record){
 __asm__ volatile("sub $40,%rsp; mov %rcx,%rax; mov %rdx,%rcx; call *%rax;"
                  ".globl consolidation_return1411; consolidation_return1411: add $40,%rsp; ret");
}
static void consolidation_cross1411(w8_context142 *walk,unsigned *caller,consolidation1411 **boundary){
 while(*boundary&&walk->rip==(uintptr_t)consolidation_return1411){
  *walk=(*boundary)->caller;
  *boundary=(*boundary)->previous;
  *caller=1;
 }
}
static NORETURN void unwind_fail142(const char*message){print8(message);print8("\n");exit8(0xc0000027u);}
static void checked_unwind_read142(uint64_t address,void*out,unsigned bytes){if(!bytes||sys8(W8_SYS_ACCESS,address,bytes,1,0,0))unwind_fail142("The Windows unwind stack or metadata is unreadable.");memcpy(out,(void*)(uintptr_t)address,bytes);}
static uint64_t stack_word142(uint64_t address){uint64_t value;checked_unwind_read142(address,&value,8);return value;}
static unsigned nonvolatile142(unsigned reg){return reg==3||reg==5||reg==6||reg==7||reg>=12;}
static uint64_t*context_register142(w8_context142*c,unsigned reg){if(reg>15)unwind_fail142("The unwind register index is invalid.");return &c->rax+reg;}
static uint8_t*unwind_data142(module141*m,uint64_t rva,unsigned bytes){if(!range141(rva,bytes,m->size)||(bytes&&sys8(W8_SYS_ACCESS,(uint64_t)m->base+rva,bytes,1,0,0)))unwind_fail142("Windows unwind data is outside readable image pages.");return m->base+rva;}
static module141*unwind_image142(uint64_t pc){for(unsigned i=0;i<MODULES141;++i){module141*m=modules141+i;uint64_t base=(uint64_t)m->base;if(m->state==2&&pc>=base&&pc-base<m->size)return m;}return 0;}
static uint8_t*unwind_function142(module141*m,uint64_t pc){unsigned low=0,high=m->unwind_bytes/12;uint32_t offset=(uint32_t)(pc-(uint64_t)m->base);while(low<high){unsigned at=low+(high-low)/2;uint8_t*f=unwind_data142(m,(uint64_t)m->unwind_rva+at*12,12);if(offset<u32(f))high=at;else if(offset>=u32(f+4))low=at+1;else return f;}return 0;}
typedef struct {uint64_t xmm[16],integer[16];} unwind_pointers1411;
static unsigned epilog_unwind142(module141*m,uint64_t pc,w8_context142*c,unwind_pointers1411 *pointers){
 unwind_pointers1411 saved={0};
 uint64_t rva=pc-(uint64_t)m->base;if(!range141(rva,1,m->size))return 0;w8_context142 work=*c;unsigned bytes=0,pops=0;
 for(unsigned step=0;step<18;++step){if(!range141(rva+bytes,8,m->size))return 0;uint8_t*b=unwind_data142(m,rva+bytes,8);unsigned used=0;
  if(!step&&b[0]==0x48&&b[1]==0x83&&b[2]==0xc4){work.rsp+=(uint8_t)b[3];used=4;}
  else if(!step&&b[0]==0x48&&b[1]==0x81&&b[2]==0xc4){work.rsp+=u32(b+3);used=7;}
  else if(!step&&(b[0]==0x48||b[0]==0x49)&&b[1]==0x8d&&(b[2]&0x38)==0x20&&(b[2]&7)!=4&&(b[2]>>6==1||b[2]>>6==2)){unsigned reg=(b[2]&7)|((b[0]&1)?8:0);int64_t offset=b[2]>>6==1?(int8_t)b[3]:(int32_t)u32(b+3);work.rsp=*context_register142(&work,reg)+offset;used=b[2]>>6==1?4:7;}
  else if(b[0]>=0x58&&b[0]<=0x5f){unsigned reg=b[0]-0x58;if(!nonvolatile142(reg))return 0;saved.integer[reg]=work.rsp;*context_register142(&work,reg)=stack_word142(work.rsp);work.rsp+=8;used=1;++pops;}
  else if(b[0]==0x41&&b[1]>=0x58&&b[1]<=0x5f){unsigned reg=b[1]-0x58+8;if(!nonvolatile142(reg))return 0;saved.integer[reg]=work.rsp;*context_register142(&work,reg)=stack_word142(work.rsp);work.rsp+=8;used=2;++pops;}
  else if(b[0]==0xc3){work.rip=stack_word142(work.rsp);work.rsp+=8;*c=work;
   if(pointers)for(unsigned i=0;i<16;++i)if(saved.integer[i])pointers->integer[i]=saved.integer[i];
   return 1;}
  else return 0;
  bytes+=used;if(bytes>64||pops>8)return 0;
 }return 0;
}
static void unwind_frame_apply1411(w8_context142*c,uint64_t pc,module141*m,uint8_t*function,
                                   unwind_frame142*out,unwind_pointers1411 *pointers){
 memset(out,0,sizeof(*out));out->module=m;out->pc=pc;out->function=function;out->establisher=c->rsp;
 if(!function){c->rip=stack_word142(c->rsp);c->rsp+=8;return;}
 uint32_t data=u32(function+8);uint8_t*initial=unwind_data142(m,data,4);if((initial[0]&7)!=1)unwind_fail142("This Windows unwind metadata version is unsupported.");
 /* A caller walk names the pre-return call site; its epilog has not run. */
 if(pc==c->rip&&pc-(uint64_t)m->base-u32(function)>=initial[1]&&epilog_unwind142(m,pc,c,pointers))return;
 for(unsigned chain=0;chain<32;++chain){uint8_t*info=unwind_data142(m,data,4);unsigned version=info[0]&7,flags=info[0]>>3,count=info[2],frame=info[3]&15,frame_offset=info[3]>>4;if(version!=1||(flags&~7u)||((flags&4)&&(flags&3))||(frame&&!nonvolatile142(frame)))unwind_fail142("Windows unwind flags or frame register are invalid.");
  uint8_t*codes=unwind_data142(m,(uint64_t)data+4,((count+1)&~1u)*2+((flags&4)?12:(flags&3)?4:0));uint64_t control=pc-(uint64_t)m->base-u32(function);unsigned previous=256;
  if(frame){unsigned established=control>=info[1];for(unsigned i=0;i<count;){unsigned op=codes[i*2+1]&15,reg=codes[i*2+1]>>4,slots=op==1?(reg==0?2:reg==1?3:0):(op==4||op==8)?2:(op==5||op==9)?3:1;if(!slots||slots>count-i)unwind_fail142("Invalid frame-pointer unwind operands.");if(op==3&&codes[i*2]<=control)established=1;i+=slots;}if(established)out->establisher=*context_register142(c,frame)-frame_offset*16u;}
  for(unsigned i=0;i<count;){unsigned offset=codes[i*2],op=codes[i*2+1]&15,reg=codes[i*2+1]>>4,slots=1;if(offset>previous||offset>info[1])unwind_fail142("Windows unwind codes are not ordered within the prolog.");previous=offset;
   if(op==1)slots=reg==0?2:reg==1?3:0;else if(op==4||op==8)slots=2;else if(op==5||op==9)slots=3;else if(op!=0&&op!=2&&op!=3)slots=0;if(!slots||slots>count-i)unwind_fail142("The Windows unwind operation or operand is unsupported.");
   if(offset<=control){uint64_t operand=slots==2?u16(codes+(i+1)*2):slots==3?u32(codes+(i+1)*2):0;
    if(op==0){if(!nonvolatile142(reg))unwind_fail142("Invalid saved nonvolatile register.");if(pointers)pointers->integer[reg]=c->rsp;*context_register142(c,reg)=stack_word142(c->rsp);c->rsp+=8;}
    else if(op==1)c->rsp+=reg?operand:operand*8;
    else if(op==2)c->rsp+=reg*8+8;
    else if(op==3){if(!frame)unwind_fail142("Invalid frame establishment operation.");c->rsp=*context_register142(c,frame)-frame_offset*16u;}
    else if(op==4||op==5){if(!nonvolatile142(reg))unwind_fail142("Invalid nonvolatile save operation.");uint64_t address=c->rsp+operand*(op==4?8:1);if(pointers)pointers->integer[reg]=address;*context_register142(c,reg)=stack_word142(address);}
    else{/* Runtime thunks can also preserve vector arguments. */uint64_t address=c->rsp+operand*(op==8?16:1);if(pointers)pointers->xmm[reg]=address;checked_unwind_read142(address,c->fx+160+reg*16,16);}
   }i+=slots;
  }
  unsigned padded=((count+1)&~1u)*2;if(flags&4){function=codes+padded;data=u32(function+8);continue;}
  if((flags&3)&&control>=info[1]){uint32_t handler=u32(codes+padded);if(!range141(handler,1,m->size)||sys8(W8_SYS_ACCESS,(uint64_t)m->base+handler,1,5,0,0))unwind_fail142("The Windows language handler is not executable.");out->handler_flags=flags&3;out->handler=(uint64_t)m->base+handler;out->data=(uint64_t)(codes+padded+4);}
  c->rip=stack_word142(c->rsp);c->rsp+=8;return;
 }unwind_fail142("The Windows chained unwind metadata is cyclic or too deep.");
}
static void virtual_unwind142(w8_context142*c,uint64_t pc,unwind_frame142*out){
 module141*m=unwind_image142(pc);
 if(!m)unwind_fail142("Unwinding through an unsupported compatibility-runtime frame is unavailable.");
 unwind_frame_apply1411(c,pc,m,unwind_function142(m,pc),out,0);
}
#ifdef ENGINE_M14
typedef const void *(MS *unwind_callback1411)(uint64_t,void *);
typedef struct {
 uint64_t id,base,bytes;
 unwind_callback1411 callback;
 void *context;
 unsigned entries,maximum;
} unwind_registration1411;
static unwind_registration1411 unwind_tables1411[64];
static lock142 unwind_tables_lock1411;

static unsigned register_unwind1411(unwind_registration1411 registration){
 lock_enter142(&unwind_tables_lock1411);
 unsigned empty=64;
 for(unsigned i=0;i<64;++i){
  if(unwind_tables1411[i].id==registration.id){
   lock_leave142(&unwind_tables_lock1411);
   return 0;
  }
  if(!unwind_tables1411[i].id&&empty==64)empty=i;
 }
 if(empty<64)unwind_tables1411[empty]=registration;
 lock_leave142(&unwind_tables_lock1411);
 return empty<64;
}
unsigned pe8_register_unwind1411(uint64_t id,uint64_t base,unsigned bytes,
                                 unwind_callback1411 callback,void *context){
 if((id&3)!=3||!bytes||base<W8_BASE||base>=W8_LIMIT||bytes>W8_LIMIT-base||
    !callback||sys8(W8_SYS_ACCESS,(uintptr_t)callback,1,5,0,0))return 0;
 return register_unwind1411((unwind_registration1411){id,base,bytes,callback,context,0,0});
}
unsigned pe8_add_unwind_table1411(const uint8_t *table,unsigned count,uint64_t base){
 if(!table||((uintptr_t)table&3u)||!count||count>262144||base<W8_BASE||base>=W8_LIMIT||
    sys8(W8_SYS_ACCESS,(uintptr_t)table,(uint64_t)count*12,1,0,0))return 0;
 unsigned end=0;
 for(unsigned i=0;i<count;++i){
  const uint8_t *entry=table+12u*i;
  unsigned begin=u32(entry),next=u32(entry+4),unwind=u32(entry+8);
  if(begin<end||begin>=next||next>W8_LIMIT-base||
     (unwind&3u)||unwind>W8_LIMIT-base-4)return 0;
  end=next;
 }
 return register_unwind1411((unwind_registration1411){(uintptr_t)table,base,end,0,(void *)table,count,0});
}
static uint64_t grow_serial36;
static unsigned grow_valid36(const uint8_t *table,unsigned count,uint64_t base,uint64_t limit){
 if(!table||((uintptr_t)table&3)||base<W8_BASE||limit<=base||limit>W8_LIMIT||
    limit-base<4||(count&&sys8(W8_SYS_ACCESS,(uintptr_t)table,(uint64_t)count*12,1,0,0)))return 0;
 uint32_t previous=0;
 for(unsigned i=0;i<count;i++){
  const uint8_t *entry=table+(uint64_t)i*12;
  unsigned begin=u32(entry),end=u32(entry+4),info=u32(entry+8);
  if(begin<previous||begin>=end||end>limit-base||(info&3)||info>W8_LIMIT-base-4)return 0;
  previous=end;
 }
 return 1;
}
unsigned pe8_register_grow36(uint64_t *out,const uint8_t *table,unsigned count,unsigned maximum,
                             uint64_t base,uint64_t limit){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,8,2,0,0))return 0xc0000005u;
 if(!maximum||count>maximum||!grow_valid36(table,count,base,limit))return 0xc000000du;
 lock_enter142(&unwind_tables_lock1411);
 unsigned slot=64;
 for(unsigned i=0;i<64;i++){
  const unwind_registration1411 *other=unwind_tables1411+i;
  if(!other->id){if(slot==64)slot=i;continue;}
  if(other->base<limit&&base<other->base+other->bytes){
   lock_leave142(&unwind_tables_lock1411);return 0xc0000018u;
  }
 }
 if(slot==64||grow_serial36==UINT64_C(0x3fffffffffff)){
  lock_leave142(&unwind_tables_lock1411);return 0xc000009au;
 }
 uint64_t id=UINT64_C(0x4752000000000001)|(++grow_serial36<<2);
 unwind_tables1411[slot]=(unwind_registration1411){id,base,limit-base,0,(void *)table,count,maximum};
 lock_leave142(&unwind_tables_lock1411);
 *out=id;
 return 0;
}
void pe8_update_grow36(uint64_t id,unsigned count,unsigned remove){
 lock_enter142(&unwind_tables_lock1411);
 for(unsigned i=0;i<64;i++){
  unwind_registration1411 *t=unwind_tables1411+i;
  if(t->id!=id||!t->maximum)continue;
  if(remove)*t=(unwind_registration1411){0};
  else if(count>t->entries&&count<=t->maximum&&
          grow_valid36(t->context,count,t->base,t->base+t->bytes))t->entries=count;
  break;
 }
 lock_leave142(&unwind_tables_lock1411);
}
unsigned pe8_delete_unwind1411(uint64_t id){
 if(!id)return 0;
 lock_enter142(&unwind_tables_lock1411);
 unsigned i=0;
 while(i<64&&unwind_tables1411[i].id!=id)++i;
 if(i<64&&unwind_tables1411[i].maximum)i=64;
 if(i<64)unwind_tables1411[i]=(unwind_registration1411){0};
 lock_leave142(&unwind_tables_lock1411);
 return i<64;
}
static unwind_registration1411 lookup_unwind_table1411(uint64_t pc){
 unwind_registration1411 result={0};
 lock_enter142(&unwind_tables_lock1411);
 for(unsigned i=0;i<64;++i){
  const unwind_registration1411 *entry=unwind_tables1411+i;
  if(entry->id&&pc>=entry->base&&pc-entry->base<entry->bytes){
   result=*entry;break;
  }
 }
 lock_leave142(&unwind_tables_lock1411);
 return result;
}
static unsigned dynamic_function_valid1411(const unwind_registration1411 *table,
                                            uint64_t pc,const void *function){
 if(!table->id||!function||sys8(W8_SYS_ACCESS,(uintptr_t)function,12,1,0,0))return 0;
 const uint8_t *entry=function;
 uint64_t offset=pc-table->base;
 return offset>=u32(entry)&&offset<u32(entry+4)&&u32(entry+4)<=table->bytes&&
        u32(entry+8)<=W8_LIMIT-table->base-4;
}
uint64_t pe8_virtual_unwind1411(unsigned type,uint64_t base,uint64_t pc,const void *function,
                               w8_context142 *context,uint64_t *data,uint64_t *establisher,
                               void *pointers){
 module141 *module=unwind_image142(pc);
 module141 dynamic={0};
 if(!module){
  unwind_registration1411 table=lookup_unwind_table1411(pc);
  if(base!=table.base||!dynamic_function_valid1411(&table,pc,function))return 0;
  dynamic.base=(void *)(uintptr_t)base;
  dynamic.size=W8_LIMIT-base;
  module=&dynamic;
 }else if((uintptr_t)module->base!=base||!function||function!=unwind_function142(module,pc))
  return 0;
 if(type>2||!context||!data||!establisher||
    sys8(W8_SYS_ACCESS,(uintptr_t)context,sizeof(*context),3,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)data,sizeof(*data),2,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)establisher,sizeof(*establisher),2,0,0)||
    (pointers&&sys8(W8_SYS_ACCESS,(uintptr_t)pointers,sizeof(unwind_pointers1411),2,0,0)))
  return 0;
 w8_context142 working=*context;
 unwind_frame142 frame;
 unwind_frame_apply1411(&working,pc,module,(uint8_t *)function,&frame,pointers);
 *context=working;
 *establisher=frame.establisher;
 *data=(frame.handler_flags&type)?frame.data:0;
 return (frame.handler_flags&type)?frame.handler:0;
}
const void *pe8_lookup_function1411(uint64_t pc,uint64_t *base){
 if(!base||sys8(W8_SYS_ACCESS,(uintptr_t)base,sizeof(*base),2,0,0))return 0;
 module141 *module=unwind_image142(pc);
 if(module){
  const void *function=unwind_function142(module,pc);
  if(function)*base=(uintptr_t)module->base;
  return function;
 }
 unwind_registration1411 table=lookup_unwind_table1411(pc);
 if(!table.id)return 0;
 const void *function=0;
 if(table.entries||table.maximum){
  unsigned low=0,high=table.entries;
  while(low<high){
   unsigned middle=low+(high-low)/2;
   const uint8_t *entry=(const uint8_t *)table.context+(uint64_t)12*middle;
   if(sys8(W8_SYS_ACCESS,(uintptr_t)entry,12,1,0,0))return 0;
   if(pc-table.base<u32(entry))high=middle;
   else if(pc-table.base>=u32(entry+4))low=middle+1;
   else {function=entry;break;}
  }
 }else{
  if(sys8(W8_SYS_ACCESS,(uintptr_t)table.callback,1,5,0,0))return 0;
  function=table.callback(pc,table.context);
 }
 if(!dynamic_function_valid1411(&table,pc,function))return 0;
 *base=table.base;
 return function;
}
#endif
static dispatcher_context142 dispatcher142(unwind_frame142*f,w8_context142*c,uint64_t target){return (dispatcher_context142){f->pc,(uint64_t)f->module->base,(uint64_t)f->function,f->establisher,target,(uint64_t)c,f->handler,f->data,0,0,0};}
#ifdef ENGINE_M14
#include "cxx-eh3-dispatch.inc"
#endif
int seh_c_specific142(w8_exception_record142*record,uint64_t frame,w8_context142*context,void*dispatcher){
 (void)context;dispatcher_context142*d=dispatcher;seh_state142*state=seh_states142[tid142()&255u];if(!state)unwind_fail142("The C scope handler has no owned dispatcher.");uint32_t count;checked_unwind_read142(d->handler_data,&count,4);if(count>4096)unwind_fail142("The C exception scope quota was exceeded.");uint64_t relative=d->control_pc-d->image_base;
 for(unsigned i=d->scope_index;i<count;++i){uint32_t row[4];checked_unwind_read142(d->handler_data+4+(uint64_t)i*16,row,16);module141*m=unwind_image142(d->control_pc);if(!m||row[0]>=row[1]||row[1]>m->size||row[2]>=m->size||row[3]>=m->size)unwind_fail142("The C exception scope table is invalid.");if(relative<row[0]||relative>=row[1])continue;
  if(record->flags&2){if(row[3])continue;uint64_t target=d->target_ip-d->image_base;if((record->flags&32)&&target>=row[0]&&target<row[1])continue;uint64_t callback=d->image_base+row[2];if(sys8(W8_SYS_ACCESS,callback,1,5,0,0))unwind_fail142("The C finally callback is not executable.");d->scope_index=i+1;((void(MS*)(unsigned,uint64_t))(uintptr_t)callback)(1,frame);continue;}
  if(!row[3])continue;int filter=1;if(row[2]!=1){uint64_t callback=d->image_base+row[2];if(sys8(W8_SYS_ACCESS,callback,1,5,0,0))unwind_fail142("The C exception filter is not executable.");w8_exception_pointers142 pointers={(uint64_t)record,(uint64_t)state->original};filter=((int(MS*)(w8_exception_pointers142*,uint64_t))(uintptr_t)callback)(&pointers,frame);}
  if(filter<0)return 0;if(filter>0){state->chosen=1;state->target=d->image_base+row[3];state->frame=frame;state->function=d->function;state->selected=*(w8_context142*)(uintptr_t)d->context;return 1;}
 }return 1;
}
static unsigned exception_dispatch_mode148(w8_exception_record142*record,w8_context142*context,unsigned software){
 unsigned thread=tid142()&255u;if(thread>=16)return 0;seh_state142 state={.previous=seh_states142[thread],.original=context,.software148=software};seh_states142[thread]=&state;w8_context142 walk=*context;unsigned caller=software;
 consolidation1411 *boundary=consolidations1411[thread];
 unsigned cpp_trace=software&&record->code==0xe06d7363u&&record->count==4&&record->arguments[3]&&!boundary;
 unsigned startup_fault=!software&&record->code==0xc0000005u&&record->count==2&&record->arguments[1]<4096;
 if(cpp_trace||startup_fault){
  w8_context142 trace=walk;
  print8(cpp_trace?"C++ exception image offsets:":"Low-address access violation image offsets:");
  for(unsigned depth=0;depth<16&&trace.rip;++depth){
   uint64_t pc=trace.rip-((depth||software)?1:0);
   module141 *module=unwind_image142(pc);
   if(!module)break;
   print8(" ");print8(module->name);print8("+");number8(pc-(uintptr_t)module->base);
   unwind_frame142 frame;
   uint64_t rsp=trace.rsp;
   virtual_unwind142(&trace,pc,&frame);
   if(trace.rsp<=rsp||trace.rsp-rsp>8*1024*1024)break;
  }
  print8("\n");
 }
 for(unsigned depth=0;depth<256;++depth){consolidation_cross1411(&walk,&caller,&boundary);if(!walk.rip)break;uint64_t pc=walk.rip-(caller?1:0);if(!unwind_image142(pc))break;w8_context142 before=walk;unwind_frame142 frame;virtual_unwind142(&walk,pc,&frame);if(frame.handler&&(frame.handler_flags&1)){dispatcher_context142 d=dispatcher142(&frame,&before,0);int result=((int(MS*)(w8_exception_record142*,uint64_t,w8_context142*,dispatcher_context142*))(uintptr_t)frame.handler)(record,frame.establisher,context,&d);if(!result){seh_states142[thread]=state.previous;return 1;}if(result!=1)unwind_fail142("The exception language-handler disposition is unsupported.");if(state.chosen)break;}if(walk.rsp<=before.rsp||walk.rsp-before.rsp>8*1024*1024)unwind_fail142("The Windows virtual unwind did not advance its stack.");caller=1;}
 if(!state.chosen){seh_states142[thread]=state.previous;return 0;}walk=*context;caller=software;unsigned old_flags=record->flags;
 boundary=consolidations1411[thread];
 for(unsigned depth=0;depth<256;++depth){consolidation_cross1411(&walk,&caller,&boundary);uint64_t pc=walk.rip-(caller?1:0);w8_context142 before=walk;unwind_frame142 frame;virtual_unwind142(&walk,pc,&frame);unsigned target=frame.establisher==state.frame&&(uint64_t)frame.function==state.function;record->flags=old_flags|2|(target?32u:0u);
  if(frame.handler&&(frame.handler_flags&2)){dispatcher_context142 d=dispatcher142(&frame,&before,state.target);int result=((int(MS*)(w8_exception_record142*,uint64_t,w8_context142*,dispatcher_context142*))(uintptr_t)frame.handler)(record,frame.establisher,context,&d);if(result!=1)unwind_fail142("The unwind language-handler disposition is unsupported.");}
  if(target){
#ifdef ENGINE_M14
   if(state.cpp_info)return cpp_complete_catch(&state,record,context,&walk,boundary,old_flags,thread);
#endif
   *context=state.selected;context->rsp=state.frame;context->rip=state.target;context->rax=record->code;record->flags=old_flags;seh_states142[thread]=state.previous;consolidations1411[thread]=boundary;return 2;
  }caller=1;
 }unwind_fail142("The selected Windows unwind target was not reached.");
}

unsigned pe8_exception_dispatch(w8_exception_record142*r,w8_context142*c){return exception_dispatch_mode148(r,c,0);}
unsigned pe8_software_dispatch148(w8_exception_record142*r,w8_context142*c){return exception_dispatch_mode148(r,c,1);}

#ifdef ENGINE_M14
/* Active-exception target unwinds reuse the fault context, never ELF frames. */
NORETURN void pe8_rtl_unwind148(uint64_t target,uint64_t ip,w8_exception_record142*record,uint64_t value,w8_context142*output,uint64_t history){
 unsigned thread=tid142()&255u;if(thread>=16)unwind_fail142("The unwind thread is outside the supported profile.");
 seh_state142*state=seh_states142[thread];
 if(!state||state->unwinding148||!target||history||!output||sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)output,sizeof(*output),3,0,0))unwind_fail142("Only active-exception target unwinds without a history table are supported.");
 w8_exception_record142*owned=(w8_exception_record142*)((uint8_t*)state->original-offsetof(w8_exception_packet142,context)+offsetof(w8_exception_packet142,record));
 unsigned consolidate=0;
 uint64_t callback=0;
 if(record&&record!=owned){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)record,sizeof(*record),3,0,0)||
     record->code!=0x80000029u||!record->count||record->count>15)
   unwind_fail142("The separate target unwind record is not a valid consolidation record.");
  consolidate=1;
  callback=record->arguments[0];
  if(!callback||sys8(W8_SYS_ACCESS,callback,1,5,0,0)||!unwind_image142(callback))
   unwind_fail142("The unwind consolidation callback is not executable PE code.");
 }else record=owned;
 if(!consolidate&&(!ip||sys8(W8_SYS_ACCESS,ip,1,5,0,0)||!unwind_image142(ip)))
  unwind_fail142("The target unwind address is not executable PE code.");
 state->unwinding148=1;w8_context142 walk=*state->original;unsigned caller=state->software148,old_flags=record->flags;
 consolidation1411 *boundary=consolidations1411[thread];
 for(unsigned depth=0;depth<256;++depth){
  consolidation_cross1411(&walk,&caller,&boundary);
  uint64_t pc=walk.rip-(caller?1:0);if(!walk.rip||!unwind_image142(pc))break;
  w8_context142 before=walk;unwind_frame142 frame;virtual_unwind142(&walk,pc,&frame);unsigned at=frame.establisher==target;
  if(at&&!consolidate&&(frame.module!=unwind_image142(ip)||!frame.function||ip<(uint64_t)frame.module->base+u32(frame.function)||ip>=(uint64_t)frame.module->base+u32(frame.function+4)))unwind_fail142("The target unwind crosses an unsupported image boundary.");
  record->flags=old_flags|2u|(at?32u:0u);
  if(frame.handler&&(frame.handler_flags&2)){
   dispatcher_context142 d=dispatcher142(&frame,&before,ip);
   int result=((int(MS*)(w8_exception_record142*,uint64_t,w8_context142*,dispatcher_context142*))(uintptr_t)frame.handler)(record,frame.establisher,state->original,&d);
   if(result!=1)unwind_fail142("Collided or unsupported target-unwind disposition.");
  }
  if(at){
   before.rsp=target;before.rax=value;
   if(!consolidate)before.rip=ip;
   *output=before;
   seh_states142[thread]=state->previous;
   consolidations1411[thread]=boundary;
   if(consolidate){
    /* Keep the original stack storage alive while invoking the catch callback. */
    print8("Unwind consolidation callback RVA=");number8(callback-(uintptr_t)unwind_image142(callback)->base);
    print8(" target RVA=");number8(frame.pc-(uintptr_t)frame.module->base);print8("\n");
    consolidation1411 active={.previous=boundary,.caller=walk};
    consolidations1411[thread]=&active;
    ip=consolidation_call1411(callback,record);
    consolidations1411[thread]=boundary;
    if(!ip||sys8(W8_SYS_ACCESS,ip,1,5,0,0)||!unwind_image142(ip))
     unwind_fail142("The unwind consolidation returned an invalid continuation address.");
    print8("Unwind consolidation continuation RVA=");number8(ip-(uintptr_t)unwind_image142(ip)->base);print8("\n");
    before.rip=ip;
    *output=before;
   }
   record->flags=old_flags;*state->original=before;exception_resume148(state->original);
  }
  if(walk.rsp<=before.rsp||walk.rsp-before.rsp>8*1024*1024)unwind_fail142("The target unwind did not advance its stack.");caller=1;
 }
 unwind_fail142("The target unwind frame was not reached.");
}

#endif

#include "cxx-eh3-type.h"

#define CPP_EXCEPTION 0xe06d7363u
#define CPP_MAGIC 0x19930520u

typedef struct cpp_active_catch {
 struct cpp_active_catch *previous;
 seh_state142 *selection;
 uint64_t args[4],begin,end;
} cpp_active_catch;

static cpp_active_catch *cpp_active[16];

static uint64_t cpp_address(const cxx_eh3_table *image,uint32_t rva)
{
 uint64_t callback=(uintptr_t)image->image+rva;
 if(!cxx_eh3_span(image,rva,1,1)||sys8(W8_SYS_ACCESS,callback,1,5,0,0))
  unwind_fail142("The C++ callback is outside executable image memory.");
 return callback;
}

void MS pe8_cxx_prepare148(uint64_t object,uint64_t info,uint64_t args[4])
{
 unsigned thread=tid142()&255u;
 cpp_active_catch *active=thread<16?cpp_active[thread]:0;
 if(!object&&!info&&active){memcpy(args,active->args,sizeof(active->args));return;}
 module141 *module=unwind_image142(info);
 if(!object||!module)unwind_fail142("The C++ throw has no owned object or type descriptor.");
 args[0]=CPP_MAGIC;
 args[1]=object;
 args[2]=info;
 args[3]=(uintptr_t)module->base;
}

static void cpp_bind_object(const cxx_eh3_table *image,const cxx_eh3_type *type,
                            const cxx_eh3_catch *handler,uint64_t frame,uint64_t object)
{
 if(!handler->type||!handler->object_offset)return;
 uint64_t target=frame+(int64_t)handler->object_offset;
 uint64_t source=object;
 if(type->virtual_table>=0){
  source+=(uint32_t)type->virtual_table;
  uint64_t table=stack_word142(source);
  int32_t displacement;
  checked_unwind_read142(table+(int64_t)type->virtual_index,&displacement,4);
  source+=(int64_t)displacement;
 }
 source+=(int64_t)type->member;
 unsigned reference=(handler->adjectives&8u)!=0;
 size_t bytes=reference?8:type->size;
 if(sys8(W8_SYS_ACCESS,target,bytes,3,0,0)||
    sys8(W8_SYS_ACCESS,source,reference?1:bytes,1,0,0))
  unwind_fail142("The C++ catch object has inaccessible storage.");
 if(reference){memcpy((void *)(uintptr_t)target,&source,8);return;}
 if(type->copy){
  uint64_t callback=cpp_address(image,type->copy);
  ((void(MS*)(uint64_t,uint64_t,unsigned))(uintptr_t)callback)(target,source,1);
 }else{
  memmove((void *)(uintptr_t)target,(const void *)(uintptr_t)source,bytes);
 }
}

static cpp_active_catch *cpp_find_active(unsigned thread,uint64_t pc)
{
 for(cpp_active_catch *active=cpp_active[thread];active;active=active->previous)
  if(pc>=active->begin&&pc<active->end)return active;
 return 0;
}

int seh_cpp3_148(w8_exception_record142 *record,uint64_t frame,w8_context142 *context,
                void *opaque)
{
 (void)context;
 unsigned thread=tid142()&255u;
 seh_state142 *state=thread<16?seh_states142[thread]:0;
 if(!state)unwind_fail142("The C++ frame handler has no owned dispatcher.");
 dispatcher_context142 *dispatch=opaque;
 module141 *module=unwind_image142(dispatch->control_pc);
 if(!module||dispatch->image_base!=(uintptr_t)module->base)
  unwind_fail142("The C++ frame handler has no matching image.");
 uint32_t descriptor;
 checked_unwind_read142(dispatch->handler_data,&descriptor,4);
 cxx_eh3_table table;
 if(!cxx_eh3_open(module->base,module->size,descriptor,&table))
  unwind_fail142("The C++ EH3 function table is invalid.");
 const w8_context142 *control=(const void *)(uintptr_t)dispatch->context;
 int32_t level=cxx_eh3_state_at(&table,(uint32_t)(control->rip-dispatch->image_base));
 cpp_active_catch *active=cpp_find_active(thread,dispatch->control_pc);
 uint64_t parent=active?active->selection->cpp_parent:frame;
 if(record->flags&2u){
  int32_t stop=(record->flags&32u)&&state->cpp_info?state->cpp_stop:-1;
  while(level>stop){
   uint32_t action;
   int32_t next;
   if(!cxx_eh3_unwind_at(&table,level,&next,&action))
    unwind_fail142("The C++ EH3 cleanup state is invalid.");
   if(action){
    uint64_t callback=cpp_address(&table,action);
    ((void(MS*)(uint64_t,uint64_t,unsigned))(uintptr_t)callback)(callback,parent,0x100);
   }
   level=next;
  }
  return 1;
 }
 if(record->code!=CPP_EXCEPTION||record->count!=4||record->arguments[0]<CPP_MAGIC||
    record->arguments[0]>CPP_MAGIC+2)return 1;
 uint64_t object=record->arguments[1],info=record->arguments[2];
 module141 *source=unwind_image142(info);
 if(!source||record->arguments[3]!=(uintptr_t)source->base||!object)
  unwind_fail142("The thrown C++ type does not belong to its image.");
 cxx_eh3_table thrown_image={.image=source->base,.size=source->size};
 cxx_eh3_throw thrown;
 if(!cxx_eh3_throw_at(&thrown_image,(uint32_t)(info-record->arguments[3]),&thrown))
  unwind_fail142("The thrown C++ metadata is invalid.");
 for(uint32_t i=0;i<table.try_count;++i){
  cxx_eh3_try block;
  if(!cxx_eh3_try_at(&table,i,&block))unwind_fail142("The C++ EH3 try range is invalid.");
  if(level<block.low||level>block.high)continue;
  for(uint32_t j=0;j<block.catch_count;++j){
   cxx_eh3_catch handler;
   cxx_eh3_type type;
   if(!cxx_eh3_catch_at(&table,&block,j,&handler))unwind_fail142("The C++ catch descriptor is invalid.");
   int match=cxx_eh3_match(&thrown_image,&thrown,&table,&handler,&type);
   if(match<0)unwind_fail142("The C++ catch type cannot be decoded.");
   if(!match)continue;
   cpp_bind_object(&thrown_image,&type,&handler,parent,object);
   state->target=cpp_address(&table,handler.callback);
   state->chosen=1;
   state->frame=frame;
   state->function=dispatch->function;
   state->selected=active?active->selection->selected:*control;
   state->cpp_parent=parent;
   state->cpp_info=info;
   state->cpp_object=object;
   state->cpp_destroy=thrown.destructor?cpp_address(&thrown_image,thrown.destructor):0;
   state->cpp_stop=block.low;
   return 1;
  }
 }
 if(table.flags&4u)unwind_fail142("A C++ exception escaped a noexcept function.");
 return 1;
}

static unsigned cpp_complete_catch(seh_state142 *state,w8_exception_record142 *record,
                                     w8_context142 *context,const w8_context142 *caller,
                                     consolidation1411 *boundary,unsigned flags,unsigned thread)
{
 module141 *module=unwind_image142(state->target);
 uint8_t *function=module?unwind_function142(module,state->target):0;
 if(!function)unwind_fail142("The C++ catch funclet has no unwind entry.");
 cpp_active_catch *previous=cpp_active[thread];
 for(cpp_active_catch *active=previous;active;active=active->previous)
  if(active->selection->cpp_parent==state->cpp_parent){previous=active->previous;break;}
 cpp_active_catch active={.previous=previous,.selection=state,
  .begin=(uintptr_t)module->base+u32(function),.end=(uintptr_t)module->base+u32(function+4)};
 memcpy(active.args,record->arguments,sizeof(active.args));
 cpp_active[thread]=&active;
 record->flags=flags;
 seh_states142[thread]=state->previous;
 consolidation1411 consolidation={.previous=boundary,.caller=*caller};
 consolidations1411[thread]=&consolidation;
 uint64_t next=((uint64_t(MS*)(uint64_t,uint64_t,unsigned))(uintptr_t)state->target)
                (state->target,state->cpp_parent,0x100);
 cpp_active[thread]=previous;
 consolidations1411[thread]=boundary;
 if(sys8(W8_SYS_ACCESS,next,1,5,0,0)||unwind_image142(next)!=module)
  unwind_fail142("The C++ catch continuation is invalid.");
 if(state->cpp_destroy)
  ((void(MS*)(uint64_t))(uintptr_t)state->cpp_destroy)(state->cpp_object);
 *context=state->selected;
 context->rip=next;
 return 2;
}

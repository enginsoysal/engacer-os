/* Shared named objects with process-owned grants; one protected worker CPU. */
#ifndef W8_NAMED_OWNER
#define W8_NAMED_OWNER (input8.user_root)
#endif
#define SYNC_BASE142 META_BASE142(SPACES142)
#define SYNC_OBJECTS142 128u
/* One kernel entry PT covers the trap stack, lazy process slabs and sync pool. */
_Static_assert(META_BASE142(0)>=TRAP8+16384,"metadata overlaps trap stack");
_Static_assert((SYNC_BASE142+SYNC_OBJECTS142*512-1)>>21 == (KERNEL_STACK>>21),
               "Windows slabs would wrap the entry page table");
#define SYNC_SEPARATOR142 0x5cu
#define SYNC_TAG142 UINT64_C(0x20000000)
/* Win32 reserves the bottom two bits for caller-defined handle flags. */
enum { SYNC_SLOT_SHIFT142=2, SYNC_GENERATION_SHIFT142=8, SYNC_GENERATION_MAX142=0x1fffff };
#define SYNC_INHERIT1411 0x80000000u
typedef struct {uint32_t kind,manual;int32_t count,maximum;uint32_t refs,active,period,creator;uint64_t due;char owner[256];uint16_t name[96];uint64_t mutex_thread;uint32_t mutex_process,mutex_depth,abandoned,deferred_timer;} sync_object142;
_Static_assert(sizeof(sync_object142)==512,"Eight lazy synchronization records per page");
static uint8_t sync_used142[SYNC_OBJECTS142];static uint64_t sync_pages142[16];static unsigned sync_generation142;
static sync_object142*sync_object_at142(unsigned i){return (void*)(uintptr_t)(SYNC_BASE142+(uint64_t)i*512);}
static unsigned ensure_sync_page142(unsigned i){unsigned page=i/8;if(sync_pages142[page])return 0;uint64_t va=SYNC_BASE142+(uint64_t)page*4096,*pt=(void*)(uintptr_t)kernel_entry_pt();if(pt[(va>>12)&511])return 1;uint64_t physical=page_alloc();if(!physical)return 1;sync_pages142[page]=physical;pt[(va>>12)&511]=physical|3|NX;__asm__ volatile("invlpg (%0)"::"r"(va):"memory");++sync_resident142;group_peak142();return 0;}
static void free_sync_page142(unsigned i){unsigned page=i/8;for(unsigned n=page*8;n<page*8+8;++n)if(sync_used142[n])return;uint64_t physical=sync_pages142[page];if(!physical)return;uint64_t va=SYNC_BASE142+(uint64_t)page*4096,*pt=(void*)(uintptr_t)kernel_entry_pt();pt[(va>>12)&511]=0;__asm__ volatile("invlpg (%0)"::"r"(va):"memory");sync_pages142[page]=0;--sync_resident142;page_free(physical);}
static int sync_slot142(uint64_t h){unsigned slot=(h>>SYNC_SLOT_SHIFT142)&63;if((h&W8_HANDLE_TAG_MASK)!=SYNC_TAG142)return -1;sync_cap142*c=spaces142[active_space142]->sync_handles+slot;return c->live&&c->generation==((h&UINT64_C(0x1fffffff))>>SYNC_GENERATION_SHIFT142)&&c->object<SYNC_OBJECTS142&&sync_used142[c->object]?(int)slot:-1;}
static uint64_t sync_reference142(unsigned object,unsigned access){if(sync_generation142>=SYNC_GENERATION_MAX142)return 0;unsigned slot=0;while(slot<64&&spaces142[active_space142]->sync_handles[slot].live)++slot;if(slot==64)return 0;sync_cap142*c=spaces142[active_space142]->sync_handles+slot;*c=(sync_cap142){1,++sync_generation142,object,access};++sync_object_at142(object)->refs;return SYNC_TAG142|((uint64_t)c->generation<<SYNC_GENERATION_SHIFT142)|(slot<<SYNC_SLOT_SHIFT142);}
static void drop_sync_reference142(sync_cap142*c){unsigned object=c->object;c->live=0;if(!sync_used142[object])return;sync_object142*o=sync_object_at142(object);if(!--o->refs){memset(o,0,sizeof(*o));sync_used142[object]=0;free_sync_page142(object);}}
static void release_sync_grants142(void){for(unsigned i=0;i<64;++i)if(spaces142[active_space142]->sync_handles[i].live)drop_sync_reference142(spaces142[active_space142]->sync_handles+i);}
#ifdef ENGINE_M14
static void sync_inherit1411(unsigned caller,unsigned target){
 const private_space142 *parent=spaces142[caller];
 private_space142 *child=spaces142[target];
 if(!parent->named_owner1410[0]||!equal8(parent->named_owner1410,child->named_owner1410))return;
 for(unsigned i=0;i<64;++i){
  const sync_cap142 *cap=parent->sync_handles+i;
  if(!cap->live||!(cap->access&SYNC_INHERIT1411))continue;
  child->sync_handles[i]=*cap;
  ++sync_object_at142(cap->object)->refs;
 }
}
#endif
static unsigned sync_name142(uint16_t*name){unsigned count=0;while(count<96&&name[count])++count;if(count==96)return 206;unsigned local=0,global=0;static const uint16_t local_name[]={'L','o','c','a','l',SYNC_SEPARATOR142,0},global_name[]={'G','l','o','b','a','l',SYNC_SEPARATOR142,0};if(count>=6&&!memcmp(name,local_name,12))local=6;if(count>=7&&!memcmp(name,global_name,14))global=7;if((local||global)&&count==(local?local:global))return 87;for(unsigned i=local?local:global;i<count;++i)if(name[i]==SYNC_SEPARATOR142)return 87;if(local){memmove(name,name+local,(count-local+1)*2);count-=local;}memset(name+count,0,(96-count)*2);return 0;}
static void mutex_reap_owner1411(sync_object142 *object){
 if(!object->mutex_depth)return;
 unsigned slot=(unsigned)(object->mutex_thread&255);
 for(unsigned index=0;index<SPACES142;++index){
  private_space142 *space=spaces142[index];
  if(!space||space->input.process_id!=object->mutex_process||!process_objects142[space->object].live)continue;
  if(slot<THREADS142){
   const thread142 *thread=space->threads+slot;
   uint64_t token=UINT64_C(0x40000000)|((uint64_t)thread->generation<<8)|slot;
   if(thread->state&&thread->state!=T142_EXITED&&object->mutex_thread==token)return;
  }
  break;
 }
 object->mutex_depth=0;
 object->abandoned=1;
}
static void mutex_acquire1411(sync_object142 *object,uint64_t thread){
 object->mutex_thread=thread;
 object->mutex_process=input8.process_id;
 ++object->mutex_depth;
 object->abandoned=0;
}
static int64_t create_sync_core36(w8_sync_request142 r,w8_sync_result142 *out,uint64_t open_only,uint64_t inherit,uint64_t explicit_access){
 w8_sync_result142 result={0};if(open_only>1)return -87;unsigned error=sync_name142(r.name);if(error)return -(int64_t)error;if(r.kind<1||r.kind>5||r.manual>1||(r.access&~0x1f0003u))return -87;
 if(r.kind==5&&(r.name[0]||open_only||!r.manual))return -87;
 if(explicit_access>1||(explicit_access&&(open_only||(r.kind!=2&&r.kind!=3&&r.kind!=4))))return -87;
 if(inherit>1||(inherit&&(open_only||(r.kind!=1&&r.kind!=3&&r.kind!=4))))return -87;
 if(open_only&&!r.name[0])return -87;if(!open_only&&((r.kind==2&&(r.manual||r.count<0||r.maximum<=0||r.count>r.maximum))||(r.kind!=2&&(r.count<0||r.count>1||r.maximum!=1))))return -87;

#ifdef ENGINE_M14
 if(mapping_name_taken146(r.name))return -6;
#endif
 unsigned object=SYNC_OBJECTS142,created=0,own=0;for(unsigned i=0;i<SYNC_OBJECTS142;++i)if(sync_used142[i]){sync_object142*o=sync_object_at142(i);if(o->creator==input8.process_id)++own;if(r.name[0]&&equal8(o->owner,W8_NAMED_OWNER)&&!memcmp(o->name,r.name,192)){if(o->kind!=r.kind)return -6;object=i;result.existed=1;break;}}
 if(object==SYNC_OBJECTS142){if(open_only)return -2;if(own>=(r.kind==1&&!r.name[0]?64u:32u))return -8;for(unsigned i=0;i<SYNC_OBJECTS142;++i)if(!sync_used142[i]){object=i;break;}if(object==SYNC_OBJECTS142||ensure_sync_page142(object))return -8;sync_object142*o=sync_object_at142(object);memset(o,0,sizeof(*o));o->kind=r.kind;o->manual=r.manual;o->count=r.count;if(r.kind==4&&r.count)mutex_acquire1411(o,thread_token142(current142));o->maximum=r.maximum;o->creator=input8.process_id;copy8(o->owner,W8_NAMED_OWNER,256);memcpy(o->name,r.name,192);sync_used142[object]=1;created=1;}
 result.handle=sync_reference142(object,((open_only||explicit_access)?r.access:0x1f0003)|(inherit?SYNC_INHERIT1411:0));if(!result.handle){if(created){memset(sync_object_at142(object),0,sizeof(sync_object142));sync_used142[object]=0;free_sync_page142(object);}return -8;}*out=result;return 0;
}
static int64_t create_sync142(uint64_t request,uint64_t output,uint64_t open_only,uint64_t inherit,uint64_t explicit_access){
 w8_sync_request142 r;w8_sync_result142 result={0};
 if(user8(request,&r,sizeof(r),0)||user8(output,&result,sizeof(result),1))return -87;
 int64_t error=create_sync_core36(r,&result,open_only,inherit,explicit_access);
 if(error)return error;
 return user8(output,&result,sizeof(result),1)?-87:0;
}
static void update_sync_timer142(sync_object142*o,uint64_t now){if(o->kind!=3||!o->active||now<o->due)return;o->count=1;if(o->period){uint64_t steps=(now-o->due)/o->period+1;if(steps>(UINT64_MAX-o->due)/o->period)o->active=0;else o->due+=steps*o->period;}else o->active=0;}
static unsigned memory_notification_signaled1411(const sync_object142 *object){
 uint64_t total=pages_stats().total_pages,current=pages_stats().current_pages;
 uint64_t free=total>current?total-current:0;
 /* Keep a middle band in which neither signal is active. */
 return object->count?free>total/4:free<=total/10;
}
/* Returns -1 while unsatisfied, other negative values encode API errors. */
static int64_t evaluate_wait142(thread142*t,unsigned consume){
#ifdef ENGINE_M14
 /* Internal wait kind 16 watches the first idle transition of a process.
    It cannot consume a sync object or be combined with a multiwait. */
 if(t->wait_all==16){
  int i=process_handle_slot142(t->wait_handles[0]);
  if(i<0)return -6;
  process_handle142 *h=spaces142[active_space142]->handles+i;
  if(h->kind!=1)return -6;
  if(!(h->access&0x100000u))return -5;
  process_object142 *o=process_objects142+h->object;
  if(o->input_idle36)return 0;
  if(!o->live||o->slot>=SPACES142||!spaces142[o->slot])return -6;
  for(unsigned j=0;j<THREADS142;j++)if(ui_queues144[o->slot][j])return -1;
  return 0; /* A process without a GUI queue has no pending GUI initialization. */
 }
 unsigned messages=(t->wait_all&2)!=0;
 unsigned message_ready=messages&&ui_message_ready148((unsigned)(t-threads142),
                                      t->message_wait_mask,t->wait_all&4);
#else
 unsigned messages=0,message_ready=0;
#endif
 unsigned ready=0,first=UINT32_MAX;uint64_t waiting=thread_token142((unsigned)(t-threads142));sync_object142*objects[32]={0};uint64_t now=m3_clock_ticks()*10;
 for(unsigned i=0;i<t->wait_count;++i){uint64_t h=t->wait_handles[i];int signaled=0;
  if((h&W8_HANDLE_TAG_MASK)==SYNC_TAG142){int slot=sync_slot142(h);if(slot<0)return -6;sync_cap142*cap=spaces142[active_space142]->sync_handles+slot;if(!(cap->access&0x100000))return -5;sync_object142*o=sync_object_at142(cap->object);objects[i]=o;for(unsigned j=0;j<i;++j)if(objects[j]==o)return -87;if(o->kind==4){
    mutex_reap_owner1411(o);
    signaled=!o->mutex_depth||(o->mutex_process==input8.process_id&&o->mutex_thread==waiting);
    if(signaled&&o->mutex_depth==UINT32_MAX)return -8;
   }else if(o->kind==5)signaled=memory_notification_signaled1411(o);
   else{update_sync_timer142(o,now);signaled=o->count>0;}}
#ifdef ENGINE_M14
  else if(spaces142[active_space142]->compat_x86&&(h>>28)==8){
   uint32_t event=spaces142[active_space142]->events24[h&31];
   if((event&0x8fffffffu)!=h)return -6;
   signaled=(event&0x20000000u)!=0;
  }
#endif
  /* Distinguish translated process handles from both i386 anonymous
   * events (0x8...) and native sync objects (0x2...) through consumption. */
  else if((h&W8_HANDLE_TAG_MASK)==(spaces142[active_space142]->compat_x86?(W8_WAIT_PROCESS32|W8_PROCESS_TAG):W8_PROCESS_TAG)){
   uint64_t process=h&~W8_WAIT_PROCESS32;
   int64_t status=process_status142(process,0,0);
   if(status<0)return status==-5?-5:-6;
   signaled=status==0;
  }
  else if(h==UINT64_MAX)signaled=0;
  else if(h==UINT64_MAX-1||(h&UINT64_C(0xffffffffc0000000))==UINT64_C(0x40000000)||(h&UINT64_C(0xffff000000000000))==W8_THREAD_DUP_TAG1411){int slot=h==UINT64_MAX-1?(int)(t-threads142):thread_access_slot36(h,0x100000);if(slot<0)return slot==-5?-5:-6;signaled=threads142[slot].state==T142_EXITED;}
  else return -6;
  if(signaled){++ready;if(first==UINT32_MAX)first=i;}
 }
 unsigned all=t->wait_all&1;
 if(message_ready&&first==UINT32_MAX)first=t->wait_count;
 if((all&&ready+message_ready==t->wait_count+messages)||(!all&&first!=UINT32_MAX)){
  unsigned abandoned=UINT32_MAX;
  for(unsigned i=0;i<t->wait_count;++i){
#ifdef ENGINE_M14
   /* Do not consume an auto-reset event until every handle has been
    * validated and the all/any condition has been satisfied. */
   uint64_t token=t->wait_handles[i];
   if(consume&&spaces142[active_space142]->compat_x86&&(token>>28)==8&&(all||i==first)){
    unsigned *event=&spaces142[active_space142]->events24[token&31];
    if(!(*event&0x10000000u))*event&=~0x20000000u;
   }
#endif
   sync_object142 *object=objects[i];
   if(!object||(!all&&i!=first))continue;
   if(object->kind==4){
    if(object->abandoned&&abandoned==UINT32_MAX)abandoned=i;
    if(consume)mutex_acquire1411(object,waiting);
   }else if(consume&&(object->kind==2||!object->manual))--object->count;
  }
  return abandoned!=UINT32_MAX?128+abandoned:all?0:first;
 }
 return -1;
}
static void refresh_sync_waits142(void){unsigned saved=active_space142;uint64_t now=m3_clock_ticks()*10;for(unsigned p=0;p<SPACES142;++p)if(spaces142[p]){active_space142=p;for(unsigned i=0;i<THREADS142;++i){thread142*t=threads142+i;if(t->state!=T142_OBJECT)continue;int64_t result=evaluate_wait142(t,1);if(result==-1&&t->deadline!=UINT64_MAX&&now>=t->deadline)result=258;if(result!=-1){
#ifdef ENGINE_M14
  /* A successful object wait gets one scheduling turn of temporary priority. */
  if(spaces142[p]->compat_x86&&result<0){
   spaces142[p]->compat_error[i]=(unsigned)-result;
   result=UINT32_MAX;
  }
  t->wake_boost=result>=0&&result<64&&!spaces142[p]->disable_priority_boost;
#endif
  t->state=T142_READY;t->frame.rax=(uint64_t)result;}}}active_space142=saved;}
static unsigned sync_deadline_needed142(void){unsigned saved=active_space142,needed=0;for(unsigned p=0;p<SPACES142&&!needed;++p)if(spaces142[p]){active_space142=p;for(unsigned i=0;i<THREADS142&&!needed;++i){thread142*t=threads142+i;if(t->state!=T142_OBJECT)continue;if(t->deadline!=UINT64_MAX){needed=1;break;}
#ifdef ENGINE_M14
 if((t->wait_all&2)&&ui_message_timer_deadline148(i,t->message_wait_mask)!=UINT64_MAX){needed=1;break;}
#endif
 for(unsigned n=0;n<t->wait_count;++n){int slot=sync_slot142(t->wait_handles[n]);if(slot>=0){sync_object142*o=sync_object_at142(spaces142[p]->sync_handles[slot].object);if((o->kind==3&&o->active&&!o->deferred_timer)||o->kind==5){needed=1;break;}}}}}active_space142=saved;return needed;}
static int64_t finish_wait142(trap_frame *frame,thread142 *thread,unsigned timeout){
 if(thread->alertable&&user_apc_ready1413(thread)){thread->alertable=0;return 192;}
 int64_t result=evaluate_wait142(thread,1);
 if(result!=-1)return result;
 if(!timeout)return 258;
#ifdef ENGINE_M14
 if((thread->wait_all&2)&&(thread->message_wait_mask&7)){
  wui_queue144 *q=ui_queue144(active_space142,current142,0);
  if(q&&!q->count&&!q->quit)process_objects142[spaces142[active_space142]->object].input_idle36=1;
 }
#endif
 thread->state=T142_OBJECT;
 thread->deadline=timeout==UINT32_MAX?UINT64_MAX:m3_clock_ticks()*10+timeout;
 context8=*frame;context8.rax=0;w8_active=0;w8_escape();
}
static int64_t wait_objects142(trap_frame*f,uint64_t address){
 w8_wait_request142 r;if(user8(address,&r,sizeof(r),0))return -87;
#ifdef ENGINE_M14
 /* Registration needs a non-consuming validation. A zero-time wait
  * would consume auto-reset events before a worker can observe them. */
 if(r.all==32){
  if(r.count!=1||r.pad||r.timeout)return -87;
  uint64_t h=r.handles[0];
  int slot=sync_slot142(h);
  if(slot>=0){
   sync_cap142 *cap=spaces142[active_space142]->sync_handles+slot;
   if(!(cap->access&0x100000))return -5;
   return sync_object_at142(cap->object)->kind==4?-50:0;
  }
  if(thread_slot142(h)>=0)return 0;
  if(process_handle_slot142(h)>=0){
   int64_t status=process_status142(h,0,0);
   return status<0?status:0;
  }
  return -6;
 }
 if(r.all==16){
  if(r.count!=1||r.pad)return -87;
 }else if(r.all&2){
  if(r.count>31||r.all>15||(r.pad&~0x1dffu))return -87;
  if(!ui_queue144(active_space142,current142,1))return -8;
  threads142[current142].message_wait_mask=r.pad;
 }else
#endif
 if(!r.count||r.count>32||r.all>1||r.pad>1)return -87;
 for(unsigned i=0;i<r.count;++i)for(unsigned j=0;j<i;++j)if(r.handles[i]==r.handles[j])return -87;
 thread142*t=threads142+current142;t->alertable=(r.all&2)?!!(r.all&8):r.pad;t->wait_count=r.count;t->wait_all=r.all;memcpy(t->wait_handles,r.handles,r.count*8);
 return finish_wait142(f,t,r.timeout);
}
static int64_t operate_sync142(uint64_t h,uint64_t operation,uint64_t value,uint64_t argument){
 int slot=sync_slot142(h);if(slot<0)return -6;sync_cap142*cap=spaces142[active_space142]->sync_handles+slot;sync_object142*o=sync_object_at142(cap->object);
 if(operation==7){
  if(o->kind!=5||!value||argument)return -87;
  unsigned signaled=memory_notification_signaled1411(o);
  return user8(value,&signaled,sizeof(signaled),1)?-998:0;
 }
 if(operation==6){
  if(o->kind!=4)return -6;
  if(!o->mutex_depth||o->mutex_process!=input8.process_id||
     o->mutex_thread!=thread_token142(current142))return -288;
  --o->mutex_depth;
  if(!o->mutex_depth)refresh_sync_waits142();
  return o->mutex_depth;
 }
 if(!(cap->access&2))return -5;
#ifdef ENGINE_M14
 if(operation==W8_SYNC_TIMER_REPLACE1413||operation==W8_SYNC_TIMER_CANCEL1413||
    operation==W8_SYNC_TIMER_REPLACE_DEFERRED1413){
  if(o->kind!=3)return -6;
  if(argument||(operation==W8_SYNC_TIMER_CANCEL1413&&value))return -87;
  update_sync_timer142(o,m3_clock_ticks()*10);
  unsigned previous=o->active;
  if(operation!=W8_SYNC_TIMER_CANCEL1413){
   o->deferred_timer=operation==W8_SYNC_TIMER_REPLACE_DEFERRED1413;
   o->due=value;
   o->period=0;
   o->count=0;
   o->active=1;
  }else o->active=0;
  refresh_sync_waits142();
  return previous;
 }
#endif
 if(operation==1||operation==2){
  if(o->kind!=1)return -6;
  int32_t previous=o->count;
  /* The DPC-safe event signal path has no caller output pointer. Reserve
     argument 1 for that path so it can still return KeSetEvent's prior
     signal state without probing or writing a pageable user address. */
  if(argument==1&&value)return -87;
  if(value&&user8(value,&previous,sizeof(previous),1))return -998;
  o->count=operation==1;
  if(argument==1)return previous;
 }
 else if(operation==3){if(o->kind!=2)return -6;if(!value||value>INT32_MAX)return -87;if(value>(uint64_t)(o->maximum-o->count))return -298;int previous=o->count;if(argument&&user8(argument,&previous,4,1))return -87;o->count+=(int)value;}
 else if(operation==4){if(o->kind!=3)return -6;if(argument>INT32_MAX)return -87;o->deferred_timer=0;o->due=value;o->period=(unsigned)argument;o->count=0;o->active=1;}
 else if(operation==5){if(o->kind!=3)return -6;o->active=0;}
 else return -87;refresh_sync_waits142();return 0;
}
static int64_t close_sync142(uint64_t h){int slot=sync_slot142(h);if(slot<0)return -6;drop_sync_reference142(spaces142[active_space142]->sync_handles+slot);refresh_sync_waits142();return 0;}

#ifdef ENGINE_M14
static int64_t signal_and_wait1411(trap_frame *frame,uint64_t signal,uint64_t wait,unsigned timeout,unsigned alertable){
 int slot=sync_slot142(signal);
 if(slot<0)return -6;
 sync_cap142 *cap=spaces142[active_space142]->sync_handles+slot;
 unsigned kind=sync_object_at142(cap->object)->kind;
 unsigned operation=kind==1?1:kind==2?3:kind==4?6:0;
 if(!operation)return -6;
 thread142 *thread=threads142+current142;
 thread->alertable=alertable;thread->wait_count=1;thread->wait_all=0;thread->wait_handles[0]=wait;
 int64_t status=evaluate_wait142(thread,0);
 if(status<-1)return status;
 status=operate_sync142(signal,operation,kind==2,0);
 if(status<0)return status;
 return finish_wait142(frame,thread,timeout);
}
#endif

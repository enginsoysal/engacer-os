/* Unnamed events and dynamic TLS belong to the current address space.
 * Event handles carry a non-recycled generation. Low five bits select
 * the slot, two internal bits encode manual reset and signalled state. */
static unsigned wake24(uint32_t handle,unsigned all){
 uint64_t now=m3_clock_ticks()*10;
 unsigned delivered=0;
 for(unsigned i=0;i<THREADS142;++i){
  thread142 *t=threads142+i;
  if(t->state!=T24_WAIT||t->address!=handle)continue;
  t->state=T142_READY;
  if(t->deadline!=UINT64_MAX&&now>=t->deadline){t->frame.rax=258;continue;}
  t->frame.rax=0;
  ++delivered;
  if(!all)break;
 }
 return delivered;
}
static uint32_t create24(const uint32_t *a){
 if(a[0]||a[1]>PE32_STACK_BYTES1410||a[4])return pe32_error1410(50,0);
 if(!pe32_executable1410(a[2])||(a[5]&&!user_access142(a[5],4,2)))return pe32_error1410(998,0);
 unsigned slot=1;
 while(slot<THREADS142&&threads142[slot].state)++slot;
 if(slot==THREADS142||generation142>=0x3fffffu)return pe32_error1410(8,0);
 uint32_t low=0x58000000u+slot*0x20000u,top=low+PE32_STACK_BYTES1410;
 if(map8(low,PE32_STACK_BYTES1410+8192,3))return pe32_error1410(8,0);
 thread142 *t=threads142+slot;
 memset(t,0,sizeof(*t));
 t->generation=++generation142;
 uint32_t tid=(uint32_t)thread_token142(slot);
 uint32_t teb[13]={UINT32_MAX,top,low,0,0,0,top,0,input8.process_id,tid,0,0,PE32_PEB36};
 uint32_t args[2]={PE32_THREAD_RETURN24,a[3]};
 t->low=t->committed_stack_low=low;t->teb=t->top=top;
 if(user8(top,teb,sizeof(teb),1)||user8(top-20,args,8,1)||(a[5]&&user8(a[5],&tid,4,1))){
  t->state=T142_EXITED;t->closed=1;
  return pe32_error1410(998,0);
 }
 spaces142[active_space142]->compat_error[slot]=0;
 spaces142[active_space142]->compat_exception[slot]=0;
 memset(spaces142[active_space142]->compat_signals36[slot],0,3*sizeof(uint32_t));
 t->frame.cs=0x3b;t->frame.ss=0x23;t->frame.rflags=0x202;
 t->frame.rip=a[2];t->frame.rsp=top-20;
 *(uint16_t*)t->fx=0x27f;*(uint32_t*)(t->fx+24)=0x1f80;
 t->created_time=now8();t->state=T142_READY;
 return tid;
}
static uint32_t pe32_thread24(trap_frame *frame,unsigned api,const uint32_t *a){
 private_space142 *space=spaces142[active_space142];
 thread142 *self=threads142+current142;
 uint32_t h=a[0];
 if(api==X86_THREAD24)return create24(a);
 if(api==X86_TID24)return (uint32_t)thread_token142(current142);
 if(api==X86_EXIT_THREAD24){
  ui_thread_release144(active_space142,current142);
  self->state=T142_EXITED;self->exit_time=now8();self->code=h;
  if(!current142){
   process_object142 *o=process_objects142+space->object;
   o->primary_done=1;o->primary_code=h;wake_process_waiters142();
  }
  uint32_t tid=(uint32_t)thread_token142(current142);
  wake24(tid,1);
  unsigned live=0;
  for(unsigned i=0;i<THREADS142;++i)
   if(threads142[i].state&&threads142[i].state!=T142_EXITED)++live;
  serial_text("PE32_THREAD_EXIT tid=");serial_hex(tid);serial_text(" code=");serial_hex(h);
  serial_text(" live=");serial_hex(live);serial_text("\n");
  if(!live){finish8(h);return 0;}
  context8=*frame;w8_active=0;w8_escape();return 0;
 }
 if(api==X86_TLS_ALLOC24){
  for(unsigned i=0;i<64;++i){
   if(space->tls24&(UINT64_C(1)<<i))continue;
   uint32_t zero=0;
   for(unsigned j=0;j<THREADS142;++j){
    thread142 *t=threads142+j;
    if(t->state&&t->state!=T142_EXITED&&user8(t->teb+0x100+i*4,&zero,4,1))
     return pe32_error1410(998,UINT32_MAX);
   }
   space->tls24|=UINT64_C(1)<<i;
   return i;
  }
  return pe32_error1410(8,UINT32_MAX);
 }
 if(api==X86_TLS_GET24||api==X86_TLS_SET24||api==X86_TLS_FREE24){
  if(h>=64||!(space->tls24&(UINT64_C(1)<<h)))return pe32_error1410(87,0);
  if(api==X86_TLS_FREE24){space->tls24&=~(UINT64_C(1)<<h);return 1;}
  uint32_t value=a[1];
  if(user8(self->teb+0x100+h*4,&value,4,api==X86_TLS_SET24))return pe32_error1410(998,0);
  return api==X86_TLS_SET24?1:pe32_error1410(0,value);
 }
 if(api==X86_EVENT24){
  if(h||a[3])return pe32_error1410(50,0);
  for(unsigned i=0;i<32&&space->event_generation24<0x1fffff;++i){
   if(space->events24[i])continue;
   uint32_t handle=0x80000000u|(++space->event_generation24<<5)|i;
   space->events24[i]=handle|(a[1]?0x10000000u:0)|(a[2]?0x20000000u:0);
   return handle;
  }
  return pe32_error1410(8,0);
 }
 int slot=thread_slot142(h);
 unsigned *event=space->events24+(h&31);
 unsigned valid=(h>>28)==8&&(*event&0x8fffffffu)==h;
 if(api==X86_CLOSE_HANDLE1410){
  if(slot>0)threads142[slot].closed=1;
  else if(valid)*event=0;
  else return pe32_error1410(6,0);
  return 1;
 }
 if(api==X86_STATUS24){
  if(slot<0)return pe32_error1410(6,0);
  if(!user_access142(a[1],4,2))return pe32_error1410(998,0);
  uint32_t status=threads142[slot].state==T142_EXITED?threads142[slot].code:259;
  return user8(a[1],&status,4,1)?pe32_error1410(998,0):1;
 }
 unsigned manual=(*event&0x10000000u)!=0;
 if(api==X86_SET24||api==X86_RESET24){
  if(!valid)return pe32_error1410(6,0);
  if(api==X86_RESET24)*event&=~0x20000000u;
  else if(!wake24(h,manual)||manual)*event|=0x20000000u;
  return 1;
 }
 if(api!=X86_WAIT24)return pe32_error1410(50,0);
 if(!valid&&slot<0)return pe32_error1410(6,UINT32_MAX);
 if(slot>=0&&threads142[slot].state==T142_EXITED)return 0;
 if(valid&&(*event&0x20000000u)){
  if(!manual)*event&=~0x20000000u;
  return 0;
 }
 if(!a[1])return 258;
 self->state=T24_WAIT;self->address=h;
 self->deadline=a[1]==UINT32_MAX?UINT64_MAX:m3_clock_ticks()*10+a[1];
 context8=*frame;w8_active=0;w8_escape();return 0;
}

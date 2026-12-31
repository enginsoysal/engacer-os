/* Classic ETW. Each enabled provider receives a process-local handle to
 * the native diagnostic sink. No application data goes to stdout. */
typedef unsigned (MS *control36)(unsigned,void*,unsigned*,void*);
typedef struct {unsigned size,provider;uint64_t history,stamp;uint8_t guid[16];unsigned client,flags;} node36;
typedef struct {const void *guid;uint64_t handle;} trace_class36;
typedef struct {uint64_t ptr;unsigned bytes,type;} field36;
typedef struct provider36 {
 struct provider36 *next;
 uint64_t registration,session;
 node36 node;
 unsigned enabling;
 uint8_t classes[][16];
} provider36;
_Static_assert(sizeof(node36)==48&&sizeof(field36)==16,"classic tracing ABI");
static lock142 trace_lock36;
static provider36 *providers36;
static uint64_t trace_generation36;
static provider36 *trace_session36(uint64_t session){
 if(session)for(provider36*p=providers36;p;p=p->next)if(p->session==session)return p;
 return 0;
}
static unsigned MS f_RegisterTraceGuidsW(control36 callback,void*context,const void*guid,
                                         unsigned count,trace_class36*classes,const void*path,
                                         const void*resource,uint64_t*registration){
 if(!registration||sys8(W8_SYS_ACCESS,(uintptr_t)registration,8,2,0,0))return 87;
 *registration=0;
 if(path||resource)return 50;
 if(!callback||!guid||sys8(W8_SYS_ACCESS,(uintptr_t)callback,1,4,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)guid,16,1,0,0))return 87;
 if(count&&(!classes||sys8(W8_SYS_ACCESS,(uintptr_t)classes,(uint64_t)count*16,3,0,0)))return 87;
 provider36*p=alloc8(sizeof(*p)+(uint64_t)count*16);
 if(!p)return 8;
 memset(p,0,sizeof(*p));memcpy(p->node.guid,guid,16);
 for(unsigned i=0;i<count;i++){
  const void*id=classes[i].guid;
  if(!id||sys8(W8_SYS_ACCESS,(uintptr_t)id,16,1,0,0)){free8(p);return 87;}
  memcpy(p->classes[i],id,16);
 }
 unsigned enabled=sys8(W8_SYS_OUTPUT,0,0,5,0,0)==1;
 lock_enter142(&trace_lock36);
 if(trace_generation36>=UINT64_C(0xffffffffffff)-count-1){
  lock_leave142(&trace_lock36);free8(p);return 8;
 }
 uint64_t id=++trace_generation36;
 p->registration=UINT64_C(0x4352000000000000)|id;
 if(enabled)p->session=UINT64_C(0x4353000000000000)|id;
 p->node.size=sizeof(node36);p->node.history=p->session;p->node.flags=0x20000;
 for(unsigned i=0;i<count;i++)classes[i].handle=UINT64_C(0x434c000000000000)|++trace_generation36;
 *registration=p->registration;p->enabling=enabled;p->next=providers36;providers36=p;
 lock_leave142(&trace_lock36);
 if(enabled){
  node36 node=p->node;unsigned size=sizeof(node);
  unsigned error=callback(4,context,&size,&node);
  lock_enter142(&trace_lock36);
  p->enabling=0;
  if(error){
   provider36**link=&providers36;while(*link!=p)link=&(*link)->next;
   *link=p->next;
  }
  lock_leave142(&trace_lock36);
  if(error){
   *registration=0;for(unsigned i=0;i<count;i++)classes[i].handle=0;
   free8(p);return error;
  }
 }
 return 0;
}
static unsigned MS f_RegisterTraceGuidsA(control36 cb,void*ctx,const void*guid,unsigned count,
 trace_class36*classes,const void*path,const void*resource,uint64_t*out){
 return f_RegisterTraceGuidsW(cb,ctx,guid,count,classes,path,resource,out);
}
static unsigned MS f_UnregisterTraceGuids(uint64_t registration){
 lock_enter142(&trace_lock36);
 provider36**link=&providers36;
 while(*link&&(*link)->registration!=registration)link=&(*link)->next;
 provider36*p=*link;
 if(!p||p->enabling){lock_leave142(&trace_lock36);return p?170:6;}
 *link=p->next;lock_leave142(&trace_lock36);free8(p);return 0;
}
static uint64_t MS f_GetTraceLoggerHandle(const node36*node){
 if(!node||sys8(W8_SYS_ACCESS,(uintptr_t)node,sizeof(*node),1,0,0)||node->size<sizeof(*node)){
  last8(87);return UINT64_MAX;
 }
 uint64_t session=node->history;
 lock_enter142(&trace_lock36);
 provider36*p=trace_session36(session);
 unsigned valid=p&&!memcmp(p->node.guid,node->guid,16);
 lock_leave142(&trace_lock36);
 if(!valid){last8(6);return UINT64_MAX;}return session;
}
static unsigned MS f_TraceEvent(uint64_t session,const void*event){
 lock_enter142(&trace_lock36);
 unsigned active=trace_session36(session)!=0;
 lock_leave142(&trace_lock36);
 if(!active)return 6;
 if(!event||sys8(W8_SYS_ACCESS,(uintptr_t)event,48,1,0,0))return 87;
 uint8_t header[48];memcpy(header,event,48);
 uint16_t size;unsigned flags;memcpy(&size,header,2);memcpy(&flags,header+44,4);
 if(size<48||sys8(W8_SYS_ACCESS,(uintptr_t)event,size,1,0,0))return 87;
 if(!(flags&0x20000))return 186;
 if(flags&0x80000){
  uintptr_t addr;memcpy(&addr,header+24,8);
  if(sys8(W8_SYS_ACCESS,addr,16,1,0,0))return 87;
  memcpy(header+24,(void*)addr,16);flags&=~0x80000u;
 }
 unsigned total=size;
 field36 fields[16];unsigned count=0;
 if(flags&0x100000){
  if((size-48)%16||(size-48)/16>16)return 87;
  count=(size-48)/16;total=48;
  memcpy(fields,(const uint8_t*)event+48,count*16);
  for(unsigned i=0;i<count;i++){
   unsigned bytes=fields[i].bytes;
   if(bytes>65535-total)return 234;
   if(bytes&&sys8(W8_SYS_ACCESS,fields[i].ptr,bytes,1,0,0))return 87;
   total+=bytes;
  }
  flags&=~0x100000u;
 }
 uint8_t*data=alloc8(total);if(!data)return 8;
 uint16_t length=(uint16_t)total;
 memcpy(header,&length,2);memcpy(header+44,&flags,4);memcpy(data,header,48);
 if(count){
  unsigned at=48;
  for(unsigned i=0;i<count;i++)if(fields[i].bytes){
   memcpy(data+at,(void*)(uintptr_t)fields[i].ptr,fields[i].bytes);at+=fields[i].bytes;
  }
 }else if(total>48)memcpy(data+48,(const uint8_t*)event+48,total-48);
 unsigned error=0;
 lock_enter142(&trace_lock36);
 if(!trace_session36(session))error=6;
 for(unsigned at=0;!error&&at<total;at+=128){
  unsigned n=total-at>128?128:total-at;
  if(sys8(W8_SYS_OUTPUT,(uintptr_t)(data+at),n,8,at!=0,at+n==total)!=n)error=29;
 }
 lock_leave142(&trace_lock36);free8(data);return error;
}

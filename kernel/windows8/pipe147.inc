/* Anonymous byte pipes: lazy pages, private grants and cross-process wakeups. */
#include <engine/winpipe147.h>
#define PIPE_OBJECTS147 32u
#define PIPE_CAPACITY147 3968u
typedef struct {unsigned readers,writers,head,count;uint8_t data[PIPE_CAPACITY147];} pipe_object147;
typedef struct {uint64_t handle;unsigned object,kind,access,inherit,message_read;} pipe_cap147;
typedef struct {pipe_cap147 caps[32];unsigned count;} pipe_process147;
_Static_assert(sizeof(pipe_object147)<=4096&&sizeof(pipe_process147)<=4096,"Pipe state exceeds one lazy page");
static pipe_object147*pipe_objects147[PIPE_OBJECTS147];static pipe_process147*pipe_processes147[SPACES142];static uint32_t pipe_generation147;
static uint64_t pipe_waits147,pipe_wakes147;
typedef struct {unsigned head,count,payload;uint8_t data[1536];} named_ring1411;
typedef struct {
 char name[256],owner[256];
 unsigned server_pid36,server,client,connected,access,message,max_instances,overlapped,connect_space;
 uint64_t connect_request,connect_event,connect_thread36;
 named_ring1411 rings[2];
} named_pipe1411;
static named_pipe1411 *named_pipes1411[PIPE_OBJECTS147];
_Static_assert(sizeof(named_pipe1411)<=4096,"Named pipe fits one page");
static void pipe_refresh147(void);
static uint64_t pipe_page147(void){uint64_t p=page_alloc();if(p){memset((void*)(uintptr_t)p,0,4096);++pipe_resident147;group_peak142();}return p;}
static void pipe_free147(void*p){page_free((uint64_t)(uintptr_t)p);--pipe_resident147;}
static pipe_cap147*pipe_find147(unsigned process,uint64_t handle){if(process>=SPACES142||!pipe_processes147[process]||(handle&WPIPE_TAG_MASK147)!=WPIPE_TAG147)return 0;unsigned slot=(unsigned)(handle&31);pipe_cap147*c=pipe_processes147[process]->caps+slot;return c->handle==handle&&c->object<PIPE_OBJECTS147&&(c->kind>=3?named_pipes1411[c->object]!=0:pipe_objects147[c->object]!=0)?c:0;}
static void pipe_trim147(unsigned process){pipe_process147*p=pipe_processes147[process];if(p&&!p->count){pipe_processes147[process]=0;pipe_free147(p);}}
/* Reserve a disjoint 32-bit pipe namespace. Preserve slot and generation
 * across inheritance without truncation. Never wrap an issued token. */
#define PIPE_TAG28 UINT32_C(0xc0000000)
static uint64_t pipe_reference147(unsigned process,unsigned object,unsigned kind,unsigned access,unsigned inherit){
 if(process>=SPACES142||!spaces142[process]||pipe_generation147==0x1ffffffu)return 0;pipe_process147*p=pipe_processes147[process];if(!p){p=(void*)(uintptr_t)pipe_page147();if(!p)return 0;pipe_processes147[process]=p;}
 unsigned slot=0;while(slot<32&&p->caps[slot].handle)++slot;if(slot==32)return 0;uint64_t handle=WPIPE_TAG147|PIPE_TAG28|((uint64_t)++pipe_generation147<<5)|slot;p->caps[slot]=(pipe_cap147){handle,object,kind,access,inherit,0};++p->count;if(kind==1)++pipe_objects147[object]->readers;else if(kind==2)++pipe_objects147[object]->writers;else if(kind==3)++named_pipes1411[object]->server;else ++named_pipes1411[object]->client;return handle;
}
static int64_t operate_sync142(uint64_t handle,uint64_t operation,uint64_t value,uint64_t argument);
static void pipe_complete_connect1411(named_pipe1411 *pipe,unsigned error){
 if(!pipe->connect_request)return;
 unsigned caller=active_space142;
 active_space142=pipe->connect_space;
 uint64_t result[2]={error==995?0xc0000120u:error?(0xc0070000u|error):0,0};
 uint64_t request=pipe->connect_request,event=pipe->connect_event;
 pipe->connect_request=0;
 pipe->connect_thread36=0;
 pipe->connect_event=0;
 if(spaces142[active_space142]){
  user8(request,result,sizeof(result),1);
  if(event)operate_sync142(event,1,0,0);
 }
 active_space142=caller;
}
static unsigned pipe_close147(unsigned process,uint64_t handle){
 pipe_cap147 *cap=pipe_find147(process,handle);
 if(!cap)return 6;
 unsigned object=cap->object,kind=cap->kind;
 cap->handle=0;
 --pipe_processes147[process]->count;
 if(kind>=3){
  named_pipe1411 *pipe=named_pipes1411[object];
  if(kind==3){pipe_complete_connect1411(pipe,995);--pipe->server;}else --pipe->client;
  if(!pipe->server&&!pipe->client){named_pipes1411[object]=0;pipe_free147(pipe);}
 }else{
  pipe_object147 *pipe=pipe_objects147[object];
  if(kind==1)--pipe->readers;else --pipe->writers;
  if(!pipe->readers&&!pipe->writers){pipe_objects147[object]=0;pipe_free147(pipe);}
 }
 pipe_trim147(process);pipe_refresh147();return 0;
}
static void pipe_release147(void){unsigned process=active_space142;pipe_process147*p=pipe_processes147[process];if(!p)return;for(unsigned i=0;i<32;++i)if(p->caps[i].handle){uint64_t h=p->caps[i].handle;pipe_close147(process,h);p=pipe_processes147[process];if(!p)break;}}
static int pipe_ready147(unsigned process,thread142*t){
 pipe_cap147 *cap=pipe_find147(process,t->address);
 if(!cap)return 1;
 if(cap->kind>=3){
  named_pipe1411 *pipe=named_pipes1411[cap->object];
  if(t->wait_count==WPIPE_NAMED_CONNECT1411)return pipe->connected!=0;
  unsigned read=t->wait_count==WPIPE_READ147;
  named_ring1411 *ring=pipe->rings+((cap->kind==3)==read);
  return !pipe->connected||!pipe->server||!pipe->client||
         (read?ring->count!=0:t->wait_count==WPIPE_NAMED_MESSAGE_WRITE1411?
          !ring->count:ring->count<sizeof(ring->data));
 }
 pipe_object147 *o=pipe_objects147[cap->object];
 return t->wait_count==WPIPE_READ147?o->count||!o->writers:o->count<PIPE_CAPACITY147||!o->readers;
}
static void pipe_refresh147(void){for(unsigned p=0;p<SPACES142;++p)if(spaces142[p])for(unsigned i=0;i<THREADS142;++i){thread142*t=spaces142[p]->threads+i;if(t->state==T147_PIPE&&pipe_ready147(p,t)){t->state=T142_READY;++pipe_wakes147;}}}
static NORETURN void pipe_park147(trap_frame*f,uint64_t handle,unsigned operation){++pipe_waits147;thread142*t=threads142+current142;t->address=handle;t->wait_count=operation;t->state=T147_PIPE;context8=*f;context8.rip-=2;w8_active=0;w8_escape();}
static unsigned pipe_inherit147(unsigned caller,unsigned target,const w8_process_request*request){
 if(request->inherit147>1||(request->startup_flags147&~0x100u))return 87;
 if(request->inherit147&&pipe_processes147[caller]){pipe_process147*parent=pipe_processes147[caller],*child=0;
  for(unsigned i=0;i<32;++i)if(parent->caps[i].handle&&parent->caps[i].inherit&&parent->caps[i].kind<3){if(!child){child=(void*)(uintptr_t)pipe_page147();if(!child)return 8;pipe_processes147[target]=child;}pipe_cap147*c=parent->caps+i;child->caps[i]=*c;++child->count;if(c->kind==1)++pipe_objects147[c->object]->readers;else ++pipe_objects147[c->object]->writers;}
 }
 if(request->startup_flags147&0x100u)for(unsigned i=0;i<3;++i){uint64_t h=request->std_handles147[i];if(!h||h==UINT64_MAX)continue;if(h>=1&&h<=3)continue;pipe_cap147*c=pipe_find147(target,h);if(!request->inherit147||!c||c->kind!=(i?2u:1u))return 6;}
 return 0;
}
#include "named-pipe1411.inc"
static int64_t pipe_pair28(unsigned process,wpipe_pair147 *request){
 if(request->hint>65536||request->inherit>1)return -87;
 unsigned object=0;while(object<PIPE_OBJECTS147&&pipe_objects147[object])++object;if(object==PIPE_OBJECTS147)return -8;
  pipe_object147*o=(void*)(uintptr_t)pipe_page147();if(!o)return -8;pipe_objects147[object]=o;request->read=pipe_reference147(process,object,1,1,request->inherit);
  if(!request->read){pipe_objects147[object]=0;pipe_free147(o);pipe_trim147(process);return -8;}
  request->write=pipe_reference147(process,object,2,2,request->inherit);if(!request->write){pipe_close147(process,request->read);return -8;}
 return 0;
}
static int64_t pipe_call147(uint64_t operation,uint64_t a,uint64_t b,uint64_t c,trap_frame*f){
 unsigned process=active_space142;
 if(operation>=WPIPE_NAMED_CREATE1411&&operation<=WPIPE_NAMED_WAIT1411)
  return b||c?-87:named_pipe_open1411((unsigned)operation,a);
 if(operation==WPIPE_CREATE147){
  if(b||c)return -87;
  wpipe_pair147 request;
  if(user8(a,&request,sizeof(request),0))return -87;
  int64_t status=pipe_pair28(process,&request);
  if(status)return status;
  if(user8(a,&request,sizeof(request),1)){pipe_close147(process,request.read);pipe_close147(process,request.write);return -998;}return 0;
 }
 if(operation==WPIPE_DUPLICATE147){
  if(b||c)return -87;wpipe_duplicate147 request;if(user8(a,&request,sizeof(request),0)||request.reserved||request.inherit>1||(request.flags&~2u)||(request.access&~3u))return -87;pipe_cap147*source=pipe_find147(process,request.source);if(!source)return -6;
  if(source->kind>=3)return -50;
  unsigned access=request.flags&2?source->access:request.access;if(access&~source->access)return -5;request.result=pipe_reference147(process,source->object,source->kind,access,request.inherit);if(!request.result)return -8;if(user8(a,&request,sizeof(request),1)){pipe_close147(process,request.result);return -998;}return 0;
 }
 pipe_cap147*cap=pipe_find147(process,a);if(!cap)return -6;
 if(operation==WPIPE_CLOSE147)return b||c?-87:-(int64_t)pipe_close147(process,a);
 if(operation==WPIPE_QUERY147)return b||c?-87:(int64_t)cap->inherit;
 if(operation==WPIPE_NAMED_CANCEL1411&&cap->kind!=3)return -1168;
 if(cap->kind>=3)return named_pipe_io1411(cap,(unsigned)operation,b,c,f);
 if(operation==WPIPE_NAMED_MODE1411||operation==WPIPE_NAMED_TRANSACTION_CHECK1411)return -6;
 if(operation==WPIPE_FLAGS147){if(b&~1u||c&~1u)return -87;cap->inherit=(cap->inherit&~(unsigned)b)|((unsigned)c&(unsigned)b);return 0;}
 if(operation==WPIPE_PEEK1411){
  if(cap->kind!=1||!(cap->access&1))return -5;
  pipe_object147 *o=pipe_objects147[cap->object];
  if(!o->count&&!o->writers)return -109;
  unsigned count=!b?0:c<o->count?(unsigned)c:o->count;
  unsigned first=PIPE_CAPACITY147-o->head;
  if(first>count)first=count;
  if(count&&(!user_range8(b,count)||user8(b,o->data+o->head,first,1)||
             (count>first&&user8(b+first,o->data,count-first,1))))return -998;
  return (int64_t)(((uint64_t)o->count<<32)|count);
 }
 if(operation!=WPIPE_READ147&&operation!=WPIPE_WRITE147)return -87;
 if(c>4096)return -87;unsigned required=operation==WPIPE_READ147?1u:2u;if(cap->kind!=required||!(cap->access&required))return -5;if(!c)return 0;pipe_object147*o=pipe_objects147[cap->object];unsigned n=(unsigned)c;
 if(operation==WPIPE_READ147){
  if(!o->count){if(!o->writers)return -109;pipe_park147(f,a,(unsigned)operation);}if(n>o->count)n=o->count;unsigned first=PIPE_CAPACITY147-o->head;if(first>n)first=n;memcpy(io8,o->data+o->head,first);if(first<n)memcpy(io8+first,o->data,n-first);if(user8(b,io8,n,1))return -998;o->head=(o->head+n)%PIPE_CAPACITY147;o->count-=n;
 }else{
  if(!o->readers)return -109;if(o->count==PIPE_CAPACITY147)pipe_park147(f,a,(unsigned)operation);if(n>PIPE_CAPACITY147-o->count)n=PIPE_CAPACITY147-o->count;if(user8(b,io8,n,0))return -998;unsigned at=(o->head+o->count)%PIPE_CAPACITY147,first=PIPE_CAPACITY147-at;if(first>n)first=n;memcpy(o->data+at,io8,first);if(first<n)memcpy(o->data,io8+first,n-first);o->count+=n;
 }pipe_refresh147();return n;
}

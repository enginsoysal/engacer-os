#include <stdint.h>
#include <engine/windows/wdm1413.h>
#include <engine/windows8.h>
#include <engine/windows/usb_interface1413.h>
typedef struct {uint32_t size;const uint16_t *name;uint32_t major,minor,build,count;const void *const **table;void *module;} bind_info;
typedef struct {uint32_t size;uintptr_t add,unload;uint32_t flags,tag;} config;
__declspec(dllimport) int32_t WdfVersionBind(wdm1413_driver_object *,const wdm1413_unicode_string *,const bind_info *,void **);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,int8_t);
static const void *const *table;
static void *globals;
static const bind_info info={sizeof(info),L"KmdfLibrary",1,15,0,444,&table,0};
__declspec(dllimport) void *ExAllocatePool2(uint64_t,size_t,uint32_t);
__declspec(dllimport) void ExFreePoolWithTag(void *,uint32_t);
static int32_t check_pool(void){
 const int32_t error=(int32_t)0xc000003eu;
 volatile uint8_t *memory=ExAllocatePool2(0x40,4097,0x446d664bu);
 if(!memory||memory[0]||memory[4096])return error;
 memory[0]=0xfa;
 memory[4096]=0xce;
 ExFreePoolWithTag((void *)memory,0);
 volatile uint8_t *reused=ExAllocatePool2(0x40,4097,0x416d664bu);
 if(reused!=memory||reused[0]||reused[4096])return error;
 ExFreePoolWithTag((void *)reused,0x416d664bu);
 return 0;
}
static uint64_t queue,destination;
static uint64_t work[2];
static uint64_t suspended_session,input_pipe,output_pipe;
__declspec(dllimport) unsigned DbgPrintEx(unsigned,unsigned,const char *,...);
static int64_t usb_link(unsigned op,uint64_t session,uint32_t *state){
 register uint64_t length __asm__("r10")=state?sizeof(*state):0;
 register uint64_t unused __asm__("r8")=0;
 uint64_t call=W8_SYS_USB_INTERFACE1413;
 __asm__ volatile("int $0x80":"+a"(call):"D"((uint64_t)op),"S"(session),"d"((uintptr_t)state),"r"(length),"r"(unused):"memory","rcx","r11");
 return (int64_t)call;
}

static uint32_t owner_thread,runs;
static uint32_t thread_id(void){
 uint32_t thread;
 __asm__ volatile("movl %%gs:0x48,%0":"=r"(thread));
 return thread;
}

static wdm1413_driver_object *loader_driver;
static uint64_t owner,device;
static uint32_t value;
static uint16_t test_number[]=L"TestNumberTAIL";
static const uint16_t wrong_type[]=L"WrongType",missing[]=L"MissingValue";
static int32_t query(uint64_t key,const uint16_t *name,unsigned units,uint32_t *out){
 const wdm1413_unicode_string text={.length=units*2,.maximum_length=units*2,.buffer=(uintptr_t)name};
 return ((int32_t (*)(void *,uint64_t,const wdm1413_unicode_string *,uint32_t *))table[240])(globals,key,&text,out);
}
typedef struct {
 uint32_t size,dispatch,power;
 unsigned char zero,is_default;
 uintptr_t otherwise,read,write,control,internal,stop,resume,canceled;
 uint32_t presented;
 uintptr_t driver;
} queue_config;
static int32_t bulk_via_pipes(void){
 const int32_t error=(int32_t)0xc000003eu;
 typedef struct {uint32_t type;void *buffer;union {uint32_t bytes;const void *offset;} data;} descriptor;
 typedef int32_t (*transfer)(void *,uint64_t,uint64_t,const void *,const descriptor *,uint32_t *);
 transfer write=(void *)table[346],read=(void *)table[348];
 void (*stop)(void *,uint64_t,unsigned)=(void *)table[172];
 int32_t (*start)(void *,uint64_t)=(void *)table[171];
 unsigned (*state)(void *,uint64_t)=(void *)table[173];
 void (*allow_short)(void *,uint64_t)=(void *)table[345];
 uint8_t out[]={0xb2,0x55,0x18,0xa3,0,1,0x17};
 uint8_t in[7];
 descriptor payload={.type=1,.buffer=out,.data.bytes=sizeof(out)};
 uint32_t done=77;
 uint64_t (*get_target)(void *,uint64_t)=(void *)table[42];
 uint64_t (*get_device)(void *,uint64_t)=(void *)table[174];
 wdm1413_device_object *(*pdo)(void *,uint64_t)=(void *)table[33];
 wdm1413_device_object *(*get_wdm)(void *,uint64_t)=(void *)table[178];
 wdm1413_device_object *(*get_pdo)(void *,uint64_t)=(void *)table[179];
 uint64_t lower=get_target(globals,device);
 if(!lower||lower==device||get_target(globals,device)!=lower||get_target(globals,owner)||
    get_device(globals,lower)!=device||!pdo(globals,device)||
    get_wdm(globals,lower)!=pdo(globals,device)||get_pdo(globals,lower)!=pdo(globals,device)||
    get_wdm(globals,device)||state(globals,lower)!=1)return error;
 stop(globals,lower,1);
 if(state(globals,lower)!=2||state(globals,output_pipe)!=1||
    start(globals,lower)||state(globals,lower)!=1)return error;
 if(!input_pipe||!output_pipe||state(globals,output_pipe)!=1||start(globals,owner)!=(int32_t)0xc0000008u)
  return error;
 stop(globals,output_pipe,2);
 if(state(globals,output_pipe)!=2||
    write(globals,output_pipe,0,0,&payload,&done)!=(int32_t)0xc0000184u||done||
    start(globals,output_pipe)||state(globals,output_pipe)!=1||
    write(globals,input_pipe,0,0,&payload,&done)!=(int32_t)0xc000000du||done)return error;
 void (*purge_target)(void *,uint64_t,unsigned)=(void *)table[420];
 purge_target(globals,output_pipe,9);
 if(state(globals,output_pipe)!=1)return error;
 purge_target(globals,output_pipe,1);
 if(state(globals,output_pipe)!=6||
    write(globals,output_pipe,0,0,&payload,&done)!=(int32_t)0xc0000184u||done||
    start(globals,output_pipe)||state(globals,output_pipe)!=1)return error;
 if(write(globals,output_pipe,0,0,&payload,&done)||done!=sizeof(out))return error;
 payload.buffer=in;
 payload.data.bytes=sizeof(in);
 if(read(globals,input_pipe,0,0,&payload,&done)!=(int32_t)0xc000000du||done)return error;
 allow_short(globals,input_pipe);
 if(read(globals,input_pipe,0,0,&payload,&done)||done!=sizeof(in)||
    in[2]!=0x64||in[3]!=0x0f||in[4]!=0xc2||in[5]!=0x98||in[6]!=0x0b)return error;
 return 0;
}
static void control(uint64_t current,uint64_t request,size_t output,size_t input,uint32_t code){
 typedef int32_t (*buffer_query)(void *,uint64_t,size_t,void **,size_t *);
 void (*complete)(void *,uint64_t,int32_t,uint64_t)=(void *)table[265];
 buffer_query get_input=(void *)table[269],get_output=(void *)table[270];
 void *in=0,*out=0;
 size_t bytes=0;
 if(current!=destination||input!=4||output!=4||
    get_input(globals,request,5,&in,&bytes)!=(int32_t)0xc0000023u||
    get_input(globals,request,4,&in,&bytes)||bytes!=4||
    get_output(globals,request,4,&out,&bytes)||bytes!=4){
  complete(globals,request,(int32_t)0xc000003eu,0);
  return;
 }
 if(code==0x80002018u){
  int32_t status=bulk_via_pipes();
  if(status>=0)*(uint32_t *)out=7;
  complete(globals,request,status,status>=0?4:0);
  return;
 }
 if(code==0x80002010u)return;
 if(code==0x80002014u){
  int64_t session=usb_link(W8_USB_INTERFACE_CURRENT1413,0,0);
  int64_t suspended=session>0?usb_link(W8_USB_INTERFACE_SUSPEND1413,(uint64_t)session,0):-999;
  DbgPrintEx(0,0,"WAKE_SUSPEND %x %x\n", (unsigned)session,(unsigned)suspended);
  if(session<=0||suspended)
   complete(globals,request,(int32_t)0xc000003eu,0);
  else suspended_session=(uint64_t)session;
  return;
 }
 if(code==0x80002004u){
  complete(globals,request,(int32_t)0xc0000022u,0);
  return;
 }
 *(uint32_t *)out=*(uint32_t *)in^value;
 complete(globals,request,0,4);
 if(code==0x80002008u)complete(globals,request,0,4);
}
static void stop(uint64_t current,uint64_t request,uint32_t flags){
 int32_t (*forward)(void *,uint64_t,uint64_t)=(void *)table[281];
 void (*complete)(void *,uint64_t,int32_t)=(void *)table[263];
 DbgPrintEx(0,0,"WAKE_STOP %x %x %x\n", (unsigned)current,flags,(unsigned)suspended_session);
 if(current==destination&&flags==1&&suspended_session){
  uint32_t state=UINT32_MAX;
  void (*ack)(void *,uint64_t,uint8_t)=(void *)table[284];
  int64_t queried=usb_link(W8_USB_INTERFACE_LINK_STATE1413,suspended_session,&state);
  DbgPrintEx(0,0,"WAKE_STOP_STATE %x %x\n",(unsigned)queried,state);
  if(!queried&&state==W8_USB_LINK_SUSPENDED1413){
   ack(globals,request,0);
   return;
  }
 }
 int32_t status=(int32_t)0xc000003eu;
 if(current==destination&&flags==2&&forward(globals,request,queue)==(int32_t)0xc000000du)
  status=(int32_t)0xc0000120u;
 complete(globals,request,status);
}
static void resume(uint64_t current,uint64_t request){
 uint32_t state=UINT32_MAX;
 void *buffer=0;
 void (*complete)(void *,uint64_t,int32_t,uint64_t)=(void *)table[265];
 int32_t (*get_output)(void *,uint64_t,size_t,void **,size_t *)=(void *)table[270];
 int64_t queried=usb_link(W8_USB_INTERFACE_LINK_STATE1413,suspended_session,&state);
 DbgPrintEx(0,0,"WAKE_RESUME %x %x %x\n",(unsigned)current,(unsigned)queried,state);
 if(current!=destination||!suspended_session||queried||state!=W8_USB_LINK_ACTIVE1413||
    get_output(globals,request,4,&buffer,0)){
  complete(globals,request,(int32_t)0xc000003eu,0);
  return;
 }
 *(uint32_t *)buffer=0x7d662e19u;
 complete(globals,request,0,4);
}
static void route(uint64_t current,uint64_t request,size_t output,size_t input,uint32_t code){
 (void)output;(void)input;
 int32_t (*forward)(void *,uint64_t,uint64_t)=(void *)table[281];
 void (*complete)(void *,uint64_t,int32_t)=(void *)table[263];
 void (*purge)(void *,uint64_t)=(void *)table[164];
 void (*start)(void *,uint64_t)=(void *)table[154];
 if(code==0x80002018u){
  purge(globals,destination);
  if(forward(globals,request,destination)!=(int32_t)0xc0200204u){
   complete(globals,request,(int32_t)0xc000003eu);
   return;
  }
  start(globals,destination);
 }
 if(runs!=2||current!=queue||forward(globals,request,queue)!=(int32_t)0xc000000du||
    forward(globals,request,UINT64_MAX)!=(int32_t)0xc000000du||
    forward(globals,request,destination)){
  complete(globals,request,(int32_t)0xc000003eu);
  return;
 }
 if(code==0x8000200cu)complete(globals,request,0);
 if(code==0x8000201cu)purge(globals,destination);
}
static int32_t verify_requests(uint64_t parent,uint64_t pipe){
 const int32_t error=(int32_t)0xc000003eu;
 typedef struct {
  uint32_t size;
  uintptr_t cleanup,destroy;
  uint32_t execution,sync;
  uint64_t parent,override,context;
 } attributes;
 attributes owned={.size=sizeof(owned),.execution=1,.sync=1,.parent=parent};
 int32_t (*create)(void *,const attributes *,uint64_t,uint64_t *)=(void *)table[247];
 wdm1413_irp *(*get)(void *,uint64_t)=(void *)table[285];
 void (*remove)(void *,uint64_t)=(void *)table[208];
 uint64_t first=77,second=0;
 if(create(globals,&owned,parent,&first)!=(int32_t)0xc0000008u||first||
    create(globals,&owned,pipe,&first)||create(globals,&owned,0,&second)||
    !first||!second||first==second)return error;
 wdm1413_irp *a=get(globals,first),*b=get(globals,second);
 if(!a||!b||a==b||a->type!=6||b->type!=6||a->stack_count!=2||b->stack_count!=1||
    a->current_location!=3||b->current_location!=2||
    a->size!=sizeof(*a)+2*sizeof(wdm1413_io_stack)||get(globals,pipe))return error;
 wdm1413_io_stack *next=(wdm1413_io_stack *)(uintptr_t)a->current_stack-1;
 if(next->major_function||next->device_object||b->system_buffer)return error;
 next->major_function=0xe;
 if(((wdm1413_io_stack *)(uintptr_t)b->current_stack-1)->major_function)return error;
 remove(globals,second);
 if(get(globals,second))return error;
 return 0;
}
static int32_t verify_pipes(uint64_t target,const uint8_t *raw,unsigned length){
 const int32_t error=(int32_t)0xc000003eu;
 typedef struct {uint32_t size,type;uint64_t modes[3];} selection;
 typedef struct {
  uint32_t size,packet;
  uint8_t endpoint,interval,setting;
  uint32_t type,maximum;
 } pipe_info;
 int32_t (*select)(void *,uint64_t,const void *,selection *)=(void *)table[330];
 uint64_t (*get_interface)(void *,uint64_t,uint8_t)=(void *)table[362];
 uint64_t (*get_pipe)(void *,uint64_t,uint8_t,pipe_info *)=(void *)table[365];
 uint8_t (*count)(void *,uint64_t)=(void *)table[364];
 uint8_t (*is_in)(void *,uint64_t)=(void *)table[342];
 uint8_t (*is_out)(void *,uint64_t)=(void *)table[343];
 selection cfg={sizeof(cfg),3,{0}};
 if(get_interface(globals,target,0)||select(globals,target,0,&cfg)||cfg.modes[2]!=1)
  return error;
 uint64_t interface=get_interface(globals,target,0);
 if(!interface||count(globals,interface)!=2||get_interface(globals,target,1)||
    get_pipe(globals,interface,2,0)||get_pipe(globals,target,0,0))return error;
 unsigned index=0;
 uint64_t first=0;
 for(unsigned offset=9;offset<length;offset+=raw[offset]){
  const uint8_t *d=raw+offset;
  if(d[1]!=5)continue;
  pipe_info info={0};
  void (*get_info)(void *,uint64_t,pipe_info *)=(void *)table[341];
  uint64_t pipe=get_pipe(globals,interface,(uint8_t)index++,0);
  get_info(globals,pipe,&info);
  if(!pipe||info.endpoint!=d[2]||info.packet!=(unsigned)(d[4]|d[5]<<8)||
     info.size||info.maximum!=1024||info.type!=3||info.interval!=d[6]||info.setting||
     is_in(globals,pipe)!=!!(d[2]&128)||is_out(globals,pipe)==is_in(globals,pipe))return error;
  if(!first)first=pipe;
 }
 if(verify_requests(interface,first))return error;
 cfg.type=6;
 if(select(globals,target,0,&cfg)!=(int32_t)0xc00000bbu||get_interface(globals,target,0)!=interface)
  return error;
 cfg.type=2;
 if(select(globals,target,0,&cfg)||(cfg.modes[0]&255)!=2||!cfg.modes[1]||
    cfg.modes[1]==interface||count(globals,interface)||is_in(globals,first)||is_out(globals,first))
  return error;
 return 0;
}
static int32_t verify_memory(void){
 const int32_t error=(int32_t)0xc000003eu;
 typedef struct {
  uint32_t size;
  uintptr_t cleanup,destroy;
  uint32_t execution,sync;
  uint64_t parent,override,context;
 } attributes;
 int32_t (*create)(void *,const attributes *,uint32_t,uint32_t,size_t,uint64_t *,void **)=(void *)table[192];
 int32_t (*create_object)(void *,const attributes *,uint64_t *)=(void *)table[207];
 void *(*get)(void *,uint64_t,size_t *)=(void *)table[194];
 void (*remove)(void *,uint64_t)=(void *)table[208];
 uint64_t handle=88,parent=0,replacement=0;
 size_t length=0;
 void *buffer=(void *)88;
 if(create(globals,0,512,0,0,&handle,&buffer)!=(int32_t)0xc000000du||handle||buffer||
    create(globals,0,512,0,65537,&handle,&buffer)!=(int32_t)0xc000009au||handle||buffer||
    create_object(globals,0,&parent)||!parent)return error;
 attributes owner={.size=sizeof(owner),.execution=1,.sync=1,.parent=UINT64_MAX};
 if(create(globals,&owner,512,0,4097,&handle,&buffer)!=(int32_t)0xc000000du||handle||buffer)
  return error;
 owner.parent=parent;
 if(create(globals,&owner,512,0x446d664bu,4097,&handle,&buffer)||!handle||!buffer||
    get(globals,handle,&length)!=buffer||length!=4097||((uintptr_t)buffer&4095))return error;
 volatile uint8_t *bytes=buffer;
 bytes[4096]=0x76;
 if(((volatile uint8_t *)get(globals,handle,0))[4096]!=0x76)return error;
 remove(globals,parent);
 if(get(globals,handle,0)||get(globals,parent,0)||
    create(globals,0,0,0,4097,&replacement,0)||replacement==handle||
    get(globals,replacement,0)!=buffer||bytes[4096])return error;
 remove(globals,replacement);
 return 0;
}
static int32_t verify_usb(void){
 const int32_t error=(int32_t)0xc000003eu;
 struct {uint32_t size,version;} config={8,0x601};
 int32_t (*make)(void *,uint64_t,const void *,const void *,uint64_t *)=(void *)table[421];
 void (*describe)(void *,uint64_t,uint8_t *)=(void *)table[324];
 int32_t (*configuration)(void *,uint64_t,uint8_t *,uint16_t *)=(void *)table[325];
 uint8_t (*interfaces)(void *,uint64_t)=(void *)table[329];
 void (*remove)(void *,uint64_t)=(void *)table[208];
 uint64_t target=42;
 if(make(globals,device,&config,0,&target)!=(int32_t)0xc00000bbu||target)return error;
 config.version=0x602;
 if(make(globals,device,&config,0,&target)||!target||target==device||interfaces(globals,target)!=1)
  return error;
 uint8_t descriptor[19]={0};
 descriptor[18]=77;
 describe(globals,target,descriptor);
 if(descriptor[0]!=18||descriptor[1]!=1||descriptor[8]!=3||descriptor[9]!=4||
    descriptor[10]!=1||descriptor[11]!=0x60||descriptor[18]!=77)return error;
 uint16_t length=0;
 uint8_t bytes[257];
 if(configuration(globals,target,0,&length)!=(int32_t)0xc0000023u||length<25||length>256)
  return error;
 uint16_t actual=1;
 bytes[0]=42;
 if(configuration(globals,target,bytes,&actual)!=(int32_t)0xc0000023u||actual!=length||bytes[0]!=42)
  return error;
 bytes[length]=77;
 if(configuration(globals,target,bytes,&length)||bytes[0]!=9||bytes[1]!=2||
    (bytes[2]|(bytes[3]<<8))!=length||bytes[4]!=1||bytes[length]!=77)return error;
 unsigned endpoints=0,high_speed=0;
 for(unsigned offset=9;offset<length;offset+=bytes[offset]){
  if(bytes[offset]<2||bytes[offset]>length-offset)return error;
  if(bytes[offset+1]==5&&bytes[offset]>=7&&(bytes[offset+3]&3)==2){
   endpoints|=bytes[offset+2]&128?1u:2u;
   if((bytes[offset+4]|bytes[offset+5]<<8)==512)high_speed=4;
  }
 }
 if(endpoints!=3||verify_pipes(target,bytes,length))return error;
 typedef struct {uint32_t size,bus,usb,host,traits;} usb_info;
 int32_t (*information)(void *,uint64_t,usb_info *)=(void *)table[323];
 usb_info info={0};
 if(information(globals,target,&info)!=(int32_t)0xc000000du||info.usb)return error;
 info.size=sizeof(info);
 unsigned traits=high_speed|((bytes[7]&0x40)?1u:0u)|((bytes[7]&0x20)?2u:0u);
 if(information(globals,device,&info)!=(int32_t)0xc0000008u||info.usb||
    information(globals,target,&info)||info.size!=sizeof(info)||info.bus||info.host||
    info.usb!=(unsigned)(descriptor[2]|descriptor[3]<<8)||info.traits!=traits)return error;

 uint64_t (*get_if)(void *,uint64_t,uint8_t)=(void *)table[362];
 uint64_t (*get_pipe)(void *,uint64_t,uint8_t,void *)=(void *)table[365];
 uint8_t (*is_in)(void *,uint64_t)=(void *)table[342];
 uint64_t link=get_if(globals,target,0),pipe0=get_pipe(globals,link,0,0),pipe1=get_pipe(globals,link,1,0);
 input_pipe=is_in(globals,pipe0)?pipe0:pipe1;
 output_pipe=input_pipe==pipe0?pipe1:pipe0;
 if(make(globals,device,&config,0,&target))return error;
 remove(globals,target);
 if(configuration(globals,target,0,&length)!=(int32_t)0xc0000008u||
    configuration(globals,device,0,&length)!=(int32_t)0xc0000008u)return error;
 return 0;
}
static void worker(uint64_t current){
 uint64_t (*parent)(void *,uint64_t)=(void *)table[381];
 if((current==work[0]||current==work[1])&&thread_id()!=owner_thread&&
    parent(globals,current)==device)
  ++runs;
}
static int32_t setup_work(void){
 const int32_t error=(int32_t)0xc000003eu;
 typedef struct {uint32_t size;uintptr_t callback;uint8_t automatic;} work_config;
 typedef struct {
  uint32_t size;
  uintptr_t cleanup,destroy;
  uint32_t execution,sync;
  uint64_t parent,override,context;
 } attributes;
 int32_t (*create)(void *,const work_config *,const attributes *,uint64_t *)=(void *)table[379];
 void (*enqueue)(void *,uint64_t)=(void *)table[380];
 void (*flush)(void *,uint64_t)=(void *)table[382];
 const work_config config={sizeof(config),(uintptr_t)worker,1};
 attributes owned={.size=sizeof(owned),.execution=1,.sync=1,.parent=owner};
 uint64_t invalid=99;
 if(create(globals,&config,&owned,&invalid)!=(int32_t)0xc000000du||invalid)return error;
 owned.parent=device;
 if(create(globals,&config,&owned,&work[0])||create(globals,&config,&owned,&work[1]))return error;
 owner_thread=thread_id();
 enqueue(globals,work[0]);
 enqueue(globals,work[0]);
 if(runs)return error;
 flush(globals,work[0]);
 if(runs!=1)return error;
 enqueue(globals,work[1]);
 enqueue(globals,work[1]);
 return runs==1?0:error;
}
static int32_t verify_quota(void){
 const int32_t error=(int32_t)0xc000003eu;
 int32_t (*make)(void *,const void *,uint64_t *)=(void *)table[207];
 void (*remove)(void *,uint64_t)=(void *)table[208];
 uint64_t handles[32];
 for(unsigned i=0;i<32;++i){
  if(make(globals,0,&handles[i])||!handles[i]||(i&&handles[i]<=handles[i-1]))return error;
 }
 uint64_t extra=71;
 if(make(globals,0,&extra)!=(int32_t)0xc000009au||extra)return error;
 for(unsigned i=0;i<32;++i)remove(globals,handles[i]);
 if(make(globals,0,&extra)||extra<=handles[31])return error;
 remove(globals,extra);
 return 0;
}
static void wait_ms(unsigned ms){
 uint64_t call=W8_SYS_SLEEP;
 register uint64_t zero4 __asm__("r10")=0;
 register uint64_t zero5 __asm__("r8")=0;
 __asm__ volatile("int $0x80":"+a"(call):"D"((uint64_t)ms),"S"(0ull),"d"(0ull),"r"(zero4),"r"(zero5):"memory","rcx","r11");
}
static int32_t verify_hold(void){
 const int32_t error=(int32_t)0xc000003eu;
 typedef struct {uint32_t size,caps,dx,timeout,control,enabled,wake,type,cold;} idle;
 int32_t (*assign)(void *,uint64_t,const idle *)=(void *)table[46];
 int32_t (*stop)(void *,uint64_t,uint8_t,void *,int32_t,const char *)=(void *)table[438];
 void (*release)(void *,uint64_t,void *,int32_t,const char *)=(void *)table[439];
 idle config={sizeof(config),1,4,50,1,1,0,0,1};
 int64_t session=usb_link(W8_USB_INTERFACE_CURRENT1413,0,0);
 if(session<=0||stop(globals,owner,1,0,0,0)!=(int32_t)0xc000000du||
    stop(globals,device,0,0,0,0)||assign(globals,device,&config)||
    stop(globals,device,1,0,0,0))return error;
 release(globals,device,0,0,0);
 uint32_t state=UINT32_MAX;
 wait_ms(200);
 if(usb_link(W8_USB_INTERFACE_LINK_STATE1413,(uint64_t)session,&state)||state!=W8_USB_LINK_ACTIVE1413)
  return error;
 release(globals,device,0,0,0);
 for(unsigned attempt=0;attempt<10;++attempt){
  wait_ms(50);
  if(usb_link(W8_USB_INTERFACE_LINK_STATE1413,(uint64_t)session,&state))return error;
  if(state==W8_USB_LINK_SUSPENDED1413)break;
 }
 if(state!=W8_USB_LINK_SUSPENDED1413||stop(globals,device,1,0,0,0)||
    usb_link(W8_USB_INTERFACE_LINK_STATE1413,(uint64_t)session,&state)||state!=W8_USB_LINK_ACTIVE1413)
  return error;
 config.enabled=0;
 if(assign(globals,device,&config))return error;
 release(globals,device,0,0,0);
 return 0;
}
static int32_t add(uint64_t handle,uint64_t init){
 if(handle!=owner||!init||verify_quota())return (int32_t)0xc000003eu;
 wdm1413_driver_object *(*get_driver)(void *,uint64_t)=(void *)table[118];
 if(get_driver(globals,owner)!=loader_driver||
    get_driver(globals,0)||get_driver(globals,init)||get_driver(0,owner))
  return (int32_t)0xc000003eu;
 const int32_t error=(int32_t)0xc000003eu;
 int32_t (*open)(void *,uint64_t,unsigned,unsigned,void *,uint64_t *)=(void *)table[125];
 void (*close)(void *,uint64_t)=(void *)table[231];
 uint64_t key=9;
 if(open(globals,init,1,2,0,&key)!=(int32_t)0xc0000022u||key||
    open(globals,init,1,0x80000000u,0,&key)||!key)return error;
 uint32_t untouched=63;
 if(query(key,missing,12,&untouched)!=(int32_t)0xc0000034u||untouched!=63||
    query(key,wrong_type,9,&untouched)!=(int32_t)0xc0000024u||untouched!=63||
    query(key,test_number,10,&value)||value!=0xa47319deu)return error;
 close(globals,key);
 if(query(key,test_number,10,&untouched)!=(int32_t)0xc0000008u||untouched!=63)return error;
 if(((int32_t (*)(void *,uint64_t *,const void *,uint64_t *))table[75])(globals,&init,0,&device))return error;
 if(check_pool()||verify_memory()||verify_usb()||verify_hold())return error;
 uint64_t reopened=0;
 if(((int32_t (*)(void *,uint64_t,unsigned,unsigned,void *,uint64_t *))table[48])(globals,device,1,1,0,&reopened)||
    !reopened||reopened==key||query(reopened,test_number,10,&untouched)||untouched!=value)return error;
 const wdm1413_unicode_string child_name={.length=34,.maximum_length=36,.buffer=(uintptr_t)L"Settings\\Advanced"};
 const wdm1413_unicode_string missing_key={.length=14,.maximum_length=16,.buffer=(uintptr_t)L"Missing"};
 const wdm1413_unicode_string escaped={.length=14,.maximum_length=16,.buffer=(uintptr_t)L"..\\Else"};
 const wdm1413_unicode_string absolute={.length=10,.maximum_length=12,.buffer=(uintptr_t)L"\\Root"};
 int32_t (*open_child)(void *,uint64_t,const wdm1413_unicode_string *,unsigned,const void *,uint64_t *)=(void *)table[229];
 uint64_t child=99;
 if(open_child(globals,reopened,&child_name,0x20019u,0,&child)!=(int32_t)0xc0000022u||child)return error;
 close(globals,reopened);
 if(open_child(globals,reopened,&child_name,1,0,&child)!=(int32_t)0xc0000008u||child)return error;
 if(((int32_t (*)(void *,uint64_t,unsigned,unsigned,void *,uint64_t *))table[48])(globals,device,1,0x1f0000u,0,&reopened))return error;
 if(open_child(globals,reopened,&missing_key,1,0,&child)!=(int32_t)0xc0000034u||child||
    open_child(globals,reopened,&escaped,1,0,&child)!=(int32_t)0xc000000du||child||
    open_child(globals,reopened,&absolute,1,0,&child)!=(int32_t)0xc000000du||child||
    open_child(globals,reopened,&child_name,0x20019u,0,&child)||!child)return error;
 close(globals,reopened);
 if(query(child,test_number,10,&untouched)||untouched!=0x5c832a01u)return error;
 close(globals,child);
 queue_config cfg={.size=sizeof(cfg),.dispatch=2,.power=2,.is_default=1,
                         .control=(uintptr_t)route,.internal=(uintptr_t)control,.presented=UINT32_MAX};
 int32_t (*create)(void *,uint64_t,const queue_config *,const void *,uint64_t *)=(void *)table[152];
 uint64_t (*get_queue)(void *,uint64_t)=(void *)table[92];
 uint64_t duplicate=42;
 if(create(globals,device,&cfg,0,&queue)||!queue||get_queue(globals,device)!=queue||
    create(globals,device,&cfg,0,&duplicate)!=(int32_t)0xc0000035u||duplicate)return error;
 cfg.is_default=0;
 cfg.control=(uintptr_t)control;
 cfg.stop=(uintptr_t)stop;
 cfg.resume=(uintptr_t)resume;
 if(create(globals,device,&cfg,0,&destination)||!destination||destination==queue)return error;
 uint64_t (*get_device)(void *,uint64_t)=(void *)table[157];
 if(get_device(globals,destination)!=device||get_device(globals,owner)||
    get_queue(globals,device)!=queue)return error;
 return setup_work();
}
int32_t DriverEntry(wdm1413_driver_object *object,wdm1413_unicode_string *registry){
 if(WdfVersionBind(object,registry,&info,&globals)||!globals||!table)return (int32_t)0xc000003eu;
 loader_driver=object;
 const config cfg={sizeof(cfg),(uintptr_t)add,0,0,0x444b4d44};
 return ((int32_t (*)(void *,wdm1413_driver_object *,const wdm1413_unicode_string *,const void *,const config *,uint64_t *))table[116])(globals,object,registry,0,&cfg,&owner);
}
void *volatile relocation_anchor=(void*)DriverEntry;

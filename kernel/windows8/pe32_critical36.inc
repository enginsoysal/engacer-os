/* i386 RTL_CRITICAL_SECTION. The kernel serializes user context switches
 * on one CPU. Do not spin while the owner is descheduled. Use the same
 * process-local park queue as the x64 runtime. No guest pointers survive
 * across a scheduling boundary: on wake, repeat the immutable call stub. */
typedef struct {
 uint32_t debug;
 int32_t lock,recursion;
 uint32_t owner,semaphore,spin;
} critical36;
_Static_assert(sizeof(critical36)==24&&offsetof(critical36,owner)==12,"i386 critical section ABI");

static uint32_t pe32_critical36(trap_frame *frame,unsigned api,const uint32_t *a){
 uint64_t address=a[0];
 critical36 c={0};
 if(api==X86_CS_EX36&&(a[2]&~0x01000000u))return pe32_error1410(87,0);
 if(!address||!user_access142(address,sizeof(c),2))goto access;
 if(api==X86_CS_INIT36||api==X86_CS_SPIN36||api==X86_CS_EX36){
  c.lock=-1;
  if(api!=X86_CS_INIT36)c.spin=a[1];
  if(user8(address,&c,sizeof(c),1))goto access;
  return 1;
 }
 if(user8(address,&c,sizeof(c),0))goto access;
 uint32_t self=(uint32_t)thread_token142(current142);
 uint64_t key=address+offsetof(critical36,owner);
 unsigned wake=0;
 if(api==X86_CS_DELETE36){
  if(c.owner||c.recursion)goto ownership;
  memset(&c,0,sizeof(c));
 }else if(api==X86_CS_LEAVE36){
  if(c.owner!=self||c.recursion<=0)goto ownership;
  if(!--c.recursion){
   c.owner=0;c.lock=-1;wake=1;
  }
 }else if(api==X86_CS_ENTER36||api==X86_CS_TRY36){
  if(c.owner==self){
   if(c.recursion<=0||c.recursion==INT32_MAX)goto ownership;
   ++c.recursion;
  }else if(!c.owner){
   if(c.recursion||c.lock!=-1)goto ownership;
   c.owner=self;c.lock=0;c.recursion=1;
  }else{
   if(api==X86_CS_TRY36)return 0;
   thread142 *t=threads142+current142;
   t->state=T142_PARK;t->address=key;t->deadline=UINT64_MAX;t->alertable=0;
   context8=*frame;
   context8.rip=PE32_THUNKS1410+16u*X86_CS_ENTER36;
   w8_active=0;w8_escape();return 0;
  }
 }else return pe32_error1410(50,0);
 if(user8(address,&c,sizeof(c),1))goto access;
 if(wake){
  for(unsigned i=0;i<THREADS142;++i){
   thread142 *t=threads142+i;
   if(t->state==T142_PARK&&t->address==key)t->state=T142_READY;
  }
 }
 return 1;
ownership:
 finish8(0xc0000264u);return 0;
access:
 finish8(0xc0000005u);return 0;
}

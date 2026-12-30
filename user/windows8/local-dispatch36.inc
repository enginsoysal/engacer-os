/* Local UI dispatch only. No global, cross-thread or cross-process callbacks.
 * No kernel callback addresses. The client owns its registrations and frames. */
#if defined(__i386__)
#define LOCALABI36 WINAPI
#define local_tid36 bridge.tid
#define local_error36 bridge.error
static void *local_new36(unsigned n){return bridge.allocate(0,n,0x3000,4);}
static void local_delete36(void *p){bridge.release(p,0,0x8000);}
static int local_code36(uintptr_t p){return bridge.buffer(p,1,4);}
#else
#define LOCALABI36 MS
#define local_tid36 tid142
#define local_error36 last8
#define local_new36 alloc8
#define local_delete36 free8
static int local_code36(uintptr_t p){return !sys8(W8_SYS_ACCESS,p,1,4,0,0);}
#endif
typedef intptr_t (LOCALABI36 *local_proc36)(int,uintptr_t,intptr_t);
typedef struct local_node36 {
 struct local_node36 *next;
 local_proc36 proc;
 unsigned serial,kind;
} local_node36;
typedef struct {unsigned tid;local_node36 *head;unsigned kind,before;} local_chain36;
static local_chain36 local_chains36[16]; /* THREADS142. Low byte is the kernel slot. */
static unsigned local_generation36;
static local_chain36 *local_state36(void){
 unsigned tid=local_tid36(),i=tid&255u;
 if(i>=sizeof(local_chains36)/sizeof(*local_chains36))return 0;
 local_chain36 *c=local_chains36+i;
 if(c->tid!=tid){
  while(c->head){local_node36 *p=c->head;c->head=p->next;local_delete36(p);}
  *c=(local_chain36){.tid=tid};
 }
 return c;
}
static uintptr_t LOCALABI36 f_SetWindowsHookExW(int kind,local_proc36 proc,uintptr_t module,unsigned tid){
 (void)module; /* The procedure must already exist in the caller's own client. */
 if(!tid||tid!=local_tid36()){local_error36(5);return 0;}
 if(kind!=3&&kind!=4&&kind!=12){local_error36(50);return 0;}
 if(!proc||!local_code36((uintptr_t)proc)){local_error36(1426);return 0;}
 local_chain36 *c=local_state36();
 if(!c){local_error36(8);return 0;}
 local_node36 *node=local_new36(sizeof(*node));
 if(!node){local_error36(8);return 0;}
 unsigned old=__atomic_load_n(&local_generation36,__ATOMIC_RELAXED);
 for(;;){
  if(old>=0x00ffffffu){local_delete36(node);local_error36(1816);return 0;}
  if(__atomic_compare_exchange_n(&local_generation36,&old,old+1,0,__ATOMIC_RELAXED,__ATOMIC_RELAXED))break;
 }
 *node=(local_node36){c->head,proc,old+1,(unsigned)kind};c->head=node;
 return 0x56000000u|node->serial;
}
static int LOCALABI36 f_UnhookWindowsHookEx(uintptr_t token){
 local_chain36 *c=local_state36();
 if(c)for(local_node36 **at=&c->head;*at;at=&(*at)->next){
  local_node36 *p=*at;
  if((0x56000000u|p->serial)==token){*at=p->next;local_delete36(p);return 1;}
 }
 local_error36(1404);return 0;
}
/* Frames hold serials, never list addresses. Callbacks can remove themselves,
 * remove an older callback, or synchronously send a nested window message. */
static intptr_t local_step36(local_chain36 *c,unsigned kind,unsigned before,int code,uintptr_t wp,intptr_t lp){
 for(local_node36 *p=c->head;p;p=p->next){
  if(p->kind!=kind||p->serial>=before)continue;
  unsigned saved_kind=c->kind,saved_before=c->before;
  c->kind=kind;c->before=p->serial;
  intptr_t result=p->proc(code,wp,lp);
  c->kind=saved_kind;c->before=saved_before;
  return result;
 }
 return 0;
}
static intptr_t LOCALABI36 f_CallNextHookEx(uintptr_t unused,int code,uintptr_t wp,intptr_t lp){
 (void)unused;
 local_chain36 *c=local_state36();
 return c&&c->kind?local_step36(c,c->kind,c->before,code,wp,lp):0;
}
static void local_deliver36(unsigned kind,uintptr_t wp,void *data){
 local_chain36 *c=local_state36();
 if(c&&c->head)local_step36(c,kind,UINT32_MAX,0,wp,(intptr_t)data);
}
typedef struct {intptr_t lp;uintptr_t wp;unsigned msg;uintptr_t window;} local_sent36;
typedef struct {intptr_t result;local_sent36 sent;} local_done36;
_Static_assert(sizeof(local_sent36)==4*sizeof(uintptr_t)&&sizeof(local_done36)==5*sizeof(uintptr_t),"window message ABI");
#undef LOCALABI36
#undef local_tid36
#undef local_error36
#undef local_new36
#undef local_delete36

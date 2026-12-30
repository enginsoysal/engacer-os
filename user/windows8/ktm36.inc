/* Process-local transaction lifetime. Handles are monotonic within
 * the process. Terminal outcomes remain observable until CloseHandle.
 * Only unbound transactions are accepted here. No resource manager
 * may enlist until it has a working atomic publication path. */
enum {TX_ACTIVE36=1,TX_COMMITTED36=2,TX_ABORTED36=3};
typedef struct transaction36 {
 struct transaction36 *next;
 HANDLE handle;
 uint8_t id[16];
 uint64_t started;
 unsigned timeout,outcome,units;
 WCHAR description[];
} transaction36;
static lock142 tx_lock36;
static transaction36 *tx_head36;
static uint64_t tx_serial36;
static transaction36 *tx_find36(HANDLE handle){
 for(transaction36 *t=tx_head36;t;t=t->next)if(t->handle==handle){
  if(t->outcome==TX_ACTIVE36&&t->timeout!=UINT32_MAX&&
     f_GetTickCount64()-t->started>=t->timeout)t->outcome=TX_ABORTED36;
  return t;
 }
 return 0;
}
static HANDLE MS tx_create36(const void *security,const void *uow,unsigned options,
                              unsigned level,unsigned isolation,unsigned timeout,const WCHAR *description){
 if(security||uow||options||level||isolation){last8(50);return UINT64_MAX;}
 size_t len=description?wlen8(description):0;
 if(len>=UINT32_MAX){last8(87);return UINT64_MAX;}
 transaction36 *t=alloc8(sizeof(*t)+(len+1)*sizeof(WCHAR));
 if(!t){last8(8);return UINT64_MAX;}
 if(f_CoCreateGuid(t->id)){free8(t);last8(31);return UINT64_MAX;}
 t->units=(unsigned)len+1;
 if(len)memcpy(t->description,description,len*sizeof(WCHAR));
 t->description[len]=0;
 t->timeout=timeout?timeout:UINT32_MAX;
 t->started=f_GetTickCount64();
 t->outcome=TX_ACTIVE36;
 lock_enter142(&tx_lock36);
 if(tx_serial36==UINT64_C(0xffffffffffff)){
  lock_leave142(&tx_lock36);free8(t);last8(4);return UINT64_MAX;
 }
 HANDLE handle=UINT64_C(0x4b54000000000000)|++tx_serial36;
 t->handle=handle;t->next=tx_head36;tx_head36=t;
 lock_leave142(&tx_lock36);return handle;
}
static int tx_finish36(HANDLE handle,unsigned outcome){
 lock_enter142(&tx_lock36);
 transaction36 *t=tx_find36(handle);
 unsigned error=!t?6:t->outcome==TX_COMMITTED36?6705:
                t->outcome==TX_ABORTED36&&outcome==TX_COMMITTED36?6704:0;
 if(!error)t->outcome=outcome;
 lock_leave142(&tx_lock36);
 if(error)last8(error);
 return !error;
}
static int MS tx_commit36(HANDLE handle){return tx_finish36(handle,TX_COMMITTED36);}
static int MS tx_rollback36(HANDLE handle){return tx_finish36(handle,TX_ABORTED36);}
static int tx_close36(HANDLE handle){
 lock_enter142(&tx_lock36);
 transaction36 **p=&tx_head36;
 while(*p&&(*p)->handle!=handle)p=&(*p)->next;
 transaction36 *t=*p;
 if(t){
  if(t->outcome==TX_ACTIVE36)t->outcome=TX_ABORTED36;
  *p=t->next;
 }
 lock_leave142(&tx_lock36);
 if(!t){last8(6);return 0;}
 free8(t);return 1;
}
static int MS tx_id36(HANDLE handle,void *out){
 if(!out){last8(87);return 0;}
 lock_enter142(&tx_lock36);
 transaction36 *t=tx_find36(handle);
 if(t)memcpy(out,t->id,16);
 lock_leave142(&tx_lock36);
 if(!t)last8(6);
 return t!=0;
}
static int MS tx_info36(HANDLE handle,unsigned *outcome,unsigned *level,unsigned *flags,
                        unsigned *timeout,unsigned capacity,WCHAR *description){
 lock_enter142(&tx_lock36);
 transaction36 *t=tx_find36(handle);
 unsigned error=!t?6:description&&capacity<t->units?234:0;
 if(!error){
  if(outcome)*outcome=t->outcome;
  if(level)*level=0;
  if(flags)*flags=0;
  if(timeout)*timeout=t->timeout;
  if(description)memcpy(description,t->description,t->units*sizeof(WCHAR));
 }
 lock_leave142(&tx_lock36);
 if(error)last8(error);
 return !error;
}

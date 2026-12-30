/* UCRT per-module termination tables are opaque to callers. Keep the
 * three pointer slots in the ABI and use process-local native allocations.
 * Never hold the list lock while calling user initializers or finalizers. */
typedef struct { uint64_t *first,*next,*end; } crt_exit_table36;
static lock142 crt_exit_lock36;
static int crt_table_access36(crt_exit_table36 *t){
 return t&&!sys8(W8_SYS_ACCESS,(uintptr_t)t,sizeof(*t),3,0,0);
}
static int crt_table_valid36(const crt_exit_table36 *t){
 if(!t->first)return !t->next&&!t->end;
 uintptr_t start=(uintptr_t)t->first,next=(uintptr_t)t->next,end=(uintptr_t)t->end;
 if(next<start||end<next||end==start||((next-start)|(end-start))%8)return 0;
 size_t size=allocation_size8(t->first);
 return size!=SIZE_MAX&&size>=end-start;
}
static int MS crt_table_init36(crt_exit_table36 *t){
 if(!crt_table_access36(t))return -1;
 lock_enter142(&crt_exit_lock36);
 int valid=crt_table_valid36(t);
 if(valid&&!t->first){
  uint64_t *block=alloc8(8*sizeof(uint64_t));
  if(!block)valid=0;
  else{t->first=t->next=block;t->end=block+8;}
 }
 lock_leave142(&crt_exit_lock36);
 return valid?0:-1;
}
static int MS crt_table_register36(crt_exit_table36 *t,uint64_t fn){
 if(!fn||!crt_table_access36(t))return -1;
 lock_enter142(&crt_exit_lock36);
 int ok=crt_table_valid36(t);
 if(ok&&t->next==t->end){
  size_t used=t->first?(size_t)(t->next-t->first):0;
  size_t cap=used?used*2:8;
  uint64_t *block=cap<=SIZE_MAX/sizeof(uint64_t)?realloc8(t->first,cap*sizeof(uint64_t)):0;
  if(!block)ok=0;
  else{t->first=block;t->next=block+used;t->end=block+cap;}
 }
 if(ok)*t->next++=fn;
 lock_leave142(&crt_exit_lock36);
 return ok?0:-1;
}
static int MS crt_table_execute36(crt_exit_table36 *t){
 if(!crt_table_access36(t))return -1;
 for(;;){
  lock_enter142(&crt_exit_lock36);
  if(!crt_table_valid36(t)){lock_leave142(&crt_exit_lock36);return -1;}
  if(t->next==t->first){
   uint64_t *block=t->first;
   t->first=t->next=t->end=0;
   lock_leave142(&crt_exit_lock36);
   if(block)free8(block);
   return 0;
  }
  uint64_t fn=*--t->next;
  lock_leave142(&crt_exit_lock36);
  if(fn)((void(MS*)(void))(uintptr_t)fn)();
 }
}
static crt_exit_table36 process_exit36;
static int MS crt_atexit36(uint64_t fn){
 return crt_table_register36(&process_exit36,fn);
}

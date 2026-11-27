/* AMD64 public 16-byte SLIST ABI, implemented with real atomic exchange.
 * No hidden allocation or per-list lock. */
typedef struct {uint64_t low,high;} slist_header147;
static slist_header147 *slist_head147(void*head){
 if(!head||((uintptr_t)head&15))fail8("A Windows SLIST header is not 16-byte aligned.");
 return head;
}
static void MS f_InitializeSListHead(void*head){slist_header147*h=slist_head147(head);h->low=h->high=0;}
static int slist_exchange147(slist_header147*h,uint64_t*low,uint64_t*high,uint64_t next_low,uint64_t next_high){
 unsigned char success;uint64_t a=*low,d=*high;
 __asm__ volatile("lock cmpxchg16b %1; sete %0":"=qm"(success),"+m"(*h),"+a"(a),"+d"(d):"b"(next_low),"c"(next_high):"cc","memory");
 *low=a;*high=d;return success;
}
static slist_header147 slist_snapshot1411(slist_header147 *header){
 slist_header147 value={0};
 slist_exchange147(header,&value.low,&value.high,0,0);
 return value;
}
static uint64_t slist_mutation1411(uint64_t low,unsigned depth){
 return ((low+UINT64_C(65536))&~UINT64_C(65535))|(depth&65535u);
}
static void *MS f_InterlockedFlushSList(void*head){
 slist_header147*h=slist_head147(head);
 if(!f_IsProcessorFeaturePresent(14))fail8("The AMD64 SLIST profile requires CMPXCHG16B.");
 slist_header147 snapshot=slist_snapshot1411(h);
 uint64_t low=snapshot.low,high=snapshot.high;
 for(;;){
  uint64_t first=high&~UINT64_C(15);if(!first)return 0;
  uint64_t sequence=slist_mutation1411(low,0);
  if(slist_exchange147(h,&low,&high,sequence,high&15))return(void*)(uintptr_t)first;
 }
}
#ifdef ENGINE_M14
static void *MS f_InterlockedPushEntrySList(void *head,void *entry){
 slist_header147 *header=slist_head147(head);
 if(!entry||((uintptr_t)entry&15))fail8("A Windows SLIST entry is not 16-byte aligned.");
 if(!f_IsProcessorFeaturePresent(14))fail8("The AMD64 SLIST profile requires CMPXCHG16B.");
 slist_header147 snapshot=slist_snapshot1411(header);
 for(;;){
  uint64_t first=snapshot.high&~UINT64_C(15);
  *(uint64_t *)entry=first;
  uint64_t low=slist_mutation1411(snapshot.low,(unsigned)snapshot.low+1);
  uint64_t high=(uintptr_t)entry|(snapshot.high&15);
  if(slist_exchange147(header,&snapshot.low,&snapshot.high,low,high))
   return (void*)(uintptr_t)first;
 }
}
static void *MS f_InterlockedPopEntrySList(void *head){
 slist_header147 *header=slist_head147(head);
 if(!f_IsProcessorFeaturePresent(14))fail8("The AMD64 SLIST profile requires CMPXCHG16B.");
 slist_header147 snapshot=slist_snapshot1411(header);
 for(;;){
  uint64_t first=snapshot.high&~UINT64_C(15),next=0;
  if(!first)return 0;
  /* A competing pop may have released this entry's mapping. */
  w8_process_read1411 request={first,(uintptr_t)&next,sizeof(next),0};
  if((int64_t)sys8(W8_SYS_PROCESSES148,UINT64_MAX,4,(uintptr_t)&request,0,0)<0){
   slist_header147 current=slist_snapshot1411(header);
   if(current.low==snapshot.low&&current.high==snapshot.high)
    fail8("A Windows SLIST entry could not be read.");
   snapshot=current;
   continue;
  }
  uint64_t low=slist_mutation1411(snapshot.low,(unsigned)snapshot.low-1);
  uint64_t high=(next&~UINT64_C(15))|(snapshot.high&15);
  if(slist_exchange147(header,&snapshot.low,&snapshot.high,low,high))
   return (void*)(uintptr_t)first;
 }
}
#endif

/* Report the same single processor exposed by the scheduler and affinity APIs. */
typedef struct {uint16_t group;uint8_t number,reserved;} processor_number1411;
typedef struct {
 unsigned relationship,bytes;
 union {
  struct {uint32_t node_or_flags;uint8_t reserved[18];uint16_t count;group_affinity1411 affinity;} processor;
  struct {uint16_t maximum,active;uint8_t reserved[20],maximum_cpus,active_cpus;
          uint8_t cpu_reserved[38];uint64_t mask;} group;
 } data;
} topology1411;

static unsigned short MS f_GetActiveProcessorGroupCount(void){return 1;}
static void MS f_GetCurrentProcessorNumberEx(processor_number1411 *out){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0))
  fail8("GetCurrentProcessorNumberEx requires a writable processor number.");
 *out=(processor_number1411){0};
}
static int MS f_GetThreadIdealProcessorEx(HANDLE thread,processor_number1411 *out){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)){last8(998);return 0;}
 if(!active_affinity_thread1411(thread)){last8(6);return 0;}
 *out=(processor_number1411){0};
 return 1;
}
static int MS f_SetThreadIdealProcessorEx(HANDLE thread,const processor_number1411 *input,
                                          processor_number1411 *previous){
 if(!input||sys8(W8_SYS_ACCESS,(uintptr_t)input,sizeof(*input),1,0,0)||
    (previous&&sys8(W8_SYS_ACCESS,(uintptr_t)previous,sizeof(*previous),2,0,0))){
  last8(998);return 0;
 }
 if(input->group||input->number||input->reserved){last8(87);return 0;}
 if(!active_affinity_thread1411(thread)){last8(6);return 0;}
 if(previous)*previous=(processor_number1411){0};
 return 1;
}
static int MS f_GetNumaProcessorNodeEx(const processor_number1411 *input,uint16_t *node){
 if(!input||!node||sys8(W8_SYS_ACCESS,(uintptr_t)input,sizeof(*input),1,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)node,sizeof(*node),2,0,0)){last8(998);return 0;}
 if(input->group||input->number||input->reserved){last8(87);return 0;}
 *node=0;
 return 1;
}
static int MS f_GetThreadGroupAffinity(HANDLE thread,group_affinity1411 *out){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)){last8(998);return 0;}
 if(!active_affinity_thread1411(thread)){last8(6);return 0;}
 *out=(group_affinity1411){.mask=1};
 return 1;
}
static int MS f_GetProcessGroupAffinity(HANDLE process,uint16_t *count,uint16_t *groups){
 int64_t id=(int64_t)sys8(W8_SYS_PROCESS_ID,process,0,0,0,0);
 if(id<0){last8(id==-1?6:(unsigned)-id);return 0;}
 if(!count||sys8(W8_SYS_ACCESS,(uintptr_t)count,sizeof(*count),3,0,0)){last8(998);return 0;}
 unsigned capacity=*count;
 *count=1;
 if(!capacity){last8(122);return 0;}
 if(!groups||sys8(W8_SYS_ACCESS,(uintptr_t)groups,sizeof(*groups),2,0,0)){last8(998);return 0;}
 groups[0]=0;
 return 1;
}
static int MS f_GetLogicalProcessorInformationEx(unsigned relationship,void *out,unsigned *bytes){
 static const topology1411 entries[]={
  {.relationship=0,.bytes=48,.data.processor={.count=1,.affinity={.mask=1}}},
  {.relationship=1,.bytes=48,.data.processor={.count=1,.affinity={.mask=1}}},
  {.relationship=3,.bytes=48,.data.processor={.count=1,.affinity={.mask=1}}},
  {.relationship=4,.bytes=80,.data.group={.maximum=1,.active=1,.maximum_cpus=1,.active_cpus=1,.mask=1}}
 };
 _Static_assert(sizeof(topology1411)==80&&offsetof(topology1411,data.processor.affinity)==32,
                "Win64 processor topology ABI");
 if(!bytes||sys8(W8_SYS_ACCESS,(uintptr_t)bytes,sizeof(*bytes),3,0,0)){last8(998);return 0;}
 unsigned capacity=*bytes,required=0;
 for(unsigned i=0;i<sizeof(entries)/sizeof(*entries);++i)
  if(relationship==0xffffu||relationship==entries[i].relationship)required+=entries[i].bytes;
 if(!required){last8(87);return 0;}
 *bytes=required;
 if(!out||capacity<required){last8(122);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)out,required,2,0,0)){last8(998);return 0;}
 uint8_t *cursor=out;
 for(unsigned i=0;i<sizeof(entries)/sizeof(*entries);++i)
  if(relationship==0xffffu||relationship==entries[i].relationship){
   memcpy(cursor,entries+i,entries[i].bytes);
   cursor+=entries[i].bytes;
  }
 return 1;
}

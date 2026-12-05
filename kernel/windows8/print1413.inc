/* Each Windows process owns its printer handle and staged document pages. */
#define PRINT_PAGES1413 16u
static struct print_job1413 {
 uint64_t owner,handle,pages[PRINT_PAGES1413];
 unsigned bytes,job,submitted,remote,operation,cancelled;
 char uri[1024];
} print_jobs1413[SPACES142];
typedef struct {uint16_t staged[128],submitted[128];} print_titles1413_data;
static print_titles1413_data *print_titles1413[SPACES142];
static uint64_t printer_handle1413;
static uint32_t printer_request1413;

static unsigned next_print_request1413(void){
 printer_request1413=(printer_request1413%0x7fffffffu)+1;
 return printer_request1413;
}

static void clear_document1413(struct print_job1413 *job){
 for(unsigned i=0;i<PRINT_PAGES1413;++i)if(job->pages[i]){
  page_free(job->pages[i]);
  job->pages[i]=0;
 }
 job->job=job->bytes=0;
 print_titles1413_data *titles=print_titles1413[active_space142];
 if(titles)memset(titles->staged,0,sizeof(titles->staged));
}

static void release_printer1413(void){
 struct print_job1413 *job=print_jobs1413+active_space142;
 if(!job->owner)return;
 ipp1413_release(job->owner);
 clear_document1413(job);
 memset(job,0,sizeof(*job));
 if(print_titles1413[active_space142]){
  page_free((uintptr_t)print_titles1413[active_space142]);
  print_titles1413[active_space142]=0;
 }
}

static unsigned read_print1413(void *context,uint64_t offset,void *output,unsigned bytes){
 struct print_job1413 *job=context;
 if(offset>job->bytes||bytes>job->bytes-offset)return 1;
 uint8_t *destination=output;
 while(bytes){
  unsigned at=(unsigned)offset%4096;
  unsigned count=4096-at;
  if(count>bytes)count=bytes;
  memcpy(destination,(const uint8_t *)(uintptr_t)job->pages[offset/4096]+at,count);
  destination+=count;offset+=count;bytes-=count;
 }
 return 0;
}

static int64_t printer_call1413(uint64_t op,uint64_t handle,uint64_t pointer,uint64_t size){
 struct print_job1413 *job=print_jobs1413+active_space142;
 uint64_t owner=input8.process_id;
 if(op==W8_PRINT_OPEN1413){
  if(handle||!pointer||size||job->owner)return -87;
  char uri[1024];
  if(string8(pointer,uri,sizeof(uri)))return -998;
  if(length8(uri)<8||memcmp(uri,"ipps://",7))return -1801;
  copy8(job->uri,uri,sizeof(job->uri));
  job->owner=owner;
  job->handle=++printer_handle1413|UINT64_C(0x1400000000000000);
  return (int64_t)job->handle;
 }
 if(!handle||job->handle!=handle||job->owner!=owner)return -6;
 if(op==W8_PRINT_QUERY1413||op==W8_PRINT_DELETE1413){
  if(pointer||!size||size!=job->submitted||!job->remote)return -87;
  if(job->operation||job->cancelled)return -170;
  unsigned operation=op==W8_PRINT_QUERY1413?IPP1413_GET_JOB_ATTRIBUTES:IPP1413_CANCEL_JOB;
  if(ipp1413_start(owner,job->uri,operation,next_print_request1413(),job->remote,0,0,0,0,0))return -1117;
  job->operation=operation;
  return 0;
 }
 print_titles1413_data *titles=print_titles1413[active_space142];
 if(op==W8_PRINT_METADATA1413){
  if(!pointer||!size||size!=job->submitted||!job->remote)return -87;
  w8_print_metadata1413 data={0};
  memcpy(data.title,titles->submitted,sizeof(data.title));
  memcpy(data.queue,job->uri,sizeof(data.queue));
  return user8(pointer,&data,sizeof(data),1)?-998:0;
 }
 if(op!=W8_PRINT_WRITE1413&&op!=W8_PRINT_START1413&&(pointer||size))return -87;
 if(op==W8_PRINT_CLOSE1413){release_printer1413();return 0;}
 if(op==W8_PRINT_ABORT1413){
  if(job->operation)job->cancelled=1;
  ipp1413_release(owner);
  job->operation=0;
  clear_document1413(job);
  return 0;
 }
 if(op==W8_PRINT_START1413){
  if(job->job||job->operation||job->cancelled)return -170;
  uint16_t title[128]={0};
  if(!pointer||!size||size>sizeof(title)||size%sizeof(title[0]))return -87;
  if(user8(pointer,title,(unsigned)size,0))return -998;
  if(title[size/sizeof(title[0])-1])return -87;
  if(!titles){
   titles=(print_titles1413_data *)(uintptr_t)page_alloc();
   if(!titles)return -8;
   memset(titles,0,sizeof(*titles));
   print_titles1413[active_space142]=titles;
  }
  memcpy(titles->staged,title,sizeof(title));
  return job->job=next_print_request1413();
 }
 if(op==W8_PRINT_RESULT1413){
  if(job->cancelled){job->cancelled=0;return -995;}
  if(!job->operation)return -87;
  ipp1413_reply reply;
  unsigned state=ipp1413_status(owner,&reply);
  if(state>=IPP1413_RESOLVING&&state<=IPP1413_RECEIVING)return 1;
  unsigned operation=job->operation,accepted=state==IPP1413_COMPLETE&&reply.status_code<=2;
  job->operation=0;
  ipp1413_release(owner);
  if(operation==IPP1413_PRINT_JOB){
   if(accepted&&reply.job_id){
    job->submitted=job->job;job->remote=reply.job_id;
    memcpy(titles->submitted,titles->staged,sizeof(titles->submitted));
   }
   clear_document1413(job);
   return accepted&&reply.job_id?0:-1117;
  }
  if(!accepted)return -1117;
  if(operation==IPP1413_GET_JOB_ATTRIBUTES)
   return reply.job_id==job->remote&&reply.job_state?(int64_t)reply.job_state:-1117;
  job->submitted=job->remote=0;
  return 0;
 }
 if(!job->job)return -87;
 unsigned state=ipp1413_status(owner,0);
 if(op==W8_PRINT_WRITE1413){
  if(state!=IPP1413_IDLE)return -170;
  if(size>PRINT_PAGES1413*4096u-job->bytes)return -1816;
  unsigned written=0;
  while(written<size){
   unsigned offset=job->bytes+written,index=offset/4096,at=offset%4096;
   unsigned chunk=4096-at;
   if(chunk>size-written)chunk=(unsigned)(size-written);
   if(!job->pages[index]&&!(job->pages[index]=page_alloc()))return -8;
   if(user8(pointer+written,(uint8_t *)(uintptr_t)job->pages[index]+at,chunk,0))return -998;
   written+=chunk;
  }
  job->bytes+=written;
  return written;
 }
 if(op==W8_PRINT_END1413){
  if(state!=IPP1413_IDLE)return -170;
  if(job->bytes<5||memcmp((const void *)(uintptr_t)job->pages[0],"%PDF-",5))return -1804;
  const uint16_t *title=titles->staged;
  unsigned units=0,at=0,used=0;
  char name[256];
  while(title[units])++units;
  while(at<units){
   uint32_t codepoint;
   if(!decode_utf16_143(title,units,&at,&codepoint)||
      !encode_utf8_143(codepoint,name,sizeof(name)-1,&used))return -1113;
  }
  name[used]=0;
  if(ipp1413_start(owner,job->uri,IPP1413_PRINT_JOB,job->job,0,"application/pdf",name,
                   job->bytes,read_print1413,job))return -1117;
  job->operation=IPP1413_PRINT_JOB;
  return 0;
 }
 return -87;
}

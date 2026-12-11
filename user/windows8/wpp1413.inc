/* Private WPP default log for the loaded x64 driver. Replay targets the app's
 * diagnostic output with the supplied session identifier. There is no ETW broker. */
enum { WPP1413_RECORDS=16, WPP1413_BYTES=256, WPP1413_FIELDS=16 };
typedef struct {
 uint64_t context;
 uint16_t verbose, reserved;
} wpp1413_control_tail;
typedef struct {
 uint32_t size;
 uint8_t enabled;
 uint32_t timestamp, precise;
} wpp1413_settings;
typedef struct {
 uint64_t timestamp;
 uint32_t flags;
 uint16_t message, bytes;
 uint8_t level, fields;
 uint16_t lengths[WPP1413_FIELDS];
 uint8_t guid[16], data[WPP1413_BYTES];
} wpp1413_record;
typedef struct {
 uint32_t size,tag,bytes,error_bytes;
 uint64_t append_value;
 uint8_t append_set;
 uint32_t identifier_bytes;
 char identifier[16];
 uint32_t timestamp,precise;
} wpp1413_create;
typedef struct {
 wpp1413_record *records;
 unsigned capacity,budget,used,next,count;
} wpp1413_ring;
typedef struct {
 uint64_t context;
 unsigned timestamp;
 wpp1413_ring ordinary,error;
} wpp1413_custom;
_Static_assert(sizeof(wpp1413_settings)==16,"x64 recorder settings");
_Static_assert(sizeof(wpp1413_create)==56,"x64 recorder log settings");
static lock142 wpp_lock1413;
static uint64_t wpp_generation1413;
static struct {
 wpp1413_control_tail *control;
 uint64_t context;
 unsigned enabled, timestamp, next, count;
 wpp1413_record *records;
} wpp1413;
static wpp1413_custom wpp_custom1413[8];

static void wpp_ring_close1413(wpp1413_ring *ring){
 if(ring->records)free8(ring->records);
 memset(ring,0,sizeof(*ring));
}

static unsigned wpp_ring_open1413(wpp1413_ring *ring,unsigned budget){
 if(!budget)return 1;
 unsigned capacity=budget/offsetof(wpp1413_record,data);
 if(!capacity)return 0;
 ring->records=calloc8(capacity,sizeof(*ring->records));
 if(!ring->records)return 0;
 ring->capacity=capacity;
 ring->budget=budget;
 return 1;
}

static void wpp_custom_close1413(wpp1413_custom *log){
 log->context=0;
 wpp_ring_close1413(&log->error);
 wpp_ring_close1413(&log->ordinary);
}

static void MS wpp_start1413(void *control,wdm1413_driver_object *driver,
 const wdm1413_unicode_string *registry){
 if(driver_execution_level1413()||!driver||driver!=wdf1413.driver||
    !wdf_registry_matches1413(registry)||!wdf_image_access1413(control,0x4c,1))return;
 wpp1413_control_tail *tail=(void *)((uint8_t *)control+0x40);
 if(!wdf_image_access1413(tail,12,2))return;
 lock_enter142(&wpp_lock1413);
 if(!wpp1413.control){
  wpp1413.records=calloc8(WPP1413_RECORDS,sizeof(*wpp1413.records));
  if(!wpp1413.records){
   lock_leave142(&wpp_lock1413);
   return;
  }
  wpp1413.control=tail;
  wpp1413.context=++wpp_generation1413;
  wpp1413.enabled=1;
  tail->context=wpp1413.context;
  tail->verbose=tail->reserved=0;
 }
 lock_leave142(&wpp_lock1413);
}

static void wpp_clear1413(void){
 for(unsigned i=0;i<8;++i)wpp_custom_close1413(&wpp_custom1413[i]);
 if(wpp1413.control){
  wpp1413.control->context=0;
  wpp1413.control->verbose=wpp1413.control->reserved=0;
 }
 if(wpp1413.records)free8(wpp1413.records);
 memset(&wpp1413,0,sizeof(wpp1413));
}

static int32_t MS wpp_create1413(const void *control,const wpp1413_create *settings,uint64_t *result){
 const int32_t invalid=(int32_t)0xc000000du,resources=(int32_t)0xc000009au;
 if(driver_execution_level1413()||!interface_access1413(settings,48,1)||
    !interface_access1413(result,sizeof(*result),2))return invalid;
 unsigned version=settings->size,bytes=settings->bytes,error=settings->error_bytes,timestamp=0;
 unsigned overhead=offsetof(wpp1413_record,data);
 if((version!=48&&version!=56)||settings->identifier_bytes>16||
    bytes>8192||error>bytes||bytes-error<overhead||(error&&error<overhead))return invalid;
 if(version==56){
  if(!interface_access1413(settings,56,1)||settings->timestamp>2||settings->precise>2)return invalid;
  if(settings->timestamp==1)timestamp=settings->precise==1?2:1;
 }
 lock_enter142(&wpp_lock1413);
 int32_t status=invalid;
 if(wpp1413.control&&control==(uint8_t *)wpp1413.control-0x40){
  status=resources;
  for(unsigned i=0;i<8;++i){
   wpp1413_custom *log=&wpp_custom1413[i];
   if(log->context)continue;
   if(wpp_ring_open1413(&log->ordinary,bytes-error)&&wpp_ring_open1413(&log->error,error)){
    log->context=++wpp_generation1413;
    log->timestamp=timestamp;
    *result=log->context;
    status=0;
   }else wpp_custom_close1413(log);
   break;
  }
 }
 lock_leave142(&wpp_lock1413);
 return status;
}

static void MS wpp_delete1413(const void *control,uint64_t context){
 if(!context||driver_execution_level1413())return;
 lock_enter142(&wpp_lock1413);
 if(wpp1413.control&&control==(uint8_t *)wpp1413.control-0x40){
  for(unsigned i=0;i<8;++i)
   if(wpp_custom1413[i].context==context){wpp_custom_close1413(&wpp_custom1413[i]);break;}
 }
 lock_leave142(&wpp_lock1413);
}

static void MS wpp_stop1413(void *control,wdm1413_driver_object *driver){
 if(driver_execution_level1413()||!driver||driver!=wdf1413.driver||
    !wdf_image_access1413(control,0x4c,1))return;
 lock_enter142(&wpp_lock1413);
 if(wpp1413.control==(void *)((uint8_t *)control+0x40))wpp_clear1413();
 lock_leave142(&wpp_lock1413);
}

static void MS wpp_configure1413(const void *control,const wpp1413_settings *settings){
 if(driver_execution_level1413()||!interface_access1413(settings,8,1))return;
 unsigned size=settings->size, timestamp=0;
 if(size!=8&&size!=16)return;
 if(size==16){
  if(!interface_access1413(settings,16,1)||settings->timestamp>2||settings->precise>2)return;
  if(settings->timestamp==1)timestamp=settings->precise==1?2:1;
 }
 lock_enter142(&wpp_lock1413);
 if(wpp1413.control&&control==(uint8_t *)wpp1413.control-0x40){
  wpp1413.enabled=settings->enabled!=0;
  wpp1413.timestamp=timestamp;
  if(!wpp1413.enabled){
   wpp1413.next=wpp1413.count=0;
   memset(wpp1413.records,0,WPP1413_RECORDS*sizeof(*wpp1413.records));
  }
 }
 lock_leave142(&wpp_lock1413);
}

static int32_t MS wpp_trace1413(uint64_t context,uint8_t level,uint32_t flags,
 const void *guid,unsigned message,...){
 const int32_t invalid=(int32_t)0xc000000du;
 if(!context||driver_execution_level1413()||!interface_access1413(guid,16,1))return invalid;
 wpp1413_record entry={0};
 entry.level=level;
 entry.flags=flags;
 entry.message=message;
 memcpy(entry.guid,guid,sizeof(entry.guid));
 __builtin_ms_va_list args;
 __builtin_ms_va_start(args,message);
 unsigned valid=1;
 for(;;){
  const void *data=__builtin_va_arg(args,const void *);
  if(!data)break;
  size_t size=__builtin_va_arg(args,size_t);
  if(entry.fields==WPP1413_FIELDS||size>sizeof(entry.data)-entry.bytes||
     (size&&!interface_access1413(data,size,1))){valid=0;break;}
  if(size)memcpy(entry.data+entry.bytes,data,size);
  entry.lengths[entry.fields++]=(uint16_t)size;
  entry.bytes+=(uint16_t)size;
 }
 __builtin_ms_va_end(args);
 if(!valid)return invalid;
 lock_enter142(&wpp_lock1413);
 unsigned timestamp=wpp1413.timestamp;
 wpp1413_ring *ring=0;
 if(context!=wpp1413.context){
  for(unsigned i=0;i<8;++i){
   wpp1413_custom *log=&wpp_custom1413[i];
   if(log->context!=context)continue;
   ring=(level<=2&&log->error.capacity)?&log->error:&log->ordinary;
   timestamp=log->timestamp;
   break;
  }
 }
 int32_t status=0;
 if(timestamp)entry.timestamp=sys8(W8_SYS_TIME,1,0,0,0,0);
 if(timestamp==1)entry.timestamp-=entry.timestamp%10000;
 if(ring){
  unsigned overhead=offsetof(wpp1413_record,data),bytes=overhead+entry.bytes;
  if(bytes>ring->budget)status=(int32_t)0x80000005u;
  else{
   while(ring->used>ring->budget-bytes||ring->count==ring->capacity){
    unsigned oldest=(ring->next+ring->capacity-ring->count)%ring->capacity;
    ring->used-=overhead+ring->records[oldest].bytes;
    --ring->count;
   }
   ring->records[ring->next]=entry;
   ring->next=(ring->next+1)%ring->capacity;
   ring->used+=bytes;
   ++ring->count;
  }
 }else if(context==wpp1413.context&&wpp1413.enabled){
  wpp1413.records[wpp1413.next]=entry;
  wpp1413.next=(wpp1413.next+1)%WPP1413_RECORDS;
  if(wpp1413.count<WPP1413_RECORDS)wpp1413.count++;
 }else status=(int32_t)0xc0000001u;
 lock_leave142(&wpp_lock1413);
 return status;
}

static char *wpp_hex1413(char *out,uint64_t value,unsigned digits){
 static const char hex[]="0123456789abcdef";
 while(digits)*out++=hex[(value>>(--digits*4))&15];
 return out;
}

static void wpp_replay_ring1413(const wpp1413_record *records,unsigned capacity,
 unsigned next,unsigned count,uint64_t session,uint8_t level){
 if(!count)return;
 unsigned first=(next+capacity-count)%capacity;
 for(unsigned i=0;i<count;i++){
   const wpp1413_record *entry=&records[(first+i)%capacity];
   if(level&&entry->level>level)continue;
   char line[700]="WPP ";
   char *out=wpp_hex1413(line+4,session,16);
   *out++=' '; out=wpp_hex1413(out,entry->timestamp,16);
   *out++=' '; out=wpp_hex1413(out,entry->flags,8);
   *out++=' '; out=wpp_hex1413(out,entry->level,2);
   *out++=' '; out=wpp_hex1413(out,entry->message,4);
   *out++=' ';
   for(unsigned j=0;j<sizeof(entry->guid);j++)out=wpp_hex1413(out,entry->guid[j],2);
   unsigned offset=0;
   for(unsigned j=0;j<entry->fields;j++){
    *out++=' ';
    for(unsigned k=0;k<entry->lengths[j];k++)out=wpp_hex1413(out,entry->data[offset++],2);
   }
   *out++='\n';
   if((int64_t)sys8(W8_SYS_OUTPUT,(uintptr_t)line,out-line,0,0,0)!=out-line)break;
 }
}

static void MS wpp_replay1413(const void *control,uint64_t session,uint32_t flags,uint8_t level){
 if(!control||!session||flags!=0x40000000u||driver_execution_level1413())return;
 lock_enter142(&wpp_lock1413);
 if(wpp1413.control&&control==(uint8_t *)wpp1413.control-0x40){
  if(wpp1413.enabled)wpp_replay_ring1413(wpp1413.records,WPP1413_RECORDS,wpp1413.next,wpp1413.count,session,level);
  for(unsigned i=0;i<8;++i){
   const wpp1413_custom *log=&wpp_custom1413[i];
   if(!log->context)continue;
   const wpp1413_ring *ordinary=&log->ordinary,*error=&log->error;
   wpp_replay_ring1413(ordinary->records,ordinary->capacity,ordinary->next,ordinary->count,session,level);
   wpp_replay_ring1413(error->records,error->capacity,error->next,error->count,session,level);
  }
 }
 lock_leave142(&wpp_lock1413);
}

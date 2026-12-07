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
_Static_assert(sizeof(wpp1413_settings)==16,"x64 recorder settings");
static lock142 wpp_lock1413;
static uint64_t wpp_generation1413;
static struct {
 wpp1413_control_tail *control;
 uint64_t context;
 unsigned enabled, timestamp, next, count;
 wpp1413_record *records;
} wpp1413;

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
 if(wpp1413.control){
  wpp1413.control->context=0;
  wpp1413.control->verbose=wpp1413.control->reserved=0;
 }
 if(wpp1413.records)free8(wpp1413.records);
 memset(&wpp1413,0,sizeof(wpp1413));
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
 if(context!=wpp1413.context||!wpp1413.enabled){
  lock_leave142(&wpp_lock1413);
  return (int32_t)0xc0000001u;
 }
 if(wpp1413.timestamp)entry.timestamp=sys8(W8_SYS_TIME,1,0,0,0,0);
 if(wpp1413.timestamp==1)entry.timestamp-=entry.timestamp%10000;
 wpp1413.records[wpp1413.next]=entry;
 wpp1413.next=(wpp1413.next+1)%WPP1413_RECORDS;
 if(wpp1413.count<WPP1413_RECORDS)wpp1413.count++;
 lock_leave142(&wpp_lock1413);
 return 0;
}

static char *wpp_hex1413(char *out,uint64_t value,unsigned digits){
 static const char hex[]="0123456789abcdef";
 while(digits)*out++=hex[(value>>(--digits*4))&15];
 return out;
}

static void MS wpp_replay1413(const void *control,uint64_t session,uint32_t flags,uint8_t level){
 if(!control||!session||flags!=0x40000000u||driver_execution_level1413())return;
 lock_enter142(&wpp_lock1413);
 if(wpp1413.control&&control==(uint8_t *)wpp1413.control-0x40&&wpp1413.enabled){
  unsigned first=(wpp1413.next+WPP1413_RECORDS-wpp1413.count)%WPP1413_RECORDS;
  for(unsigned i=0;i<wpp1413.count;i++){
   const wpp1413_record *entry=&wpp1413.records[(first+i)%WPP1413_RECORDS];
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
 lock_leave142(&wpp_lock1413);
}

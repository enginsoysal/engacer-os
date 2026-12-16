/* Local raw-count performance data from the kernel page and volume accounting. */
#define PERF_MORE147 0x800007d2u
#define PERF_EMPTY147 0x800007d5u
#define PERF_MISSING147 0xc0000bb9u
#define PERF_BAD147 0xc0000bbcu
#define PERF_ARG147 0xc0000bbdu
typedef struct {unsigned status,low,high,pad;uint64_t first,second;unsigned count,padding;} raw147;
typedef struct {unsigned status,pad;uint64_t value;} formatted147;
typedef struct {
 unsigned length,type,version,status,scale,default_scale;
 uint64_t user,query_user;
 WCHAR *path,*machine,*object,*instance,*parent;
 unsigned index,pad;
 WCHAR *counter,*description;
} perf_info147;
_Static_assert(sizeof(perf_info147)==104&&sizeof(raw147)==40,"Win64 PDH record layout");
static const WCHAR *const paths147[]={
 u"\\Memory\\Available Bytes",u"\\Memory\\Available MBytes",
 u"\\LogicalDisk(_Total)\\Free Megabytes",u"\\LogicalDisk(*)\\Free Megabytes"
};
typedef struct {HANDLE id,query;uint64_t user;unsigned kind;raw147 sample;} meter147;
static meter147 meters147[64];
static unsigned serial_perf147;
static lock142 perf_lock147;
static meter147 *meter_find147(HANDLE id){
 meter147 *m=meters147+(id&63);
 return id&&m->id==id?m:0;
}
static unsigned perf_leave147(unsigned status){lock_leave142(&perf_lock147);return status;}
static unsigned perf_path147(const WCHAR *path){
 for(unsigned k=0;k<4;k++){
  unsigned n=wlen8(paths147[k])+1;
  if(!access_wsa147(path,n*2,1))continue;
  unsigned i=0;
  while(i<n&&path[i]<128&&lower8(path[i])==lower8(paths147[k][i]))i++;
  if(i==n)return k;
 }
 return 4;
}
static unsigned MS f_PdhValidatePathW(const WCHAR *path){
 return perf_path147(path)<4?0:PERF_MISSING147;
}
static unsigned perf_new147(HANDLE query,unsigned kind,uint64_t user,HANDLE *out){
 if(!access_wsa147(out,8,2))return PERF_ARG147;
 lock_enter142(&perf_lock147);
 if(query){
  meter147 *q=meter_find147(query);
  if(!q||q->query)return perf_leave147(PERF_BAD147);
 }
 for(unsigned i=0;i<64&&serial_perf147!=UINT32_MAX;i++)if(!meters147[i].id){
  HANDLE id=UINT64_C(0x2350000000000000)|((uint64_t)++serial_perf147<<6)|i;
  meters147[i]=(meter147){.id=id,.query=query,.user=user,.kind=kind};
  *out=id;return perf_leave147(0);
 }
 return perf_leave147(0xc0000bbbu);
}
static unsigned MS f_PdhOpenQuery(const void *source,uint64_t user,HANDLE *out){
 return source?PERF_ARG147:perf_new147(0,0,user,out);
}
#define f_PdhOpenQueryA f_PdhOpenQuery
#define f_PdhOpenQueryW f_PdhOpenQuery
static unsigned MS f_PdhCloseQuery(HANDLE query){
 lock_enter142(&perf_lock147);
 meter147 *q=meter_find147(query);
 if(!q||q->query)return perf_leave147(PERF_BAD147);
 for(unsigned i=0;i<64;i++)if(meters147[i].query==query)meters147[i].id=0;
 q->id=0;return perf_leave147(0);
}
static unsigned MS f_PdhAddCounterW(HANDLE query,const WCHAR *path,uint64_t user,HANDLE *out){
 if(!query)return PERF_BAD147;
 unsigned k=perf_path147(path);
 return k==4?PERF_MISSING147:perf_new147(query,k,user,out);
}
#define f_PdhAddEnglishCounterW f_PdhAddCounterW
static unsigned MS f_PdhCollectQueryDataWithTime(HANDLE query,uint64_t *stamp){
 if(!access_wsa147(stamp,8,2))return PERF_ARG147;
 lock_enter142(&perf_lock147);
 meter147 *q=meter_find147(query);
 if(!q||q->query)return perf_leave147(PERF_BAD147);
 uint64_t now=sys8(W8_SYS_TIME,1,0,0,0,0);
 if(!now)return perf_leave147(PERF_EMPTY147);
 unsigned count=0;
 uint64_t available=sys8(W8_SYS_INFO,2,0,0,0,0);
 for(unsigned i=0;i<64;i++){
  meter147 *m=meters147+i;
  if(!m->id||m->query!=query)continue;
  uint64_t value=m->kind<2?available:sys8(W8_SYS_INFO,3,0,0,0,0);
  m->sample=(raw147){.low=(unsigned)now,.high=now>>32,.first=m->kind?value>>20:value,.count=1};
  count++;
 }
 *stamp=now;return perf_leave147(count?0:PERF_EMPTY147);
}
static unsigned MS f_PdhCollectQueryData(HANDLE query){
 uint64_t stamp;return f_PdhCollectQueryDataWithTime(query,&stamp);
}
static unsigned perf_read147(HANDLE id,unsigned format,unsigned *type,void *out,unsigned array){
 if(type&&!access_wsa147(type,4,2))return PERF_ARG147;
 if(!access_wsa147(out,format?16:40,2))return PERF_ARG147;
 lock_enter142(&perf_lock147);
 meter147 *m=meter_find147(id);
 if(!m||!m->query)return perf_leave147(PERF_BAD147);
 if((m->kind==3)!=array)return perf_leave147(PERF_ARG147);
 if(!m->sample.count)return perf_leave147(PERF_EMPTY147);
 if(type)*type=0x10100;
 if(!format)memcpy(out,&m->sample,40);
 else{
  uint64_t v=m->sample.first;
  switch(format&~0x81000u){
   case 0x100: if(v>INT32_MAX)return perf_leave147(0xc0000bbau);break;
   case 0x200:{
    /* Exact IEEE-754 representation of these bounded integer counts. */
    if(v){unsigned top=63-__builtin_clzll(v);v=((uint64_t)(1023+top)<<52)|((v^(UINT64_C(1)<<top))<<(52-top));}
    break;
   }
   case 0x400:break;
   default:return perf_leave147(PERF_ARG147);
  }
  *(formatted147*)out=(formatted147){.value=v};
 }
 return perf_leave147(0);
}
static unsigned MS f_PdhGetRawCounterValue(HANDLE id,unsigned *type,raw147 *out){return perf_read147(id,0,type,out,0);}
static unsigned MS f_PdhGetFormattedCounterValue(HANDLE id,unsigned fmt,unsigned *type,formatted147 *out){
 return fmt?perf_read147(id,fmt,type,out,0):PERF_ARG147;
}
static unsigned perf_array147(HANDLE id,unsigned fmt,unsigned *bytes,unsigned *items,void *out){
 if(!access_wsa147(bytes,4,3)||!access_wsa147(items,4,2))return PERF_ARG147;
 raw147 value;
 unsigned error=perf_read147(id,fmt,0,&value,1);if(error)return error;
 unsigned n=fmt?16:40,required=8+n+14,capacity=*bytes;
 *bytes=required;*items=1;
 if(capacity<required)return PERF_MORE147;
 if(!access_wsa147(out,required,2))return PERF_ARG147;
 uint8_t *base=out;*(void**)base=base+8+n;
 memcpy(base+8,&value,n);memcpy(base+8+n,u"_Total",14);return 0;
}
static unsigned MS f_PdhGetRawCounterArrayW(HANDLE id,unsigned *bytes,unsigned *items,void *out){
 return perf_array147(id,0,bytes,items,out);
}
static unsigned MS f_PdhGetFormattedCounterArrayW(HANDLE id,unsigned fmt,unsigned *bytes,unsigned *items,void *out){
 return fmt?perf_array147(id,fmt,bytes,items,out):PERF_ARG147;
}
static unsigned MS f_PdhExpandWildCardPathW(const WCHAR *source,const WCHAR *path,WCHAR *out,unsigned *units,unsigned flags){
 if(source||flags||!access_wsa147(units,4,3))return PERF_ARG147;
 unsigned k=perf_path147(path);if(k==4)return PERF_MISSING147;
 const WCHAR *text=paths147[k==3?2:k];
 unsigned n=wlen8(text)+2,cap=*units;*units=n;
 if(cap<n)return PERF_MORE147;
 if(!access_wsa147(out,n*2,2))return PERF_ARG147;
 memcpy(out,text,(n-1)*2);out[n-1]=0;return 0;
}
static unsigned MS f_PdhGetCounterInfoW(HANDLE id,int explain,unsigned *bytes,perf_info147 *out){
 if(!access_wsa147(bytes,4,3))return PERF_ARG147;
 lock_enter142(&perf_lock147);
 meter147 *m=meter_find147(id);
 if(!m||!m->query)return perf_leave147(PERF_BAD147);
 unsigned k=m->kind;
 const WCHAR *strings[]={paths147[k],k<2?u"Memory":u"LogicalDisk",k<2?0:k==2?u"_Total":u"*",
   k==0?u"Available Bytes":k==1?u"Available MBytes":u"Free Megabytes",
   explain?(k<2?u"Free physical memory":u"Free space on the system volume"):0};
 unsigned n=sizeof(*out),cap=*bytes;
 for(unsigned i=0;i<5;i++)if(strings[i])n+=2*(wlen8(strings[i])+1);
 *bytes=n;
 if(cap<n)return perf_leave147(PERF_MORE147);
 if(!access_wsa147(out,n,2))return perf_leave147(PERF_ARG147);
 *out=(perf_info147){.length=n,.type=0x10100,.user=m->user,.query_user=meter_find147(m->query)->user};
 WCHAR **fields[]={&out->path,&out->object,&out->instance,&out->counter,&out->description};
 WCHAR *ptr=(void*)(out+1);
 for(unsigned i=0;i<5;i++)if(strings[i]){
  unsigned len=wlen8(strings[i])+1;
  *fields[i]=ptr;memcpy(ptr,strings[i],len*2);ptr+=len;
 }
 return perf_leave147(0);
}

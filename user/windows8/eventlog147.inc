/* App-private append-only event reports. Each record contains the source,
 * UTF-16 insertion strings and any binary payload, in that order. */
typedef struct {HANDLE token;WCHAR name[128];} event_source147;
typedef struct {
 unsigned magic,length;
 uint64_t stamp;
 unsigned id,payload;
 uint16_t type,category,count,source_units;
} event_header147;
static event_source147 sources147[16];
static unsigned event_generation147;
static lock142 event_lock147;
static int event_error147(unsigned code){last8(code);return 0;}
static HANDLE MS f_RegisterEventSourceW(const WCHAR *server,const WCHAR *source){
 if(server)return event_error147(50);
 WCHAR name[128];
 if(!scm_read_text1411(source,name,128))return event_error147(87);
 lock_enter142(&event_lock147);
 HANDLE token=0;
 for(unsigned i=0;i<16&&event_generation147!=UINT32_MAX;i++)if(!sources147[i].token){
  token=UINT64_C(0x2352000000000000)|((uint64_t)++event_generation147<<4)|i;
  sources147[i].token=token;widecopy8(sources147[i].name,name,128);break;
 }
 lock_leave142(&event_lock147);
 if(!token)last8(8);
 return token;
}
static int MS f_DeregisterEventSource(HANDLE token){
 lock_enter142(&event_lock147);
 event_source147 *slot=sources147+(token&15);
 unsigned valid=token&&slot->token==token;
 if(valid)slot->token=0;
 lock_leave142(&event_lock147);
 return valid?1:event_error147(6);
}
static int MS f_ReportEventW(HANDLE token,uint16_t type,uint16_t category,
                             uint32_t event,const void *sid,uint16_t count,
                             uint32_t bytes,const WCHAR *const *strings,const void *data){
 if(sid)return event_error147(50);
 if(bytes>61440||!access_wsa147(data,bytes,1)||!access_wsa147(strings,count*8,1))return event_error147(87);
 WCHAR name[128],path[260];
 lock_enter142(&event_lock147);
 event_source147 *slot=sources147+(token&15);
 unsigned valid=token&&slot->token==token;
 if(valid)widecopy8(name,slot->name,128);
 lock_leave142(&event_lock147);
 if(!valid)return event_error147(6);
 if(f_SHGetFolderPathW(0,0x801c,0,0,path))return event_error147(3);
 unsigned n=wlen8(path);
 static const WCHAR suffix[]=u"\\Application.events";
 if(n+sizeof(suffix)/2>260)return event_error147(206);
 memcpy(path+n,suffix,sizeof(suffix));
 event_header147 *header=alloc8(65536);
 if(!header)return event_error147(8);
 unsigned units=wlen8(name)+1;
 *header=(event_header147){.magic=0x31545645,.stamp=sys8(W8_SYS_TIME,1,0,0,0,0),
  .id=event,.payload=bytes,.type=type,.category=category,.count=count,.source_units=units};
 memcpy(header+1,name,units*2);
 unsigned offset=sizeof(*header)+units*2;
 uint8_t *raw=(void*)header;
 for(unsigned i=0;i<count;i++){
  const WCHAR *text=strings[i];unsigned j=0;
  for(;;){
   if(offset+bytes+2>65536||!text||!access_wsa147(text+j,2,1)){
    free8(header);return event_error147(87);
   }
   WCHAR ch=text[j++];memcpy(raw+offset,&ch,2);offset+=2;
   if(!ch)break;
  }
 }
 if(bytes)memcpy(raw+offset,data,bytes);
 header->length=offset+bytes;
 HANDLE file=f_CreateFileW(path,0x40000000u,1,0,4,0,0);
 if(file==UINT64_MAX){free8(header);return 0;}
 unsigned written=0;
 int ok=f_SetFilePointerEx(file,0,0,2)&&f_WriteFile(file,header,header->length,&written,0)&&
        written==header->length&&f_FlushFileBuffers(file);
 unsigned error=f_GetLastError();
 if(!f_CloseHandle(file)&&ok){error=f_GetLastError();ok=0;}
 free8(header);
 return ok?1:event_error147(error?error:1117);
}

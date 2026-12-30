/* Shared file identities, per-process grants and bounded sparse dirty pages.
 * All callers run on the one Windows worker CPU with syscall serialization. */
#define FILE_OBJECTS143 128u
/* Cache pressure triggers writeback, never a fixed maximum file length.
 * Bound private content by both the mounted volume and the page index. */
static uint64_t file_capacity36(void){
 uint64_t bytes=v6_capacity(m6_volume()),indexed=UINT64_C(4096)<<32;
 return bytes<indexed?bytes:indexed;
}
typedef struct {uint32_t index,pad;uint64_t page;} file_dirty_entry143;
typedef struct file_dirty_chunk143 {uint64_t next;unsigned count,group;file_dirty_entry143 entries[255];} file_dirty_chunk143;
_Static_assert(sizeof(file_dirty_chunk143)==4096,"Dirty directory must occupy one page");
typedef struct {uint64_t offset,length;unsigned owner,exclusive,live,reserved;} file_lock143;
typedef struct {char path[256];uint64_t size,backing_size,chunks,installation;unsigned refs,dirty,existed,crc,delete_pending,staged,metadata_dirty;file_metadata143 metadata;file_lock143 locks[16];} file_object143;
_Static_assert(sizeof(file_object143)<=4096,"File identity exceeds one owned page");
static file_object143 *file_objects143[FILE_OBJECTS143];
static unsigned file_generation143,file_dirty_pages143;
#ifndef ENGINE_M14
#define v6_preserve_page36 v6_read
#define v6_verify_update36 v6_verify
#endif
static unsigned file_denied36(const char *path,unsigned bits){
#ifdef ENGINE_M14
 unsigned mask=0;
 if(v6_get_denied36(m6_volume(),path,&mask)==V6_OK)return mask&bits;
#else
 (void)path;(void)bits;
#endif
 return 0;
}
static void file_refresh_waits143(void);
static unsigned file_overlap143(uint64_t a,uint64_t an,uint64_t b,uint64_t bn){return an&&bn&&a<b+bn&&b<a+an;}
static unsigned file_io_lock143(file_object143*object,unsigned owner,uint64_t offset,uint64_t bytes,unsigned write){
 for(unsigned i=0;i<16;++i){file_lock143*lock=object->locks+i;if(lock->live&&file_overlap143(offset,bytes,lock->offset,lock->length)&&((lock->exclusive&&lock->owner!=owner)||(write&&!lock->exclusive)))return 33;}return 0;
}
static void file_account143(int delta){if(delta>0)file_resident143+=(unsigned)delta;else file_resident143-=(unsigned)-delta;group_peak142();}
/* Charge sparse directory pages separately from the index space
 * needed for dense file contents. A dense chunk maps 255 data pages. */
static unsigned file_overhead36(void){
 return file_resident143-file_dirty_pages143-file_dirty_pages143/255u;
}
static uint64_t file_page143(void){if(file_overhead36()>=256)return 0;uint64_t page=page_alloc();if(page){memset((void*)(uintptr_t)page,0,4096);file_account143(1);}return page;}
static void file_free_page143(uint64_t page){page_free(page);file_account143(-1);}
static void file_clear_dirty143(file_object143*object){
 uint64_t next=object->chunks;object->chunks=0;
 while(next){file_dirty_chunk143*chunk=(void*)(uintptr_t)next;uint64_t old=next;next=chunk->next;
  for(unsigned i=0;i<chunk->count;++i)if(chunk->entries[i].page){file_free_page143(chunk->entries[i].page);--file_dirty_pages143;}
  file_free_page143(old);
 }
}
static uint64_t file_dirty143(file_object143*object,unsigned index,unsigned create){
 /* A sparse group indexes 255 adjacent pages. Sequential insertions
  * hit the most recent group without walking all earlier dirty pages. */
 file_dirty_chunk143 *available=0;
 unsigned slot=index%255;
 for(uint64_t at=object->chunks;at;){
  file_dirty_chunk143 *chunk=(void*)(uintptr_t)at;
  if(chunk->group==index/255){
   if(chunk->entries[slot].page)return chunk->entries[slot].page;
   available=chunk;break;
  }
  at=chunk->next;
 }
 if(!create)return 0;
 uint64_t page=file_page143();if(!page)return 0;
 uint64_t offset=(uint64_t)index*4096;
 if(offset<object->backing_size){uint64_t remain=object->backing_size-offset;unsigned got=0,bytes=remain>4096?4096:(unsigned)remain;
  if(v6_preserve_page36(m6_volume(),object->path,offset,(void*)(uintptr_t)page,bytes,&got)||got!=bytes){file_free_page143(page);return 0;}}
 if(!available){uint64_t chunk_page=file_page143();if(!chunk_page){file_free_page143(page);return 0;}
  available=(void*)(uintptr_t)chunk_page;available->group=index/255;available->next=object->chunks;object->chunks=chunk_page;}
 if(slot>=available->count)available->count=slot+1;
 available->entries[slot]=(file_dirty_entry143){index,0,page};++file_dirty_pages143;return page;
}
static unsigned file_pages36(void*context,uint64_t offset,void*out,unsigned bytes,unsigned preserve){
 file_object143*object=context;uint8_t*destination=out;
 while(bytes){unsigned part=4096-(unsigned)(offset&4095);if(part>bytes)part=bytes;
  uint64_t page=file_dirty143(object,(unsigned)(offset/4096),0);
  if(page)memcpy(destination,(void*)(uintptr_t)(page+(offset&4095)),part);
  else{memset(destination,0,part);if(offset<object->backing_size){uint64_t remaining=object->backing_size-offset;unsigned got=0,read=remaining<part?(unsigned)remaining:part;
    unsigned status=preserve?v6_preserve_page36(m6_volume(),object->path,offset,destination,read,&got):
                              v6_read(m6_volume(),object->path,offset,destination,read,&got);
    if(status||got!=read)return 1;
    if(read<part)memset(destination+read,0,part-read);}}
  offset+=part;destination+=part;bytes-=part;
 }return 0;
}
static unsigned file_source143(void*context,uint64_t offset,void*out,unsigned bytes){
 return file_pages36(context,offset,out,bytes,0);
}
static unsigned file_preserve36(void*context,uint64_t offset,void*out,unsigned bytes){
 return file_pages36(context,offset,out,bytes,1);
}
static unsigned file_flush_metadata143(file_object143*object){if(!object->metadata_dirty)return 0;unsigned error=metadata_save143(&object->metadata);if(!error)object->metadata_dirty=0;return error;}
static unsigned file_set_metadata143(file_object143*object,const w8_file_info*information){
 if(information->attributes&~0x1a7u)return 50;file_metadata143 previous=object->metadata;unsigned dirty=object->metadata_dirty;
 if(!memcmp(previous.times,information->time,sizeof(previous.times))&&previous.attributes==information->attributes)return 0;
 memcpy(object->metadata.times,information->time,sizeof(object->metadata.times));object->metadata.attributes=information->attributes?information->attributes:128;object->metadata_dirty=1;
 unsigned error=file_flush_metadata143(object);if(error){object->metadata=previous;object->metadata_dirty=dirty;}return error;
}
static void file_modified143(file_object143*object){if(!metadata_scope148(object->path))return;uint64_t time=now8();unsigned attributes=(object->metadata.attributes&~128u)|32;if(time!=object->metadata.times[2]||attributes!=object->metadata.attributes){object->metadata.times[2]=time;object->metadata.attributes=attributes;object->metadata_dirty=1;}}
static unsigned file_flush143(file_object143*object){
 if(!object->dirty)return file_flush_metadata143(object);const v6_entry*entry=find8(object->path);
 if((entry&&!object->existed)||(!entry&&object->existed)||(entry&&(entry->kind!=1||entry->crc!=object->crc)))return 1117;
 unsigned status=v6_put(m6_volume(),object->path,object->size,file_preserve36,object);
 if(status)return status==V6_ACCESS?5:status==V6_FULL?112:1117;
 entry=find8(object->path);if(!entry)return 1117;object->existed=1;object->crc=entry->crc;object->backing_size=object->size;object->dirty=0;object->staged=0;file_clear_dirty143(object);return file_flush_metadata143(object);
}
/* Keep shared document locks global. A replacement installation owns
 * a distinct cache even while the old process still holds a grant. */
static uint64_t file_installation35(const char *path){
#ifdef ENGINE_M14
 if(active_space142<SPACES142&&spaces142[active_space142]&&
    input8.product_root[0]&&prefix8(path,input8.product_root))
  return spaces142[active_space142]->app_generation1410;
#else
 (void)path;
#endif
 return 0;
}
static unsigned file_object_slot143(const char*path){
 uint64_t installation=file_installation35(path);
 for(unsigned i=0;i<FILE_OBJECTS143;++i){
  file_object143 *object=file_objects143[i];
  if(object&&equal8(object->path,path)&&(!installation||installation==object->installation))return i;
 }
 return FILE_OBJECTS143;
}
static unsigned file_share_access143(unsigned access){
 return (access&7)|((access&W8_FILE_EXECUTE1411)?1u:0u);
}
static unsigned file_sharing143(unsigned object,unsigned access,unsigned share){
 unsigned requested=file_share_access143(access);
 if(!requested)return 0;
 for(unsigned process=0;process<SPACES142;++process){
  if(!spaces142[process])continue;
  for(unsigned i=0;i<32;++i){
   file8 *grant=spaces142[process]->files+i;
   if(!grant->live||grant->object!=object)continue;
   unsigned existing=file_share_access143(grant->access);
   if(existing&&((requested&~grant->share)||(existing&~share)))return 32;
  }
 }
 return 0;
}
static unsigned file_resize143(file_object143*object,uint64_t size){
#ifdef ENGINE_M14
 if(file_denied36(object->path,V6_DENY_WRITE))return 5;
#endif
 if(size>file_capacity36())return 223;
 if(size<object->size){
  /* A zero tail is retained in a dirty page so later growth cannot expose data. */
  if(size&4095){uint64_t page=file_dirty143(object,(unsigned)(size/4096),1);if(!page)return 8;memset((void*)(uintptr_t)(page+(size&4095)),0,4096-(unsigned)(size&4095));}
  for(uint64_t at=object->chunks;at;){file_dirty_chunk143*chunk=(void*)(uintptr_t)at;
   for(unsigned i=0;i<chunk->count;++i)if(chunk->entries[i].page&&(uint64_t)chunk->entries[i].index*4096>=size){file_free_page143(chunk->entries[i].page);chunk->entries[i].page=0;--file_dirty_pages143;}at=chunk->next;}
  if(object->backing_size>size)object->backing_size=size;
 }object->size=size;object->dirty=1;file_modified143(object);return 0;
}
static int64_t file_open143(const char*path,unsigned access,unsigned share,unsigned creation,unsigned flags,unsigned legacy){
 unsigned inherit=(flags&W8_FILE_OPEN_INHERIT1411)!=0;
 unsigned asynchronous=(flags&W8_FILE_OPEN_OVERLAPPED1413)!=0;
 flags&=~(W8_FILE_OPEN_INHERIT1411|W8_FILE_OPEN_OVERLAPPED1413);
 if(access&~(31u|W8_FILE_EXECUTE1411|W8_FILE_READ_CONTROL36|W8_FILE_WRITE_DAC36)||share&~7u||creation<1||creation>5)return -87;
 if(!path_content1410(path)||((access&(22|W8_FILE_WRITE_DAC36))&&!path8(path,1)))return -5;
#ifdef ENGINE_M14
 if(((access&22)||creation==2||creation==5)&&exe_image_pinned148(path))return -32;
#endif
 if(flags&~0x040001a7u)return -50;if((flags&0x04000000u)&&!(access&4))return -5;
 const v6_entry*entry=find8(path);unsigned object=file_object_slot143(path);file_object143*value=object<FILE_OBJECTS143?file_objects143[object]:0;
 unsigned exists=entry||value;
 if(value&&value->delete_pending)return -303;
 if(exists&&creation==1)return -80;if(!exists&&(creation==3||creation==5))return -2;
 if(entry&&file_denied36(path,((access&(1|W8_FILE_EXECUTE1411))?1u:0u)|((access&22)?2u:0u)))return -5;
 if(entry&&entry->kind!=1)return -5;if((creation==2||creation==5)&&!(access&2))return -5;
 if(!exists){if(!path8(path,1))return -5;char parent[256];copy8(parent,path,256);unsigned n=length8(parent);while(n&&parent[n-1]!='/')--n;if(!n)return -3;parent[n-1]=0;const v6_entry*directory=find8(parent);if(!directory||directory->kind!=2)return -3;}
 if(legacy&&input8.command==W8_INSTALL&&exists&&access&2)return -80;
 if(value){unsigned error=file_sharing143(object,access,share);if(error)return -(int64_t)error;}
 unsigned slot=0;while(slot<32&&files8[slot].live)++slot;if(slot==32||file_generation143==0x7fffffu)return -4;
 unsigned allocated=0;if(!value){object=0;while(object<FILE_OBJECTS143&&file_objects143[object])++object;if(object==FILE_OBJECTS143)return -4;
  if(entry){
   unsigned check=file_denied36(path,V6_DENY_READ)?
    ((access&2)?v6_verify_update36(m6_volume(),path):0):v6_verify(m6_volume(),path);
   if(check)return check==V6_ACCESS?-5:-23;
  }
  uint64_t page=file_page143();if(!page)return -8;value=(void*)(uintptr_t)page;copy8(value->path,path,256);value->installation=file_installation35(path);
  value->size=value->backing_size=entry?entry->size:0;value->existed=entry!=0;value->crc=entry?entry->crc:0;
  unsigned error=metadata_load143(path,1,&value->metadata);if(error&&entry){file_free_page143(page);return -(int64_t)error;}
  if(!entry){metadata_default143(path,1,&value->metadata);for(unsigned i=0;i<3;++i)value->metadata.times[i]=now8();unsigned attributes=flags&0x1a7u;if(attributes&256u)attributes|=32u;value->metadata.attributes=(attributes&~128u)?attributes&~128u:32;value->metadata_dirty=metadata_scope148(path);}
  if(entry&&((access&2)||(flags&0x04000000u))&&(value->metadata.attributes&1)){file_free_page143(page);return -5;}
  file_objects143[object]=value;allocated=1;
 }
 if(exists&&((access&2)||(flags&0x04000000u))&&(value->metadata.attributes&1))return -5;
 unsigned error=0;
 if(!exists){value->dirty=1;value->staged=legacy!=0;if(!legacy)error=file_flush143(value);}
 if(!error&&(creation==2||creation==5))error=file_resize143(value,0);
 if(error){if(allocated){if(!exists&&!legacy&&value->existed&&v6_remove(m6_volume(),path))error=1117;file_clear_dirty143(value);file_objects143[object]=0;file_free_page143((uint64_t)(uintptr_t)value);}return -(int64_t)error;}
 file8*grant=files8+slot;memset(grant,0,sizeof(*grant));grant->live=1;grant->write=(access&2)!=0;grant->access=access;grant->share=share;grant->object=object;grant->token_serial=grant->generation=++file_generation143;
 grant->size=value->size;grant->legacy=legacy;copy8(grant->path,path,256);++value->refs;if(flags&0x04000000u)value->delete_pending=1;
 grant->inherit=inherit;
 grant->mode=(asynchronous?0:0x20u)|(flags&0x04000000u?0x1000u:0);
 return slot;
}
static uint64_t file_token143(unsigned slot){return W8_FILE_TAG143|((uint64_t)files8[slot].token_serial<<5)|slot;}
static int file_handle143(uint64_t handle){unsigned slot=(unsigned)(handle&31);return (handle&UINT64_C(0xfffffffff0000000))==W8_FILE_TAG143&&files8[slot].live&&!files8[slot].legacy&&files8[slot].token_serial==((handle&0x0fffffffu)>>5)?(int)slot:-1;}
static uint64_t *file_position143(file8 *grant){
 if(grant->shared){
  for(unsigned p=0;p<SPACES142;++p)if(spaces142[p])
   for(unsigned i=0;i<32;++i){
    file8 *other=spaces142[p]->files+i;
    if(other->live&&other->generation==grant->generation)return &other->position;
   }
 }
 return &grant->position;
}
#ifdef ENGINE_M14
/* generation identifies the open description (offset and locks). Each
 * independent handle has its own token so reuse cannot revive a closed one. */
static int64_t file_duplicate36(file8 *source,unsigned inherit){
 unsigned i=0;
 while(i<32&&files8[i].live)++i;
 if(i==32||file_generation143==0x7fffffu)return -4;
 file_object143 *object=file_objects143[source->object];
 if(object->installation&&(object->installation!=file_installation35(object->path)||
    !app_context_current1410(spaces142[active_space142])))return -5;
 uint64_t position=*file_position143(source);
 source->shared=1;
 file8 *out=files8+i;
 *out=*source;
 out->position=position;
 out->inherit=inherit;
 out->token_serial=++file_generation143;
 ++object->refs;
 return (int64_t)file_token143(i);
}
static void file_inherit1411(unsigned caller,unsigned target){
 for(unsigned i=0;i<32;++i){
  file8 *source=spaces142[caller]->files+i;
  if(!source->live||source->legacy||!source->inherit)continue;
  uint64_t position=*file_position143(source);
  file8 *out=spaces142[target]->files+i;
  source->shared=1;
  *out=*source;
  out->position=position;
  ++file_objects143[source->object]->refs;
 }
}
#endif
static unsigned close8(unsigned slot,unsigned commit){
 if(slot>=32||!files8[slot].live)return 6;file8*grant=files8+slot;unsigned object=grant->object;file_object143*value=file_objects143[object];
 unsigned stale=0;
#ifdef ENGINE_M14
 if(value->installation&&(grant->write||value->delete_pending))
  stale=value->installation!=file_installation35(value->path)||!app_context_current1410(spaces142[active_space142]);
#endif
 unsigned error=!stale&&commit&&grant->write?file_flush143(value):0;if(error)return error;
 unsigned remaining=0;
 if(grant->shared){
  uint64_t position=*file_position143(grant);
  for(unsigned p=0;p<SPACES142;++p)if(spaces142[p])
   for(unsigned i=0;i<32;++i){
    file8 *other=spaces142[p]->files+i;
    if(other!=grant&&other->live&&other->generation==grant->generation){
     other->position=position;
     remaining=1;
    }
   }
 }
 if(!remaining)for(unsigned i=0;i<16;++i)if(value->locks[i].live&&value->locks[i].owner==grant->generation)memset(value->locks+i,0,sizeof(file_lock143));
 memset(grant,0,sizeof(*grant));if(--value->refs){file_refresh_waits143();return 0;}
 if(!stale&&value->delete_pending&&value->existed){unsigned removal=v6_remove(m6_volume(),value->path);if(removal)error=removal==V6_ACCESS?5:1117;else error=metadata_remove143(value->path);}
 file_clear_dirty143(value);file_objects143[object]=0;file_free_page143((uint64_t)(uintptr_t)value);file_refresh_waits143();return stale?5:error;
}
static void file_release143(void){for(unsigned i=0;i<32;++i)if(files8[i].live)(void)close8(i,0);}
#ifdef ENGINE_M14
#include <engine/windows/wdm1413.h>
enum { FILE_CONTROL_QUERY_RANGES1413=0x940cf, FILE_CONTROL_GET_COMPRESSION1413=0x9003c };
typedef struct {int64_t offset,length;} file_range1413;

static int32_t file_dispatch_control1413(const file8 *grant,const file_object143 *object,
                                         const wdm1413_io_stack *stack,wdm1413_irp *irp){
 unsigned code=stack->parameters.device_control.code;
 unsigned required_access=(code>>14)&3u;
 if(required_access&~grant->access)return (int32_t)0xc0000022u;
 unsigned output_bytes=stack->parameters.device_control.output_length;
 if(code==FILE_CONTROL_GET_COMPRESSION1413){
  uint16_t compression=0; /* The native extent volume stores uncompressed files. */
  if(output_bytes<sizeof(compression))return (int32_t)0xc0000023u;
  memcpy((void *)(uintptr_t)irp->system_buffer,&compression,sizeof(compression));
  irp->io_status.information=sizeof(compression);
  return 0;
 }
 if(code!=FILE_CONTROL_QUERY_RANGES1413)return (int32_t)0xc0000010u;
 if(!(grant->access&1))return (int32_t)0xc0000022u;
 file_range1413 range;
 if(stack->parameters.device_control.input_length<sizeof(range))return (int32_t)0xc000000du;
 if(user8(stack->parameters.device_control.type3_input_buffer,&range,sizeof(range),0))return (int32_t)0xc0000005u;
 if(range.offset<0||range.length<0||range.offset>INT64_MAX-range.length)return (int32_t)0xc000000du;
 if(!range.length||(uint64_t)range.offset>=object->size)return 0;
 uint64_t remaining=object->size-(uint64_t)range.offset;
 if((uint64_t)range.length>remaining)range.length=(int64_t)remaining;
 if(output_bytes<sizeof(range))return (int32_t)0xc0000023u;
 memcpy((void *)(uintptr_t)irp->system_buffer,&range,sizeof(range));
 irp->io_status.information=sizeof(range);
 return 0;
}

static int64_t file_control1413(const file8 *grant,const file_object143 *object,uint64_t address){
 w8_file_control1413 request;
 if(user8(address,&request,sizeof(request),0))return -998;
 if(request.reserved)return -87;
 if(request.overlapped)return -50;
 file_range1413 output={0};
 wdm1413_io_stack stack={.major_function=0x0d,.parameters.device_control={
    .output_length=request.output_bytes,.input_length=request.input_bytes,.code=request.code,
    .type3_input_buffer=request.input}};
 wdm1413_irp irp={.type=6,.size=sizeof(irp),.requestor_mode=1,.stack_count=1,.current_location=1,
                  .system_buffer=(uintptr_t)&output,.user_buffer=request.output};
 irp.io_status.result.status=file_dispatch_control1413(grant,object,&stack,&irp);
 switch((uint32_t)irp.io_status.result.status){
 case 0:break;
 case 0xc0000023u:return -122;
 case 0xc0000010u:return -1;
 case 0xc0000022u:return -5;
 case 0xc000000du:return -87;
 case 0xc0000005u:return -998;
 default:return -31;
 }
 unsigned bytes=(unsigned)irp.io_status.information;
 if(bytes&&(bytes>sizeof(output)||user8(irp.user_buffer,&output,bytes,1)))return -998;
 return bytes;
}
#endif
static int64_t file_read143(unsigned slot,uint64_t output,unsigned bytes){
 if(slot>=32||!files8[slot].live)return -6;file8*grant=files8+slot;if(!(grant->access&1))return -5;if(bytes>4096)return -87;
 if(file_denied36(grant->path,V6_DENY_READ))return -5;
 file_object143*value=file_objects143[grant->object];unsigned count=0;if((*file_position143(grant))<value->size){uint64_t remaining=value->size-(*file_position143(grant));count=remaining<bytes?(unsigned)remaining:bytes;}
 unsigned error=file_io_lock143(value,grant->generation,(*file_position143(grant)),count,0);if(error)return -(int64_t)error;
 if(file_source143(value,(*file_position143(grant)),io8,count))return -30;if(count&&user8(output,io8,count,1))return -998;(*file_position143(grant))+=count;return count;
}
static int64_t file_write143(unsigned slot,uint64_t input,unsigned bytes){
 if(slot>=32||!files8[slot].live)return -6;file8*grant=files8+slot;if(!(grant->access&2))return -5;
 if(bytes>4096)return -87;
 if(file_denied36(grant->path,V6_DENY_WRITE))return -5;
 uint64_t limit=file_capacity36(),pos=*file_position143(grant);
 if(pos>limit||bytes>limit-pos)return -223;
 if(bytes&&user8(input,io8,bytes,0))return -998;if(!bytes)return 0;file_object143*value=file_objects143[grant->object];
 unsigned error=file_io_lock143(value,grant->generation,(*file_position143(grant)),bytes,1);if(error)return -(int64_t)error;
 /* Leave space for metadata and filesystem work. Only commit the
  * current object, never another owner's pending transaction. Staged
  * legacy creations remain unpublished until explicit commit. */
 page_stats stats=pages_stats();
 uint64_t spare=stats.total_pages>stats.current_pages?stats.total_pages-stats.current_pages:0;
 /* V6 commits to a new contiguous extent and retains the previous
  * generation. Spilling a growing prefix too early can strand enough
  * space to prevent the final replacement. Use up to a quarter of the
  * available page pool for growing files. Keep the smaller threshold
  * for overwrites which do not grow the file. */
 unsigned growth=pos+bytes>value->backing_size;
 if(value->dirty&&!value->staged&&value->chunks&&
    ((uint64_t)file_dirty_pages143*(growth?3u:7u)>=spare||file_overhead36()>=240)){
  unsigned status=file_flush143(value);
  if(status)return -(int64_t)status;
  if(user8(input,io8,bytes,0))return -998;
 }
 /* At most two pages are touched. Reserve both before changing visible bytes. */
 unsigned first=(unsigned)((*file_position143(grant))/4096),last=(unsigned)(((*file_position143(grant))+bytes-1)/4096);
 uint64_t pages[2];pages[0]=file_dirty143(value,first,1);pages[1]=last==first?pages[0]:file_dirty143(value,last,1);if(!pages[0]||!pages[1])return -8;
 unsigned offset=(unsigned)((*file_position143(grant))&4095),part=4096-offset;if(part>bytes)part=bytes;
 memcpy((void*)(uintptr_t)(pages[0]+offset),io8,part);if(part<bytes)memcpy((void*)(uintptr_t)pages[1],io8+part,bytes-part);
 (*file_position143(grant))+=bytes;if((*file_position143(grant))>value->size)value->size=(*file_position143(grant));value->dirty=1;file_modified143(value);return bytes;
}
static int64_t file_seek143(unsigned slot,int64_t offset,unsigned method){
 if(slot>=32||!files8[slot].live)return -6;if(method>2)return -87;file8*grant=files8+slot;file_object143*value=file_objects143[grant->object];
 int64_t base=method==0?0:method==1?(int64_t)(*file_position143(grant)):(int64_t)value->size,position;
 if(__builtin_add_overflow(base,offset,&position)||position<0||((uint64_t)position>file_capacity36()&&(uint64_t)position>value->size))return -87;(*file_position143(grant))=(uint64_t)position;return position;
}
static unsigned file_try_lock143(unsigned slot,uint64_t offset,uint64_t length,unsigned exclusive){
 file8*grant=files8+slot;if(!(grant->access&3))return 5;file_object143*object=file_objects143[grant->object];unsigned empty=16;
 for(unsigned i=0;i<16;++i){file_lock143*lock=object->locks+i;if(!lock->live){if(empty==16)empty=i;continue;}
  if(file_overlap143(offset,length,lock->offset,lock->length)&&(exclusive||(lock->exclusive&&lock->owner!=grant->generation)))return 33;}
 if(empty==16)return 8;object->locks[empty]=(file_lock143){offset,length,grant->generation,exclusive,1,0};return 0;
}
static void file_refresh_waits143(void){
 unsigned saved=active_space142;
 for(unsigned process=0;process<SPACES142;++process){if(!spaces142[process])continue;active_space142=process;
  for(unsigned i=0;i<THREADS142;++i){thread142*thread=threads142+i;if(thread->state!=T143_FILELOCK)continue;
   int slot=file_handle143(thread->wait_handles[0]);unsigned error=slot<0?6:file_try_lock143((unsigned)slot,thread->wait_handles[1],thread->wait_handles[2],thread->wait_all);
   if(error!=33){thread->state=T142_READY;thread->frame.rax=(uint64_t)-(int64_t)error;}
  }
 }active_space142=saved;
}
static int64_t file_lock_call143(trap_frame*frame,unsigned slot,uint64_t handle,uint64_t address,unsigned unlock){
 w8_file_lock_request143 request;if(user8(address,&request,sizeof(request),0))return -998;
 if(request.reserved||(request.flags&~3u)||!request.length||request.length>UINT64_MAX-request.offset)return -87;
 if(unlock){file_object143*object=file_objects143[files8[slot].object];unsigned selected=16;for(unsigned i=0;i<16;++i){file_lock143*lock=object->locks+i;
   if(lock->live&&lock->owner==files8[slot].generation&&lock->offset==request.offset&&lock->length==request.length){selected=i;if(lock->exclusive)break;}}
  if(selected==16)return -158;memset(object->locks+selected,0,sizeof(file_lock143));file_refresh_waits143();return 0;
 }
 unsigned error=file_try_lock143(slot,request.offset,request.length,(request.flags&2)!=0);if(error!=33||(request.flags&1))return -(int64_t)error;
 thread142*thread=threads142+current142;thread->wait_handles[0]=handle;thread->wait_handles[1]=request.offset;thread->wait_handles[2]=request.length;thread->wait_all=(request.flags&2)!=0;thread->state=T143_FILELOCK;thread->deadline=UINT64_MAX;
 context8=*frame;context8.rax=0;w8_active=0;w8_escape();
}
#ifdef ENGINE_M14
/* At terminal removal the host drops only this app's private state along
 * with its empty product root, in one volume commit. A visible file or other
 * control record still makes the directory nonempty.
 */
static void registry_bundle_removed1410(const char *path);
static unsigned removable_setup_tree1412(const char *path,unsigned registered){
 char control[256],registry[256],temporary[256],assembly[256],appdata[256],setup[256];
 copy8(control,path,sizeof(control));
 path_append143(control,"/.Engacer",sizeof(control));
 copy8(registry,control,sizeof(registry));
 path_append143(registry,"/Registry",sizeof(registry));
 copy8(temporary,control,sizeof(temporary));
 path_append143(temporary,"/Temp",sizeof(temporary));
 copy8(assembly,control,sizeof(assembly));
 path_append143(assembly,"/Assembly",sizeof(assembly));
 copy8(appdata,control,sizeof(appdata));
 path_append143(appdata,"/AppData",sizeof(appdata));
 copy8(setup,control,sizeof(setup));
 path_append143(setup,"/Setup",sizeof(setup));
 const v6_entry *directory=find8(control);
 if(!directory||directory->kind!=2)return 0;
 unsigned root_length=length8(path);
 v6_volume *volume=m6_volume();
 for(unsigned i=0;i<V6_ENTRIES;++i){
  const v6_entry *entry=volume->entries+i;
  if(entry->kind&&prefix8(entry->path,path)&&!equal8(entry->path,path)&&
     !equal8(entry->path,control)&&!prefix8(entry->path,registry)&&
     !prefix8(entry->path,temporary)&&!prefix8(entry->path,assembly)&&!prefix8(entry->path,appdata)&&!prefix8(entry->path,setup)&&
     !(entry->kind==1&&(equal8(entry->path+root_length,W8_DEPENDENCY_RECORD1412)||
                       (registered&&equal8(entry->path+root_length,"/product.bin")))))return 0;
 }
 return 1;
}
static unsigned removable_bundle_tree1410(const char *path){
 return installer_remove_authority1410()&&equal8(path,input8.product_root)&&removable_setup_tree1412(path,0);
}
#endif
static unsigned file_delete143(const char*path){
#ifdef ENGINE_M14
 if(exe_image_pinned148(path)||file_denied36(path,V6_DENY_WRITE))return 5;
#endif
 if(!path8(path,1))return 5;const v6_entry*entry=find8(path);if(!entry)return 2;
 unsigned object=file_object_slot143(path);
 file_metadata143 metadata;unsigned error=0;if(object<FILE_OBJECTS143)metadata=file_objects143[object]->metadata;else error=metadata_load143(path,entry->kind,&metadata);if(error)return error;if(entry->kind==1&&(metadata.attributes&1))return 5;
 if(object<FILE_OBJECTS143){file_object143*value=file_objects143[object];if(value->delete_pending)return 303;
  unsigned error=file_sharing143(object,4,7);if(error)return error;value->delete_pending=1;return 0;}
 if(entry->kind==2){for(unsigned i=0;i<FILE_OBJECTS143;++i)if(file_objects143[i]&&prefix8(file_objects143[i]->path,path))return 32;}
#ifdef ENGINE_M14
 if(entry->kind==2&&removable_bundle_tree1410(path)){
  unsigned removal=v6_remove_tree11(m6_volume(),path);if(removal)return removal==V6_ACCESS?5:1117;
  registry_bundle_removed1410(path);
  return metadata_remove143(path);
 }
#endif
 unsigned removal=v6_remove(m6_volume(),path);if(removal)return removal==V6_ACCESS?5:1117;return metadata_remove143(path);
}
#ifdef ENGINE_M14
static unsigned assembly_move_tree1411(const char *source,const char *destination){
 char assembly[256];app_work_root1411("Assembly/",assembly);
 if(!prefix8(source,assembly)||!prefix8(destination,assembly)||
    equal8(source,assembly)||equal8(destination,assembly)||prefix8(destination,source))
  return 50;
 if(find8(destination))return 183;
 for(unsigned i=0;i<FILE_OBJECTS143;++i)
  if(file_objects143[i]&&prefix8(file_objects143[i]->path,source))return 32;
 v6_volume *volume=m6_volume();
 unsigned from=length8(source),to=length8(destination),error=0,at=0;
 char target[256],record_path[256];
 for(;at<V6_ENTRIES;++at){
  const v6_entry *entry=volume->entries+at;
  if(!entry->kind||!prefix8(entry->path,source))continue;
  if(to+length8(entry->path+from)>=sizeof(target)){error=206;break;}
  metadata_path143(entry->path,record_path);
  if(!find8(record_path))continue;
  file_metadata143 metadata;
  error=metadata_load143(entry->path,entry->kind,&metadata);
  if(error)break;
  copy8(target,destination,sizeof(target));
  copy8(target+to,entry->path+from,sizeof(target)-to);
  copy8(metadata.path,target,sizeof(metadata.path));
  error=metadata_save143(&metadata);
  if(error)break;
 }
 if(!error){
  unsigned status=v6_move_tree11(volume,source,destination,0);
  if(status)error=status==V6_ACCESS?5:status==V6_LIMIT?206:status==V6_EXISTS?183:1117;
 }
 const char *active=error?source:destination;
 const char *obsolete=error?destination:source;
 unsigned active_length=error?from:to,old_length=error?to:from;
 for(unsigned i=0;i<at;++i){
  const v6_entry *entry=volume->entries+i;
  if(!entry->kind||!prefix8(entry->path,active))continue;
  copy8(target,obsolete,sizeof(target));
  copy8(target+old_length,entry->path+active_length,sizeof(target)-old_length);
  unsigned cleanup=metadata_remove143(target);
  if(!error&&cleanup)error=cleanup;
 }
 return error;
}
#endif
#ifdef ENGINE_M14
static unsigned file_replace36(const char*target,const char*source,const char*backup){
 const char*paths[3]={target,source,backup};
 char records[3][256];const char*meta[3]={records[0],records[1],records[2]};
 file_metadata143 info[3];unsigned error;
 for(unsigned i=0;i<(backup?3u:2u);i++){
  const char*p=paths[i];
  if(!path8(p,1)||!metadata_scope148(p)||file_denied36(p,V6_DENY_READ|V6_DENY_WRITE))return 5;
  for(unsigned j=0;j<i;j++)if(equal8(paths[j],p))return 87;
  if(exe_image_pinned148(p)||file_object_slot143(p)<FILE_OBJECTS143)return 32;
  const v6_entry*entry=find8(p);
  if(!entry&&i<2)return 2;
  if(entry&&entry->kind!=1)return 5;
  if(!entry){
   char parent[256];copy8(parent,p,256);unsigned len=length8(parent);
   while(len&&parent[len-1]!='/')--len;if(!len)return 3;parent[len-1]=0;
   const v6_entry*dir=find8(parent);if(!dir||dir->kind!=2)return 3;
  }
  error=metadata_load143(p,1,info+i);if(error)return error;
  if(entry&&(info[i].attributes&1))return 5;
  metadata_path143(p,records[i]);
 }
 char directory[256];protected_root143("Files",directory);
 error=protected_prepare143(directory);if(error)return error;
 copy8(info[1].path,target,256);info[1].times[0]=info[0].times[0];
 if(backup)copy8(info[0].path,backup,256);
 unsigned s=v6_replace36(m6_volume(),paths,meta,&info[1],&info[0],sizeof(info[0]));
 return !s?0:s==V6_ACCESS||s==V6_RO?5:s==V6_FULL?112:s==V6_INVALID?87:s==V6_NOTFOUND?2:1117;
}
#endif
static unsigned file_move143(const char*source,const char*destination,unsigned replace){
#ifdef ENGINE_M14
 if(file_denied36(source,V6_DENY_WRITE)||file_denied36(destination,V6_DENY_WRITE))return 5;
 if(exe_image_pinned148(source)||exe_image_pinned148(destination))return 32;
#endif
 if(replace>1)return 87;if(!path8(source,1)||!path8(destination,1))return 5;
 const v6_entry*entry=find8(source);if(!entry)return 2;if(equal8(source,destination))return 0;
 unsigned source_slot=file_object_slot143(source),target_slot=file_object_slot143(destination);
 if(source_slot<FILE_OBJECTS143){file_object143*value=file_objects143[source_slot];if(value->delete_pending)return 303;unsigned error=file_sharing143(source_slot,4,7);if(error)return error;}
 if(target_slot<FILE_OBJECTS143)return 32;
 if(find8(destination)&&!replace)return 183;
 char parent[256];copy8(parent,destination,256);unsigned length=length8(parent);while(length&&parent[length-1]!='/')--length;if(!length)return 3;parent[length-1]=0;const v6_entry*directory=find8(parent);if(!directory||directory->kind!=2)return 3;
 if(entry->kind!=1){
#ifdef ENGINE_M14
  return assembly_move_tree1411(source,destination);
#else
  return 50;
#endif
 }
 if(source_slot<FILE_OBJECTS143){unsigned error=file_flush143(file_objects143[source_slot]);if(error)return error;}
 file_metadata143 metadata,old_target;unsigned error=metadata_load143(source,1,&metadata);if(error)return error;
 error=metadata_load143(destination,1,&old_target);if(error)return error;const v6_entry*target=find8(destination);if(target&&(old_target.attributes&1))return 5;
 char target_record[256];metadata_path143(destination,target_record);unsigned had_target_record=find8(target_record)!=0;copy8(metadata.path,destination,256);error=metadata_save143(&metadata);if(error)return error;
 unsigned moved=v6_rename(m6_volume(),source,destination,replace);if(moved){unsigned restore=had_target_record?metadata_save143(&old_target):metadata_remove143(destination);return restore?restore:moved==V6_ACCESS?5:1117;}
 if(source_slot<FILE_OBJECTS143){copy8(file_objects143[source_slot]->path,destination,256);file_objects143[source_slot]->metadata=metadata;file_objects143[source_slot]->metadata_dirty=0;}
 for(unsigned process=0;process<SPACES142;++process){if(!spaces142[process])continue;
  for(unsigned i=0;i<32;++i)if(spaces142[process]->files[i].live&&equal8(spaces142[process]->files[i].path,source))copy8(spaces142[process]->files[i].path,destination,256);
 }return metadata_remove143(source);
}
static unsigned file_attributes143(const char*path,unsigned attributes){
 if(!path8(path,1))return 5;if(attributes&~0xb7u)return 50;const v6_entry*entry=find8(path);if(!entry)return 2;
 unsigned object=file_object_slot143(path);file_metadata143 record;unsigned error=0;if(object<FILE_OBJECTS143)record=file_objects143[object]->metadata;else error=metadata_load143(path,entry->kind,&record);if(error)return error;
 unsigned selected=attributes&0x1a7u;if(!selected)selected=128;if((selected&~128u)||entry->kind==2)selected&=~128u;selected|=entry->kind==2?16u:0u;if(selected==record.attributes)return 0;record.attributes=selected;error=metadata_save143(&record);
 if(!error&&object<FILE_OBJECTS143){file_objects143[object]->metadata=record;file_objects143[object]->metadata_dirty=0;}return error;
}

#ifdef ENGINE_M14
/* Stream directly into one checked copy-on-write extent; no dirty-page growth. */
static int64_t file_copy148(unsigned destination,uint64_t source){
 int input=file_handle143(source);if(input<0||destination>=32||!files8[destination].live)return -6;
 file8*in=files8+input,*out=files8+destination;
 if(!(in->access&1)||!(out->access&2)||!path_content1410(in->path)||!path8(out->path,1))return -5;
 if(file_denied36(in->path,V6_DENY_READ)||file_denied36(out->path,V6_DENY_WRITE))return -5;
 if(in->object==out->object)return -32;
 file_object143*from=file_objects143[in->object],*to=file_objects143[out->object];
 unsigned error=file_io_lock143(from,in->generation,0,from->size,0);
 if(!error)error=file_io_lock143(to,out->generation,0,from->size,1);if(error)return -(int64_t)error;
 const v6_entry*previous=find8(to->path);
 if((previous&&!to->existed)||(!previous&&to->existed)||(previous&&(previous->kind!=1||previous->crc!=to->crc)))return -1117;
 unsigned status=v6_put(m6_volume(),to->path,from->size,file_source143,from);
 if(status)return status==V6_ACCESS?-5:status==V6_FULL?-112:status==V6_RO?-19:-1117;
 const v6_entry*entry=find8(to->path);if(!entry)return -1117;
 file_clear_dirty143(to);to->size=from->size;to->backing_size=from->size;to->crc=entry->crc;to->existed=1;to->dirty=0;to->staged=0;file_modified143(to);
 return -(int64_t)file_flush_metadata143(to);
}
/* Whole-buffer writes to an empty/truncated file need no second RAM copy. */
typedef struct {uint64_t pointer;unsigned error;} file_memory148;
static unsigned file_memory_source148(void*opaque,uint64_t offset,void*out,unsigned bytes){file_memory148*source=opaque;if(user8(source->pointer+offset,out,bytes,0)){source->error=8;return 1;}return 0;}
static int64_t file_write_large148(unsigned slot,uint64_t input,unsigned bytes){
 if(slot>=32||!files8[slot].live)return -6;file8*grant=files8+slot;
 if(!(grant->access&2)||!path8(grant->path,1))return -5;
 if(bytes>64u*1024u*1024u)return -223;
 if(file_denied36(grant->path,V6_DENY_WRITE))return -5;
 file_object143*object=file_objects143[grant->object];if(bytes<=65536||(*file_position143(grant))||object->size)return -50;
 if(input<W8_BASE||input>=W8_LIMIT||bytes>W8_LIMIT-input)return -998;
 for(uint64_t at=input&~UINT64_C(4095);at<input+bytes;at+=4096){uint64_t*p=pte8(at,0);if(!p||!(*p&(1|RESERVED141)))return -998;}
 unsigned error=file_io_lock143(object,grant->generation,0,bytes,1);if(error)return -(int64_t)error;
 const v6_entry*previous=find8(object->path);
 if((previous&&!object->existed)||(!previous&&object->existed)||(previous&&(previous->kind!=1||previous->crc!=object->crc)))return -1117;
 file_memory148 source={input,0};unsigned status=v6_put(m6_volume(),object->path,bytes,file_memory_source148,&source);
 if(source.error)return -(int64_t)source.error;if(status)return status==V6_ACCESS?-5:status==V6_FULL?-112:status==V6_RO?-19:-1117;
 const v6_entry*entry=find8(object->path);if(!entry)return -1117;
 file_clear_dirty143(object);object->size=bytes;object->backing_size=bytes;object->crc=entry->crc;object->existed=1;object->dirty=0;object->staged=0;(*file_position143(grant))=bytes;file_modified143(object);
 return bytes;
}
#endif

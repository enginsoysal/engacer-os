/* Shared RAM-backed committed sections, with process-owned grants and views. */
#include <engine/winmap146.h>
#include <engine/winimage1411.h>
#define IMAGE_VECTOR_PAGES1411 512u
#define IMAGE_VECTORS1411 (W8_IMAGE_BYTES1411/4096/IMAGE_VECTOR_PAGES1411)
#ifndef W8_NAMED_OWNER
#define W8_NAMED_OWNER (input8.user_root)
#endif
#define MAP_OBJECTS146 16u
#define MAP_PAGES146 256u
#define MAP_VIEWS146 16u
#define MAP_EXECUTE_READ1411 0x20u
#define MAP_VIEW_EXECUTE1411 0x20u
typedef struct {
 uint64_t bytes,pages[MAP_PAGES146];
 unsigned refs,protection,image,file_backed;
 char owner[256];
 uint16_t name[96];
 w8_image_layout1411 layout;
 uint64_t *image_pages[IMAGE_VECTORS1411];
} mapping_object146;
typedef struct {unsigned live,generation,object,access;} mapping_cap146;
typedef struct {uint64_t base,bytes,offset;unsigned live,object,writable,reserved;} mapping_view146;
typedef struct {mapping_cap146 handles[64];mapping_view146 views[MAP_VIEWS146];} mapping_process146;
_Static_assert(sizeof(mapping_object146)<=4096,"One section metadata page");
_Static_assert(sizeof(mapping_process146)<=4096,"One lazy process grant/view page");
static mapping_object146*mapping_objects146[MAP_OBJECTS146];
static mapping_process146*mapping_processes146[SPACES142];
static unsigned mapping_generation146;
static void*mapping_page146(void){uint64_t p=page_alloc();if(!p)return 0;memset((void*)(uintptr_t)p,0,4096);++mapping_resident146;group_peak142();return(void*)(uintptr_t)p;}
static void mapping_free_page146(void*p){if(p){page_free((uint64_t)(uintptr_t)p);--mapping_resident146;}}
static mapping_process146*mapping_process_get146(unsigned create){if(!mapping_processes146[active_space142]&&create)mapping_processes146[active_space142]=mapping_page146();return mapping_processes146[active_space142];}
static void mapping_process_trim146(void){mapping_process146*p=mapping_process_get146(0);if(!p)return;for(unsigned i=0;i<64;++i)if(p->handles[i].live)return;for(unsigned i=0;i<MAP_VIEWS146;++i)if(p->views[i].live)return;mapping_processes146[active_space142]=0;mapping_free_page146(p);}
static void mapping_drop146(unsigned index){
 mapping_object146 *object=mapping_objects146[index];
 if(!object||object->refs)return;
 for(unsigned i=0;i<MAP_PAGES146;++i)
  mapping_free_page146((void *)(uintptr_t)object->pages[i]);
 for(unsigned i=0;i<IMAGE_VECTORS1411;++i){
  uint64_t *vector=object->image_pages[i];
  if(!vector)continue;
  for(unsigned j=0;j<IMAGE_VECTOR_PAGES1411;++j)
   mapping_free_page146((void *)(uintptr_t)vector[j]);
  mapping_free_page146(vector);
 }
 mapping_objects146[index]=0;
 mapping_free_page146(object);
}
static int mapping_slot146(uint64_t h){if((h&W8_HANDLE_TAG_MASK)!=WMAP_TAG146)return -1;mapping_process146*p=mapping_process_get146(0);if(!p)return -1;unsigned slot=(unsigned)(h&63);mapping_cap146*c=p->handles+slot;return c->live&&c->generation==((h&0x1fffffffu)>>6)&&c->object<MAP_OBJECTS146&&mapping_objects146[c->object]?(int)slot:-1;}
static uint64_t mapping_reference146(unsigned object,unsigned access){
 if(mapping_generation146>=0x7fffffu)return 0;mapping_process146*p=mapping_process_get146(1);if(!p)return 0;unsigned slot=0;while(slot<64&&p->handles[slot].live)++slot;if(slot==64)return 0;
 p->handles[slot]=(mapping_cap146){1,++mapping_generation146,object,access};++mapping_objects146[object]->refs;return WMAP_TAG146|((uint64_t)mapping_generation146<<6)|slot;
}
static int64_t mapping_close146(uint64_t h){int slot=mapping_slot146(h);if(slot<0)return -6;mapping_cap146*c=mapping_process_get146(0)->handles+slot;unsigned index=c->object;c->live=0;--mapping_objects146[index]->refs;mapping_drop146(index);mapping_process_trim146();return 0;}
static unsigned mapping_name_taken146(const uint16_t*name){if(!name[0])return 0;for(unsigned i=0;i<MAP_OBJECTS146;++i){mapping_object146*o=mapping_objects146[i];if(o&&equal8(o->owner,W8_NAMED_OWNER)&&!memcmp(o->name,name,192))return 1;}return 0;}
static unsigned mapping_access146(unsigned value){return value==2||value==4||value==6||value==0xf001f;}
static uint64_t mapping_image_page1411(const mapping_object146 *object,unsigned page){
 return object->image_pages[page/IMAGE_VECTOR_PAGES1411][page%IMAGE_VECTOR_PAGES1411];
}
static int mapping_image_read1411(mapping_object146 *object,file_object143 *file,
                                  unsigned generation,unsigned address,unsigned offset,unsigned bytes){
 if(file_io_lock143(file,generation,offset,bytes,0))return 33;
 while(bytes){
  unsigned within=address&4095,part=4096-within;
  if(part>bytes)part=bytes;
  void *destination=(void *)(uintptr_t)(mapping_image_page1411(object,address/4096)+within);
  if(file_source143(file,offset,destination,part))return 30;
  address+=part;
  offset+=part;
  bytes-=part;
 }
 return 0;
}
static int mapping_allocate_file_pages1411(mapping_object146 *object){
 unsigned pages=(unsigned)((object->bytes+4095)/4096);
 for(unsigned i=0;i<pages;++i){
  uint64_t **vector=object->image_pages+i/IMAGE_VECTOR_PAGES1411;
  if(!*vector)*vector=mapping_page146();
  if(!*vector)return 8;
  void *page=mapping_page146();
  if(!page)return 8;
  (*vector)[i%IMAGE_VECTOR_PAGES1411]=(uintptr_t)page;
 }
 return 0;
}
static int mapping_fill_flat1411(mapping_object146 *object,uint64_t handle){
 int slot=file_handle143(handle);
 if(slot<0)return 6;
 const file8 *grant=files8+slot;
 if(!(grant->access&1)||file_denied36(grant->path,V6_DENY_READ))return 5;
 if(object->protection==MAP_EXECUTE_READ1411&&!(grant->access&W8_FILE_EXECUTE1411))return 5;
 file_object143 *file=file_objects143[grant->object];
 if(!object->bytes)object->bytes=file->size;
 if(!object->bytes||object->bytes>file->size||object->bytes>W8_IMAGE_BYTES1411)return 87;
 int error=mapping_allocate_file_pages1411(object);
 if(error)return error;
 return mapping_image_read1411(object,file,grant->generation,0,0,(unsigned)object->bytes);
}
static int mapping_fill_image1411(mapping_object146 *object,uint64_t handle){
 int slot=file_handle143(handle);
 if(slot<0)return 6;
 const file8 *grant=files8+slot;
 if(!(grant->access&1)||file_denied36(grant->path,V6_DENY_READ))return 5;
 file_object143 *file=file_objects143[grant->object];
 unsigned available=file->size<4096?(unsigned)file->size:4096;
 if(!available||file->size>UINT32_MAX)return 193;
 if(file_io_lock143(file,grant->generation,0,available,0))return 33;
 if(file_source143(file,0,io8,available))return 30;
 if(!w8_image_layout_read1411(io8,available,file->size,&object->layout))return 193;
 if(object->layout.subsystem==W8_IMAGE_NATIVE_SUBSYSTEM1413)return 193;
 for(unsigned i=0;i<object->layout.count;++i)
  if(object->layout.sections[i].characteristics&0x80000000u)return 50;
 object->bytes=object->layout.bytes;
 int allocated=mapping_allocate_file_pages1411(object);
 if(allocated)return allocated;
 int error=mapping_image_read1411(object,file,grant->generation,0,0,object->layout.headers);
 for(unsigned i=0;!error&&i<object->layout.count;++i){
  const w8_image_span1411 *section=object->layout.sections+i;
  if(section->file_bytes)
   error=mapping_image_read1411(object,file,grant->generation,section->address,
                                section->file_offset,section->file_bytes);
 }
 return error;
}
static uint64_t mapping_image_permissions1411(const mapping_object146 *object,uint64_t at){
 for(unsigned i=0;i<object->layout.count;++i){
  const w8_image_span1411 *section=object->layout.sections+i;
  if(at>=section->address&&at-section->address<section->bytes)
   return (section->characteristics&0x20000000u)?0:NX;
 }
 return NX;
}
static int64_t mapping_create_core36(wmap_create146 r,wmap_result146 *out,unsigned open){
 wmap_result146 result={0};
 if(r.reserved[0]||r.reserved[1])return -87;unsigned error=sync_name142(r.name);if(error)return -(int64_t)error;
 if(open){if(!r.name[0]||r.file||r.bytes||r.protection||!mapping_access146(r.access))return -87;}
 unsigned image=!open&&r.protection==0x01000002u;
 unsigned flat=!open&&r.file!=UINT64_MAX&&
               (r.protection==2||r.protection==MAP_EXECUTE_READ1411);
 if(image){
  if(r.file==UINT64_MAX||r.name[0]||r.bytes||r.access)return -50;
 }else if(flat){
  if(r.name[0]||r.access)return -50;
 }else if(!open&&(r.file!=UINT64_MAX||
          ((r.protection&~0x08000000u)!=2&&(r.protection&~0x08000000u)!=4)||r.access))return -50;
 for(unsigned i=0;i<SYNC_OBJECTS142;++i)if(sync_used142[i]){sync_object142*o=sync_object_at142(i);if(r.name[0]&&equal8(o->owner,W8_NAMED_OWNER)&&!memcmp(o->name,r.name,192))return -6;}
 unsigned index=MAP_OBJECTS146,created=0;
 for(unsigned i=0;i<MAP_OBJECTS146;++i){mapping_object146*o=mapping_objects146[i];if(o&&r.name[0]&&equal8(o->owner,W8_NAMED_OWNER)&&!memcmp(o->name,r.name,192)){index=i;result.existed=1;break;}}
 if(index==MAP_OBJECTS146){
  if(open)return -2;if(!image&&!flat&&!r.bytes)return -87;if(!image&&!flat&&r.bytes>MAP_PAGES146*UINT64_C(4096))return -1816;
  for(unsigned i=0;i<MAP_OBJECTS146;++i)if(!mapping_objects146[i]){index=i;break;}if(index==MAP_OBJECTS146)return -1816;
  mapping_object146*o=mapping_page146();if(!o)return -8;mapping_objects146[index]=o;o->bytes=r.bytes;o->protection=r.protection&255;memcpy(o->owner,W8_NAMED_OWNER,256);memcpy(o->name,r.name,192);created=1;
  if(image||flat){
   o->image=image;
   o->file_backed=1;
   int error=image?mapping_fill_image1411(o,r.file):mapping_fill_flat1411(o,r.file);
   if(error){mapping_drop146(index);return -error;}
  }else{
   for(unsigned i=0;i<(r.bytes+4095)/4096;++i){
    void *page=mapping_page146();
    if(!page){mapping_drop146(index);return -8;}
    o->pages[i]=(uintptr_t)page;
   }
  }
 }
 mapping_object146*o=mapping_objects146[index];unsigned access=open?r.access:6;
 if(flat&&o->protection==MAP_EXECUTE_READ1411)access=4|MAP_VIEW_EXECUTE1411;
 if(open&&(access&2)&&o->protection!=4)return -5;
 result.handle=mapping_reference146(index,access);result.bytes=o->bytes;
 if(!result.handle){if(created)mapping_drop146(index);mapping_process_trim146();return -8;}
 *out=result;return 0;
}
static int64_t mapping_create146(uint64_t input,uint64_t output,unsigned open){
 wmap_create146 r;wmap_result146 result={0};if(user8(input,&r,sizeof(r),0)||user8(output,&result,sizeof(result),1))return -998;
 int64_t status=mapping_create_core36(r,&result,open);
 if(status)return status;
 if(user8(output,&result,sizeof(result),1)){mapping_close146(result.handle);return -998;}return 0;
}
static int64_t mapping_unmap146(uint64_t);
static unsigned mapping_free_range146(uint64_t base,uint64_t bytes){for(uint64_t at=base;at<base+bytes;at+=4096){uint64_t*p=pte8(at,0);if(p&&*p)return 0;}return 1;}
static int64_t mapping_view_core36(wmap_view146 r,wmap_result146 *out,unsigned narrow){
 wmap_result146 result={0};
 if(r.reserved)return -87;
 int slot=mapping_slot146(r.handle);if(slot<0)return -6;mapping_process146*p=mapping_process_get146(0);mapping_cap146*c=p->handles+slot;mapping_object146*o=mapping_objects146[c->object];unsigned writable=(r.access&2)!=0,executable=0;
 if(o->image){
  if(r.offset||r.bytes||(!mapping_access146(r.access)&&r.access!=0&&r.access!=0x20u))return -50;
  writable=0;
 }else{
  if(r.access==(4|MAP_VIEW_EXECUTE1411)){
   if(!(c->access&MAP_VIEW_EXECUTE1411)||o->protection!=MAP_EXECUTE_READ1411)return -5;
   executable=1;
  }else if(!mapping_access146(r.access))return -50;
  if(writable?(!(c->access&2)||o->protection!=4):!(c->access&4))return -5;
 }if(r.offset&65535)return -1132;if(r.offset>=o->bytes)return -87;
 uint64_t bytes=r.bytes?r.bytes:o->bytes-r.offset;if(bytes>o->bytes-r.offset)return -87;bytes=(bytes+4095)&~UINT64_C(4095);if(bytes/4096>VIRTUAL141_PAGES-virtual_pages141)return -8;
 unsigned view=0;while(view<MAP_VIEWS146&&p->views[view].live)++view;if(view==MAP_VIEWS146)return -1816;
 uint64_t base=r.base;
 if(narrow){
  /* Above the relocated image and below the PE32 allocation arena. */
  const uint64_t first=0x44000000u,limit=0x48000000u;
  if(base)return -50;
  for(base=first;base+bytes<=limit;base+=65536)if(mapping_free_range146(base,bytes))break;
  if(base+bytes>limit)return -8;
 }else if(base){if((base&65535)||base<W8_BASE||base>=W8_LIMIT||bytes>W8_LIMIT-base)return -487;if(!mapping_free_range146(base,bytes))return -487;}
 else{for(base=UINT64_C(0x130000000);base+bytes<=UINT64_C(0x138000000);base+=65536)if(mapping_free_range146(base,bytes))break;if(base+bytes>UINT64_C(0x138000000))return -8;}
 for(uint64_t at=base;at<base+bytes;at+=4096)if(!pte8(at,1))return -8;
 for(uint64_t at=0;at<bytes;at+=4096){
  uint64_t *entry=pte8(base+at,0);
  uint64_t page=o->file_backed?mapping_image_page1411(o,(unsigned)((r.offset+at)/4096)):
                                  o->pages[(r.offset+at)/4096];
  uint64_t permissions=o->image?mapping_image_permissions1411(o,at):(executable?0:NX)|(writable?2:0);
  *entry=page|5|MAP_SHARED146|permissions;
  __asm__ volatile("invlpg (%0)"::"r"(base+at):"memory");
 }
 p->views[view]=(mapping_view146){base,bytes,r.offset,1,c->object,writable,0};++o->refs;virtual_pages141+=bytes/4096;account_memory1411((int)(bytes/4096),0);result.handle=base;result.bytes=bytes;
 *out=result;return 0;
}
static int64_t mapping_view146_call(uint64_t input,uint64_t output){
 wmap_view146 r;wmap_result146 result={0};if(user8(input,&r,sizeof(r),0)||user8(output,&result,sizeof(result),1))return -998;
 int64_t status=mapping_view_core36(r,&result,0);
 if(status)return status;
 if(user8(output,&result,sizeof(result),1)){mapping_unmap146(result.handle);return -998;}return 0;
}
static int64_t mapping_unmap146(uint64_t base){
 mapping_process146*p=mapping_process_get146(0);if(!p)return -487;unsigned index=0;while(index<MAP_VIEWS146&&(!p->views[index].live||p->views[index].base!=base))++index;if(index==MAP_VIEWS146)return -487;
 mapping_view146*v=p->views+index;for(uint64_t at=v->base;at<v->base+v->bytes;at+=4096){uint64_t*entry=pte8(at,0);if(entry)*entry=0;__asm__ volatile("invlpg (%0)"::"r"(at):"memory");}virtual_pages141-=v->bytes/4096;account_memory1411(-(int)(v->bytes/4096),0);unsigned object=v->object;memset(v,0,sizeof(*v));--mapping_objects146[object]->refs;mapping_drop146(object);mapping_process_trim146();return 0;
}
static unsigned mapping_protect146(uint64_t address,unsigned permission){mapping_process146*p=mapping_process_get146(0);if(!p)return 0;for(unsigned i=0;i<MAP_VIEWS146;++i){mapping_view146*v=p->views+i;if(v->live&&address>=v->base&&address-v->base<v->bytes)return !(permission&4)&&(!(permission&2)||v->writable);}return 0;}
static uint64_t mapping_skip146(uint64_t base,uint64_t bytes,uint64_t limit){
 while(base<limit&&bytes<=limit-base){
  uint64_t at=base;
  for(;at<base+bytes;at+=4096){
   const uint64_t *pte=pte8(at,0);
   if(pte&&*pte)break;
  }
  if(at==base+bytes)return base;
  base=(at+65536)&~UINT64_C(65535);
 }
 return 0;
}
static uint64_t mapping_top_down1411(uint64_t first,uint64_t limit,uint64_t bytes){
 uint64_t base=(limit-bytes)&~UINT64_C(65535);
 while(base>=first){
  uint64_t overlap=base+bytes;
  while(overlap>base){
   overlap-=4096;
   const uint64_t *entry=pte8(overlap,0);
   if(entry&&*entry)break;
  }
  const uint64_t *entry=pte8(overlap,0);
  if(!entry||!*entry)return base;
  if(overlap-first<bytes)return 0;
  base=(overlap-bytes)&~UINT64_C(65535);
 }
 return 0;
}
static void mapping_release146(void){
 mapping_process146*p=mapping_process_get146(0);if(!p)return;for(unsigned i=0;i<MAP_VIEWS146;++i)if(p->views[i].live){uint64_t base=p->views[i].base;(void)mapping_unmap146(base);p=mapping_process_get146(0);if(!p)return;}
 for(unsigned i=0;i<64;++i)if(p->handles[i].live){uint64_t h=WMAP_TAG146|((uint64_t)p->handles[i].generation<<6)|i;(void)mapping_close146(h);p=mapping_process_get146(0);if(!p)return;}mapping_process_trim146();
}
static const mapping_view146 *mapping_find_view1411(uint64_t base,uint64_t bytes){
 mapping_process146 *process=mapping_process_get146(0);
 if(!process)return 0;
 for(unsigned i=0;i<MAP_VIEWS146;++i){
  const mapping_view146 *view=process->views+i;
  if(view->live&&base>=view->base&&base-view->base<view->bytes&&
     bytes<=view->bytes-(base-view->base))return view;
 }
 return 0;
}
static int64_t mapping_call146(uint64_t operation,uint64_t value,uint64_t result,uint64_t extra){
 if(extra&&(operation!=WMAP_SKIP146||extra!=1))return -87;
 if(operation==WMAP_QUERY146){
  if(!result||value<W8_BASE||value>=W8_LIMIT||result>W8_LIMIT-value)return -87;
  const mapping_view146 *view=mapping_find_view1411(value,result);
  return view?(view->writable?3:1):0;
 }
 if(operation==WMAP_FLUSH1411){
  if(!mapping_find_view1411(value,result))return -487;
  /* Supported mappings share resident RAM pages and have no disk backing. */
  __asm__ volatile("mfence":::"memory");
  return 0;
 }
 if(operation==WMAP_CREATE146||operation==WMAP_OPEN146)return mapping_create146(value,result,operation==WMAP_OPEN146);
 if(operation==WMAP_VIEW146)return mapping_view146_call(value,result);
 if(operation==WMAP_SKIP146){
  unsigned large=value>=W8_LARGE_VM_BASE1411;
  const uint64_t first=large?W8_LARGE_VM_BASE1411:UINT64_C(0x128000000);
  const uint64_t limit=large?W8_LIMIT:UINT64_C(0x138000000);
  if(!result||result>(large?W8_LARGE_VM_MAX1411:24u*1024u*1024u)||
     (result&4095)||value<first||value>limit||(value&65535))return -87;
  if(result>limit-first)return -487;
  if(extra){
   uint64_t top=mapping_top_down1411(first,limit,result);
   return top?(int64_t)top:-487;
  }
  uint64_t base=mapping_skip146(value,result,limit);
  if(!base&&value!=first)base=mapping_skip146(first,result,limit);
  return base?(int64_t)base:-487;
 }
 if(result)return -87;if(operation==WMAP_CLOSE146)return mapping_close146(value);if(operation==WMAP_UNMAP146)return mapping_unmap146(value);return -87;
}

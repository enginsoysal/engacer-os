/* Checked native i386 mapping. All addresses stay in the child space. */
#include <engine/winpe32_1410.h>
#define W8_PE32_IMAGE1410 UINT32_C(0x41000000)

static unsigned pe32_file_read1410(void *path,unsigned offset,void *out,unsigned bytes){
 return exact8(path,offset,out,bytes);
}
static inline unsigned pe32_parse_file1410(const char *source,win_pe32_image1410 *image){
 const v6_entry *file=find8(source);
 return file&&file->kind==1&&file->size<=UINT32_MAX&&
        !v6_verify(m6_volume(),source)&&
        win_pe32_parse1410(pe32_file_read1410,(void*)source,(uint32_t)file->size,image);
}
static inline unsigned pe32_reviewed36(const char *source,win_pe32_image1410 *image){
 const v6_entry *file=find8(source);
 return file&&file->kind==1&&file->size<=UINT32_MAX&&
        !v6_verify(m6_volume(),source)&&
        win_pe32_layout36(pe32_file_read1410,(void*)source,(uint32_t)file->size,image,0,0,1);
}
static unsigned pe32_copy1410(const char *source,uint32_t from,uint32_t to,unsigned bytes){
 while(bytes){
  unsigned chunk=bytes>sizeof(io8)?sizeof(io8):bytes;
  if(exact8(source,from,io8,chunk)||user8(to,io8,chunk,1))return 1;
  from+=chunk;to+=chunk;bytes-=chunk;
 }
 return 0;
}
static unsigned pe32_relocate1410(const win_pe32_image1410 *image,uint32_t base){
 uint32_t delta=base-image->preferred;
 if(!delta)return 0;
 win_pe32_directory1410 directory=image->directories[5];
 if(!directory.bytes)return 1;
#ifdef PE32_TRACE20
 unsigned logged=0;
#endif
 for(unsigned at=0;at<directory.bytes;){
  uint32_t header[2];
  if(directory.bytes-at<sizeof(header)||
     user8(base+directory.rva+at,header,sizeof(header),0))return 1;
  uint32_t page=header[0],size=header[1];
  if((page&4095)||size<sizeof(header)||(size&1)||size>directory.bytes-at)return 1;
  for(unsigned item=sizeof(header);item<size;item+=2){
   uint16_t entry;
   if(user8(base+directory.rva+at+item,&entry,sizeof(entry),0))return 1;
   unsigned type=entry>>12;
   if(!type)continue;
   unsigned offset=entry&4095;
   if(type!=3||page>UINT32_MAX-offset)return 1;
   uint32_t rva=page+offset;
   if(!win_pe32_mapped1410(image,rva,4))return 1;
   /* A fixup must not mutate the relocation records being parsed. */
   if(rva<directory.rva+directory.bytes&&directory.rva<rva+4)return 1;
   uint32_t value;
   if(user8(base+rva,&value,sizeof(value),0))return 1;
   value+=delta;
   if(user8(base+rva,&value,sizeof(value),1))return 1;
#ifdef PE32_TRACE20
   if(pe32_trace20()&&logged++<128){
    uint32_t actual,target=0;
    if(user8(base+rva,&actual,4,0)||actual!=value)return 1;
    if(actual>=base&&win_pe32_mapped1410(image,actual-base,4)&&user8(actual,&target,4,0))return 1;
    serial_text("PE32_FIXUP");pe32_field20(rva);pe32_field20(value-delta);
    pe32_field20(actual);pe32_field20(target);serial_text("\n");
   }
#endif
  }
  at+=size;
 }
 return 0;
}
static inline unsigned pe32_protect1410(uint32_t base,const win_pe32_image1410 *image){
 for(uint32_t page=0;page<image->bytes;page+=4096){
  uint64_t *entry=pte8(base+page,0);
  if(!entry||!(*entry&1))return 1;
  *entry=(*entry&UINT64_C(0x000ffffffffff000))|5|NX;
 }
 for(unsigned i=0;i<image->sections;++i){
  const win_pe32_section1410 *section=image->section+i;
  /* A mixed section starts writable, never executable. Instruction
   * fetch on a reviewed image page may seal it permanently. */
  uint64_t flags=section->flags&0x80000000u?NX|2:
                 section->flags&0x20000000u?0:NX;
  for(uint32_t page=0;page<section->size;page+=4096){
   uint64_t *entry=pte8(base+section->rva+page,0);
   *entry=(*entry&UINT64_C(0x000ffffffffff000))|5|flags;
  }
 }
 return 0;
}
static inline unsigned pe32_fill25(const char *source,const win_pe32_image1410 *image,uint32_t base){
 if(pe32_copy1410(source,0,base,image->headers))return 1;
 for(unsigned i=0;i<image->sections;++i){
  const win_pe32_section1410 *section=image->section+i;
  if(pe32_copy1410(source,section->raw,base+section->rva,section->bytes))return 1;
 }
 return pe32_relocate1410(image,base);
}
/* Use the installed kernel's reserved PE window only for images
 * without base relocations. All other images retain their normal slot. */
static inline uint32_t pe32_base36(const win_pe32_image1410 *image){
#if defined(ENGINE_M14) && !defined(ENGINE_SETUP_MEDIA75)
 if(!image->directories[5].bytes&&image->bytes&&
    w8_fixed_pe_range1412(image->preferred,image->bytes))return image->preferred;
#else
 (void)image;
#endif
 return W8_PE32_IMAGE1410;
}
static inline unsigned pe32_map1410(const char *source,const win_pe32_image1410 *image){
 uint32_t base=pe32_base36(image);
 if(base==W8_PE32_IMAGE1410&&!w8_user_range1410(1,base,image->bytes))return 1;
 return map8(base,image->bytes,3)||pe32_fill25(source,image,base);
}

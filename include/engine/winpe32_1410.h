#ifndef ENGINE_WINPE32_1410_H
#define ENGINE_WINPE32_1410_H
#include <engine/base.h>

#define WIN_PE32_SECTIONS1410 32u
/* The slot bounds mapped pages. An installer may carry an unmapped
 * archive and a certificate beyond the sections. The reader uses 32-bit
 * offsets, so check the on-disk length before narrowing it at each caller. */
#define WIN_PE32_IMAGE_LIMIT1410 (32u*1024u*1024u)

typedef unsigned (*win_pe32_read1410)(void*,unsigned,void*,unsigned);
typedef struct {uint32_t rva,size,raw,bytes,flags;} win_pe32_section1410;
typedef struct {uint32_t rva,bytes;} win_pe32_directory1410;
typedef struct {
 uint32_t preferred,entry,bytes,headers,sections;
 win_pe32_directory1410 directories[16];
 win_pe32_section1410 section[WIN_PE32_SECTIONS1410];
} win_pe32_image1410;

static inline uint16_t win_pe32_u161410(const void *bytes){
 uint16_t value;memcpy(&value,bytes,sizeof(value));return value;
}
static inline uint32_t win_pe32_u321410(const void *bytes){
 uint32_t value;memcpy(&value,bytes,sizeof(value));return value;
}
static inline unsigned win_pe32_range1410(uint32_t offset,uint32_t bytes,uint32_t limit){
 return offset<=limit&&bytes<=limit-offset;
}
static inline unsigned win_pe32_mapped1410(const win_pe32_image1410 *image,uint32_t rva,uint32_t bytes){
 if(win_pe32_range1410(rva,bytes,image->headers))return 1;
 for(unsigned i=0;i<image->sections;++i){
  const win_pe32_section1410 *section=image->section+i;
  if(rva>=section->rva&&win_pe32_range1410(rva-section->rva,bytes,section->size))return 1;
 }
 return 0;
}
/* A review describes a fully checked layout, never a permission grant.
 * A mixed section still fails admission. Finish checking the remaining
 * ranges first so a malformed file cannot be reported as merely mixed. */
typedef struct {unsigned sections,mixed,bytes;} win_pe32_review36;
static inline unsigned win_pe32_layout36(win_pe32_read1410 read,void *context,
                                         uint32_t length,win_pe32_image1410 *image,unsigned dll,
                                         win_pe32_review36 *review,unsigned seal_pages){
 unsigned mixed=0;
 if(review)memset(review,0,sizeof(*review));
 uint8_t dos[64],coff[24],optional[224];
 if(length<sizeof(dos)||
    read(context,0,dos,sizeof(dos))||memcmp(dos,"MZ",2))return 0;
 uint32_t offset=win_pe32_u321410(dos+60);
 if(offset<sizeof(dos)||!win_pe32_range1410(offset,sizeof(coff),length)||
    read(context,offset,coff,sizeof(coff))||memcmp(coff,"PE\0\0",4)||
    win_pe32_u161410(coff+4)!=0x014c)return 0;
 unsigned sections=win_pe32_u161410(coff+6),opts=win_pe32_u161410(coff+20);
 unsigned flags=win_pe32_u161410(coff+22);
 offset+=sizeof(coff);
 if(!sections||sections>WIN_PE32_SECTIONS1410||opts<96||opts>sizeof(optional)||
    !(flags&2)||(!!(flags&0x2000)!=dll)||!win_pe32_range1410(offset,opts+sections*40u,length)||
    read(context,offset,optional,opts)||win_pe32_u161410(optional)!=0x010b)return 0;
 unsigned file_alignment=win_pe32_u321410(optional+36);
 unsigned subsystem=win_pe32_u161410(optional+68),directories=win_pe32_u321410(optional+92);
 if(win_pe32_u321410(optional+32)!=4096||file_alignment<512||file_alignment>4096||
    (file_alignment&(file_alignment-1))||(subsystem!=2&&subsystem!=3)||
    directories>16||96+directories*8u>opts)return 0;
 memset(image,0,sizeof(*image));
 image->preferred=win_pe32_u321410(optional+28);image->entry=win_pe32_u321410(optional+16);
 image->bytes=win_pe32_u321410(optional+56);image->headers=win_pe32_u321410(optional+60);
 image->sections=sections;offset+=opts;
 if(!image->bytes||(image->bytes&4095)||image->bytes>WIN_PE32_IMAGE_LIMIT1410||
    image->headers<offset+sections*40u||image->headers>length||image->headers>image->bytes||
    (image->headers&(file_alignment-1))||(!dll&&!image->entry)||image->entry>=image->bytes||
    (image->preferred&65535))return 0;
 /* The declared virtual header span may include the rest of the
  * first page. Never copy a section's raw bytes into that padding.
  * The complete aligned section table remains mandatory, as does
  * separation from the declared header range in virtual memory. */
 unsigned table_end=offset+sections*40u;
 unsigned required=(table_end+file_alignment-1u)&~(file_alignment-1u);
 if(required<table_end||required>image->headers)return 0;
 unsigned previous=(image->headers+4095u)&~4095u,entry=0;
 for(unsigned i=0;i<sections;++i){
  uint8_t table[40];
  if(read(context,offset+i*40u,table,sizeof(table)))return 0;
  win_pe32_section1410 *target=image->section+i;
  target->rva=win_pe32_u321410(table+12);target->raw=win_pe32_u321410(table+20);
  target->bytes=win_pe32_u321410(table+16);target->size=win_pe32_u321410(table+8);
  if(target->bytes>target->size)target->size=target->bytes;
  target->flags=win_pe32_u321410(table+36);
  if(!target->size||(target->rva&4095)||target->rva<previous||
     !win_pe32_range1410(target->rva,target->size,image->bytes))return 0;
  if((target->flags&0xa0000000u)==0xa0000000u)++mixed;
  if(target->bytes){
   if(target->raw<required||(target->raw&(file_alignment-1))||
      !win_pe32_range1410(target->raw,target->bytes,length))return 0;
   if(target->raw<image->headers){
    if(dll||image->headers!=4096||target->raw!=required)return 0;
    image->headers=required;
   }
   for(unsigned j=0;j<i;++j){
    const win_pe32_section1410 *prior=image->section+j;
    if(prior->bytes&&target->raw<prior->raw+prior->bytes&&prior->raw<target->raw+target->bytes)return 0;
   }
  }
  previous=(target->rva+target->size+4095u)&~4095u;
  if((target->flags&0x20000000u)&&image->entry>=target->rva&&
     image->entry-target->rva<target->bytes)entry=1;
 }
 if(!entry&&image->entry)return 0;
 for(unsigned i=0;i<directories;++i){
  uint32_t rva=win_pe32_u321410(optional+96+i*8u),bytes=win_pe32_u321410(optional+100+i*8u);
  if((!rva)!=(!bytes))return 0;
  if(bytes&&(i==4?!win_pe32_range1410(rva,bytes,length):!win_pe32_mapped1410(image,rva,bytes)))return 0;
  /* Delay descriptors are data for the linker's user-mode helper.
   * Check the mapped envelope and record size. Leave the initial IAT
   * intact so optional DLLs are requested only on first use. */
  if(i==13&&bytes&&(bytes<32u||bytes%32u))return 0;
  image->directories[i]=(win_pe32_directory1410){rva,bytes};
 }
 if(review)*review=(win_pe32_review36){sections,mixed,image->bytes};
 if(mixed&&(!seal_pages||dll)){
  memset(image,0,sizeof(*image));
  return 0;
 }
 return 1;
}
/* Ordinary EXEs, DLLs and read-only review retain strict admission.
 * Only the kernel's reviewed EXE path supplies the seal-pages policy. */
static inline unsigned win_pe32_check36(win_pe32_read1410 read,void *context,
                                         uint32_t length,win_pe32_image1410 *image,unsigned dll,
                                         win_pe32_review36 *review){
 return win_pe32_layout36(read,context,length,image,dll,review,0);
}
static inline unsigned win_pe32_parse_kind25(win_pe32_read1410 read,void *context,
                                         uint32_t length,win_pe32_image1410 *image,unsigned dll){
 return win_pe32_check36(read,context,length,image,dll,0);
}
static inline unsigned win_pe32_parse1410(win_pe32_read1410 read,void *context,
                                         uint32_t length,win_pe32_image1410 *image){
 return win_pe32_parse_kind25(read,context,length,image,0);
}
#endif

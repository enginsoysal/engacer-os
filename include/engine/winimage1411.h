#ifndef ENGINE_WINIMAGE1411_H
#define ENGINE_WINIMAGE1411_H
#include <stdint.h>

#define W8_IMAGE_SECTIONS1411 32u
#define W8_IMAGE_NATIVE_SUBSYSTEM1413 1u
#define W8_IMAGE_BYTES1411 (32u*1024u*1024u)

typedef struct {
 uint32_t address,bytes,file_offset,file_bytes,characteristics;
} w8_image_span1411;

typedef struct {
 uint32_t bytes,headers,count,subsystem;
 w8_image_span1411 sections[W8_IMAGE_SECTIONS1411];
} w8_image_layout1411;

static inline uint32_t w8_image_word1411(const uint8_t *p){
 return (uint32_t)p[0]|((uint32_t)p[1]<<8);
}
static inline uint32_t w8_image_long1411(const uint8_t *p){
 return w8_image_word1411(p)|(w8_image_word1411(p+2)<<16);
}

/* Validate the complete PE header before any view is allocated or published. */
static inline int w8_image_layout_read1411(const uint8_t *data,uint32_t available,
                                           uint64_t file_bytes,w8_image_layout1411 *out){
 if(available<64||file_bytes<available||w8_image_word1411(data)!=0x5a4d)return 0;
 uint32_t pe=w8_image_long1411(data+60);
 if(pe<64||pe>available-24||w8_image_long1411(data+pe)!=0x4550)return 0;
 const uint8_t *coff=data+pe;
 uint32_t machine=w8_image_word1411(coff+4),count=w8_image_word1411(coff+6);
 uint32_t options=w8_image_word1411(coff+20);
 if(!count||count>W8_IMAGE_SECTIONS1411||options<70||
    options+count*40>available-pe-24)return 0;
 const uint8_t *optional=coff+24;
 uint32_t magic=w8_image_word1411(optional);
 if((machine!=0x8664||magic!=0x20b)&&(machine!=0x14c||magic!=0x10b))return 0;
 uint32_t alignment=w8_image_long1411(optional+32);
 uint32_t bytes=w8_image_long1411(optional+56),headers=w8_image_long1411(optional+60);
 if(alignment<4096||(alignment&(alignment-1))||!bytes||bytes>W8_IMAGE_BYTES1411||
    (bytes&(alignment-1))||headers<pe+24+options+count*40||
    headers>file_bytes||headers>bytes)return 0;
 const uint8_t *section=optional+options;
 uint32_t previous=(headers+4095u)&~4095u;
 for(uint32_t i=0;i<count;++i,section+=40){
  uint32_t size=w8_image_long1411(section+8),address=w8_image_long1411(section+12);
  uint32_t raw=w8_image_long1411(section+16),offset=w8_image_long1411(section+20);
  uint32_t flags=w8_image_long1411(section+36);
  if(raw>size)size=raw;
  if(size&&(address<previous||(address&(alignment-1))||address>=bytes||
            size>bytes-address||(raw&&(offset<headers||offset>file_bytes||
            raw>file_bytes-offset))||(flags&0xa0000000u)==0xa0000000u))return 0;
  if(size)previous=(address+size+4095u)&~4095u;
  out->sections[i]=(w8_image_span1411){address,size,offset,raw,flags};
 }
 out->bytes=bytes;
 out->headers=headers;
 out->count=count;
 out->subsystem=w8_image_word1411(optional+68);
 return 1;
}
#endif

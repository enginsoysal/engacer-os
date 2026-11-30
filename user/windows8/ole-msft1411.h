/* Decode the fixed header and segment directory of a standalone MSFT typelib. */
#ifndef ENGACER_MSFT_TYPELIB1411_H
#define ENGACER_MSFT_TYPELIB1411_H
#include <stddef.h>
#include <stdint.h>

typedef struct {
 uint32_t guid_offset,guid_base,guid_bytes,index_offset,type_offset,type_bytes,type_count,locale,system_kind;
 uint16_t major,minor,flags;
} msft_typelib1411;

static inline uint32_t msft_word1411(const uint8_t *data){
 return (uint32_t)data[0]|((uint32_t)data[1]<<8)|
        ((uint32_t)data[2]<<16)|((uint32_t)data[3]<<24);
}
static inline int msft_typelib_read1411(const uint8_t *data,size_t bytes,msft_typelib1411 *result){
 enum {header_bytes=84,segment_count=15,segment_bytes=16,type_bytes=100,guid_segment=5};
 if(!data||!result||bytes<header_bytes||msft_word1411(data)!=0x5446534du||
    msft_word1411(data+4)!=0x10002u)return 0;
 uint32_t flags=msft_word1411(data+20),count=msft_word1411(data+32);
 size_t index=header_bytes+((flags&0x100u)?4u:0u);
 if(index>bytes||count>(bytes-index)/4)return 0;
 size_t directory=index+(size_t)count*4;
 if(bytes-directory<segment_count*segment_bytes)return 0;
 const uint8_t *segments=data+directory;
 for(unsigned i=0;i<segment_count;++i){
  uint32_t offset=msft_word1411(segments+i*segment_bytes);
  uint32_t length=msft_word1411(segments+i*segment_bytes+4);
  if(!length)continue;
  if(offset<directory+segment_count*segment_bytes||offset>bytes||length>bytes-offset)
   return 0;
 }
 uint32_t type_offset=msft_word1411(segments),type_length=msft_word1411(segments+4);
 if(count>type_length/type_bytes)return 0;
 for(unsigned i=0;i<count;++i){
  uint32_t offset=msft_word1411(data+index+(size_t)i*4);
  if(offset%type_bytes||offset>type_length-type_bytes||
     (msft_word1411(data+type_offset+offset)&15u)>7)return 0;
 }
 const uint8_t *guid=segments+guid_segment*segment_bytes;
 uint32_t guid_base=msft_word1411(guid),guid_length=msft_word1411(guid+4);
 uint32_t guid_index=msft_word1411(data+8);
 uint32_t guid_offset=0;
 if(guid_index!=UINT32_MAX){
  if(guid_length<16||guid_index>guid_length-16)return 0;
  if(guid_index>UINT32_MAX-guid_base)return 0;
  guid_offset=guid_base+guid_index;
 }
 uint32_t version=msft_word1411(data+24),system_kind=flags&15u;
 if(system_kind>3)return 0;
 *result=(msft_typelib1411){
  .guid_offset=guid_offset,.guid_base=guid_base,.guid_bytes=guid_length,
  .index_offset=(uint32_t)index,.type_offset=type_offset,.type_bytes=type_length,
  .type_count=count,.locale=msft_word1411(data+12),.system_kind=system_kind,
  .major=(uint16_t)version,.minor=(uint16_t)(version>>16),.flags=(uint16_t)msft_word1411(data+28)
 };
 return 1;
}
#endif

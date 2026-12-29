#ifndef ENGINE_WINDOWS_GUID_H
#define ENGINE_WINDOWS_GUID_H

#include <stddef.h>
#include <stdint.h>

static inline int win_guid_parse(const uint16_t *text,size_t units,uint8_t guid[16]){
 static const uint8_t order[]={3,2,1,0,5,4,7,6,8,9,10,11,12,13,14,15};
 if(units!=38||*text++!='{')return 0;
 for(unsigned i=0;i<16;++i){
  if((i==4||i==6||i==8||i==10)&&*text++!='-')return 0;
  unsigned byte=0;
  for(unsigned j=0;j<2;++j){
   unsigned digit=*text++;
   if(digit>='A'&&digit<='F')digit+='a'-'A';
   if(digit>='0'&&digit<='9')digit-='0';
   else if(digit>='a'&&digit<='f')digit=digit-'a'+10;
   else return 0;
   byte=(byte<<4)|digit;
  }
  guid[order[i]]=(uint8_t)byte;
 }
 return *text=='}';
}

/* Parse into a temporary so malformed inputs cannot expose partial data.
 * IIDFromString differentiates a length error from incorrect syntax. */
static inline uint32_t win_iid36(const uint16_t *text,size_t units,uint8_t out[16]){
 uint8_t bytes[16]={0};
 if(text&&units!=38)return 0x80070057u;
 if(text&&!win_guid_parse(text,units,bytes))return 0x800401f4u;
 for(unsigned i=0;i<16;++i)out[i]=bytes[i];
 return 0;
}
#endif

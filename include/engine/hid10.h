#ifndef ENGINE_HID10_H
#define ENGINE_HID10_H
#include <stdint.h>
/* Admit a report wheel only when descriptor bits prove the familiar boot
 * button/X/Y layout. Report IDs and other layouts retain boot-protocol input. */
static inline unsigned hid10_boot_wheel(const uint8_t*data,unsigned length){
 unsigned page=0,size=0,count=0,bits=0,usage[8],usages=0,minimum=0,buttons=0,x=0,y=0,wheel=0;
 if(!data||length>256)return 0;
 for(unsigned at=0;at<length;){unsigned prefix=data[at++],n=prefix&3;if(n==3)n=4;if(prefix==254||n>length-at)return 0;unsigned value=0;for(unsigned j=0;j<n;++j)value|=(unsigned)data[at++]<<(8*j);unsigned type=(prefix>>2)&3,tag=prefix>>4;
  if(type==1){if(tag==0)page=value;else if(tag==7)size=value;else if(tag==9)count=value;else if(tag==8||tag==10||tag==11)return 0;}
  else if(type==2){if(tag==0){if(usages==8)return 0;usage[usages++]=value;}else if(tag==1)minimum=value;}
  else if(type==0){if(tag==8){if(!size||size>32||!count||count>32||bits>64||size*count>64-bits)return 0;
    if(!(value&1)){if(page==9&&bits==0&&size==1&&count<=8&&minimum==1)buttons=1;
     if(page==1&&size==8&&(value&6)==6)for(unsigned i=0;i<count&&i<usages;++i){unsigned where=bits+i*size;if(usage[i]==0x30)x=where==8;if(usage[i]==0x31)y=where==16;if(usage[i]==0x38)wheel=where==24;}}
    bits+=size*count;
   }usages=minimum=0;
  }
 }return buttons&&x&&y&&wheel&&bits>=32;
}
/* Summary of a report descriptor, independent of the selected boot protocol. */
typedef struct {
 uint16_t usage_page,usage,input_bytes,output_bytes,feature_bytes,applications;
} hid1413_caps;

static inline unsigned hid1413_report_caps(const uint8_t *data,unsigned length,hid1413_caps *caps){
 typedef struct {unsigned page,size,count,id;} report_state;
 report_state state={0},saved[8];
 uint16_t bits[256][3]={{0}};
 hid1413_caps found={0};
 unsigned saved_count=0,depth=0,usage=0,have_usage=0,uses_id=0;
 if(!data||!caps||!length||length>256)return 0;
 for(unsigned at=0;at<length;){
  unsigned prefix=data[at++],n=prefix&3,type=(prefix>>2)&3,tag=prefix>>4;
  if(n==3)n=4;
  if(prefix==254||n>length-at)return 0;
  unsigned value=0;
  for(unsigned i=0;i<n;++i)value|=(unsigned)data[at++]<<(i*8);
  if(type==1){
   switch(tag){
   case 0:state.page=value;break;
   case 7:state.size=value;break;
   case 8:if(!value||value>255)return 0;state.id=value;uses_id=1;break;
   case 9:state.count=value;break;
   case 10:if(saved_count==8)return 0;saved[saved_count++]=state;break;
   case 11:if(!saved_count)return 0;state=saved[--saved_count];break;
   }
  }else if(type==2&&tag==0&&!have_usage){
   usage=n==4?value:(state.page<<16)|(value&0xffff);
   have_usage=1;
  }else if(type==0){
   if(tag==10){
    if(!depth&&value==1){
     if(!have_usage)return 0;
     if(!found.applications){found.usage_page=(uint16_t)(usage>>16);found.usage=(uint16_t)usage;}
     ++found.applications;
    }
    ++depth;
   }else if(tag==12){
    if(!depth)return 0;
    --depth;
   }else if(tag==8||tag==9||tag==11){
    if(!depth||!state.size||state.size>256||!state.count||state.count>8192)return 0;
    unsigned field=tag==8?0:tag==9?1:2;
    uint16_t *total=&bits[state.id][field];
    unsigned added=state.size*state.count;
    if(added>8192u-*total)return 0;
    *total=(uint16_t)(*total+added);
   }
   have_usage=0;
  }
 }
 if(depth||saved_count||!found.applications||(uses_id&&(bits[0][0]||bits[0][1]||bits[0][2])))return 0;
 uint16_t *maximum[]={&found.input_bytes,&found.output_bytes,&found.feature_bytes};
 for(unsigned id=0;id<256;++id)for(unsigned field=0;field<3;++field){
  unsigned size=(bits[id][field]+7u)/8u;
  if(size&&id)++size;
  if(size>*maximum[field])*maximum[field]=(uint16_t)size;
 }
 if(!found.input_bytes&&!found.output_bytes&&!found.feature_bytes)return 0;
 *caps=found;
 return 1;
}
#endif

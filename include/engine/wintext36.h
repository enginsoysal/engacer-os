#ifndef ENGINE_WINTEXT36_H
#define ENGINE_WINTEXT36_H
/* Explicit-length spans only. Callers handle address translation and
 * the -1 terminated-string convention outside these conversion loops. */
static const uint16_t cp1252_high147[]={0x20ac,0x81,0x201a,0x192,0x201e,0x2026,0x2020,0x2021,0x2c6,0x2030,0x160,0x2039,0x152,0x8d,0x17d,0x8f,0x90,0x2018,0x2019,0x201c,0x201d,0x2022,0x2013,0x2014,0x2dc,0x2122,0x161,0x203a,0x153,0x9d,0x17e,0x178};
/* Consume exactly one Unicode scalar or one maximal malformed prefix.
 * Strict conversion reports the error without consuming any input. */
static inline unsigned win_decode36(unsigned cp,unsigned flags,const uint8_t *src,unsigned n,unsigned *scalar){
 unsigned first=src[0],value=first;
 if(cp==1252){
  *scalar=first>=128&&first<160?cp1252_high147[first-128]:first;
  return 1;
 }
 if(first<128){*scalar=first;return 1;}
 unsigned count=first<0xc2||first>0xf4?0:first<0xe0?2:first<0xf0?3:4;
 unsigned used=1;
 value&=count==2?31:count==3?15:7;
 while(used<count&&used<n){
  unsigned c=src[used];
  if((c&0xc0)!=0x80)break;
  if(used==1&&((first==0xe0&&c<0xa0)||(first==0xed&&c>=0xa0)||
               (first==0xf0&&c<0x90)||(first==0xf4&&c>=0x90)))break;
  value=(value<<6)|(c&63);++used;
 }
 if(used==count){*scalar=value;return used;}
 if((flags&8)||cp!=65001)return 0;
 *scalar=0xfffd;return used;
}
static inline unsigned win_units_out36(unsigned value,uint16_t *out){
 if(value<=65535){if(out)out[0]=(uint16_t)value;return 1;}
 value-=65536;
 if(out){out[0]=(uint16_t)(0xd800+(value>>10));out[1]=(uint16_t)(0xdc00+(value&1023));}
 return 2;
}
static inline int win_mb36(unsigned *error,unsigned cp,unsigned flags,const char*src,int count,uint16_t*out,int capacity){
 if(!src||count<=0||capacity<0||(capacity&&!out)||(flags&~8u)||(cp!=0&&cp!=1&&cp!=65001&&cp!=1252)){*error=87;return 0;}
 unsigned used=0;
 for(unsigned i=0;i<(unsigned)count;){
  unsigned value;
  unsigned n=win_decode36(cp,flags,(const uint8_t*)src+i,(unsigned)count-i,&value);
  if(!n){*error=1113;return 0;}
  if(capacity&&used+win_units_out36(value,0)>(unsigned)capacity){*error=122;return 0;}
  used+=win_units_out36(value,capacity?out+used:0);
  i+=n;
 }
 return (int)used;
}
static inline int win_wc36(unsigned *error,unsigned cp,unsigned flags,const uint16_t*src,int count,char*out,int capacity,const char*default_char,int*used_default){
 if(!src||!count||count<0||capacity<0||(capacity&&!out)||
    (cp!=0&&cp!=1&&cp!=65001&&cp!=1252)||
    (cp==65001&&(default_char||used_default))){
  *error=87;return 0;
 }
 if(cp==65001){
  if(flags&~0x80u){*error=1004;return 0;}
 }else if(flags&~0x400u){*error=87;return 0;}
 unsigned n=(unsigned)count,used=0;
 if(used_default)*used_default=0;
 for(unsigned i=0;i<n;++i){
  unsigned v=src[i];
  if(v>=0xd800&&v<=0xdfff){
   if(v<=0xdbff&&i+1<n&&src[i+1]>=0xdc00&&src[i+1]<=0xdfff){
    v=0x10000+((v-0xd800)<<10)+(src[++i]-0xdc00);
   }else if(cp==65001&&!(flags&0x80u)){
    /* Consume just the unpaired unit. A following high surrogate can
       still begin a valid pair, even during a size-only conversion. */
    v=0xfffd;
   }else{
    *error=1113;return 0;
   }
  }
  unsigned encoded147=UINT32_MAX;if(cp==1252){if(v<128||(v>=160&&v<=255))encoded147=v;else for(unsigned k=0;k<32;++k)if(v==cp1252_high147[k]){encoded147=k+128;break;}if(encoded147>255){encoded147=(uint8_t)(default_char?*default_char:'?');if(used_default)*used_default=1;}}
  unsigned bytes=cp==1252?1:v<128?1:v<2048?2:v<65536?3:4;if(capacity&&used+bytes>(unsigned)capacity){*error=122;return 0;}if(out&&capacity){if(cp==1252){out[used]=(char)encoded147;}else if(bytes==1)out[used]=(char)v;else{out[used]=(char)((bytes==2?0xc0:bytes==3?0xe0:0xf0)|(v>>(6*(bytes-1))));for(unsigned j=1;j<bytes;++j)out[used+j]=(char)(0x80|((v>>(6*(bytes-j-1)))&63));}}used+=bytes;
 }return (int)used;
}

static inline int win_compare36(uint64_t a,uint64_t b){return (a>b)-(a<b);}
#endif

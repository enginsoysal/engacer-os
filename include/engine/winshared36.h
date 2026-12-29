#ifndef ENGINE_WINSHARED36_H
#define ENGINE_WINSHARED36_H
/* Shared value semantics. No guest address or host service crosses this API.
 * The two ABIs validate and transfer their own buffers. */
/* The Windows compatibility profile exposed to foreign applications and drivers. */
enum {
 /* Guest ABI selection only. This never grants an API, capability or permission. */
#ifdef ENGINE_WIN_API_10
 windows_major148=10,windows_minor148=0,windows_build148=19045,
#else
 windows_major148=6,windows_minor148=1,windows_build148=7601,
#endif
 windows_platform148=2,windows_product148=1,
 /* English (US) is currently the only packaged desktop UI language. */
 windows_ui_language36=(1u<<10)|9u
};

static inline void version_profile148(void *data,unsigned bytes,unsigned extended_size){
 uint32_t *fields=data;
 for(unsigned i=4;i<bytes;++i)((uint8_t*)data)[i]=0;
 fields[1]=windows_major148;
 fields[2]=windows_minor148;
 fields[3]=windows_build148;
 fields[4]=windows_platform148;
 if(bytes==extended_size)((uint8_t*)data)[extended_size-2]=windows_product148;
}

static inline uint32_t win_version36(void){
 return windows_build148<<16|windows_minor148<<8|windows_major148;
}
/* Signed 32-bit scaling with a full 64-bit product and nearest rounding. */
/* Preserve Windows' observed signed-magnitude overflow boundary, including
 * nonzero INT_MIN products; zero products remain valid. */
static inline int win_scale36(int number,int numerator,int denominator){
 if(!denominator)return -1;if((number==INT32_MIN&&numerator)||(numerator==INT32_MIN&&number))return -1;int64_t product=(int64_t)number*numerator;unsigned negative=(product<0)^(denominator<0);
 uint64_t magnitude=(uint64_t)(product<0?-product:product),divisor=(uint64_t)(denominator<0?-(int64_t)denominator:denominator);
 uint64_t rounded=(magnitude+divisor/2)/divisor;if(rounded>INT32_MAX)return -1;return negative?-(int)rounded:(int)rounded;
}

static const uint16_t system_directory1411[]=u"C:\\Windows\\System32";
static const uint16_t windows_directory1411[]=u"C:\\Windows";
/* Count code units, including unpaired UTF-16 surrogates, up to a
 * terminator or the end of a validated input span. */
static inline unsigned win_units36(const void *src,unsigned width,unsigned available){
 const uint8_t *p=src;
 unsigned n=0;
 while(n<available&&(p[0]||(width==2&&p[1]))){p+=width;++n;}
 return n;
}
static inline uint32_t win_size36(uint64_t bytes,uint32_t *upper){
 *upper=(uint32_t)(bytes>>32);
 return (uint32_t)bytes;
}
/* Prepare the complete result before writing the caller's buffer.
 * Capacity and return values count characters, not bytes. */
typedef struct {uint16_t storage[sizeof(system_directory1411)/2];unsigned bytes;} win_dir36;
static inline unsigned win_directory36(win_dir36 *result,unsigned system,unsigned wide,unsigned capacity){
 const uint16_t *path=system?system_directory1411:windows_directory1411;
 unsigned units=(unsigned)(system?sizeof(system_directory1411):sizeof(windows_directory1411))/2;
 result->bytes=0;
 if(capacity<units)return units;
 for(unsigned i=0;i<units;++i){
  if(wide)result->storage[i]=path[i];
  else ((uint8_t*)result->storage)[i]=(uint8_t)path[i];
 }
 result->bytes=units*(wide?2u:1u);
 return units-1;
}
#endif

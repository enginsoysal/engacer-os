#ifndef ENGINE_WINMODULE36_H
#define ENGINE_WINMODULE36_H
/* Count code units for W and bytes for A. Reserve space for the NUL even
 * when the caller supplied exactly the length of the un-terminated name.
 * The caller owns a local, mutable, terminated conversion buffer. */
static inline unsigned module_result36(void *text,unsigned wide,unsigned length,
                                       unsigned capacity,unsigned *bytes){
 if(!capacity){*bytes=0;return 0;}
 unsigned used=length<capacity?length+1:capacity;
 *bytes=used*(wide?2u:1u);
 if(wide)((uint16_t*)text)[used-1]=0;
 else ((char*)text)[used-1]=0;
 return length<capacity?length:capacity;
}
#endif

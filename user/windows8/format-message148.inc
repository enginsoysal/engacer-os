#include <engine/winmessage36.h>
static const char *system_message148(unsigned flags,unsigned code,unsigned language){
 unsigned error;
 const char *text=win_message36(flags,code,language,&error);
 if(!text)last8(error);
 return text;
}

static unsigned message_output148(unsigned flags,void*out,unsigned capacity,
                                  const void*text,unsigned units,unsigned width){
 if(!(flags&0x100)&&capacity<units){last8(122);return 0;}
 unsigned bytes=units*width;
 if(!out||sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)out,flags&0x100?sizeof(void*):bytes,2,0,0)){
  last8(998);return 0;
 }
 if(flags&0x100){
  if(capacity>65536){last8(8);return 0;}
  unsigned size=(capacity>units?capacity:units)*width;
  void*buffer=alloc8(size);
  if(!buffer){last8(8);return 0;}
  memcpy(buffer,text,bytes);*(void**)out=buffer;
 }else memcpy(out,text,bytes);
 return units-1;
}

static int MS f_FormatMessageW(unsigned flags,const void*source,unsigned code,unsigned language,void*out,unsigned capacity,void*arguments){
 (void)source;(void)arguments;
 const char*message=system_message148(flags,code,language);
 if(!message)return 0;
 WCHAR wide[128];
 int units=utf8_to16(message,wide,128);
 if(units<0)return 0;
 return message_output148(flags,out,capacity,wide,(unsigned)units+1,sizeof(WCHAR));
}

#ifdef ENGINE_M14
static unsigned MS f_FormatMessageA(unsigned flags,const void*source,unsigned code,unsigned language,void*out,unsigned capacity,void*arguments){
 (void)source;(void)arguments;
 const char*message=system_message148(flags,code,language);
 return message?message_output148(flags,out,capacity,message,len8(message)+1,1):0;
}
#endif

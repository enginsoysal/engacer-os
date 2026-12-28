#include <engine/winmessage36.h>
/* Same English system catalog as the 64-bit runtime. String inserts,
 * arbitrary format resources and other languages fail explicitly. */
static uint32_t pe32_message36(const uint32_t *a,unsigned wide){
 unsigned error;
 const char *message=win_message36(a[0],a[2],a[3],&error);
 if(!message)return pe32_error1410(error,0);
 unsigned alloc=a[0]&0x100u,cap=a[5],width=wide?2:1;
 uint16_t text[128];
 unsigned length=length8(message),at=0,count=0;
 if(wide){
  while(at<length){
   uint32_t scalar;
   if(!decode_utf8_143(message,length,&at,&scalar)||!encode_utf16_143(scalar,text,127,&count))
    return pe32_error1410(1113,0);
  }
  text[count]=0;
 }else count=length;
 unsigned units=count+1,bytes=units*width;
 if(!alloc&&cap<units)return pe32_error1410(122,0);
 if(!a[4]||!user_access142(a[4],alloc?4:bytes,2))return pe32_error1410(998,0);
 uint32_t dest=a[4];
 if(alloc){
  if(cap>65536)return pe32_error1410(8,0);
  dest=local_alloc36(0,(cap>units?cap:units)*width);
  if(!dest)return 0;
 }
 if(user8(dest,wide?(void*)text:(void*)message,bytes,1)||
    (alloc&&user8(a[4],&dest,4,1))){
  if(alloc)local_free36(dest);
  return pe32_error1410(998,0);
 }
 return count;
}

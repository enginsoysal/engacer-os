#include <engine/winargv36.h>
/* Page 0 contains the initial env pointer, argc, argv and argument text.
 * The environment follows, sized for the UTF-8 expansion of UTF-16. */
static unsigned args_init36(void){
 char text[1200]={0};unsigned short offsets[600];
 unsigned n=split_argv36(input8.startup_command,text,offsets);
 uint32_t header[]={ARGS_PAGE36+4096,n};
 if(map8(ARGS_PAGE36,8192,3)||user8(ARGS_PAGE36,header,8,1)||
    user8(ARGS_PAGE36+2600,text,sizeof(text),1))return 8;
 for(unsigned i=0;i<=n;++i){
  uint32_t item=i==n?0:ARGS_PAGE36+2600+offsets[i];
  if(user8(ARGS_PAGE36+8+i*4,&item,4,1))return 998;
 }
 return 0;
}
static unsigned args_environment36(void){
 unsigned units=input8.environment_bytes/2;
 if(!units)return 0;
 unsigned bytes=(512+units*3+4095)&~4095u;
 if(bytes>4096&&map8(ARGS_PAGE36+8192,bytes-4096,3))return 8;
 uint32_t vector[65]={0},dst=ARGS_PAGE36+4096+512;
 unsigned start=1,count=0;
 for(unsigned at=0;at<units;){
  uint16_t u[2];uint32_t cp;unsigned cursor=0,n=0;char buf[4];
  if(user8(input8.environment+2*at++,u,2,0))return 998;
  if(start&&!u[0])break;
  if(start){
   if(count==64)return 8;
   vector[count++]=dst;start=0;
  }
  unsigned pair=u[0]>=0xd800&&u[0]<=0xdbff;
  if(pair&&(at==units||user8(input8.environment+2*at++,u+1,2,0)))return 1113;
  if(!decode_utf16_143(u,1+pair,&cursor,&cp)||!encode_utf8_143(cp,buf,4,&n))return 1113;
  if(user8(dst,buf,n,1))return 998;
  dst+=n;start=!cp;
 }
 return user8(ARGS_PAGE36+4096,vector,sizeof(vector),1)?998:0;
}

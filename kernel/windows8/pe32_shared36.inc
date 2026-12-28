#include <engine/winshared36.h>
/* An i386 address is never a kernel pointer. Copy from validated pages,
 * including the split code unit at an odd address on a page boundary. */
static uint32_t pe32_measure36(uint32_t address,unsigned width){
 if(!address)return 0;
 uint8_t bytes[128];
 uint64_t cursor=address;
 for(;;){
  unsigned take=4096-(cursor&4095u);
  if(take>sizeof(bytes))take=sizeof(bytes);
  if(width==2)take=take==1?2:take&~1u;
  if(cursor+take>UINT64_C(0x100000000)||user8(cursor,bytes,take,0))
   return UINT32_MAX;
  unsigned count=win_units36(bytes,width,take/width);
  if(count<take/width)return (uint32_t)((cursor-address)/width)+count;
  cursor+=take;
 }
}
static uint32_t pe32_length36(uint32_t address,unsigned width){
 uint32_t count=pe32_measure36(address,width);
 return count==UINT32_MAX?pe32_error1410(998,0):count;
}
static uint32_t pe32_shared36(unsigned api,const uint32_t *a){
 switch(api){
 case X86_SCALE36:return (uint32_t)win_scale36((int32_t)a[0],(int32_t)a[1],(int32_t)a[2]);
 case X86_VERSION36:return win_version36();
 case X86_LENA36:case X86_LENW36:return pe32_length36(a[0],api==X86_LENW36?2:1);
 case X86_FILESIZE36:{
  int slot=file_handle143(a[0]);
  if(slot<0)return pe32_error1410(6,UINT32_MAX);
  uint32_t high,low=win_size36(file_objects143[files8[slot].object]->size,&high);
  if(a[1]&&(!user_access142(a[1],4,2)||user8(a[1],&high,4,1)))
   return pe32_error1410(998,UINT32_MAX);
  return pe32_error1410(0,low);
 }
 case X86_SYSW36:case X86_WINW36:case X86_SYSWINW36:
 case X86_SYSA36:case X86_WINA36:case X86_SYSWINA36:{
  win_dir36 result;
  unsigned n=win_directory36(&result,api==X86_SYSW36||api==X86_SYSA36,api<=X86_SYSWINW36,a[1]);
  if(!result.bytes)return n;
  if(!a[0])return pe32_error1410(87,0);
  if(!user_access142(a[0],result.bytes,2)||user8(a[0],result.storage,result.bytes,1))
   return pe32_error1410(998,0);
  return n;
 }
 default:return pe32_error1410(50,0);
 }
}

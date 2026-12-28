/* Transport the full 21-bit generation and 6-bit slot. The native
 * synchronization tag conflicts with i386 process handles. */
static uint64_t named_token36(uint32_t token){
 return SYNC_TAG142|(token&0x1fffffffu);
}
static unsigned object_name36(uint32_t address,unsigned wide,uint16_t *name_out){
 if(wide){
  unsigned i=0;
  for(;i<96;++i){
   if(user8((uint64_t)address+2*i,name_out+i,2,0))return pe32_error1410(998,0);
   if(!name_out[i])break;
  }
  if(i==96)return pe32_error1410(206,0);
 }else{
  char name[96];unsigned bytes=0;
  while(bytes<sizeof(name)){
   if(user8((uint64_t)address+bytes,name+bytes,1,0))return pe32_error1410(998,0);
   if(!name[bytes])break;
   ++bytes;
  }
  if(bytes==sizeof(name))return pe32_error1410(206,0);
  unsigned at=0,n=0;
  while(at<bytes){
   uint32_t cp;
   if(!decode_utf8_143(name,bytes,&at,&cp)||!encode_utf16_143(cp,name_out,95,&n))
    return pe32_error1410(1113,0);
  }
 }
 return 1;
}
static uint32_t named_event36(const uint32_t *args,unsigned wide){
 if(args[0])return pe32_error1410(50,0);
 w8_sync_request142 r={.kind=1,.manual=!!args[1],.count=!!args[2],.maximum=1};
 w8_sync_result142 result={0};
 if(!object_name36(args[3],wide,r.name))return 0;
 int64_t status=create_sync_core36(r,&result,0,0,0);
 if(status<0)return pe32_error1410((unsigned)-status,0);
 return pe32_error1410(result.existed?183:0,0xa0000000u|(result.handle&0x1fffffffu));
}
static uint32_t named_operation36(trap_frame *frame,unsigned api,const uint32_t *args){
 uint64_t handle=named_token36(args[0]);
 if(api==X86_WAIT24){
  thread142 *t=threads142+current142;
  t->wait_count=1;t->wait_all=t->alertable=0;t->wait_handles[0]=handle;
  int64_t status=finish_wait142(frame,t,args[1]);
  return status<0?pe32_error1410((unsigned)-status,UINT32_MAX):(uint32_t)status;
 }
 int64_t status=api==X86_CLOSE_HANDLE1410?close_sync142(handle):
                operate_sync142(handle,api==X86_SET24?1:2,0,0);
 return status<0?pe32_error1410((unsigned)-status,0):1;
}

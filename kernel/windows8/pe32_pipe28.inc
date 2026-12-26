/* Resolve every operation against this process's grant table. The high
 * tag selects the existing kernel pipe implementation, never an object ID. */
static uint32_t pe32_pipe28(trap_frame *frame,unsigned api,const uint32_t *a){
 if(api==X86_PIPE28){
  uint32_t security[3]={0};
  if(!a[0]||!a[1]||a[0]==a[1])return pe32_error1410(87,0);
  if(!user_access142(a[0],4,2)||!user_access142(a[1],4,2))return pe32_error1410(998,0);
  if(a[2]){
   if(user8(a[2],security,12,0))return pe32_error1410(998,0);
   if(security[0]!=12||security[1])return pe32_error1410(security[1]?50:87,0);
  }
  wpipe_pair147 pair={.hint=a[3],.inherit=!!security[2]};
  int64_t status=pipe_pair28(active_space142,&pair);
  if(status)return pe32_error1410((unsigned)-status,0);
  uint32_t reader=(uint32_t)pair.read,writer=(uint32_t)pair.write;
  if(user8(a[0],&reader,4,1)||user8(a[1],&writer,4,1)){
   pipe_close147(active_space142,pair.read);pipe_close147(active_space142,pair.write);
   return pe32_error1410(998,0);
  }
  return 1;
 }
 uint64_t h=WPIPE_TAG147|a[0];
 if(api==X86_CLOSE_HANDLE1410||api==X86_GET_FLAGS28||api==X86_SET_FLAGS28){
  unsigned set=api==X86_SET_FLAGS28;
  int64_t r=pipe_call147(set?WPIPE_FLAGS147:api==X86_GET_FLAGS28?WPIPE_QUERY147:WPIPE_CLOSE147,
                          h,set?a[1]:0,set?a[2]:0,frame);
  if(r<0)return pe32_error1410((unsigned)-r,0);
  uint32_t flags=(uint32_t)r;
  if(api==X86_GET_FLAGS28&&user8(a[1],&flags,4,1))return pe32_error1410(998,0);
  return 1;
 }
 uint32_t done=0;
 if(!a[3]||a[4])return pe32_error1410(87,0);
 if(user8(a[3],&done,4,1))return pe32_error1410(998,0);
 unsigned write=api==X86_WRITE1410;
 if(a[2]&&!user_access142(a[1],a[2],write?1:2))return pe32_error1410(998,0);
 /* A blocked syscall re-enters at the interrupt instruction. Commit one
  * transfer per return so retries cannot replay previously written bytes. */
 int64_t r=pipe_call147(write?WPIPE_WRITE147:WPIPE_READ147,h,a[1],a[2]>4096?4096:a[2],frame);
 if(r<0)return pe32_error1410((unsigned)-r,0);
 done=(uint32_t)r;
 return user8(a[3],&done,4,1)?pe32_error1410(998,0):1;
}

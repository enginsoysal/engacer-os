/* Constant kernel stack cost regardless of the user buffer length.
 * The CRT gate uses cdecl. Return the original destination or a signed
 * difference between the first unequal unsigned bytes. */
static uint32_t pe32_bytes36(unsigned api,const uint32_t *args){
 uint64_t dst=args[0],src=args[1],size=args[2];
 unsigned compare=api==X86_COMPARE36,fill=api==X86_FILL36;
 unsigned reverse=api==X86_MEMMOVE36&&dst>src&&dst-src<size;
 if(!size)return compare?0:args[0];
 if(!user_access142(dst,size,compare?1:2)||(!fill&&!user_access142(src,size,1)))goto fault;
 uint8_t bytes[256],left[256];
 if(fill)memset(bytes,(uint8_t)src,sizeof(bytes));
 for(uint64_t done=0;done<size;){
  unsigned n=size-done>sizeof(bytes)?sizeof(bytes):(unsigned)(size-done);
  uint64_t offset=reverse?size-done-n:done;
  if(!fill&&user8(src+offset,bytes,n,0))goto fault;
  if(compare){
   if(user8(dst+offset,left,n,0))goto fault;
   for(unsigned i=0;i<n;++i)if(left[i]!=bytes[i])return (uint32_t)(left[i]-bytes[i]);
  }else if(user8(dst+offset,bytes,n,1))goto fault;
  done+=n;
 }
 return compare?0:args[0];
fault:
 finish8(0xc0000005u);
 return 0;
}

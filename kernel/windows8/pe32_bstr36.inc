/* OLE Automation stores a byte count before the data. A BSTR may
 * contain embedded NULs, or even an odd number of bytes. */
static uint32_t pe32_bstr36(unsigned api,const uint32_t *a){
 uint32_t source=a[0],bytes=0;
 if(api==X86_BSTR_FREE36){
  if(source&&(source<4||!slab_release36(source-4,2)))return pe32_error1410(6,0);
  return 0;
 }
 if(api==X86_BSTR_SIZE36||api==X86_BSTR_BSIZE36){
  if(!source)return 0;
  if(source<4||user8(source-4,&bytes,4,0))return pe32_error1410(998,0);
  return api==X86_BSTR_SIZE36?bytes/2:bytes;
 }
 if(api==X86_BSTR36){
  if(!source)return 0;
  for(;;){
   uint16_t unit;
   if((uint64_t)source+bytes+2>UINT64_C(0x100000000)||
      user8(source+bytes,&unit,2,0))return pe32_error1410(998,0);
   if(!unit)break;
   if(bytes>UINT32_MAX-8)return 0;
   bytes+=2;
  }
 }else{
  uint64_t n=(uint64_t)a[1]*(api==X86_BSTR_LEN36?2:1);
  if(n>UINT32_MAX-6)return 0;
  bytes=(uint32_t)n;
 }
 if(source&&bytes&&!user_access142(source,bytes,1))return pe32_error1410(998,0);
 uint32_t base=slab_alloc36(bytes+6,2);
 if(!base)return 0;
 uint8_t block[256]={0};
 uint16_t zero=0;
 if(user8(base,&bytes,4,1))goto fault;
 for(uint32_t offset=0;offset<bytes;){
  unsigned n=bytes-offset;
  if(n>sizeof(block))n=sizeof(block);
  if((source&&user8(source+offset,block,n,0))||user8(base+4+offset,block,n,1))goto fault;
  offset+=n;
 }
 if(user8(base+4+bytes,&zero,2,1))goto fault;
 return base+4;
fault:
 slab_release36(base,2);
 return pe32_error1410(998,0);
}

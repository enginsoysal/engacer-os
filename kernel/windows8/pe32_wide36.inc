/* Windows CRT wchar_t is an unsigned 16-bit code unit. Preserve even
 * unpaired surrogates and return byte addresses into the original text. */
static int unit36(string_window36 *w,uint64_t address){
 int lo=byte_at36(w,address);
 if(lo<0)return -1;
 int hi=byte_at36(w,address+1);
 return hi<0?-1:lo|(hi<<8);
}
static uint32_t pe32_wide36(unsigned api,const uint32_t *args){
 string_window36 lhs={0},rhs={0};
 uint64_t a=args[0],b=api==X86_CRT_WCSLEN36?0:args[1];
 if(api==X86_CRT_WCSSTR36){
  int first=unit36(&rhs,b);
  if(first<0)goto fault;
  if(!first)return (uint32_t)a;
  for(;;a+=2){
   int x=unit36(&lhs,a);
   if(x<0)goto fault;
   if(!x)return 0;
   if(x!=first)continue;
   for(uint64_t j=2;;j+=2){
    int y=unit36(&rhs,b+j);
    if(y<0)goto fault;
    if(!y)return (uint32_t)a;
    x=unit36(&lhs,a+j);
    if(x<0)goto fault;
    if(!x)return 0;
    if(x!=y)break;
   }
  }
 }
 for(uint64_t i=0;;++i){
  int x=unit36(&lhs,a+i*2);
  if(x<0)goto fault;
  if(api==X86_CRT_WCSLEN36){
   if(!x)return (uint32_t)i;
  }else{
   int y=unit36(&rhs,b+i*2);
   if(y<0)goto fault;
   if(!x||x!=y)return (uint32_t)(x-y);
  }
 }
fault:
 finish8(0xc0000005u);
 return 0;
}

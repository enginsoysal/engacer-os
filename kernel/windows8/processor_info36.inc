/* Architecture describes the requested view. Pointer fields always
 * follow the caller ABI. The address envelope may contain unmapped holes. */
static int64_t processor_info36(uint64_t out,unsigned narrow,unsigned native){
 uint32_t words[12]={0},signature;
 unsigned size=narrow?36:48;
 if(!user_access142(out,size,2))return -998;
 __asm__ volatile("cpuid":"=a"(signature):"a"(1):"rbx","rcx","rdx");
 unsigned family=(signature>>8)&15u,model=(signature>>4)&15u;
 if(family==6||family==15)model|=(signature>>12)&0xf0u;
 if(family==15)family+=(signature>>20)&255u;
 unsigned revision=(model<<8)|(signature&15u);
 uint64_t low=narrow?W8_X86_BASE:W8_BASE;
 uint64_t high=(narrow?W8_X86_LIMIT:W8_LIMIT)-1;
#if defined(ENGINE_M14) && !defined(ENGINE_SETUP_MEDIA75)
 if(narrow){
  private_space142 *space=spaces142[active_space142];
  if(space->compat_size36&&w8_fixed_pe_range1412(space->compat_image36,1))
   low=space->compat_image36;
 }else low=W8_FIXED_PE_BASE1412;
#endif
 uint64_t mask=WINDOWS_ONLINE36;
 unsigned processors=0;
 for(uint64_t bits=mask;bits;bits>>=1)processors+=bits&1;
 words[0]=native?9:0;
 words[1]=4096;
 if(narrow){
  words[2]=(uint32_t)low;words[3]=(uint32_t)high;words[4]=(uint32_t)mask;
 }else{
  memcpy(words+2,&low,8);memcpy(words+4,&high,8);memcpy(words+6,&mask,8);
 }
 unsigned i=narrow?5:8;
 words[i]=processors;words[i+1]=native?8664:586;
 words[i+2]=65536;words[i+3]=family|(revision<<16);
 return user8(out,words,size,1)?-998:0;
}

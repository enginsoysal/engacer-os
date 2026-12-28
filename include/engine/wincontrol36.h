#pragma once
/* Active thread state, not a software copy. CRT exception flags have
 * different bit positions from x87 and MXCSR. _controlfp leaves the
 * denormal exception mask unchanged. */
static unsigned fp_masks36(unsigned hw){
 return ((hw&1)<<4)|((hw&2)<<18)|((hw&4)<<1)|((hw&8)>>1)|
        ((hw&16)>>3)|((hw&32)>>5);
}
static unsigned fp_hardware36(unsigned crt){
 return ((crt&16)>>4)|((crt&8)>>1)|((crt&4)<<1)|((crt&2)<<3)|((crt&1)<<5);
}
static unsigned fp_mx36(unsigned mx){
 unsigned den=(mx>>6)&1u,flush=(mx>>15)&1u;
 return fp_masks36(mx>>7)|((mx>>5)&0x300u)|
        ((den?(flush?1u:2u):(flush?3u:0u))<<24);
}
static unsigned fp_cw36(unsigned cw){
 unsigned precision=(cw>>8)&3;
 return fp_masks36(cw)|((cw>>2)&0x300u)|((cw&0x1000u)<<6)|
        (precision==0?0x20000u:precision==2?0x10000u:0);
}
static unsigned fp_control36(unsigned value,unsigned mask,unsigned i386){
 unsigned mx;
 __asm__ volatile("stmxcsr %0":"=m"(mx));
 unsigned before=fp_mx36(mx);
 unsigned common=mask&0x31fu;
 unsigned requested=(before&~mask)|(value&mask);
 unsigned bits=(fp_hardware36(common)<<7)|((common&0x300u)<<5);
 unsigned next=(mx&~bits)|(((fp_hardware36(requested)<<7)|((requested&0x300u)<<5))&bits);
 if(mask&0x03000000u){
  _Alignas(16) unsigned char save[512];
  __asm__ volatile("fxsave64 %0":"=m"(save));
  unsigned mode=(requested>>24)&3u;
  next&=~0x8040u;
  if(mode==1||mode==3)next|=0x8000u;
  if((mode==1||mode==2)&&(save[28]&64))next|=64;
 }
 if(next!=mx)__asm__ volatile("ldmxcsr %0"::"m"(next):"memory");
 unsigned result=fp_mx36(next);
 if(!i386)return result;
 unsigned short cw;
 __asm__ volatile("fnstcw %0":"=m"(cw));
 unsigned old=fp_cw36(cw);
 requested=(old&~mask)|(value&mask);
 bits=fp_hardware36(common)|((common&0x300u)<<2);
 unsigned short updated=(cw&~bits)|((fp_hardware36(requested)|((requested&0x300u)<<2))&bits);
 if(mask&0x30000u){
  unsigned pc=(requested>>16)&3u;
  if(pc!=3)updated=(updated&~0x300u)|(pc==2?0:pc==1?0x200:0x300);
 }
 if(mask&0x40000u)updated=(updated&~0x1000u)|((requested>>6)&0x1000u);
 if(updated!=cw)__asm__ volatile("fldcw %0"::"m"(updated):"memory");
 unsigned x87=fp_cw36(updated);
 if((x87^result)&0x8031fu)x87|=0x80000000u;
 return x87|(result&0x03000000u);
}

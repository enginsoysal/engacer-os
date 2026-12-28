#include <engine/wincontrol36.h>
int entry(void){
 unsigned short fc=0x27f;unsigned mx=0x1f80;
 for(unsigned arch=0;arch<2;++arch)
 for(unsigned round=0;round<4;++round)
 for(unsigned i=0;i<32;++i){
  __asm__ volatile("fninit; fldcw %0; ldmxcsr %1"::"m"(fc),"m"(mx));
  unsigned expected=0x80000|(arch<<16)|(round<<8)|i;
  if(fp_control36(expected,0x8031f,arch)!=expected)return 1;
  if(fp_control36(0,0,arch)!=expected)return 2;
  unsigned short control;unsigned actual;
  __asm__ volatile("fnstcw %0; stmxcsr %1":"=m"(control),"=m"(actual));
  unsigned flags=2;
  unsigned positions[]={5,4,3,2,0};
  for(unsigned j=0;j<5;++j)flags|=((i>>j)&1)<<positions[j];
  if(control!=(arch?(flags|0x240|(round<<10)):fc))return 3;
  if(actual!=((flags<<7)|(round<<13)))return 4;
 }
 __asm__ volatile("fninit; ldmxcsr %0"::"m"(mx));
 return 0;
}

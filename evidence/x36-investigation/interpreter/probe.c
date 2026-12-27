/* Offline feasibility only. Guest memory consists of NX byte arrays.
 * Stop on the first imported function. No guest-to-host API forwarding. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "include/x86emu.h"
enum { stack_start=0x60000000, stack_bytes=0x100000, gates=0x70000000 };
static unsigned char *image,stack[stack_bytes],*rights;
static unsigned base,length,imports,reason,at,reads,writes;
static int stop(x86emu_t *emu,unsigned why,unsigned address){
 if(!reason){reason=why;at=address;}
 x86emu_stop(emu);
 return 1;
}
static int fault(x86emu_t *emu,u8 vector,unsigned type){
 (void)type;return stop(emu,3,vector);
}
static int before(x86emu_t *emu){
 unsigned pc=emu->x86.R_EIP;
 if(reason)return 1;
 if(pc>=gates && (pc-gates)%16==0 && (pc-gates)/16<imports)
  return stop(emu,1,(pc-gates)/16);
 return 0;
}
static unsigned access32(x86emu_t *emu,u32 addr,u32 *value,unsigned type){
 unsigned size=type&255,mode=type&~255u;
 if(reason)return 1;
 if(size>2||mode>X86EMU_MEMIO_X)return stop(emu,4,addr);
 unsigned n=1u<<size,offset=addr-base;
 unsigned char *p;
 if(offset<=length-n){
  unsigned bit=mode==X86EMU_MEMIO_X?1:mode==X86EMU_MEMIO_W?2:4;
  if(!(rights[offset>>12]&bit)||!(rights[(offset+n-1)>>12]&bit))return stop(emu,5,addr);
  p=image+offset;
 }else if(addr-stack_start<=stack_bytes-n&&mode!=X86EMU_MEMIO_X)p=stack+(addr-stack_start);
 else return stop(emu,6,addr);
 if(mode==X86EMU_MEMIO_W){memcpy(p,value,n);writes++;}
 else {*value=0;memcpy(value,p,n);reads++;}
 return 0;
}
#include <fcntl.h>
#include <io.h>
int main(void){
 _setmode(_fileno(stdin),_O_BINARY);
 unsigned fields[4];
 if(fread(fields,4,4,stdin)!=4)return 10;
 base=fields[0];length=fields[1];imports=fields[3];
 if(!length||(length&4095)||length>32u*1024*1024||base<65536||
    base>stack_start-length||fields[2]>=length||imports>4096)return 11;
 image=malloc(length);rights=malloc(length/4096);
 if(!image||!rights||fread(image,1,length,stdin)!=length||
    fread(rights,1,length/4096,stdin)!=length/4096)return 12;
 x86emu_t *emu=x86emu_new(0,0);
 if(!emu)return 13;
 x86emu_set_memio_handler(emu,access32);
 x86emu_set_intr_handler(emu,fault);
 x86emu_set_code_handler(emu,before);
 emu->x86.R_CS=0;emu->x86.R_CS_BASE=0;
 for(unsigned i=0;i<6;i++){
  emu->x86.seg[i].limit=0xffffffff;
  emu->x86.seg[i].acc|=0x400;
 }
 emu->x86.R_EIP=base+fields[2];
 emu->x86.R_ESP=stack_start+stack_bytes-16;
 emu->max_instr=50000000;
 unsigned result=x86emu_run(emu,X86EMU_RUN_MAX_INSTR);
 printf("%u %u %u %llu %u %u\n",reason,at,result,(unsigned long long)emu->x86.R_TSC,reads,writes);
 x86emu_done(emu);free(image);free(rights);
 return 0;
}

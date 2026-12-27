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
 if(pc>=gates && (pc-gates)%16==0 && ((pc-gates)/16<imports||((pc-gates)/16>=4096&&(pc-gates)/16<4096+OP_COUNT)))
  {reason=1;at=(pc-gates)/16;return 1;}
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

/* Per-process 64 KiB allocation granularity. One kernel-owned page records
 * lengths in pages at allocation bases. Only complete owned regions can
 * be released, never a stack, image or caller-supplied interior address. */
/* Locate the original allocation even when the range starts in its
 * second or later 64 KiB block. Never coalesce adjacent reservations. */
static uint32_t pe32_range36(const uint32_t *args,unsigned commit){
 uint16_t *regions=spaces142[active_space142]->compat_regions22;
 uint64_t addr=args[0],size=args[1];
 if(!regions||addr<PE32_ARENA22||addr>=PE32_END36)return pe32_error1410(487,0);
 unsigned slot=(unsigned)((addr-PE32_ARENA22)>>16);
 while(slot&&!regions[slot])--slot;
 uint64_t base=PE32_ARENA22+((uint64_t)slot<<16),bytes=(uint64_t)regions[slot]<<12;
 if(addr-base>=bytes||size>bytes-(addr-base))return pe32_error1410(487,0);
 if(!size&&(commit||addr!=base))return pe32_error1410(87,0);
 uint64_t first=addr&~UINT64_C(4095),end=size?(addr+size+4095)&~UINT64_C(4095):base+bytes;
 if(!commit){
  int64_t result=decommit36(first,end-first);
  return result<0?pe32_error1410((unsigned)-result,0):1;
 }
 if(args[3]!=4&&args[3]!=2)return pe32_error1410(87,0);
 for(uint64_t at=first;at<end;at+=4096){
  uint64_t *p=pte8(at,0);
  if(!p||!(*p&(1|RESERVED141))||!(*p&4))return pe32_error1410(487,0);
 }
 for(uint64_t at=first;at<end;at+=4096){
  uint64_t *p=pte8(at,0);
  if(*p&PAGE_UNCOMMITTED1411){
   *p=RESERVED141|4|NX|(args[3]==4?2:0);
   account_memory1411(0,1);
  }
 }
 return (uint32_t)first;
}
static uint32_t pe32_alloc22(const uint32_t *args){
 if(args[0]&&args[2]==0x1000)return pe32_range36(args,1);
 uint64_t size=((uint64_t)args[1]+4095)&~UINT64_C(4095);
 if(!size||args[0]||(args[2]!=0x3000&&args[2]!=0x1000)||
    (args[3]!=4&&args[3]!=2))return pe32_error1410(87,0);
 if(size>mapping_limit141(PE32_ARENA22,size))return pe32_error1410(8,0);
 private_space142 *space=spaces142[active_space142];
 if(!space->compat_regions22){
  space->compat_regions22=(uint16_t*)(uintptr_t)allocate8();
  if(!space->compat_regions22)return pe32_error1410(8,0);
  memset(space->compat_regions22,0,4096);
 }
 uint16_t *regions=space->compat_regions22;
 unsigned blocks=(unsigned)((size+65535)>>16),run=0;
 for(unsigned i=0;i<PE32_BLOCKS22;){
  if(regions[i]){run=0;i+=(regions[i]+15u)/16u;continue;}
  ++i;
  if(++run<blocks)continue;
  unsigned first=i-blocks;
  uint32_t base=PE32_ARENA22+(first<<16);
  if(map8(base,size,args[3]==4?3:1))return pe32_error1410(8,0);
  regions[first]=(uint16_t)(size>>12);
  return base;
 }
 return pe32_error1410(8,0);
}
static uint32_t pe32_free22(const uint32_t *args){
 uint16_t *regions=spaces142[active_space142]->compat_regions22;
 uint32_t base=args[0],slot=(base-PE32_ARENA22)>>16;
 if(args[2]==0x4000)return pe32_range36(args,0);
 if(args[1]||args[2]!=0x8000)return pe32_error1410(87,0);
 if(!regions||(base&65535)||slot>=PE32_BLOCKS22||!regions[slot])
  return pe32_error1410(487,0);
 unsigned pages=regions[slot];
 for(unsigned i=0;i<pages;++i){
  uint64_t *p=pte8(base+i*4096u,0);
  if(!p||!(*p&(1|RESERVED141))||!(*p&4))return pe32_error1410(487,0);
 }
 for(unsigned i=0;i<pages;++i){
  uint64_t va=base+i*4096u,*p=pte8(va,0),physical=*p&UINT64_C(0x000ffffffffff000);
  unsigned present=*p&1;
  account_memory1411(-(int)present,-!(*p&PAGE_UNCOMMITTED1411));
  *p=0;
  __asm__ volatile("invlpg (%0)"::"r"(va):"memory");
  if(present)free_owned8(physical);
 }
 virtual_pages141-=pages;
 regions[slot]=0;
 return 1;
}

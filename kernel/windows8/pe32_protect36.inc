/* VirtualProtect for private i386 allocations and writable image data.
 * Mapping changes are serialized by the Windows worker. Validate all pages
 * and the output before modifying the first translation. */
static uint32_t pe32_protect36(const uint32_t *args){
 uint32_t address=args[0],bytes=args[1],mode=args[2],output=args[3];
 if(!bytes||bytes-1>UINT32_MAX-address||(mode!=2&&mode!=4&&mode!=0x20))
  return pe32_error1410(87,0);
 uint32_t first=address&~4095u;
 uint64_t end=((uint64_t)address+bytes+4095)&~UINT64_C(4095);
 private_space142 *space=spaces142[active_space142];
 unsigned owned=0;
 if(first>=PE32_ARENA22){
  unsigned slot=(first-PE32_ARENA22)>>16;
  const uint16_t *regions=space->compat_regions22;
  if(regions&&slot<PE32_BLOCKS22){
   while(slot&&!regions[slot])--slot;
   uint64_t base=PE32_ARENA22+(slot<<16);
   owned=end<=base+(uint64_t)regions[slot]*4096;
  }
 }else if(first>=space->compat_image36&&
          end<=(uint64_t)space->compat_image36+space->compat_headers36){
  /* The loader copied the headers into this address space. The validated
   * sections start on later pages. The original file stays immutable. */
  if(mode==0x20)return pe32_error1410(5,0);
  owned=1;
 }else{
  for(unsigned i=0;i<32&&space->compat_data36[i].start;++i){
   if(first>=space->compat_data36[i].start&&end<=space->compat_data36[i].end){
    if((space->seal_mask36&(UINT32_C(1)<<i))||mode==0x20)return pe32_error1410(5,0);
    owned=1;break;
   }
  }
 }
 if(!owned)return pe32_error1410(487,0);
 uint32_t old=0;
 for(uint64_t va=first;va<end;va+=4096){
  const uint64_t *entry=pte8(va,0);
  if(!entry||(*entry&5)!=5)return pe32_error1410(487,0);
  if(va==first)old=(*entry&NX)?((*entry&2)?4:2):0x20;
 }
 if(!output||!user_access142(output,sizeof(old),2)||user8(output,&old,sizeof(old),1))
  return pe32_error1410(998,0);
 uint64_t bits=mode==0x20?0:NX|(mode==4?2:0);
 for(uint64_t va=first;va<end;va+=4096){
  uint64_t *entry=pte8(va,0);
  *entry=(*entry&~(NX|UINT64_C(2)))|bits;
  __asm__ volatile("invlpg (%0)"::"r"(va):"memory");
 }
 return 1;
}

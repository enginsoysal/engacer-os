/* Per-address-space, single-direction page lifecycle for a reviewed
 * installer. Only mixed image extents are candidates. No writable alias,
 * no promotion of stack/heap/data, and no path back to writable via
 * VirtualProtect. Engacer runs one user context on this CPU at a time. */
static unsigned pe32_seal36(const trap_frame *frame,uint64_t address){
 if(frame->error!=21u||frame->rip>UINT32_MAX||address<frame->rip||
    address-frame->rip>=15||address>UINT32_MAX)return 0;
 private_space142 *space=spaces142[active_space142];
 if(!space||!space->compat_x86||!space->seal_mask36||
    address<space->compat_image36||address-space->compat_image36>=space->compat_size36)return 0;
 uint64_t page=address&~UINT64_C(4095);
 for(unsigned i=0;i<32;++i){
  if(!(space->seal_mask36&(UINT32_C(1)<<i))||
     page<space->compat_data36[i].start||page>=space->compat_data36[i].end)continue;
  uint64_t *entry=pte8(page,0);
  if(!entry||(*entry&(NX|7))!=(NX|7))return 0;
  uint64_t prev=*entry;
  *entry=prev&~(NX|UINT64_C(2));
  __asm__ volatile("invlpg (%0)"::"r"(page):"memory");
  serial_text("PE32_SEAL36 pid=");serial_hex(input8.process_id);
  serial_text(" ip=");serial_hex(frame->rip);
  serial_text(" page=");serial_hex(page);
  serial_text(" old=");serial_hex(prev&(NX|7));
  serial_text(" new=");serial_hex(*entry&(NX|7));serial_text("\n");
  return 1;
 }
 return 0;
}

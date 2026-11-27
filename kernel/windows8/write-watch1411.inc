static int64_t write_watch1411(uint64_t base,uint64_t bytes,uint64_t out,
                               uint64_t capacity,uint64_t mode){
 if(!bytes||bytes>24*1024*1024||!user_range8(base,bytes)||mode>2||
    (mode==2?(out||capacity):(!out||!capacity)))return -87;
 uint64_t first=base&~UINT64_C(4095),end=(base+bytes+4095)&~UINT64_C(4095);
 for(uint64_t page=first;page<end;page+=4096){
  const uint64_t *pte=pte8(page,0);
  if(!pte||!(*pte&WRITE_WATCH1411))return -87;
 }
 uint64_t found=0,stop=first;
 if(mode!=2){
  for(;stop<end&&found<capacity;stop+=4096){
   const uint64_t *pte=pte8(stop,0);
   if(!(*pte&PAGE_DIRTY1411))continue;
   if(!user_range8(out,(found+1)*sizeof(stop))||
      user8(out+found*sizeof(stop),&stop,sizeof(stop),1))return -998;
   ++found;
  }
 }else stop=end;
 if(mode)for(uint64_t page=first;page<stop;page+=4096){
  uint64_t *pte=pte8(page,0);
  if(!(*pte&PAGE_DIRTY1411))continue;
  *pte&=~PAGE_DIRTY1411;
  __asm__ volatile("invlpg (%0)"::"r"(page):"memory");
 }
 return (int64_t)found;
}

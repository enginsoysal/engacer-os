/* Private WDM descriptors for CPU-visible data whose pages stay resident.
 * Physical page identities stay inside the native memory manager. */
enum { MDL1413_MAPPED=1, MDL1413_LOCKED=2, MDL1413_NONPAGED=4, MDL1413_PARTIAL=0x10,
       MDL1413_TAG=0x3331444d };
typedef struct mdl_slot1413 {
 wdm1413_mdl *header;
 uint64_t address,pin,view;
 uint32_t length,capacity,children,flags;
 struct mdl_slot1413 *parent;
} mdl_slot1413;
static mdl_slot1413 driver_mdls1413[8];
static lock142 driver_mdls_lock1413;

static unsigned mdl_page_count1413(uint64_t address,uint32_t length){
 return (unsigned)((length+(address&4095u)+4095u)/4096u);
}

static mdl_slot1413 *mdl_lookup1413(const wdm1413_mdl *header){
 if(header)for(unsigned i=0;i<8;++i)if(driver_mdls1413[i].header==header)return &driver_mdls1413[i];
 return 0;
}

static void mdl_write_header1413(mdl_slot1413 *slot,unsigned flags){
 slot->flags=flags;
 *slot->header=(wdm1413_mdl){.size=(int16_t)(sizeof(*slot->header)+slot->capacity*sizeof(uint64_t)),
  .flags=(int16_t)flags,.mapped_system_va=flags&MDL1413_MAPPED?slot->view:0,
  .start_va=slot->address&~UINT64_C(4095),.byte_count=slot->length,
  .byte_offset=(uint32_t)(slot->address&4095u)};
}

static wdm1413_mdl *MS driver_mdl_allocate1413(void *address,uint32_t length,uint8_t secondary,
                                              uint8_t charge,wdm1413_irp *request){
 uint64_t start=(uintptr_t)address;
 if(!start||!length||length>W8_MDL_MAX_BYTES1413||start+length<start||
    secondary||charge||request)return 0;
 unsigned capacity=mdl_page_count1413(start,length);
 lock_enter142(&driver_mdls_lock1413);
 wdm1413_mdl *header=0;
 for(unsigned i=0;i<8;++i){
  mdl_slot1413 *slot=&driver_mdls1413[i];
  if(slot->header)continue;
  header=driver_pool_allocate1413(0x40,sizeof(*header)+capacity*sizeof(uint64_t),MDL1413_TAG);
  if(header){
   *slot=(mdl_slot1413){.header=header,.address=start,.length=length,.capacity=capacity};
   mdl_write_header1413(slot,0);
  }
  break;
 }
 lock_leave142(&driver_mdls_lock1413);
 return header;
}

static unsigned mdl_pin1413(mdl_slot1413 *slot,unsigned write,unsigned flags){
 if(!slot||slot->pin||slot->parent)return 0;
 int64_t pin=(int64_t)sys8(W8_SYS_WDM_MDL1413,W8_MDL_PIN1413,slot->address,slot->length,write,0);
 if(pin<=0)return 0;
 slot->pin=(uint64_t)pin;
 if(flags&MDL1413_MAPPED)slot->view=slot->address;
 mdl_write_header1413(slot,flags);
 return 1;
}

static void MS driver_mdl_probe_lock1413(wdm1413_mdl *header,uint8_t mode,unsigned operation){
 lock_enter142(&driver_mdls_lock1413);
 unsigned ok=mode<=1&&operation<=2&&mdl_pin1413(mdl_lookup1413(header),operation!=0,MDL1413_LOCKED);
 lock_leave142(&driver_mdls_lock1413);
 if(!ok)fail8("Invalid private MDL page lock.");
}

static void MS driver_mdl_build_nonpaged1413(wdm1413_mdl *header){
 lock_enter142(&driver_mdls_lock1413);
 mdl_slot1413 *slot=mdl_lookup1413(header);
 unsigned ok=0;
 if(slot&&slot->address>=DRIVER_POOL_BASE1413){
  uint64_t offset=slot->address-DRIVER_POOL_BASE1413;
  unsigned index=(unsigned)(offset/DRIVER_POOL_SLOT1413);
  if(offset<16u*DRIVER_POOL_SLOT1413&&index<16){
   unsigned within=(unsigned)(offset%DRIVER_POOL_SLOT1413);
   lock_enter142(&driver_pool_lock1413);
   if(within<driver_pool1413[index].bytes&&slot->length<=driver_pool1413[index].bytes-within)
    ok=mdl_pin1413(slot,1,MDL1413_NONPAGED|MDL1413_MAPPED);
   lock_leave142(&driver_pool_lock1413);
  }
 }
 lock_leave142(&driver_mdls_lock1413);
 if(!ok)fail8("Private nonpaged MDL must describe live driver pool memory.");
}

static void MS driver_mdl_partial1413(wdm1413_mdl *source,wdm1413_mdl *target,
                                      void *address,uint32_t length){
 uint64_t start=(uintptr_t)address;
 lock_enter142(&driver_mdls_lock1413);
 mdl_slot1413 *from=mdl_lookup1413(source),*to=mdl_lookup1413(target);
 unsigned valid=from&&to&&from!=to&&(from->pin||from->parent)&&
  !to->pin&&!to->parent&&!to->children&&start>=from->address&&start-from->address<from->length;
 if(valid){
  uint32_t remaining=from->length-(uint32_t)(start-from->address);
  if(!length)length=remaining;
  valid=length<=remaining&&mdl_page_count1413(start,length)<=to->capacity;
  if(valid){
   to->address=start;to->length=length;to->parent=from;
   ++from->children;
   if(from->flags&MDL1413_MAPPED)to->view=from->view+(start-from->address);
   unsigned flags=MDL1413_PARTIAL|(from->flags&(MDL1413_NONPAGED|MDL1413_MAPPED));
   mdl_write_header1413(to,flags);
  }
 }
 lock_leave142(&driver_mdls_lock1413);
 if(!valid)fail8("Private partial MDL exceeds its locked source or target capacity.");
}

/* Only isolated driver-space mappings of ordinary cached RAM are supported. */
static void *MS driver_mdl_map1413(wdm1413_mdl *header,uint8_t mode,unsigned cache,
                                   void *requested,unsigned fatal,unsigned priority){
 const unsigned no_write=0x80000000u,no_execute=0x40000000u;
 unsigned level=priority&~(no_write|no_execute);
 if(mode||cache!=1||requested||fatal||(level!=0&&level!=16&&level!=32))return 0;
 lock_enter142(&driver_mdls_lock1413);
 mdl_slot1413 *slot=mdl_lookup1413(header);
 int64_t mapped=0;
 if(slot&&!(slot->flags&MDL1413_MAPPED)&&!slot->children){
  mdl_slot1413 *root=slot;
  while(root->parent)root=root->parent;
  if(root->pin)mapped=(int64_t)sys8(W8_SYS_WDM_MDL1413,W8_MDL_MAP1413,root->pin,
                                    slot->address,slot->length,(priority&no_write)!=0);
  if(mapped>0){
   slot->view=(uint64_t)mapped;
   mdl_write_header1413(slot,slot->flags|MDL1413_MAPPED);
  }
 }
 lock_leave142(&driver_mdls_lock1413);
 return mapped>0?(void *)(uintptr_t)mapped:0;
}

static unsigned mdl_drop_mapping1413(mdl_slot1413 *slot){
 if(!(slot->flags&MDL1413_MAPPED)||slot->view==slot->address)return 1;
 if(slot->parent&&(slot->parent->flags&MDL1413_MAPPED))return 1;
 if(sys8(W8_SYS_WDM_MDL1413,W8_MDL_UNMAP1413,slot->view,0,0,0))return 0;
 slot->view=0;
 mdl_write_header1413(slot,slot->flags&~MDL1413_MAPPED);
 return 1;
}

static void MS driver_mdl_unmap1413(void *address,wdm1413_mdl *header){
 lock_enter142(&driver_mdls_lock1413);
 mdl_slot1413 *slot=mdl_lookup1413(header);
 unsigned ok=slot&&slot->view==(uintptr_t)address&&slot->view&&
             slot->view!=slot->address&&!slot->children&&
             (!slot->parent||!(slot->parent->flags&MDL1413_MAPPED))&&mdl_drop_mapping1413(slot);
 lock_leave142(&driver_mdls_lock1413);
 if(!ok)fail8("Invalid private MDL mapping release.");
}

static unsigned mdl_unpin1413(mdl_slot1413 *slot){
 if(!mdl_drop_mapping1413(slot))return 0;
 if(!slot->pin)return 1;
 if(sys8(W8_SYS_WDM_MDL1413,W8_MDL_UNPIN1413,slot->pin,0,0,0))return 0;
 slot->pin=0;
 return 1;
}

static void MS driver_mdl_unlock1413(wdm1413_mdl *header){
 lock_enter142(&driver_mdls_lock1413);
 mdl_slot1413 *slot=mdl_lookup1413(header);
 unsigned ok=slot&&slot->pin&&!slot->children&&(slot->flags&MDL1413_LOCKED)&&mdl_unpin1413(slot);
 if(ok)mdl_write_header1413(slot,0);
 lock_leave142(&driver_mdls_lock1413);
 if(!ok)fail8("Private MDL unlock with invalid lifetime or retained children.");
}

static void mdl_release1413(mdl_slot1413 *slot){
 if(slot->parent)--slot->parent->children;
 wdm1413_mdl *header=slot->header;
 *slot=(mdl_slot1413){0};
 driver_pool_free1413(header,MDL1413_TAG);
}

static void MS driver_mdl_free1413(wdm1413_mdl *header){
 lock_enter142(&driver_mdls_lock1413);
 mdl_slot1413 *slot=mdl_lookup1413(header);
 unsigned ok=slot&&!slot->children&&(!slot->pin||(slot->flags&MDL1413_NONPAGED))&&mdl_unpin1413(slot);
 if(ok)mdl_release1413(slot);
 lock_leave142(&driver_mdls_lock1413);
 if(!ok)fail8("Private MDL freed while locked or still referenced.");
}

static void driver_mdls_close1413(void){
 /* Driver workers are already joined. Drop children before their parents. */
 for(unsigned pass=0;pass<8;++pass)
  for(unsigned i=0;i<8;++i){
   mdl_slot1413 *slot=&driver_mdls1413[i];
   if(!slot->header||slot->children)continue;
   if(!mdl_unpin1413(slot))fail8("Private MDL page pin could not be released.");
   mdl_release1413(slot);
  }
}

/* Retained lifetime objects are distinct from live private address spaces. */
static int new_process_object142(void){
 if(process_id142==UINT32_MAX)return -1;for(unsigned i=0;i<32;++i)if(!process_objects142[i].used){process_objects142[i]=(process_object142){.affinity36=WINDOWS_ONLINE36,.used=1,.pid=process_id142++,.slot=UINT32_MAX};return (int)i;}return -1;
}
static void drop_process_object142(unsigned object){process_object142*o=process_objects142+object;if(o->used&&!o->live&&!o->refs)memset(o,0,sizeof(*o));}
static int process_handle_slot142(uint64_t handle){
 unsigned slot=(unsigned)(handle&63);if((handle&W8_HANDLE_TAG_MASK)!=W8_PROCESS_TAG||slot>=32)return -1;process_handle142*h=spaces142[active_space142]->handles+slot;
 return h->live&&h->generation==((handle&UINT64_C(0x1fffffff))>>6)&&h->object<32&&process_objects142[h->object].used?(int)slot:-1;
}
static uint64_t new_process_handle142(unsigned object,unsigned kind){
 if(process_handle_generation142>=0x7fffffu)return 0;unsigned slot=0;while(slot<32&&spaces142[active_space142]->handles[slot].live)++slot;if(slot==32)return 0;
 process_handle142*h=spaces142[active_space142]->handles+slot;*h=(process_handle142){1,++process_handle_generation142,object,kind,0x1fffffu};++process_objects142[object].refs;
 return W8_PROCESS_TAG|((uint64_t)h->generation<<6)|slot;
}
static int64_t close_process_handle142(uint64_t handle){int slot=process_handle_slot142(handle);if(slot<0)return -1;process_handle142*h=spaces142[active_space142]->handles+slot;unsigned object=h->object;h->live=0;--process_objects142[object].refs;drop_process_object142(object);return 0;}
#ifdef ENGINE_M14
static int64_t query_process_space1411(unsigned pid){
 if(!pid)return -87;
 for(unsigned i=0;i<SPACES142;++i){
  const private_space142 *space=spaces142[i];
  if(!space)continue;
  const process_object142 *object=process_objects142+space->object;
  if(!object->live||object->pid!=pid)continue;
  return equal8(space->named_owner1410,spaces142[active_space142]->named_owner1410)?
         (int64_t)i:-5;
 }
 return -87;
}
static int64_t restart_register36(uint64_t source,uint64_t flags){
 if(flags&~UINT64_C(15))return -87;
 restart_info36 next={.flags=(unsigned)flags};
 if(source){
  while(next.length<1025){
   uint16_t ch;
   if(user8(source+next.length*2,&ch,2,0))return -87;
   if(!ch)break;
   next.arguments[next.length++]=ch;
  }
  if(next.length>1024)return -87;
 }
 next.length++;
 memcpy(restart_table36+active_space142,&next,sizeof(next));return 0;
}
static int64_t restart_query36(uint64_t handle,uint64_t command,uint64_t capacity,uint64_t flags){
 unsigned slot=active_space142;
 if(handle!=UINT64_MAX){
  int h=process_handle_slot142(handle);if(h<0)return -6;
  process_handle142*grant=spaces142[slot]->handles+h;
  if(grant->kind!=1)return -6;
  if(!(grant->access&0x10))return -5;
  process_object142*o=process_objects142+grant->object;
  if(!o->live||o->slot>=SPACES142)return -1168;
  slot=o->slot;
  if(!spaces142[slot]||!equal8(spaces142[slot]->named_owner1410,
                             spaces142[active_space142]->named_owner1410))return -5;
 }
 unsigned n;
 if(!user_access142(capacity,4,3)||!user_access142(flags,4,2)||
    user8(capacity,&n,4,0)||(!command&&n))return -87;
 restart_info36*r=restart_table36+slot;
 if(!r->length)return -1168;
 if(user8(capacity,&r->length,4,1))return -87;
 if(command&&n<r->length)return -122;
 if(command&&user8(command,r->arguments,2*r->length,1))return -87;
 return user8(flags,&r->flags,4,1)?-87:0;
}
static int64_t console_operation36(uint64_t op,uint64_t value,uint64_t units){
 unsigned slot=active_space142;console36*con=membership36[slot];
 if(op==0){leave_console36(slot);return 0;}
 if(op==1||op==2){
  if(con)return -5;
  if(op==1){new_console36(slot);return membership36[slot]?0:-8;}
  if(value>UINT32_MAX)return -87;
  unsigned pid=value==UINT32_MAX?process_objects142[spaces142[slot]->object].parent_pid:(unsigned)value;
  int64_t peer=query_process_space1411(pid);
  if(peer<0)return peer;
  if(group142[slot]!=group142[peer])return -5;
  if(!membership36[peer])return -6;
  membership36[slot]=membership36[peer];++membership36[slot]->refs;return 0;
 }
 if(!con)return -6;
 if(op==3){
  if(units>32766)return -87;
  unsigned bytes=(unsigned)units*2;
  if(bytes&&!user_access142(value,bytes,1))return -998;
  uint64_t fresh[16]={0};int error=0;
  for(unsigned offset=0;offset<bytes;offset+=4096){
   uint64_t page=fresh[offset/4096]=page_alloc();
   if(!page){error=8;break;}
   if(user8(value+offset,(void*)(uintptr_t)page,bytes-offset>4096?4096:bytes-offset,0)){error=998;break;}
  }
  for(unsigned i=0;i<16;i++){
   uint64_t discard=error?fresh[i]:con->pages[i];
   if(discard)page_free(discard);
  }
  if(error)return -error;
  memcpy(con->pages,fresh,sizeof(fresh));con->length=(unsigned)units;return 0;
 }
 if(op==4&&units){
  unsigned bytes=(con->length<units?con->length:(unsigned)units-1)*2;
  if(!user_access142(value,bytes+2,2))return -998;
  for(unsigned offset=0;offset<bytes;offset+=4096)
   if(user8(value+offset,(void*)(uintptr_t)con->pages[offset/4096],bytes-offset>4096?4096:bytes-offset,1))return -998;
  uint16_t end=0;
  return user8(value+bytes,&end,2,1)?-998:(int64_t)con->length;
 }
 return -87;
}
/* Only duplicate grants within this process. Do not silently downgrade
 * inheritance or transfer authority to another address space. */
static int64_t duplicate_process36(uint64_t source,unsigned access,unsigned flags){
 if(flags&~3u)return -87;
 unsigned object=spaces142[active_space142]->object,kind=1,allowed=0x1fffffu;
 if(source!=UINT64_MAX){
  int slot=process_handle_slot142(source);
  if(slot<0)return -6;
  process_handle142 h=spaces142[active_space142]->handles[slot];
  object=h.object;kind=h.kind;allowed=h.access;
 }
 if(flags&2u)access=allowed;
 int64_t result=-5;
 if(!(access&~allowed)){
  uint64_t copy=new_process_handle142(object,kind);
  if(copy){
   spaces142[active_space142]->handles[process_handle_slot142(copy)].access=access;
   result=(int64_t)copy;
  }else result=-8;
 }
 if((flags&1u)&&source!=UINT64_MAX)close_process_handle142(source);
 return result;
}
static int64_t open_process148(unsigned pid,unsigned access,unsigned inherit){
 if(!pid)return -87;if(inherit||access&~0x101618u)return -50;
 int64_t target=query_process_space1411(pid);
 if(target<0)return target;
 if((access&0x218u)&&target!=active_space142)return -50;
 uint64_t handle=new_process_handle142(spaces142[target]->object,1);
 if(!handle)return -8;
 int slot=process_handle_slot142(handle);
 spaces142[active_space142]->handles[slot].access=access;
 return (int64_t)handle;
}
static int64_t process_self_access1411(uint64_t handle,unsigned access){
 if(handle==UINT64_MAX)return 0;
 int slot=process_handle_slot142(handle);
 if(slot<0)return -6;
 const private_space142 *space=spaces142[active_space142];
 const process_handle142 *grant=space->handles+slot;
 if(grant->kind!=1)return -6;
 if(access&~grant->access)return -5;
 return grant->object==space->object?0:-50;
}
static int64_t process_memory_counters1411(uint64_t handle,uint64_t output){
 int64_t status=process_self_access1411(handle,0x400);
 if(status==-5)status=process_self_access1411(handle,0x1000);
 if(status)return status;
 const private_space142 *space=spaces142[active_space142];
 uint64_t counters[]={space->lazy_faults,space->resident_pages,space->peak_resident_pages,
                     space->commit_pages,space->peak_commit_pages};
 return user8(output,counters,sizeof(counters),1)?-998:0;
}
static unsigned readable_process_range1411(uint64_t address,uint64_t bytes,unsigned write){
 if(!bytes)return 1;
 if(!user_range8(address,bytes))return 0;
 for(uint64_t page=address&~UINT64_C(4095);page<address+bytes;page+=4096){
  uint64_t *entry=pte8(page,0);
  if(!entry||!(*entry&(1|RESERVED141))||(write&&!(*entry&2)))return 0;
 }
 return 1;
}
static int64_t read_process_memory1411(uint64_t handle,uint64_t request){
 int64_t result=process_self_access1411(handle,0x10u);
 if(result)return result;
 w8_process_read1411 r;
 if(user8(request,&r,sizeof(r),0))return -998;
 uint64_t copied=0;
 if(r.transferred&&user8(r.transferred,&copied,sizeof(copied),1))return -998;
 if(!readable_process_range1411(r.source,r.bytes,0)||
    !readable_process_range1411(r.destination,r.bytes,1))return -299;
 unsigned reverse=r.destination>r.source&&r.destination-r.source<r.bytes;
 uint8_t scratch[256];
 while(copied<r.bytes){
  uint64_t remaining=r.bytes-copied;
  unsigned chunk=remaining>sizeof(scratch)?sizeof(scratch):(unsigned)remaining;
  uint64_t offset=reverse?remaining-chunk:copied;
  if(user8(r.source+offset,scratch,chunk,0)||
     user8(r.destination+offset,scratch,chunk,1)){
   result=-299;break;
  }
  copied+=chunk;
 }
 if(r.transferred&&user8(r.transferred,&copied,sizeof(copied),1))return -998;
 return result;
}
static int64_t flush_process_instructions1411(uint64_t handle){
 int64_t result=process_self_access1411(handle,0);
 if(result)return result;
 /* x86 has coherent caches. Serialize instruction fetch on the single
  * worker CPU that executes the protected Windows processes. */
 uint32_t a,b,c,d;
 __asm__ volatile("cpuid":"=a"(a),"=b"(b),"=c"(c),"=d"(d):"a"(0u):"memory");
 return 0;
}
static int64_t process_job_membership1411(uint64_t handle,uint64_t job,uint64_t output){
 if(handle!=UINT64_MAX){
  int slot=process_handle_slot142(handle);
  if(slot<0)return -6;
  const process_handle142 *grant=spaces142[active_space142]->handles+slot;
  if(grant->kind!=1)return -6;
  if(!(grant->access&0x1400u))return -5;
 }
 /* The native execution task is not a Win32 job object. */
 if(job)return -6;
 unsigned member=0;
 return user8(output,&member,sizeof(member),1)?-998:0;
}
static int64_t process_image148(uint64_t handle,uint64_t output){
 unsigned object=spaces142[active_space142]->object;if(handle!=UINT64_MAX){int slot=process_handle_slot142(handle);if(slot<0)return -6;process_handle142*h=spaces142[active_space142]->handles+slot;if(h->kind!=1)return -6;if(!(h->access&0x1400u))return -5;object=h->object;}
 process_object142*o=process_objects142+object;if(!o->live||o->slot>=SPACES142||!spaces142[o->slot])return -6;private_space142*target=spaces142[o->slot];const char*path=target->exe_context148&&o->slot==0?"/System/Windows/runtime8.elf":target->input.source;
 return user8(output,(void*)path,length8(path)+1,1)?-998:0;
}
/* Consult the kernel process object, including while a handle references
 * an exited child. A query neither opens the process nor grants new access. */
static int64_t process_machine36(uint64_t handle,uint64_t output,uint64_t native,unsigned pair){
 unsigned object=spaces142[active_space142]->object;
 if(handle!=UINT64_MAX){
  int slot=process_handle_slot142(handle);
  if(slot<0)return -6;
  const process_handle142 *grant=spaces142[active_space142]->handles+slot;
  if(grant->kind!=1)return -6;
  if(!(grant->access&0x1400u))return -5;
  object=grant->object;
 }
 unsigned result=process_objects142[object].compat_x86!=0;
 if(!pair)return user8(output,&result,sizeof(result),1)?-998:0;
 uint16_t machine=result?0x014c:0,host=0x8664;
 if(!user_access142(output,sizeof(machine),2)||
    (native&&!user_access142(native,sizeof(host),2)))return -998;
 if(user8(output,&machine,sizeof(machine),1))return -998;
 return native&&user8(native,&host,sizeof(host),1)?-998:0;
}
#endif
static void release_grants142(void){for(unsigned i=0;i<32;++i){process_handle142*h=spaces142[active_space142]->handles+i;if(h->live){unsigned object=h->object;h->live=0;if(object<32&&process_objects142[object].used&&process_objects142[object].refs){--process_objects142[object].refs;drop_process_object142(object);}}}}
static void wake_process_waiters142(void){for(unsigned p=0;p<SPACES142;++p)if(spaces142[p]){++spaces142[p]->wait_epoch;for(unsigned i=0;i<THREADS142;++i){thread142*t=spaces142[p]->threads+i;if(t->state==T142_PARK){t->state=T142_READY;t->frame.rax=0;}}}refresh_sync_waits142();}
static int64_t process_status142(uint64_t handle,uint64_t output,unsigned required){
 process_object142*o;unsigned kind;if(handle==UINT64_MAX){if(required==2)return -1;o=process_objects142+spaces142[active_space142]->object;kind=1;}
 else{int slot=process_handle_slot142(handle);if(slot<0)return -1;process_handle142*h=spaces142[active_space142]->handles+slot;kind=h->kind;if(required&&kind!=required)return -1;if(!(h->access&(required?0x1400u:0x100000u)))return -5;o=process_objects142+h->object;}
 unsigned done=kind==1?!o->live:o->primary_done,code=kind==1?o->code:o->primary_code;if(output&&user8(output,&code,4,1))return -1;return done?0:259;
}
static unsigned worker_mask36(unsigned object){
 return process_objects142[object].affinity36&WINDOWS_ONLINE36;
}
#ifdef ENGINE_M14
static unsigned class_weight36(unsigned value){
 switch(value){
 case 0x40:return 1;
 case 0x4000:return 2;
 case 0x20:return 3;
 case 0x8000:return 4;
 case 0x80:return 5;
 default:return 0;
 }
}
static int64_t priority_class36(uint64_t handle,unsigned value,unsigned set){
 private_space142 *space=spaces142[active_space142];unsigned object=space->object;
 if(handle!=UINT64_MAX){
  int h=process_handle_slot142(handle);
  if(h<0||space->handles[h].kind!=1)return -6;
  if(!(space->handles[h].access&(set?0x200u:0x1400u)))return -5;
  object=space->handles[h].object;
 }
 process_object142*o=process_objects142+object;
 if(!o->live)return -6;
 if(!set)return o->priority_class36?o->priority_class36:0x20;
 if(value==0x100||value==0x100000||value==0x200000)return -50;
 if(!class_weight36(value))return -87;
 o->priority_class36=value;return 0;
}
static unsigned class_round36;
#endif
static int choose_space142(void){
 /* Weighted round robin on the Windows worker. Round zero includes
  * all classes, so even continuously busy high-priority jobs cannot
  * exclude an idle-class sibling. Equal classes retain slot order. */
 unsigned scans=1;
#ifdef ENGINE_M14
 scans=5;
#endif
 for(unsigned n=0;n<scans*SPACES142;n++){
  unsigned slot=space_cursor142;
  space_cursor142=(slot+1)%SPACES142;
#ifdef ENGINE_M14
  unsigned round=class_round36;
  if(!space_cursor142)class_round36=(class_round36+1)%5;
#endif
  if(!spaces142[slot]||!(worker_mask36(spaces142[slot]->object)&(1u<<WINDOWS_WORKER36)))continue;
#ifdef ENGINE_M14
  unsigned value=process_objects142[spaces142[slot]->object].priority_class36;
  if(round>=(value?class_weight36(value):3))continue;
#endif
  active_space142=slot;
  reap_threads142();
  if(choose_thread142())return 1;
 }
 active_space142=0;return 0;
}
static int64_t affinity36(uint64_t handle,uint64_t process,uint64_t system,unsigned width){
 private_space142 *space=spaces142[active_space142];
 unsigned object=space->object;
 if(handle!=UINT64_MAX){
  int h=process_handle_slot142(handle);
  if(h<0||space->handles[h].kind!=1)return -6;
  if(!(space->handles[h].access&0x1400u))return -5;
  object=space->handles[h].object;
 }
 if(!process||!system)return -87;
 if(!user_access142(process,width,2)||!user_access142(system,width,2))return -998;
 uint64_t allowed=worker_mask36(object),online=WINDOWS_ONLINE36;
 return user8(process,&allowed,width,1)||user8(system,&online,width,1)?-998:0;
}
#ifdef ENGINE_M14
typedef struct {
 uint64_t magic,generation,drive_bytes;
 uint8_t source_digest[32],stage_digest[32];
 uint32_t drive_files,registry_files;
 uint8_t identity_digest[32];
} setup_receipt1412;
static struct {
 char stage[256],source[256],standalone[256];
 unsigned child_status,wrapper36;
 setup_receipt1412 receipt;
} setup_capture1412;

static void setup_key1412(char out[33],const char owner[65],const uint8_t digest[32]){
 engine_sha256_context hash;
 uint8_t key[32];
 engine_sha256_init(&hash);
 engine_sha256_update(&hash,owner,64);
 engine_sha256_update(&hash,digest,32);
 engine_sha256_final(&hash,key);
 static const char digits[]="0123456789abcdef";
 for(unsigned i=0;i<16;++i){
  out[2*i]=digits[key[i]>>4];
  out[2*i+1]=digits[key[i]&15];
 }
 out[32]=0;
}
static unsigned published_setup_path1412(const char *source,const char *root,const char *user,
                                         char key[33],setup_receipt1412 *receipt){
 static const char prefix[]="/.Engacer/Setup/";
 const unsigned n=length8(root);
 if(!win_product_root147(root)||length8(source)<n+sizeof(prefix)-1||!prefix8(source,root)||
    memcmp(source+n,prefix,sizeof(prefix)-1))return 0;
 const char *id=source+n+sizeof(prefix)-1;
 if(length8(id)<32)return 0;
 if(id[32]&&!prefix8(id+32,"/Drive"))return 0;
 char path[256];
 memcpy(path,source,(unsigned)(id-source)+32);
 path[(unsigned)(id-source)+32]=0;
 if(path_append143(path,"/review.bin",sizeof(path)))return 0;
 const v6_entry *entry=find8(path);
 const unsigned legacy=offsetof(setup_receipt1412,identity_digest);
 uint64_t generation;
 if(!entry||entry->kind!=1||(entry->size!=legacy&&entry->size!=sizeof(*receipt))||
    v6_verify(m6_volume(),path)||exact8(path,0,receipt,(unsigned)entry->size)||
    receipt->magic!=UINT64_C(0x3150525554455345)||!receipt->drive_files||
    app_generation1410(root,0,&generation)||!generation||receipt->generation!=generation)return 0;
 if(entry->size==legacy)memcpy(receipt->identity_digest,receipt->source_digest,32);
 char owner[65];
 hash_app_owner1412(owner,root+sizeof(WIN_PRODUCT_BASE147)-1,user,generation);
 setup_key1412(key,owner,receipt->identity_digest);
 return !memcmp(id,key,32);
}
unsigned w8_published_setup_path1412(const char *source,const char *root,const char *user){
 char key[33];
 setup_receipt1412 receipt;
 return published_setup_path1412(source,root,user,key,&receipt);
}
static unsigned setup_source_read1412(void *context,uint64_t offset,void *out,unsigned bytes){
 return exact8(context,offset,out,bytes);
}

static const char setup_standalone_marker1412[]="/.Engacer/Standalone.bin";
static unsigned setup_image31(const char *,unsigned *);
/* A wrapped application must leave an executable in its private drive.
 * Logs, the cached installer, and registry writes alone do not qualify.
 * This is a minimum output check, not a launch or compatibility verdict. */
static unsigned setup_application36(const v6_entry *entry){
 const char *path=entry->path;
 unsigned length=length8(path),i386;
 if(length<5||!pe32_name_equal1410(path+length-4,".exe")||
    setup_image31(path,&i386))return 0;
 if(i386)return 1;
 uint32_t offset=0,entrypoint=0;
 uint16_t sections=0,optional=0,flags=0;
 if(exact8(path,60,&offset,4)||
    exact8(path,(uint64_t)offset+6,&sections,2)||
    exact8(path,(uint64_t)offset+20,&optional,2)||
    exact8(path,(uint64_t)offset+22,&flags,2)||!(flags&2)||
    exact8(path,(uint64_t)offset+40,&entrypoint,4)||!entrypoint)return 0;
 uint64_t table=(uint64_t)offset+24+optional;
 if(table+(uint64_t)sections*40>entry->size)return 0;
 for(unsigned i=0;i<sections;i++){
  uint32_t section[10];
  if(exact8(path,table+40u*i,section,sizeof(section)))return 0;
  if((section[9]&0x20000000u)&&entrypoint>=section[3]&&
     entrypoint-section[3]<section[4]&&
     (uint64_t)section[5]+section[4]<=entry->size)return 1;
 }
 return 0;
}
static unsigned finish_setup_capture1412(void){
 const char *stage=setup_capture1412.stage;
 if(!stage[0])return V6_OK;
 unsigned status=root_info142->status?V6_OK:setup_capture1412.child_status;
 setup_receipt1412 *receipt=&setup_capture1412.receipt;
 char drive[256],registry[256],path[256];
 copy8(drive,stage,sizeof(drive));copy8(registry,stage,sizeof(registry));copy8(path,stage,sizeof(path));
 if(path_append143(drive,"/Drive",sizeof(drive))||path_append143(registry,"/Registry",sizeof(registry))||
    path_append143(path,"/review.bin",sizeof(path)))status=V6_INVALID;
 if(!status&&!root_info142->status&&find8(drive)){
  engine_sha256_context hash;engine_sha256_init(&hash);
  unsigned application=0;
  const unsigned length=length8(stage);
  const v6_volume *volume=m6_volume();
  for(unsigned i=0;i<V6_ENTRIES&&!status;++i){
   const v6_entry *entry=volume->entries+i;
   if(!entry->kind)continue;
   unsigned in_drive=prefix8(entry->path,drive);
   if(!in_drive&&!prefix8(entry->path,registry))continue;
   const char *relative=entry->path+length;
   engine_sha256_update(&hash,relative,length8(relative)+1);
   engine_sha256_update(&hash,&entry->kind,sizeof(entry->kind));
   engine_sha256_update(&hash,&entry->size,sizeof(entry->size));
   if(entry->kind!=1)continue;
   uint8_t digest[32];
   status=hash_file8(entry->path,entry->size,digest);
   if(status)break;
   engine_sha256_update(&hash,digest,sizeof(digest));
   if(in_drive&&setup_capture1412.wrapper36&&!application)
    application=setup_application36(entry);
   if(in_drive){++receipt->drive_files;receipt->drive_bytes+=entry->size;}
   else ++receipt->registry_files;
  }
  if(!status&&setup_capture1412.wrapper36&&!application){
   serial_text("W8_SETUP_REJECT missing executable output\n");
   status=V6_INVALID;
  }
  if(!status&&receipt->drive_files){
   engine_sha256_final(&hash,receipt->stage_digest);
   char cache[256];
   copy8(cache,stage,sizeof(cache));
   const v6_entry *source=find8(setup_capture1412.source);
   const uint64_t bytes=source&&source->kind==1?source->size:0;
   if(!bytes||path_append143(cache,"/source.exe",sizeof(cache)))status=V6_INVALID;
   if(!status)status=v6_put(m6_volume(),cache,bytes,setup_source_read1412,setup_capture1412.source);
   uint8_t digest[32];
   if(!status)status=hash_file8(cache,bytes,digest);
   if(!status&&memcmp(digest,receipt->source_digest,sizeof(digest)))status=V6_INVALID;
   if(!status&&setup_capture1412.wrapper36)status=v6_remove(m6_volume(),setup_capture1412.source);
   unsigned record_bytes=memcmp(receipt->identity_digest,receipt->source_digest,32)?
                         sizeof(*receipt):offsetof(setup_receipt1412,identity_digest);
   if(!status)status=v6_put(m6_volume(),path,record_bytes,memory_source8,receipt);
   if(!status){
    char published[256];
    copy8(published,stage,sizeof(published));
    published[length8(published)-(sizeof(".pending")-1)]=0;
    status=v6_replace_tree1412(m6_volume(),stage,published);
    if(!status&&setup_capture1412.standalone[0]){
     char marker[256],product[256];
     copy8(marker,setup_capture1412.standalone,sizeof(marker));
     copy8(product,setup_capture1412.standalone,sizeof(product));
     if(path_append143(marker,setup_standalone_marker1412,sizeof(marker))||
        path_append143(product,"/product.bin",sizeof(product)))status=V6_INVALID;
     else status=v6_rename(m6_volume(),marker,product,0);
     if(!status)setup_capture1412.standalone[0]=0;
    }
   }
  }
 }
 if(find8(stage)){
  unsigned cleanup=v6_remove_tree11(m6_volume(),stage);
  if(!status)status=cleanup;
 }
 if(setup_capture1412.standalone[0]){
  unsigned cleanup=v6_remove_tree11(m6_volume(),setup_capture1412.standalone);
  setup_capture1412.standalone[0]=0;
  if(!status)status=cleanup;
  if(!status&&!root_info142->status)status=V6_INVALID;
 }
 setup_capture1412.stage[0]=0;
 return status;
}
#endif
static void finalize_group142(void){
 if(group_live142(0))return;active_space142=0;if(!w8_tasks_alive()){timer_needed142=0;timer_claim142(1,0);}
#ifdef ENGINE_M14
 if(root_terminal142&&advance_framework_chain1412(root_info142->status))return;
 if(root_terminal142){
  unsigned setup_status=0;
  if(setup_capture1412.stage[0])
   setup_status=root_info142->status?root_info142->status:setup_capture1412.child_status;
  unsigned status=finish_setup_capture1412();
  if(setup_status==1641||setup_status==3010){
   root_info142->status=setup_status;root_terminal142=3;
   copy8(root_end_message142,"Setup requires a Windows restart. This installation was not applied.",sizeof(root_end_message142));
   copy8(root_info142->message,root_end_message142,sizeof(root_info142->message));
  }else if(status&&!root_info142->status){
   root_info142->status=status;root_terminal142=3;
   copy8(root_end_message142,"The setup ended, but its staged output could not be verified.",sizeof(root_end_message142));
   copy8(root_info142->message,root_end_message142,sizeof(root_info142->message));
  }
 }
#endif
 if(root_terminal142){if(root_waiting142)copy8(root_info142->message,root_end_message142[0]?root_end_message142:"The main program and its child processes have finished.",sizeof(root_info142->message));root_info142->state=root_terminal142;serial_text(root_info142->status?"M8_JOB_FAILED code=":"M8_JOB_DONE code=");serial_hex(root_info142->status);serial_text("\n");++root_info142->revision;root_terminal142=0;}
}
static void end_space142(unsigned slot,unsigned code){
 active_space142=slot;unsigned object=spaces142[slot]->object;process_object142*o=process_objects142+object;unsigned pid=o->pid;
#ifdef ENGINE_M14
 if(!slot)finish_offer18(pid,code);
#endif
 unsigned g=group142[slot];
 if(g&&g<JOBS142&&leader142[slot])terminal142[g]=info8.state;
 if(!slot){root_terminal142=info8.state;copy8(root_end_message142,root_info142->message,sizeof(root_end_message142));}
 o->code=code;o->live=0;o->slot=UINT32_MAX;if(!o->primary_done){o->primary_done=1;o->primary_code=code;}
#ifdef ENGINE_M14
 if(slot&&code&&foreground_space1411(slot)&&setup_scope_active1412()&&
    setup_capture1412.stage[0]&&!setup_capture1412.child_status)
  setup_capture1412.child_status=code;
 if(slot&&code&&foreground_space1411(slot)&&spaces142[0]&&spaces142[0]->exe_context148)spaces142[0]->exe_child_error148=code;
#endif
 usage_snapshot("exit");
 release8();drop_process_object142(object);wake_process_waiters142();
 serial_text(slot?"M142_CHILD_EXIT pid=":"M142_ROOT_EXIT pid=");serial_hex(pid);serial_text(" code=");serial_hex(code);serial_text("\n");
 leader142[slot]=0;
 if(g&&g<JOBS142&&terminal142[g]){
  w8_info *job=job142(g);
  if(group_live142(g))job->state=1;
  else{
   job->state=terminal142[g];terminal142[g]=0;
   serial_text("W8_TASK_EXIT pid=");serial_hex(job->job_id147);
   serial_text(" code=");serial_hex(job->status);serial_text("\n");
  }
  ++job->revision;
 }
 if(!slot&&group_live142(0)){root_waiting142=1;root_info142->state=1;copy8(root_info142->message,"The main program ended; waiting for child processes.",sizeof(root_info142->message));++root_info142->revision;}
 active_space142=0;finalize_group142();
}
static int64_t resume_process_thread142(uint64_t handle){
 int slot=process_handle_slot142(handle);if(slot<0)return -1;process_handle142*h=spaces142[active_space142]->handles+slot;process_object142*o=process_objects142+h->object;
 if(h->kind!=2||!o->live||o->primary_done||o->slot>=SPACES142||!spaces142[o->slot])return -1;
 thread142*t=spaces142[o->slot]->threads;unsigned suspended=t->state==T142_SUSPENDED;if(suspended)t->state=T142_READY;return suspended;
}
static int64_t terminate_process142(uint64_t handle,unsigned code){
 if(handle==UINT64_MAX){finish8(code);return -1;}
 int h=process_handle_slot142(handle);if(h<0)return -1;process_handle142*cap=spaces142[active_space142]->handles+h;process_object142*o=process_objects142+cap->object;
 if(!(cap->access&1u))return -5;
 if(cap->kind!=1)return -1;
 if(!o->live)return -5;
 if(o->slot>=SPACES142||!spaces142[o->slot])return -1;
 /* A duplicated current-process handle follows the same exit path as
  * the pseudo handle, but only after its granted access was checked. */
 if(o->slot==active_space142){finish8(code);return -1;}
 unsigned caller=active_space142,target=o->slot;active_space142=target;info8.status=code;info8.state=code?3:2;copy8(info8.message,"The Windows process was terminated without application cleanup.",sizeof(info8.message));end_space142(target,code);active_space142=caller;return 0;
}
static unsigned child_image142(const char*source){
 const v6_entry*e=find8(source);if(!e||e->kind!=1)return 2;if(e->size<256||e->size>W8_PE_IMAGE_MAX)return 193;
 uint8_t dos[64],pe[24],optional[72];if(exact8(source,0,dos,64)||memcmp(dos,"MZ",2))return 193;uint32_t at;memcpy(&at,dos+60,4);
 if(at>e->size-96||exact8(source,at,pe,24)||memcmp(pe,"PE\0\0",4))return 193;uint16_t machine,flags,magic,subsystem,bytes;memcpy(&machine,pe+4,2);memcpy(&bytes,pe+20,2);memcpy(&flags,pe+22,2);
 if((flags&0x2000)||bytes<sizeof(optional)||bytes>e->size-at-sizeof(pe)||exact8(source,(uint64_t)at+sizeof(pe),optional,sizeof(optional)))return 193;
 memcpy(&magic,optional,2);memcpy(&subsystem,optional+68,2);
#ifdef ENGINE_M14
 /* A recognized x86 helper is distinct from a malformed or mismatched image.
  * Child startup checks full PE32 layout before constructing a compatibility task. */
 if(machine==0x014c&&magic==0x010b)return bytes>=96?216:193;
#endif
 if(machine!=0x8664||magic!=0x020b)return 193;
 return subsystem==3||subsystem==2?0:50;
}
static unsigned environment_validate143(const w8_process_request*request){
 unsigned bytes=request->environment_bytes;
#ifdef ENGINE_M14
 if(request->error_mode148&~0x8003u)return 87;
#else
 if(request->error_mode148)return 87;
#endif
 if(!bytes)return request->environment?87:0;
 if(!request->environment||bytes<4||bytes>W8_ENVIRONMENT_LIMIT143||(bytes&1))return 87;
 if(bytes==4){uint16_t empty[2];if(user8(request->environment,empty,4,0))return 998;if(!empty[0]&&!empty[1])return 0;}
 unsigned ended=0,value=0,name_units=0,value_units=0,surrogate=0;
 for(unsigned offset=0;offset<bytes;offset+=2){uint16_t unit;if(user8(request->environment+offset,&unit,2,0))return 998;
  if(!unit){if(surrogate)return 1113;if(ended)return offset+2==bytes?0:87;if(!value||!name_units)return 87;ended=1;value=name_units=value_units=0;continue;}
  ended=0;if(surrogate){if(unit<0xdc00||unit>0xdfff)return 1113;surrogate=0;}else if(unit>=0xd800&&unit<=0xdbff)surrogate=1;else if(unit>=0xdc00&&unit<=0xdfff)return 1113;
  if(unit=='='&&!value){if(!name_units)return 87;value=1;continue;}
  if(value){if(++value_units>2047)return 206;}else if(++name_units>255)return 206;
 }return 87;
}
static unsigned environment_copy143(const w8_process_request*request,unsigned caller,unsigned target){
 if(!request->environment_bytes)return 0;unsigned bytes=request->environment_bytes;active_space142=target;
 uint64_t destination=W8_ENVIRONMENT143;
#ifdef ENGINE_M14
 /* The process environment outlives the primary thread and both TEB pages. */
 if(spaces142[target]->compat_x86)destination=UINT32_C(0x5fb00000);
#endif
 if(map8(destination,destination==W8_ENVIRONMENT143?((bytes+4095u)&~UINT64_C(4095)):W8_ENVIRONMENT_LIMIT143,3)){active_space142=caller;return 8;}
 for(unsigned offset=0;offset<bytes;){unsigned count=bytes-offset;if(count>4096)count=4096;active_space142=caller;
  if(user8(request->environment+offset,io8,count,0))return 998;active_space142=target;if(user8(destination+offset,io8,count,1)){active_space142=caller;return 998;}offset+=count;}
 input8.environment=destination;input8.environment_bytes=bytes;
 unsigned error=destination==W8_ENVIRONMENT143&&user8(W8_MAILBOX,&input8,sizeof(input8),1)?998:0;active_space142=caller;return error;
}
#ifdef ENGINE_M14
static unsigned registry_fold143(const char *,char *,unsigned);
static unsigned process_service_name1411(uint64_t address,char name[256]){
 char source[256];
 unsigned error=path_user_string143(address,source,sizeof(source));
 if(error)return error;
 if(!source[0])return 87;
 for(unsigned i=0;source[i];++i)if(source[i]=='/'||source[i]==92)return 123;
 return registry_fold143(source,name,256);
}
static private_space142 *process_service_find1411(const char *name){
 const private_space142 *caller=spaces142[active_space142];
 for(unsigned i=0;i<SPACES142;++i){
  private_space142 *target=spaces142[i];
  if(target&&process_objects142[target->object].live&&
     equal8(target->named_owner1410,caller->named_owner1410)&&
     equal8(target->service_name1411,name))return target;
 }
 return 0;
}
static int64_t process_service_validate1411(uint64_t address){
 private_space142 *space=spaces142[active_space142];
 if(!space->service_name1411[0])return -1063;
 char name[256];
 unsigned error=process_service_name1411(address,name);
 if(error)return -(int64_t)error;
 return equal8(name,space->service_name1411)?0:-1083;
}
static int64_t process_service_connect1411(uint64_t address){
 private_space142 *space=spaces142[active_space142];
 process_object142 *object=process_objects142+space->object;
 if(!space->service_name1411[0])return -1063;
 if(object->service_connected1411)return -1056;
 int64_t status=process_service_validate1411(address);
 if(status)return status;
 object->service_connected1411=1;
 space->background_service1411=1;
 return 0;
}
static int64_t process_service_connection1411(uint64_t handle){
 int slot=process_handle_slot142(handle);
 if(slot<0)return -6;
 const process_handle142 *grant=spaces142[active_space142]->handles+slot;
 if(grant->kind!=1||!(grant->access&0x1400u))return -5;
 const process_object142 *object=process_objects142+grant->object;
 if(!object->live)return -1067;
 return object->service_connected1411?1:0;
}
static int64_t process_service_status1411(uint64_t address,uint64_t output){
 char name[256];
 unsigned error=process_service_name1411(address,name);
 if(error)return -(int64_t)error;
 private_space142 *target=process_service_find1411(name);
 w8_service_status1411 status=target?target->service_status1411:
     (w8_service_status1411){.type=16,.state=1};
 return user8(output,&status,sizeof(status),1)?-998:0;
}
static int64_t process_service_set_status1411(uint64_t address){
 private_space142 *space=spaces142[active_space142];
 if(!space->service_name1411[0]||!process_objects142[space->object].service_connected1411)return -1063;
 w8_service_status1411 status;
 if(user8(address,&status,sizeof(status),0))return -998;
 if(status.type!=16||status.state<1||status.state>4||(status.accepted&~5u)||
    (status.state!=4&&status.accepted))return -87;
 unsigned previous=space->service_status1411.state;
 if((previous==1&&status.state!=1)||(previous==3&&status.state!=3&&status.state!=1)||
    (previous==4&&status.state==2))return -87;
 serial_text("W8_SERVICE_STATUS pid=");serial_hex(space->input.process_id);
 serial_text(" state=");serial_hex(status.state);serial_text(" error=");serial_hex(status.exit_code);serial_text("\n");
 if(status.state==4&&previous!=4)usage_snapshot("running");
 space->service_status1411=status;
 return 0;
}
static int64_t process_service_stop1411(uint64_t address,uint64_t output){
 char name[256];
 unsigned error=process_service_name1411(address,name);
 if(error)return -(int64_t)error;
 private_space142 *target=process_service_find1411(name);
 if(!target||target->service_status1411.state==1)return -1062;
 w8_service_status1411 status=target->service_status1411;
 if(status.state!=4||!(status.accepted&1)||target->service_stop_requested1411)return -1061;
 if(user8(output,&status,sizeof(status),1))return -998;
 target->service_stop_requested1411=1;
 target->service_stop_pending1411=1;
 wake_process_waiters142();
 return 0;
}
unsigned w8_shutdown_services147(void){
 if(w8_pending())return 0;
 for(unsigned i=0;i<SPACES142;++i){
  private_space142 *space=spaces142[i];
  if(!space||!space->service_name1411[0]||space->service_stop_requested1411)continue;
  if(space->service_status1411.state!=4||!(space->service_status1411.accepted&5))return 0;
 }
 for(unsigned i=0;i<SPACES142;++i){
  private_space142 *space=spaces142[i];
  if(!space||!space->service_name1411[0]||space->service_stop_requested1411)continue;
  space->service_stop_requested1411=1;
  space->service_stop_pending1411=(space->service_status1411.accepted&4)?5:1;
 }
 wake_process_waiters142();
 uint64_t start=m3_clock_ticks();
 while(w8_tasks_alive()&&m3_clock_ticks()-start<3000){
  if(w8_runnable())w8_pump();
  else __asm__ volatile("pause");
 }
 if(w8_tasks_alive())serial_text("W8_SERVICE_STOP_TIMEOUT\n");
 return !w8_tasks_alive();
}
static int64_t process_service_take_control1411(void){
 private_space142 *space=spaces142[active_space142];
 if(!space->service_name1411[0])return -1063;
 unsigned pending=space->service_stop_pending1411;
 space->service_stop_pending1411=0;
 return pending;
}
#endif
#ifdef ENGINE_M14
static unsigned bootstrap_msi_scope1412(const w8_process_request *process){
 const private_space142 *space=spaces142[active_space142];
 if(!app_context_current1410(space)||space->compat_x86||space->exe_context148||
    !app_temp_enabled1410()||!space->app_generation1410||
    !win_product_root147(input8.product_root))return 5;
 uint64_t generation;
 if(app_generation1410(input8.product_root,0,&generation)||generation!=space->app_generation1410)
  return 5;
 win_msi_command1412 command;
 if(!win_msi_install_command1412(process->command,sizeof(process->command),&command))return 87;
 char temporary[256],cwd[256];
 app_work_root1411("Temp/",temporary);
 path_context143 context={input8.user_root,input8.product_root,input8.windows_root,
                          m6_volume()->entries,V6_ENTRIES};
 unsigned status=path_user_alias143(&context,cwd,sizeof(cwd));
 if(!status)status=path_append143(cwd,"\\AppData\\Temp",sizeof(cwd));
 w8_path_result143 path;
 if(!status)status=path_policy_with_temp1410(&context,command.package,cwd,0,&path,temporary,0,0,0);
 if(status)return status;
 if(!prefix8(path.native,temporary)||equal8(path.native,temporary)||!path8(path.native,0))return 5;
 const v6_entry *package=find8(path.native);
 if(!package||package->kind!=1)return 2;
 if(!package->size||package->size>WIN_MSI_SOURCE_MAX1412)return 1816;
 return save_bootstrap_msi1412(space,path.native,(unsigned)package->size,&command);
}
#endif
#ifdef ENGINE_M14
/* Embedded EXEs use the ordinary PE loader in a read-only console process.
 * No object handles, environment or installer privilege cross this boundary. */
static unsigned helper_call19(uint64_t op,uint64_t a,uint64_t b){
 (void)a;
 switch(op){
 case W8_SYS_FILE_OP143:return !a&&b==15; /* read-only metadata, checked by path */
 case W8_SYS_OPEN:return !b;
 case W8_SYS_PROCESSES148:return b==1;
 case W8_SYS_READ:case W8_SYS_CLOSE:case W8_SYS_SEEK:case W8_SYS_STAT:
 case W8_SYS_MAP:case W8_SYS_UNMAP:case W8_SYS_PROTECT:case W8_SYS_RESERVE:
 case W8_SYS_ACCESS:case W8_SYS_VMINFO:case W8_SYS_VM_QUERY1411:case W8_SYS_VM_REJECTED:
 case W8_SYS_STACK_GUARANTEE1411:case W8_SYS_EXCEPTION_REGISTER:case W8_SYS_EXCEPTION_RETURN:
 case W8_SYS_PROCESS_ID:case W8_SYS_THREAD_ID:case W8_SYS_PROCESS_EPOCH:
 case W8_SYS_TIME:case W8_SYS_INFO:case W8_SYS_YIELD:case W8_SYS_PARK:case W8_SYS_WAKE:
 case W8_SYS_SLEEP:case W8_SYS_OUTPUT:case W8_SYS_EXIT:case W8_SYS_QUIESCE:
 case W8_SYS_THREAD_BEGIN_EXIT:case W8_SYS_THREAD_EXIT:case W8_SYS_TEXT143:
 case W8_SYS_PAGE145:case W8_SYS_PATH143:return 1;
 default:return 0;
 }
}
static unsigned helper_owner19(void){
 return !active_space142&&input8.command==W8_INSTALL&&installer_authority147()&&
        win_product_root147(input8.product_root)&&!win_tx_zero147(input8.source_sha147,32)&&
        !spaces142[0]->exe_context148;
}
static unsigned helper_admit19(const w8_process_request *r){
 if(!helper_owner19()||!equal8(r->directory,input8.product_root)||!r->command[0]||
    r->flags||r->inherit147||r->startup_flags147||r->environment||r->environment_bytes||
    r->std_handles147[0]||r->std_handles147[1]||r->std_handles147[2])return 0;
 char path[256];
 copy8(path,input8.product_root,256);
 if(path_append143(path,"/.EngacerMSI/stage/action.exe",256)||!equal8(path,r->source))return 0;
 copy8(path,input8.product_root,256);
 win_tx_header147 journal;
 if(path_append143(path,"/.EngacerMSI/transaction.bin",256)||
    exact8(path,0,&journal,sizeof(journal))||
    !win_tx_bound147(&journal,input8.product_root,input8.user_root,input8.source_sha147)||
    !win_tx_generation147(&journal,spaces142[0]->app_generation1410)||
    transaction_keep147()!=2)return 0;
 return 1;
}
static int64_t helper_output19(uint64_t handle,uint64_t address){
 if(!helper_owner19())return -5;
 int slot=process_handle_slot142(handle);
 if(slot<0)return -6;
 process_handle142 *h=&spaces142[0]->handles[slot];
 process_object142 *o=process_objects142+h->object;
 if(h->kind!=1||!(h->access&0x1400u)||!o->msi_child19||o->live||
    o->parent_pid!=input8.process_id||o->output_error19)return -5;
 engine_sha256_context hash=o->stdout19;
 uint8_t digest[32];
 if(!engine_sha256_final(&hash,digest)||user8(address,digest,32,1))return -998;
 serial_text("MSI_CHILD_FINISHED code=");serial_hex(o->code);serial_text("\n");
 return 0;
}
#endif
/* Both ABIs submit a kernel-owned snapshot to the same admission path. */
static int64_t launch_process27(w8_process_request request,w8_process_result *out,uint64_t service,unsigned helper){
 if(!terminated142(request.source,sizeof(request.source))||!terminated142(request.command,sizeof(request.command))||!terminated142(request.directory,sizeof(request.directory))||(request.flags&~W8_CREATE_FLAGS147))return -87;
#ifdef ENGINE_M14
 if(helper){
  if(service||!helper_admit19(&request))return -5;
 }else if(bundle_installer_path1412(request.source))return -5;
 if(equal8(request.source,W8_MSIEXEC1412))
  return -(int64_t)(service?5:bootstrap_msi_scope1412(&request));
#endif
 if(!path_content1410(request.source)||!path8(request.directory,0))return -5;const v6_entry*directory=find8(request.directory);if(!directory||directory->kind!=2)return -3;unsigned error=environment_validate143(&request);if(error)return -(int64_t)error;error=child_image142(request.source);
 unsigned compat_x86=0;
#ifdef ENGINE_M14
 if(error==216&&!helper){
  win_pe32_image1410 image;
  if(!prefix8(request.source,input8.product_root)||!pe32_parse_file1410(request.source,&image))return -193;
  compat_x86=1;error=0;
 }
#endif
 if(error)return -(int64_t)error;
#ifdef ENGINE_M14
 char service_name[256]={0};
 if(service){
  if(spaces142[active_space142]->app_admission1410!=W8_RUN){
   if(active_space142||input8.command!=W8_INSTALL||!installer_authority147()||
      request.inherit147||request.flags||request.startup_flags147)return -5;
  }
  unsigned root=length8(input8.product_root);
  if(compat_x86||!root||!prefix8(request.source,input8.product_root)||request.source[root]!='/')return -5;
  error=process_service_name1411(service,service_name);
  if(error)return -(int64_t)error;
  if(process_service_find1411(service_name))return -1056;
 }
 if(spaces142[active_space142]->exe_context148&&!equal8(request.source,"/System/Windows/Tools/cmd.exe")&&!equal8(request.source,"/System/Windows/Tools/xcopy.exe")){error=exe_hash_file148(request.source,EXE148_SOURCE_BYTES,EXE148_SOURCE_SHA);if(error)return -(int64_t)error;}
#endif
#ifndef ENGINE_M14
 if(service||helper)return -50;
#endif
 unsigned caller=active_space142,target=1,free_handles=0;while(target<SPACES142&&spaces142[target])++target;for(unsigned i=0;i<32;++i)if(!spaces142[caller]->handles[i].live)++free_handles;if(target==SPACES142){usage_failure("process_slots_full");return -8;}
 if(free_handles<2){usage_failure("process_handles_full");return -8;}
 int object=new_process_object142();if(object<0)return -8;
 group142[target]=group142[caller];leader142[target]=0;
 unsigned status=start_space142(W8_RUN,request.source,0,0,"",target,(unsigned)object,&request,spaces142[caller],compat_x86,0);active_space142=caller;
 if(status){drop_process_object142((unsigned)object);return -8;}
#ifdef ENGINE_M14
 if(!service&&!(request.flags&(W8_DETACHED_PROCESS36|0x10u))){
  leave_console36(target);
  membership36[target]=membership36[caller];
  if(membership36[target])++membership36[target]->refs;
  else spaces142[target]->input.startup_flags|=W8_DETACHED_PROCESS36;
 }
#endif
 process_objects142[object].parent_pid=spaces142[caller]->input.process_id;
#ifdef ENGINE_M14
 if(helper){
  spaces142[target]->install_authority147=0;
  spaces142[target]->app_admission1410=W8_RUN;
  process_objects142[object].msi_child19=1;
  engine_sha256_init(&process_objects142[object].stdout19);
 }
 if(service){
  /* A service always runs as an ordinary private app, even during MSI setup. */
  spaces142[target]->install_authority147=0;
  spaces142[target]->app_admission1410=W8_RUN;
  copy8(spaces142[target]->service_name1411,service_name,256);
  spaces142[target]->service_status1411=(w8_service_status1411){.type=16,.state=2};
 }
 spaces142[target]->exe_context148=spaces142[caller]->exe_context148;
 if(spaces142[target]->exe_context148){const v6_entry*image=find8(request.source);spaces142[target]->image_pin148=(unsigned)(image-m6_volume()->entries)+1;spaces142[target]->input.reserved147=spaces142[caller]->input.reserved147;spaces142[target]->input.profile147=W8_PROFILE_EXE148;}
 error=pipe_inherit147(caller,target,&request);if(error){active_space142=target;info8.status=error;info8.state=3;end_space142(target,error);active_space142=caller;return -(int64_t)error;}
 if(request.inherit147){
  sync_inherit1411(caller,target);
  file_inherit1411(caller,target);
 }
 spaces142[target]->input.startup_flags147=request.startup_flags147;memcpy(spaces142[target]->input.std_handles147,request.std_handles147,sizeof(request.std_handles147));copy8(spaces142[target]->input.windows_root,spaces142[caller]->input.windows_root,256);
 spaces142[target]->input.error_mode148=(request.flags&0x04000000u)?0:request.error_mode148;
 active_space142=target;error=!compat_x86&&user8(W8_MAILBOX,&input8,sizeof(input8),1)?998:0;active_space142=caller;if(error){active_space142=target;info8.status=error;info8.state=3;end_space142(target,error);active_space142=caller;return -(int64_t)error;}
#endif
 error=environment_copy143(&request,caller,target);
#ifdef ENGINE_M14
 if(!error&&compat_x86&&request.environment_bytes){
  active_space142=target;error=args_environment36();active_space142=caller;
 }
#endif
 if(error){active_space142=target;info8.status=error;info8.state=3;end_space142(target,error);active_space142=caller;return -(int64_t)error;}
 w8_process_result result={0};
 result.process=new_process_handle142((unsigned)object,1);result.thread=new_process_handle142((unsigned)object,2);
 if(!result.process||!result.thread){if(result.process)close_process_handle142(result.process);if(result.thread)close_process_handle142(result.thread);active_space142=target;info8.status=8;info8.state=3;end_space142(target,8);active_space142=caller;return -8;}
 result.process_id=process_objects142[object].pid;result.thread_id=process_objects142[object].primary_id;
 *out=result;
 serial_text("W8_PROCESS_CREATE parent=");serial_hex(input8.process_id);
 serial_text(" child=");serial_hex(result.process_id);
 serial_text(compat_x86?" machine=i386\n":" machine=amd64\n");
 if(helper){serial_text("MSI_CHILD_STARTED pid=");serial_hex(result.process_id);serial_text("\n");}
 return 0;
}
static int64_t create_process142(uint64_t request_address,uint64_t result_address,uint64_t service,unsigned helper){
 w8_process_request request;w8_process_result result={0};if(user8(request_address,&request,sizeof(request),0)||user8(result_address,&result,sizeof(result),1))return -87;
 int64_t status=launch_process27(request,&result,service,helper);
 if(status)return status;
 return user8(result_address,&result,sizeof(result),1)?-87:0;
}
#ifdef ENGINE_M14
static unsigned migrate_registry1410(const char*,const char*);
#endif
#ifdef ENGINE_M14
#include "patch-source1412.inc"
#endif
static unsigned apps_only142;
unsigned w8_parallel_apps(void){return apps_only142;}
static unsigned launch142(unsigned command,const char*source,const char*root,const char*user,const char*arguments,unsigned component,const char *alias,unsigned reviewed_i386){
 unsigned app=alias!=0&&!reviewed_i386;
 unsigned x86=reviewed_i386;
#ifdef ENGINE_M14
 if(app&&command==W8_RUN&&child_image142(source)==216)x86=1;
#endif
 unsigned concurrent=w8_pending();
 if(concurrent&&(!app||!apps_only142||command!=W8_RUN))return V6_BUSY;
#ifdef ENGINE_M14
 if(!concurrent&&w8_drop18(0))return V6_IO;
 if((!component&&!win_product_root147(root))||!user||!prefix8(user,"/Users"))return V6_INVALID;
 if(command==W8_RUN){
  char pending[256];
  copy8(pending,root,sizeof(pending));
  if(path_append143(pending,"/.EngacerMSI/transaction.bin",sizeof(pending))||find8(pending)||
     w8_pending_framework_app1412(root))return V6_NOTFOUND;
 }
 if(command==W8_INSTALL){
  char completion[256];
  if(find8(root)||
     (win_product_completion147(completion,sizeof(completion),root)&&find8(completion)))return V6_EXISTS;
 }
 /* Quiesce only the selected installation before maintenance can take ownership. */
 if(command==W8_REMOVE){
  for(unsigned i=1;i<SPACES142;i++){
   private_space142 *service=spaces142[i];
   if(!service||!equal8(service->input.product_root,root))continue;
   if(!service->background_service1411||!service->service_name1411[0]||
      !equal8(service->input.user_root,user)||!device_space_installation_current1413(service)||
      service->service_status1411.state!=4||!(service->service_status1411.accepted&1))return V6_BUSY;
   if(!service->service_stop_requested1411){
    service->service_stop_requested1411=1;
    service->service_stop_pending1411=1;
    wake_process_waiters142();
   }
   uint64_t start=m3_clock_ticks();
   while(spaces142[i]&&m3_clock_ticks()-start<3000){
    if(w8_runnable())w8_pump();
    else __asm__ volatile("pause");
   }
   if(spaces142[i])return V6_BUSY;
  }
 }
 if(command!=W8_RUN&&command!=W8_INSPECT&&command!=W8_PREVIEW)
  for(unsigned i=1;i<SPACES142;++i)
   if(spaces142[i]&&equal8(root,spaces142[i]->input.product_root))return V6_BUSY;
 if(!component&&(command==W8_RUN||command==W8_REMOVE||command==W8_INSTALL||command==W8_REPAIR1410||
    (command==W8_UPDATE1410&&!patch_source1412(source)))){
  unsigned migration=migrate_registry1410(root,user);
  if(migration)return migration;
 }
 if(command==W8_REPAIR1410){
  char cached[256];copy8(cached,root,sizeof(cached));
  path_append143(cached,"/.EngacerMSI/source.msi",sizeof(cached));
  if(!source||!equal8(source,cached)){
   copy8(cached,root,sizeof(cached));
   path_append143(cached,"/" WIN_TX_MSIX_CACHE1412,sizeof(cached));
  }
  if(!source||!equal8(source,cached)||!find8(cached))return V6_INVALID;
 }
 v6_set_guard148(exe_volume_guard148);
 v6_set_capacity_report(usage_failure);
#else
 (void)component;
#endif
 if(concurrent){
#ifdef ENGINE_M14
  if(!ensure_history142()){usage_failure("task_history_memory");return V6_BUSY;}
#endif
  unsigned g=0,slot=0;
  while(g<JOBS142&&group_live142(g))++g;
  if(g==JOBS142){usage_failure("foreground_jobs_full");return V6_BUSY;}
  if(g)for(slot=1;slot<SPACES142&&spaces142[slot];++slot){}
  if(slot==SPACES142||spaces142[slot]){usage_failure("process_slots_full");return V6_BUSY;}
  int object=new_process_object142();
  if(object<0)return V6_BUSY;
  group142[slot]=g;leader142[slot]=1;terminal142[g]=0;
  if(!g){root_terminal142=root_waiting142=0;root_end_message142[0]=0;}
  unsigned status=start_space142(command,source,root,user,arguments,slot,(unsigned)object,0,0,x86,alias);
  active_space142=0;
  if(status){
   drop_process_object142((unsigned)object);
   leader142[slot]=0;job142(g)->state=3;job142(g)->status=status;
  }else selected142=g;
  return status;
 }
 apps_only142=app;
 if(extra_jobs142)memset(extra_jobs142,0,(JOBS142-1)*sizeof(w8_info));
 active_space142=0;group142[0]=selected142=0;leader142[0]=1;root_terminal142=root_waiting142=0;root_end_message142[0]=0;space_cursor142=0;memset(root_info142,0,sizeof(*root_info142));int object=new_process_object142();if(object<0)return V6_INVALID;
 unsigned status=start_space142(command,source,root,user,arguments,0,(unsigned)object,0,0,x86,alias);active_space142=0;if(status)drop_process_object142((unsigned)object);
#ifdef ENGINE_M14
 if(!status&&command==W8_REMOVE&&equal8(root,EXE148_ROOT)){status=exe_admit148(command,0);if(status)w8_cancel();}
#endif
 return status;
}
static unsigned w8_start_root142(unsigned command,const char *source,const char *root,const char *user,const char *arguments,unsigned component){
 return launch142(command,source,root,user,arguments,component,0,0);
}
unsigned w8_start(unsigned command,const char *source,const char *root,const char *user,const char *arguments){
 return w8_start_root142(command,source,root,user,arguments,0);
}
#ifdef ENGINE_M14
unsigned w8_start_app1410(const char *source,const char *root,const char *user,const char *alias){
 return w8_start_app_args147(source,root,user,alias,"");
}
unsigned w8_start_app_args147(const char *source,const char *root,const char *user,const char *alias,const char *arguments){
 if(!win_product_root147(root)||!source||!prefix8(source,root)||
    equal8(source,root)||bundle_installer_path1412(source)||!win_tx_alias147(alias))return V6_INVALID;
 char key[33];
 unsigned published=bundle_control_path1410(source);
 setup_receipt1412 receipt;
 if(published&&(!published_setup_path1412(source,root,user,key,&receipt)||
    length8(source)<=length8(root)+sizeof("/.Engacer/Setup/")-1+32+sizeof("/Drive/")-1))return V6_INVALID;
 unsigned status=launch142(W8_RUN,source,root,user,arguments,0,alias,0);
 if(status)return status;
 unsigned slot=0;
 while(slot<SPACES142&&(!leader142[slot]||group142[slot]!=selected142))++slot;
 if(slot==SPACES142)return V6_INVALID;
 active_space142=slot;
 if(published){
  copy8(spaces142[slot]->setup_id1412,key,sizeof(key));
  spaces142[slot]->setup_published1412=1;
 }
 copy8(input8.windows_root,alias,sizeof(input8.windows_root));
 if(!spaces142[slot]->compat_x86&&user8(W8_MAILBOX+offsetof(w8_mailbox,windows_root),
          input8.windows_root,sizeof(input8.windows_root),1)){
  active_space142=0;w8_cancel_task();return V6_INVALID;
 }
 serial_text("W8_TASK pid=");serial_hex(input8.process_id);
 serial_text(" owner=");serial_text(spaces142[slot]->app_id1410);
 serial_text(" generation=");serial_hex(spaces142[slot]->app_generation1410);serial_text("\n");
 active_space142=0;
 return 0;
}
#endif
static unsigned w8_start_reviewed_root147(unsigned command,const char*source,const char*root,const char*user,const char*arguments,const uint8_t digest[32],unsigned component){
 if((command!=W8_INSTALL&&command!=W8_UPDATE1410&&command!=W8_REMOVE)||!digest)return V6_INVALID;unsigned nonzero=0;for(unsigned i=0;i<32;++i)nonzero|=digest[i];if(!nonzero)return V6_INVALID;
 unsigned status=w8_start_root142(command,source,root,user,arguments,component);if(status)return status;
 memcpy(input8.source_sha147,digest,32);
#ifdef ENGINE_M14
 if(equal8(root,EXE148_ROOT)){status=exe_admit148(command,digest);if(status){w8_cancel();return status;}}
#endif
 if(user8(W8_MAILBOX+offsetof(w8_mailbox,source_sha147),input8.source_sha147,32,1)){w8_cancel();return V6_INVALID;}return 0;
}
unsigned w8_start_reviewed147(unsigned command,const char *source,const char *root,const char *user,
                               const char *arguments,const uint8_t digest[32]){
 return w8_start_reviewed_root147(command,source,root,user,arguments,digest,0);
}
#ifdef ENGINE_M14
static unsigned bootstrap_job1412(const w8_bootstrap_msi1412 *record){
 spaces142[0]->bootstrap_source1412=1;
 memcpy(input8.arguments,W8_BOOTSTRAP_ARGS1412,sizeof(W8_BOOTSTRAP_ARGS1412));
 memcpy(input8.arguments+sizeof(W8_BOOTSTRAP_ARGS1412),record->properties,record->property_bytes);
 if(user8(W8_MAILBOX+offsetof(w8_mailbox,arguments),input8.arguments,sizeof(input8.arguments),1)){
  w8_cancel();return V6_INVALID;
 }
 return V6_OK;
}
/* Only accept a supported PE type here. The loader still checks the full
 * image and imports before it admits a reviewed installer. */
static unsigned setup_image31(const char *source,unsigned *i386){
 unsigned status=child_image142(source);
 *i386=status==216;
 if(!*i386)return status;
 win_pe32_image1410 image;
 return pe32_parse_file1410(source,&image)?0:193;
}
static unsigned staged_image36(const char *source,unsigned *i386){
 unsigned status=child_image142(source);
 *i386=status==216;
 if(!*i386)return status;
 win_pe32_image1410 image;
 return pe32_reviewed36(source,&image)?0:193;
}
static unsigned start_setup_args36(const char *source,const uint8_t digest[32],
                               const uint8_t identity_digest[32],const w8_install_target1412 *ticket,unsigned standalone,const char *arguments){
 if(!w8_install_target_current1412(W8_INSTALL,ticket->root,ticket->user,ticket))return V6_NOTFOUND;
 if(w8_pending())return V6_BUSY;
 const v6_entry *image=find8(source);
 unsigned i386;
 if(!image||image->kind!=1||!image->size||(!arguments&&image->size>64u*1024u*1024u)||
    (arguments?staged_image36(source,&i386):setup_image31(source,&i386)))
  return V6_INVALID;
 uint8_t actual[32];
 if(hash_file8(source,image->size,actual)||memcmp(actual,digest,32))return V6_NOTFOUND;
 char path[256];
 copy8(path,ticket->root,sizeof(path));
 if(path_append143(path,standalone?setup_standalone_marker1412:"/product.bin",sizeof(path)))return V6_INVALID;
 const v6_entry *product=find8(path);
 win_tx_header147 header;
 if(!product||product->kind!=1||product->size>WIN_TX_LIMIT147||
    exact8(path,0,&header,sizeof(header))||!win_tx_header_shape147(&header,(unsigned)product->size)||
    !win_tx_bound147(&header,ticket->root,ticket->user,0)||v6_verify(m6_volume(),path)||
    header.install_generation!=ticket->generation)return V6_INVALID;
 if(arguments&&length8(arguments)>=sizeof(input8.arguments))return V6_INVALID;
 unsigned status=launch142(W8_RUN,source,ticket->root,ticket->user,arguments?arguments:"",
                           0,arguments&&i386?header.alias:0,arguments&&i386?2u:i386);
 if(status)return status;
 /* Scope the persisted staging area to the reviewed bytes and the app's
  * owning profile and installation generation. */
 setup_key1412(spaces142[0]->setup_id1412,spaces142[0]->named_owner1410,identity_digest);
 setup_stage_root1412(setup_capture1412.stage);
 /* Clear only an interrupted attempt. Keep the last published tree. */
 if(find8(setup_capture1412.stage)){
  status=v6_remove_tree11(m6_volume(),setup_capture1412.stage);
  if(status){
   setup_capture1412.stage[0]=0;w8_cancel();return status;
  }
 }
 setup_capture1412.wrapper36=arguments!=0;
 copy8(setup_capture1412.source,source,sizeof(setup_capture1412.source));
 setup_capture1412.child_status=0;
 setup_capture1412.standalone[0]=0;
 setup_capture1412.receipt=(setup_receipt1412){.magic=UINT64_C(0x3150525554455345),.generation=ticket->generation};
 memcpy(setup_capture1412.receipt.source_digest,digest,32);
 memcpy(setup_capture1412.receipt.identity_digest,identity_digest,32);
 spaces142[0]->image_pin148=(unsigned)(image-m6_volume()->entries)+1;
 copy8(input8.windows_root,header.alias,sizeof(input8.windows_root));
 copy8(input8.startup_directory,ticket->root,sizeof(input8.startup_directory));
 if(i386)return V6_OK; /* PE32 runs directly and has no runtime mailbox. */
 if(user8(W8_MAILBOX+offsetof(w8_mailbox,windows_root),input8.windows_root,sizeof(input8.windows_root),1)||
    user8(W8_MAILBOX+offsetof(w8_mailbox,startup_directory),input8.startup_directory,sizeof(input8.startup_directory),1)){
  setup_capture1412.stage[0]=0;w8_cancel();return V6_INVALID;
 }
 return V6_OK;
}
static unsigned start_setup1412(const char *source,const uint8_t digest[32],
                               const uint8_t identity_digest[32],const w8_install_target1412 *ticket,unsigned standalone){
 return start_setup_args36(source,digest,identity_digest,ticket,standalone,0);
}
static unsigned standalone_setup_root1412(const char *user,const uint8_t digest[32],char root[256]){
 /* The identity is independent of the display name and bound to this profile. */
 uint8_t actual[32];
 engine_sha256_context hash;
 engine_sha256_init(&hash);
 engine_sha256_update(&hash,"Engacer standalone EXE",sizeof("Engacer standalone EXE"));
 engine_sha256_update(&hash,user,length8(user)+1);
 engine_sha256_update(&hash,digest,32);
 engine_sha256_final(&hash,actual);
 actual[6]=(actual[6]&15u)|0x80u;
 actual[8]=(actual[8]&63u)|0x80u;
 static const char digits[]="0123456789ABCDEF";
 char code[39]="{";
 unsigned at=1;
 for(unsigned i=0;i<16;++i){
  if(i==4||i==6||i==8||i==10)code[at++]='-';
  code[at++]=digits[actual[i]>>4];code[at++]=digits[actual[i]&15];
 }
 code[at++]='}';code[at]=0;
 return win_product_make147(root,256,code);
}
unsigned w8_start_standalone_setup1412(const char *source,const uint8_t digest[32],
                                         const char *user,const char *label){
 if(w8_pending())return V6_BUSY;
 if(!source||!digest||!user||!label||!prefix8(user,"/Users")||!prefix8(source,user)||
    !win_tx_text147(label,96,0)||win_tx_zero147(digest,32))return V6_INVALID;
 const v6_entry *image=find8(source);
 uint8_t actual[32];unsigned i386;
 if(!image||image->kind!=1||!image->size||image->size>64u*1024u*1024u||
    setup_image31(source,&i386)||hash_file8(source,image->size,actual)||memcmp(actual,digest,32))return V6_INVALID;
 char root[256],marker[256],directory[256];
 if(!standalone_setup_root1412(user,digest,root))return V6_INVALID;
 copy8(marker,root,sizeof(marker));
 copy8(directory,root,sizeof(directory));
 if(path_append143(marker,setup_standalone_marker1412,sizeof(marker))||
    path_append143(directory,"/.Engacer",sizeof(directory)))return V6_INVALID;
 win_tx_header147 header;
 if(find8(root)){
  const v6_entry *pending=find8(marker);
  char product[256];copy8(product,root,sizeof(product));path_append143(product,"/product.bin",sizeof(product));
  if(find8(product)||!pending||pending->kind!=1||pending->size!=sizeof(header)||
     v6_verify(m6_volume(),marker)||exact8(marker,0,&header,sizeof(header))||
     !win_tx_validate147(&header,sizeof(header))||!win_tx_bound147(&header,root,user,digest))return V6_EXISTS;
  unsigned status=v6_remove_tree11(m6_volume(),root);
  if(status)return status;
 }
 memset(&header,0,sizeof(header));
 header.magic=WIN_TX_MAGIC147;header.schema=1;header.bytes=sizeof(header);
 copy8(header.code,root+sizeof(WIN_PRODUCT_BASE147)-1,sizeof(header.code));
 copy8(header.user,user,sizeof(header.user));
 copy8(header.alias,"C:\\Program Files\\Engacer Application",sizeof(header.alias));
 copy8(header.product,label,sizeof(header.product));
 copy8(header.version,"Unknown",sizeof(header.version));
 copy8(header.publisher,"Windows EXE",sizeof(header.publisher));
 memcpy(header.source_sha,digest,32);
 unsigned status=app_generation1410(root,1,&header.install_generation);
 if(status)return status;
 if(!win_tx_digest147(&header,sizeof(header),header.checksum)||
    !win_tx_validate147(&header,sizeof(header)))return V6_INVALID;
 status=protected_prepare143(directory);
 if(!status)status=v6_put(m6_volume(),marker,sizeof(header),memory_source8,&header);
 w8_install_target1412 ticket;
 if(!status)status=w8_capture_install_target1412(W8_INSTALL,root,user,&ticket);
 if(!status)status=start_setup1412(source,digest,digest,&ticket,1);
 if(status){
  if(find8(root))v6_remove_tree11(m6_volume(),root);
 }else copy8(setup_capture1412.standalone,root,sizeof(setup_capture1412.standalone));
 return status;
}
/* Only the desktop can consume this sealed, user-approved stage. No
 * user-mode syscall grants an MSI executable installer authority. */
unsigned w8_execute36(unsigned job,const char *path,const char *user){
 if(!job||!path||!user||w8_pending()||root_info142->job_id147!=job||
    w8_stage_state18(job,path)!=2||!equal8(stage18.user,user))return V6_INVALID;
 uint8_t seal[32],digest[32],package[32];
 uint64_t gen=0;
 seal_action36(seal);
 if(memcmp(seal,stage18.seal,32)||find8(stage18.root)||
    app_generation1410(stage18.root,0,&gen)||!gen||gen-1!=stage18.generation||
    stage18.action.argument_bytes>=sizeof(input8.arguments))return V6_INVALID;
 const v6_entry *msi=find8(path),*exe=find8(stage18.file);
 if(!msi||msi->kind!=1||!exe||exe->kind!=1||exe->size!=stage18.bytes)return V6_NOTFOUND;
 if(hash_file8(path,msi->size,package)||hash_file8(stage18.file,exe->size,digest))return V6_IO;
 if(memcmp(package,stage18.package,32)||memcmp(digest,stage18.payload,32))return V6_NOTFOUND;
 unsigned i386;
 if(staged_image36(stage18.file,&i386)||(stage18.action.writable_code&&!i386))return V6_INVALID;
 /* launch142 drops the old review. Keep owned copies across that boundary. */
 char root[256],marker[256],directory[256],source[256],arguments[sizeof(input8.arguments)];
 copy8(root,stage18.root,sizeof(root));copy8(marker,root,sizeof(marker));
 copy8(directory,root,sizeof(directory));copy8(source,root,sizeof(source));
 copy8(arguments,stage18.arguments,sizeof(arguments));
 if(path_append143(marker,setup_standalone_marker1412,sizeof(marker))||
    path_append143(directory,"/.Engacer",sizeof(directory))||
    path_append143(source,"/.Engacer/Installer.exe",sizeof(source)))return V6_INVALID;
 win_tx_header147 header={0};
 header.magic=WIN_TX_MAGIC147;header.schema=1;header.bytes=sizeof(header);
 header.install_generation=gen;
 copy8(header.code,root+sizeof(WIN_PRODUCT_BASE147)-1,sizeof(header.code));
 copy8(header.user,user,sizeof(header.user));
 copy8(header.alias,"C:\\Program Files\\Engacer Application",sizeof(header.alias));
 copy8(header.product,stage18.action.product,sizeof(header.product));
 copy8(header.version,stage18.action.version,sizeof(header.version));
 copy8(header.publisher,stage18.action.publisher,sizeof(header.publisher));
 memcpy(header.source_sha,package,32);
 if(!win_tx_digest147(&header,sizeof(header),header.checksum)||
    !win_tx_validate147(&header,sizeof(header)))return V6_INVALID;
 unsigned status=protected_prepare143(directory);
 if(!status)status=v6_put(m6_volume(),marker,sizeof(header),memory_source8,&header);
 w8_install_target1412 ticket;
 if(!status)status=w8_capture_install_target1412(W8_INSTALL,root,user,&ticket);
 if(!status&&ticket.generation!=gen)status=V6_NOTFOUND;
 if(!status)status=v6_rename(m6_volume(),stage18.file,source,0);
 if(!status){
  stage18.file[0]=0;
  w8_drop18(job);
  status=start_setup_args36(source,digest,package,&ticket,1,arguments);
 }
 if(status){
  if(find8(root)&&v6_remove_tree11(m6_volume(),root))return V6_IO;
 }else copy8(setup_capture1412.standalone,root,sizeof(setup_capture1412.standalone));
 return status;
}
unsigned w8_capture_setup_update1412(const char *stage,const char *root,const char *user,
                                    w8_install_target1412 *ticket){
 char id[33];
 setup_receipt1412 receipt;
 if(length8(stage)!=length8(root)+sizeof("/.Engacer/Setup/")-1+32||
    !published_setup_path1412(stage,root,user,id,&receipt))return V6_NOTFOUND;
 unsigned status=w8_capture_install_target1412(W8_INSTALL,root,user,ticket);
 if(status)return status;
 memcpy(ticket->setup_id,id,sizeof(ticket->setup_id));
 memcpy(ticket->source_digest,receipt.source_digest,32);
 return V6_OK;
}
unsigned w8_start_setup1412(const char *source,const uint8_t digest[32],
                              const w8_install_target1412 *ticket){
 if(!source||!digest||!ticket||!prefix8(source,ticket->user))return V6_NOTFOUND;
 if(!ticket->setup_id[0])return start_setup1412(source,digest,digest,ticket,0);
 char stage[256],id[33];
 setup_receipt1412 current;
 copy8(stage,ticket->root,sizeof(stage));
 if(path_append143(stage,"/.Engacer/Setup/",sizeof(stage))||
    path_append143(stage,ticket->setup_id,sizeof(stage))||
    !published_setup_path1412(stage,ticket->root,ticket->user,id,&current)||
    memcmp(ticket->source_digest,current.source_digest,32))return V6_NOTFOUND;
 if(!memcmp(digest,current.source_digest,32))return V6_EXISTS;
 for(unsigned i=0;i<SPACES142;++i)
  if(spaces142[i]&&spaces142[i]->setup_published1412&&
     equal8(spaces142[i]->input.product_root,ticket->root)&&equal8(spaces142[i]->setup_id1412,id))
   return V6_BUSY;
 return start_setup1412(source,digest,current.identity_digest,ticket,0);
}
unsigned w8_repair_published_setup1412(const char *stage,const char *root,const char *user){
 char key[33];
 setup_receipt1412 receipt;
 if(!stage||!root||!user||length8(stage)!=length8(root)+sizeof("/.Engacer/Setup/")-1+32||
    !published_setup_path1412(stage,root,user,key,&receipt))return V6_NOTFOUND;
 w8_install_target1412 ticket;
 unsigned status=w8_capture_install_target1412(W8_INSTALL,root,user,&ticket);
 if(status)return status;
 char path[256];
 copy8(path,stage,sizeof(path));
 if(path_append143(path,"/source.exe",sizeof(path)))return V6_INVALID;
 return start_setup1412(path,receipt.source_digest,receipt.identity_digest,&ticket,0);
}
unsigned w8_start_bootstrap_review1412(const char *root,const char *user,
                                        w8_install_target1412 *ticket,char source[256]){
 w8_bootstrap_msi1412 record;
 unsigned status=w8_saved_bootstrap1412(root,user,&record);
 if(status)return status;
 char owner[256];
 copy8(owner,root,sizeof(owner));
 status=w8_capture_install_target1412(W8_INSTALL,owner,user,ticket);
 if(status)return status;
 if(record.generation!=ticket->generation)return V6_NOTFOUND;
 status=w8_start(W8_PREVIEW,record.source,owner,user,"");
 if(!status)status=bootstrap_job1412(&record);
 if(status)return status;
 ticket->bootstrap=1;
 engine_sha256(&record,sizeof(record),ticket->bootstrap_digest);
 memcpy(ticket->source_digest,record.digest,32);
 copy8(source,record.source,256);
 return V6_OK;
}
unsigned w8_start_bootstrap_install1412(const char *code,const uint8_t digest[32],
                                         const w8_install_target1412 *ticket){
 if(!ticket||!ticket->bootstrap||!digest||memcmp(ticket->source_digest,digest,32)||
    !w8_install_target_current1412(W8_INSTALL,ticket->root,ticket->user,ticket))return V6_NOTFOUND;
 w8_bootstrap_msi1412 record;
 unsigned status=w8_saved_bootstrap1412(ticket->root,ticket->user,&record);
 if(status||record.generation!=ticket->generation||memcmp(record.digest,digest,32))return V6_NOTFOUND;
 uint8_t bootstrap_digest[32];
 engine_sha256(&record,sizeof(record),bootstrap_digest);
 if(memcmp(bootstrap_digest,ticket->bootstrap_digest,32))return V6_NOTFOUND;
 for(unsigned i=1;i<SPACES142;++i)
  if(spaces142[i]&&prefix8(spaces142[i]->input.product_root,ticket->root))return V6_BUSY;
 char root[256];
 if(!win_component_make1412(root,sizeof(root),ticket->root+sizeof(WIN_PRODUCT_BASE147)-1,code))
  return V6_INVALID;
 status=w8_start_reviewed_root147(W8_INSTALL,record.source,root,ticket->user,"",digest,1);
 return status?status:bootstrap_job1412(&record);
}
unsigned w8_start_component1412(const char *source,const char *code,const char *user,
                                const uint8_t digest[32],const w8_install_target1412 *target){
 if(!target||!w8_install_target_current1412(W8_INSTALL,target->root,user,target)||
    !target->generation||!target->directory_present)return V6_NOTFOUND;
 if(target->requirement.error){
  w8_dependency_request1412 current;
  if(w8_saved_dependency1412(target->root,user,&current)||
     !equal8(current.component,target->requirement.component)||
     current.machine!=target->requirement.machine||current.error!=target->requirement.error||
     memcmp(current.version,target->requirement.version,sizeof(current.version)))return V6_NOTFOUND;
  if(current.machine!=0x8664&&current.machine!=0x014c)return V6_INVALID;
 }
 if(w8_pending())return V6_BUSY;
 if(!source||!digest||win_tx_zero147(digest,32)||!prefix8(source,user))return V6_INVALID;
 const v6_entry *input=find8(source);
 if(!input||input->kind!=1)return V6_NOTFOUND;
 for(unsigned i=1;i<SPACES142;++i)
  if(spaces142[i]&&prefix8(spaces142[i]->input.product_root,target->root))return V6_BUSY;
 char root[256];
 if(!win_component_make1412(root,sizeof(root),target->root+sizeof(WIN_PRODUCT_BASE147)-1,code))
  return V6_INVALID;
 unsigned status=w8_start_reviewed_root147(W8_INSTALL,source,root,user,"",digest,1);
 if(status||!target->requirement.error)return status;
 input8.dependency_requirement1412=target->requirement;
 if(user8(W8_MAILBOX+offsetof(w8_mailbox,dependency_requirement1412),
          &input8.dependency_requirement1412,sizeof(input8.dependency_requirement1412),1)){
  w8_cancel();return V6_INVALID;
 }
 return V6_OK;
}
static unsigned standalone_setup_product1412(const char *root,const char *user,uint64_t generation){
 char path[256],expected[256];
 copy8(path,root,sizeof(path));
 if(path_append143(path,"/product.bin",sizeof(path)))return 0;
 const v6_entry *file=find8(path);
 win_tx_header147 header;
 return file&&file->kind==1&&file->size==sizeof(header)&&!v6_verify(m6_volume(),path)&&
        !exact8(path,0,&header,sizeof(header))&&win_tx_validate147(&header,sizeof(header))&&
        win_tx_bound147(&header,root,user,0)&&header.install_generation==generation&&
        standalone_setup_root1412(user,header.source_sha,expected)&&equal8(root,expected);
}
static unsigned remove_standalone_setup1412(const char *root){
 if(w8_pending())return V6_BUSY;
 for(unsigned i=0;i<SPACES142;++i)
  if(spaces142[i]&&prefix8(spaces142[i]->input.product_root,root))return V6_BUSY;
 if(!removable_setup_tree1412(root,1))return V6_EXISTS;
 unsigned status=v6_remove_tree11(m6_volume(),root);
 if(!status)registry_bundle_removed1410(root);
 return status;
}
unsigned w8_start_maintenance1412(unsigned command,const char *source,const char *root,
                                 const char *user,const uint8_t digest[32],
                                 const w8_install_target1412 *target){
 if(!w8_install_target_current1412(command,root,user,target))return V6_NOTFOUND;
 if(command==W8_REMOVE&&standalone_setup_product1412(root,user,target->generation))
  return remove_standalone_setup1412(root);
 if(command==W8_REMOVE&&digest&&win_product_root147(root)&&!equal8(root,EXE148_ROOT))
  return w8_start_reviewed_root147(command,source,root,user,"",digest,0);
 char parent[256];
 if(component_target_parent1412(root,parent)){
  for(unsigned i=1;i<SPACES142;++i)
   if(spaces142[i]&&prefix8(spaces142[i]->input.product_root,parent))return V6_BUSY;
  if(command==W8_UPDATE1410){
   if(!digest||!source||!prefix8(source,user)||memcmp(target->source_digest,digest,32))return V6_NOTFOUND;
   return w8_start_reviewed_root147(command,source,root,user,"",digest,1);
  }
  if(command!=W8_REMOVE&&command!=W8_REPAIR1410)return V6_INVALID;
  return w8_start_root142(command,source,root,user,"",1);
 }
 if(command==W8_UPDATE1410){
  if(!digest||memcmp(target->source_digest,digest,sizeof(target->source_digest)))return V6_NOTFOUND;
  return w8_start_reviewed147(command,source,root,user,"",target->source_digest);
 }
 return w8_start(command,source,root,user,"");
}
unsigned w8_start_patch_check1412(const char *source,const char *root,const char *user,
                                  w8_install_target1412 *ticket){
 if(w8_pending())return V6_BUSY;
 if(!patch_source1412(source)||!user||!root||!prefix8(source,user)||equal8(root,EXE148_ROOT))
  return V6_INVALID;
 w8_install_target1412 target;
 unsigned status=w8_capture_install_target1412(W8_UPDATE1410,root,user,&target);
 if(status)return status;
 if(!target.directory_present||!target.generation)return V6_NOTFOUND;
 const v6_entry *input=find8(source);
 if(!input||input->kind!=1||!input->size||input->size>WIN_MSI_SOURCE_MAX1412)return V6_INVALID;
 if(hash_file8(source,input->size,target.source_digest))return V6_IO;
 status=w8_start_maintenance1412(W8_UPDATE1410,source,root,user,target.source_digest,&target);
 if(!status&&ticket)*ticket=target;
 return status;
}
unsigned w8_start_patch_apply1412(const char *source,const w8_install_target1412 *ticket){
 if(w8_pending())return V6_BUSY;
 if(!ticket||!patch_source1412(source)||!prefix8(source,ticket->user)||
    !w8_install_target_current1412(W8_UPDATE1410,ticket->root,ticket->user,ticket))return V6_NOTFOUND;
 const v6_entry *input=find8(source);
 uint8_t digest[32];
 if(!input||input->kind!=1||!input->size||input->size>WIN_MSI_SOURCE_MAX1412||
    hash_file8(source,input->size,digest)||memcmp(digest,ticket->source_digest,32))return V6_NOTFOUND;
 char parent[256];
 unsigned component=component_target_parent1412(ticket->root,parent);
 if(component)for(unsigned i=1;i<SPACES142;++i)
  if(spaces142[i]&&prefix8(spaces142[i]->input.product_root,parent))return V6_BUSY;
 return w8_start_reviewed_root147(W8_UPDATE1410,source,ticket->root,ticket->user,
                                  W8_PATCH_APPLY_ARGUMENT1412,digest,component);
}
#endif
void w8_next_task(void){
 if(!extra_jobs142)return;
 for(unsigned i=1;i<=JOBS142;++i){
  unsigned g=(selected142+i)%JOBS142;
  if(job142(g)->job_id147){selected142=g;return;}
 }
}
void w8_cancel_task(void){
 unsigned g=selected142;
 if(!group_live142(g))return;
 if(!apps_only142||job142(g)->command!=W8_RUN){w8_cancel();return;}
 for(unsigned i=0;i<SPACES142;++i)if(foreground_space1411(i)&&group142[i]==g){
  active_space142=i;cancel8=1;info8.state=3;info8.status=1223;end_space142(i,1223);
 }
 w8_info *job=job142(g);
 job->state=3;job->status=1223;
 copy8(job->message,"Task cancelled.",sizeof(job->message));++job->revision;
 active_space142=0;
}
void w8_cancel(void){
#ifdef ENGINE_M14
 if(w8_pending())w8_drop18(0);
#endif
 if(!w8_pending())return;unsigned cleanup_failed=0,kept=0,damaged=0;
 /* Finalization discards setup files and rolls back a framework chain
  * after its cancelled foreground processes have all exited. */
 for(unsigned slot=0;slot<SPACES142;++slot)if(foreground_space1411(slot)){active_space142=slot;cancel8=1;info8.state=3;info8.status=1223;unsigned cleanup=rollback8();if(cleanup==2)kept=1;else if(cleanup==3)damaged=1;else if(cleanup)cleanup_failed=1;end_space142(slot,1223);}
 active_space142=0;root_terminal142=3;root_info142->state=3;root_info142->status=1;copy8(root_info142->message,damaged?"Cancelled. A recovery record needs inspection. Files were kept.":kept?"Cancelled. Its transaction was kept; choose Recover / remove.":cleanup_failed?"Cancelled. Disk cleanup was interrupted; use Recover / remove.":"Operation cancelled. Uncommitted file writes were discarded.",sizeof(root_info142->message));++root_info142->revision;root_terminal142=0;if(!w8_tasks_alive()){timer_needed142=0;timer_claim142(1,0);}
}

/* Session startup reads only committed own-process MSI services. */

static int service_value162(const char *root,const char *user,const char *key,const char *name,
 const win_tx_reg147 *v,const uint8_t *expected){
 char path[256],hash[33],canonical[768],field[256],file[256];
 if(registry_fold143(key,canonical,sizeof(canonical))||registry_fold143(name,field,sizeof(field)))return 0;
 copy8(path,root,256);path_append143(path,"/.Engacer/Registry/",256);
 protected_hash143(user,hash);path_append143(path,hash,256);path_append143(path,"/k",256);
 protected_hash143(canonical,hash);path_append143(path,hash,256);
 registry_value_path143(path,field,file);
 registry_value_record143 r;
 const v6_entry *e=find8(file);
 if(!e||e->kind!=1||e->size!=offsetof(registry_value_record143,data)+v->after_bytes||
    v6_verify(m6_volume(),file)||exact8(file,0,&r,(unsigned)e->size))return 0;
 return r.magic==REGISTRY_VALUE_MAGIC143&&r.type==v->after_type&&r.bytes==v->after_bytes&&
  terminated142(r.user,256)&&terminated142(r.key,768)&&terminated142(r.name,256)&&
  equal8(r.user,user)&&equal8(r.key,canonical)&&equal8(r.name,field)&&!memcmp(r.data,expected,r.bytes);
}
static int service_text162(char *out,unsigned cap,const uint8_t *p,unsigned n){
 if(n<2||(n&1)||n/2>cap||p[n-1]||p[n-2])return 0;
 for(unsigned i=0;i+2<n;i+=2){
  if(p[i]<32||p[i]>126||p[i+1])return 0;
  out[i/2]=(char)p[i];
 }
 out[n/2-1]=0;return 1;
}
static void service_boot162(const char *root,const char *user,void *boot_tx162){
 char path[256],name[256]={0},image[256]={0},args[1024]={0};
 copy8(path,root,256);path_append143(path,"/.EngacerMSI/transaction.bin",256);
 if(find8(path))return;
 copy8(path,root,256);path_append143(path,WIN_TX_READY1412,256);
 if(find8(path))return;
 copy8(path,root,256);path_append143(path,"/product.bin",256);
 const v6_entry *e=find8(path);
 const win_tx_header147 *h=(const void*)boot_tx162;
 uint64_t gen=0;
 if(!e||e->kind!=1||e->size>WIN_TX_LIMIT147||exact8(path,0,boot_tx162,(unsigned)e->size)||
    !win_tx_validate147(h,(unsigned)e->size)||!win_tx_bound147(h,root,user,0)||
    app_generation1410(root,0,&gen)||!gen||gen!=h->install_generation)return;
 const uint8_t *base=(const void*)h;
 unsigned seen=0;
 for(unsigned off=sizeof(*h);off<h->bytes;){
  const win_tx_record147 *rec=(const void*)(base+off);off+=rec->bytes;
  if(rec->type!=WIN_TX_REG147)continue;
  const win_tx_reg147 *v=(const void*)(rec+1);
  if(v->reserved!=WIN_TX_SERVICE147)continue;
  const char *key=(const void*)(v+1),*field=key+v->key_bytes;
  const uint8_t *data=(const void*)(field+v->name_bytes);
  char folded[256];
  if(registry_fold143(key+sizeof("System\\CurrentControlSet\\Services\\")-1,folded,256)||
     (name[0]&&!equal8(name,folded))||!service_value162(root,user,key,field,v,data))return;
  copy8(name,folded,256);
  if(equal8(field,"Start")||equal8(field,"Type")){
   unsigned value;
   if(v->after_type!=4||v->after_bytes!=4)return;
   memcpy(&value,data,4);
   if(equal8(field,"Start")){if(value!=2)return;seen|=1;}
   else{if(value!=16)return;seen|=2;}
  }else if(equal8(field,"ImagePath")){
   if(v->after_type!=1||!service_text162(image,sizeof(image),data,v->after_bytes))return;
   seen|=4;
  }else if(equal8(field,"Arguments")){
   if(v->after_type!=1||!service_text162(args,sizeof(args),data,v->after_bytes))return;
  }
 }
 if(seen!=7||!name[0])return;
 unsigned n=length8(h->alias);
 if(!n||length8(image)<=n||memcmp(image,h->alias,n)||image[n]!='\\'||!win_tx_relative147(image+n+1,'\\'))return;
 char relative[256];copy8(relative,image+n+1,256);
 for(unsigned i=0;relative[i];i++)if(relative[i]=='\\')relative[i]='/';
 const win_tx_file147 *file=0;
 for(unsigned off=sizeof(*h);off<h->bytes;){
  const win_tx_record147 *rec=(const void*)(base+off);off+=rec->bytes;
  if(rec->type!=WIN_TX_FILE147)continue;
  const win_tx_file147 *f=(const void*)(rec+1);
  if(f->flags==WIN_TX_PAYLOAD147&&equal8(f->path,relative))file=f;
 }
 if(!file||length8(root)+length8(relative)+2>256)return;
 w8_process_request req={0};
 copy8(req.source,root,256);path_append143(req.source,"/",256);path_append143(req.source,relative,256);
 uint8_t digest[32];e=find8(req.source);
 if(!e||e->kind!=1||e->size!=file->bytes||hash_file8(req.source,file->bytes,digest)||memcmp(digest,file->sha,32))return;
 if(length8(image)+length8(args)+4>sizeof(req.command))return;
 copy8(req.command,"\"",sizeof(req.command));path_append143(req.command,image,sizeof(req.command));
 path_append143(req.command,args[0]?"\" ":"\"",sizeof(req.command));path_append143(req.command,args,sizeof(req.command));
 copy8(req.directory,root,256);
 unsigned slot=1;
 for(unsigned i=1;i<SPACES142;i++){
  if(!spaces142[i])continue;
  if(equal8(spaces142[i]->input.product_root,root)&&equal8(spaces142[i]->service_name1411,name))return;
 }
 while(slot<SPACES142&&spaces142[slot])slot++;
 if(slot==SPACES142){usage_failure("autostart_slots_full");return;}
 int object=new_process_object142();if(object<0){usage_failure("autostart_objects_full");return;}
 group142[slot]=JOBS142;leader142[slot]=0;
 if(start_space142(W8_RUN,req.source,root,user,"",slot,(unsigned)object,&req,0,0,0)){
  usage_failure("autostart_load_failed");drop_process_object142((unsigned)object);active_space142=0;return;
 }
 copy8(spaces142[slot]->service_name1411,name,256);
 spaces142[slot]->service_status1411=(w8_service_status1411){.type=16,.state=2};
 copy8(input8.windows_root,h->alias,256);
 if(user8(W8_MAILBOX,&input8,sizeof(input8),1))end_space142(slot,998);
 else{serial_text("W8_AUTO_SERVICE pid=");serial_hex(input8.process_id);serial_text("\n");}
 active_space142=0;
}
void w8_session_services162(const char *user){
 v6_volume *volume=m6_volume();
 if(!volume||w8_pending())return;
 if(!ensure_history142())usage_failure("task_history_memory");
 unsigned pages=WIN_TX_LIMIT147/4096;
 uint64_t scratch=pages_alloc_run(pages);
 if(!scratch){serial_text("W8_AUTO_SERVICE out of memory\n");return;}
 v6_set_guard148(exe_volume_guard148);
 v6_set_capacity_report(usage_failure);
 for(unsigned i=0;i<V6_ENTRIES;i++){
  const v6_entry *e=volume->entries+i;
  if(e->kind==2&&win_product_root147(e->path))service_boot162(e->path,user,(void*)(uintptr_t)scratch);
 }
 while(pages)page_free(scratch+4096*--pages);
}

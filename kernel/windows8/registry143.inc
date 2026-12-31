/* Durable bounded HKCU records. Hashes locate records; full identities authorize them. */
#define REGISTRY_KEYS143 64u
#ifdef ENGINE_M14
/* Durable namespace capacity is independent of the lazy live-object budget. */
#define REGISTRY_PERSISTED_KEYS148 512u
#define REGISTRY_VALUES143 1024u
#else
#define REGISTRY_PERSISTED_KEYS148 REGISTRY_KEYS143
#define REGISTRY_VALUES143 128u
#endif
#define REGISTRY_KEY_MAGIC143 UINT64_C(0x314b52454734314d)
#define REGISTRY_VALUE_MAGIC143 UINT64_C(0x315652454734314d)
typedef struct {uint64_t magic,time;char user[256],canonical[768],display[768];} registry_key_record143;
typedef struct {uint64_t magic;uint32_t type,bytes;char user[256],key[768],name[256],display[256];uint8_t data[2048];} registry_value_record143;
typedef struct {registry_key_record143 record;char directory[256];
#ifdef ENGINE_M14
 char app_owner[65];
 unsigned profile_key;
#endif
 unsigned refs,deleted;} registry_object143;
_Static_assert(sizeof(registry_object143)<=4096&&sizeof(registry_value_record143)<=4096,"Registry records exceed the scratch-page budget");
static registry_object143*registry_objects143[REGISTRY_KEYS143];
static unsigned registry_generation143;
static uint64_t registry_page143(void){if(registry_resident143>=REGISTRY_KEYS143+2)return 0;uint64_t page=page_alloc();if(page){memset((void*)(uintptr_t)page,0,4096);++registry_resident143;group_peak142();}return page;}
static void registry_free143(uint64_t page){page_free(page);--registry_resident143;}
#ifdef ENGINE_M14
/* Per-syscall namespace selection; syscall work does not yield between phases. */
static unsigned registry_machine147;
static const char*registry_owner147(void){return registry_machine147==1?"/Machine/64":registry_machine147==2?"/Machine/32":input8.user_root;}
static unsigned registry_hklm147(uint64_t h){return h==UINT64_C(0x80000002)||h==UINT64_C(0xffffffff80000002);}
static unsigned registry_profile_key1411(const char *key){
 static const char prefix[]="software\\microsoft\\windows nt\\currentversion\\profilelist\\s-1-5";
 unsigned prefix_length=sizeof(prefix)-1;
 if(!registry_machine147||length8(key)<prefix_length||memcmp(key,prefix,prefix_length))return 0;
 uint8_t sid[W8_PROFILE_SID_BYTES1411];
 profile_sid1411(sid);
 const char *suffix=key+prefix_length;
 for(unsigned i=8;i<sizeof(sid);i+=4){
  if(*suffix++!='-')return 0;
  uint32_t sub;
  memcpy(&sub,sid+i,sizeof(sub));
  char reverse[10];unsigned digits=0;
  do{reverse[digits++]=(char)('0'+sub%10);sub/=10;}while(sub);
  while(digits)if(*suffix++!=reverse[--digits])return 0;
 }
 const v6_entry *owner=find8(input8.user_root);
 return !*suffix&&owner&&owner->kind==2;
}
#else
#define registry_owner147() input8.user_root
#endif
static unsigned registry_hkcu143(uint64_t handle){return handle==UINT64_C(0x80000001)||handle==UINT64_C(0xffffffff80000001)
#ifdef ENGINE_M14
 ||registry_hklm147(handle)
#endif
 ;}
static unsigned registry_fold143(const char*source,char*out,unsigned cap){
 unsigned bytes=length8(source),at=0,used=0;while(at<bytes){uint32_t scalar;if(!decode_utf8_143(source,bytes,&at,&scalar)||!encode_utf8_143(fold143(scalar),out,cap-1,&used))return 206;}out[used]=0;return 0;
}
#define registry_hash143 protected_hash143
#define registry_prepare143 protected_prepare143
static void registry_root143(char*out){
#ifdef ENGINE_M14
 char hash[33];
 protected_hash143(registry_owner147(),hash);
 const private_space142 *space=spaces142[active_space142];
 if(setup_scope_active1412()){
  setup_stage_root1412(out);
  path_append143(out,"/Registry/",256);
 }else{
  if(!space||!app_owner_root1412(space,out))copy8(out,input8.product_root,256);
  path_append143(out,"/.Engacer/Registry/",256);
 }
 path_append143(out,hash,256);
#else
 protected_root143("Registry",out);
#endif
}
static void registry_directory143(const char*canonical,char*out){char hash[33];registry_hash143(canonical,hash);registry_root143(out);path_append143(out,"/k",256);path_append143(out,hash,256);}
static unsigned registry_flat143(const char *key){
#ifdef ENGINE_M14
 const v6_entry *entry=find8(key);
 return entry&&entry->kind==1;
#else
 (void)key;return 0;
#endif
}
static const char *registry_leaf143(const char *path){
 const char *leaf=path;
 for(;*path;++path)if(*path=='/')leaf=path+1;
 return leaf;
}
static unsigned registry_key_leaf143(const char *leaf){
#ifdef ENGINE_M14
 if(leaf[0]=='k'&&length8(leaf)==33)return 1;
#endif
 return equal8(leaf,"$key");
}
static unsigned registry_value_leaf143(const char *leaf){
#ifdef ENGINE_M14
 if(leaf[0]=='k'&&length8(leaf)==63&&leaf[33]=='.')return 1;
#endif
 return leaf[0]=='v';
}
static unsigned registry_value_entry143(const char *path,const char *key){
 unsigned length=length8(key);
 if(length8(path)<=length||memcmp(path,key,length))return 0;
 if(path[length]=='/')return path[length+1]=='v';
#ifdef ENGINE_M14
 if(path[length]=='.')return length8(path+length+1)==29;
#endif
 return 0;
}
static void registry_value_path143(const char *key,const char *name,char path[256]){
 char hash[33];registry_hash143(name,hash);copy8(path,key,256);
 if(registry_flat143(key)){
  hash[29]=0;path_append143(path,".",256);
 }else path_append143(path,"/v",256);
 path_append143(path,hash,256);
}
static unsigned registry_load_key143(const char*canonical,const char*directory,registry_key_record143*out){
 char path[256];copy8(path,directory,256);if(!registry_flat143(directory))path_append143(path,"/$key",256);const v6_entry*entry=find8(path);if(!entry)return 2;
 unsigned got=0;if(entry->kind!=1||entry->size!=sizeof(*out)||v6_verify(m6_volume(),path)||v6_read(m6_volume(),path,0,out,sizeof(*out),&got)||got!=sizeof(*out))return 13;
 if(out->magic!=REGISTRY_KEY_MAGIC143||!terminated142(out->user,256)||!terminated142(out->canonical,768)||!terminated142(out->display,768)||!equal8(out->user,registry_owner147())||!equal8(out->canonical,canonical))return 13;
 char folded[768];if(registry_fold143(out->display,folded,sizeof(folded))||!equal8(folded,canonical))return 13;return 0;
}
static unsigned registry_count143(unsigned values){char root[256];registry_root143(root);unsigned count=0;v6_volume*volume=m6_volume();
 for(unsigned i=0;i<V6_ENTRIES;++i){const v6_entry*entry=volume->entries+i;if(entry->kind!=1||!prefix8(entry->path,root))continue;const char *leaf=registry_leaf143(entry->path);
  if(values?registry_value_leaf143(leaf):registry_key_leaf143(leaf))++count;
 }return count;
}
#ifdef ENGINE_M14
static void registry_changed36(const char *canonical,unsigned filter);
#endif
static unsigned registry_ensure_key143(const char*canonical,const char*display,registry_key_record143*scratch){
#ifdef ENGINE_M14
 const v6_entry *bundle=find8(input8.product_root);
 if(!bundle||bundle->kind!=2)return 3;
#endif
 char directory[256],path[256];registry_directory143(canonical,directory);unsigned error=registry_load_key143(canonical,directory,scratch);if(!error)return 0;if(error!=2)return error;
 if(registry_count143(0)>=REGISTRY_PERSISTED_KEYS148)return 1450;
 copy8(path,directory,256);
#ifdef ENGINE_M14
 /* Keep existing directory-backed records readable, including migrated data. */
 if(!find8(directory)){
  char root[256];registry_root143(root);error=registry_prepare143(root);
 }else
#endif
 {
  error=registry_prepare143(directory);path_append143(path,"/$key",256);
 }
 if(error)return error;
 memset(scratch,0,sizeof(*scratch));scratch->magic=REGISTRY_KEY_MAGIC143;scratch->time=now8();copy8(scratch->user,registry_owner147(),256);copy8(scratch->canonical,canonical,768);copy8(scratch->display,display,768);
 if(v6_put(m6_volume(),path,sizeof(*scratch),memory_source8,scratch))return 1117;
#ifdef ENGINE_M14
 registry_changed36(canonical,1);
#endif
 return 0;
}
static unsigned registry_object_owned143(const registry_object143*object){
#ifdef ENGINE_M14
 return object&&equal8(object->app_owner,W8_NAMED_OWNER);
#else
 return object!=0;
#endif
}
static int registry_slot143(uint64_t handle){unsigned slot=(unsigned)(handle&31);registry_cap143*cap=spaces142[active_space142]->registry_handles+slot;
 return (handle&W8_HANDLE_TAG_MASK)==W8_REGISTRY_TAG143&&cap->live&&cap->generation==((handle&UINT64_C(0x1fffffff))>>5)&&cap->object<REGISTRY_KEYS143&&registry_object_owned143(registry_objects143[cap->object])?(int)slot:-1;
}
#ifdef ENGINE_M14
#include "registry-notify36.inc"
#endif
static unsigned registry_close143(uint64_t handle){if(registry_hkcu143(handle))return 0;int slot=registry_slot143(handle);if(slot<0)return 6;registry_cap143*cap=spaces142[active_space142]->registry_handles+slot;unsigned object=cap->object;
#ifdef ENGINE_M14
 registry_signal36(active_space142,(unsigned)slot);
#endif
 cap->live=0;
 if(!--registry_objects143[object]->refs){registry_free143((uint64_t)(uintptr_t)registry_objects143[object]);registry_objects143[object]=0;}return 0;
}
#ifdef ENGINE_M14
static void registry_abort_all36(void);
#endif
static void registry_release143(void){
#ifdef ENGINE_M14
 registry_abort_all36();
#endif
for(unsigned i=0;i<32;++i){registry_cap143*cap=spaces142[active_space142]->registry_handles+i;if(cap->live){uint64_t handle=W8_REGISTRY_TAG143|((uint64_t)cap->generation<<5)|i;(void)registry_close143(handle);}}}
static unsigned registry_full_key143(uint64_t root,uint64_t name,unsigned access,unsigned create,char*display,char*canonical){
 if(access&~0xf003fu)return 50;display[0]=0;
 if(!registry_hkcu143(root)){int slot=registry_slot143(root);if(slot<0)return 6;registry_cap143*cap=spaces142[active_space142]->registry_handles+slot;registry_object143*object=registry_objects143[cap->object];if(object->deleted)return 1018;
  if((access&~cap->access)||(create&&!(cap->access&4)))return 5;copy8(display,object->record.display,768);
 }
 char relative[768];relative[0]=0;unsigned error=name?path_user_string143(name,relative,sizeof(relative)):0;if(error)return error;
 if(relative[0]){if(display[0]&&(error=path_append143(display,"\\",768)))return error;if((error=path_append143(display,relative,768)))return error;}
 unsigned depth=display[0]?1:0;for(unsigned i=0;display[i];++i)if(display[i]=='\\'){if(!i||!display[i+1]||display[i-1]=='\\')return 161;if(++depth>32)return 206;}
 return registry_fold143(display,canonical,768);
}
static unsigned registry_open143(const w8_registry_request143*request,unsigned create,w8_registry_result143*result){
 if(request->flags)return 50;char display[768],canonical[768];unsigned error=registry_full_key143(request->root,request->name,request->access,create,display,canonical);if(error)return error;
#ifdef ENGINE_M14
 unsigned profile=registry_profile_key1411(canonical);
 if(profile&&(create||(request->access&~0x20019u)))return 5;
#endif
 unsigned cap_slot=0;while(cap_slot<32&&spaces142[active_space142]->registry_handles[cap_slot].live)++cap_slot;if(cap_slot==32||registry_generation143==0x7fffffu)return 8;
 char directory[256];registry_directory143(canonical,directory);
 unsigned object_slot=0;while(object_slot<REGISTRY_KEYS143){registry_object143*object=registry_objects143[object_slot];if(registry_object_owned143(object)&&!object->deleted&&equal8(object->directory,directory)&&equal8(object->record.user,registry_owner147())&&equal8(object->record.canonical,canonical))break;++object_slot;}
 unsigned existing_object=object_slot<REGISTRY_KEYS143;if(!existing_object){object_slot=0;while(object_slot<REGISTRY_KEYS143&&registry_objects143[object_slot])++object_slot;if(object_slot==REGISTRY_KEYS143)return 8;}
 uint64_t page=registry_page143();if(!page)return 8;registry_object143*loaded=(void*)(uintptr_t)page;copy8(loaded->directory,directory,sizeof(loaded->directory));
#ifdef ENGINE_M14
 loaded->profile_key=profile;
 if(profile){
  loaded->record.magic=REGISTRY_KEY_MAGIC143;
  copy8(loaded->record.user,registry_owner147(),256);
  copy8(loaded->record.display,display,768);
  copy8(loaded->record.canonical,canonical,768);
 }else
#endif
 error=registry_load_key143(canonical,loaded->directory,&loaded->record);
 unsigned existed=!error||!canonical[0];
 if(error==2&&create){
  /* Create each selected ancestor, retaining the first stored display spelling. */
  for(unsigned i=0;;++i){if(display[i]&&display[i]!='\\')continue;char save=display[i];display[i]=0;char folded[768];error=registry_fold143(display,folded,sizeof(folded));if(!error)error=registry_ensure_key143(folded,display,&loaded->record);display[i]=save;if(error||!save)break;}
  if(!error)error=registry_load_key143(canonical,loaded->directory,&loaded->record);
 }
 if(error==2&&!canonical[0]){error=0;loaded->record.magic=REGISTRY_KEY_MAGIC143;copy8(loaded->record.user,registry_owner147(),256);}
 if(error){registry_free143(page);return error;}
 if(existing_object)registry_free143(page);else{
#ifdef ENGINE_M14
  copy8(loaded->app_owner,W8_NAMED_OWNER,sizeof(loaded->app_owner));
#endif
  registry_objects143[object_slot]=loaded;
 }
 registry_cap143*cap=spaces142[active_space142]->registry_handles+cap_slot;*cap=(registry_cap143){1,++registry_generation143,object_slot,request->access};++registry_objects143[object_slot]->refs;
 result->handle=W8_REGISTRY_TAG143|((uint64_t)cap->generation<<5)|cap_slot;result->disposition=existed?2:1;return 0;
}
static unsigned registry_value_name143(registry_object143*object,uint64_t name,registry_value_record143*record,char*path){
 memset(record,0,sizeof(*record));record->magic=REGISTRY_VALUE_MAGIC143;copy8(record->user,registry_owner147(),256);copy8(record->key,object->record.canonical,768);
 unsigned error=name?path_user_string143(name,record->display,sizeof(record->display)):0;if(error)return error;if((error=registry_fold143(record->display,record->name,sizeof(record->name))))return error;
 registry_value_path143(object->directory,record->name,path);return 0;
}
static unsigned registry_load_value143(const char*path,registry_value_record143*record){
 const v6_entry*entry=find8(path);if(!entry)return 2;if(entry->kind!=1||entry->size<offsetof(registry_value_record143,data)||entry->size>sizeof(*record)||v6_verify(m6_volume(),path))return 13;
 char expected_name[256];copy8(expected_name,record->name,256);char expected_key[768];copy8(expected_key,record->key,768);
 unsigned got=0;if(v6_read(m6_volume(),path,0,record,(unsigned)entry->size,&got)||got!=entry->size)return 13;
 if(record->magic!=REGISTRY_VALUE_MAGIC143||record->bytes>sizeof(record->data)||entry->size!=offsetof(registry_value_record143,data)+record->bytes||!terminated142(record->user,256)||!terminated142(record->key,768)||!terminated142(record->name,256)||!terminated142(record->display,256)||!equal8(record->user,registry_owner147())||!equal8(record->key,expected_key)||!equal8(record->name,expected_name))return 13;
 char folded[256];if(registry_fold143(record->display,folded,256)||!equal8(folded,record->name))return 13;return 0;
}
static unsigned registry_key_entry143(const v6_entry*entry,registry_key_record143*record){
 unsigned got=0;if(entry->kind!=1||entry->size!=sizeof(*record)||v6_verify(m6_volume(),entry->path)||v6_read(m6_volume(),entry->path,0,record,sizeof(*record),&got)||got!=sizeof(*record))return 13;
 if(record->magic!=REGISTRY_KEY_MAGIC143||!terminated142(record->user,256)||!terminated142(record->canonical,768)||!terminated142(record->display,768)||!equal8(record->user,registry_owner147()))return 13;
 char directory[256],folded[768];registry_directory143(record->canonical,directory);if(!registry_flat143(directory))path_append143(directory,"/$key",256);
 if(!equal8(directory,entry->path)||registry_fold143(record->display,folded,768)||!equal8(folded,record->canonical))return 13;return 0;
}
static unsigned registry_child143(const registry_key_record143*parent,const registry_key_record143*child){
 unsigned n=length8(parent->canonical);const char*relative=child->canonical;
 if(n){if(memcmp(relative,parent->canonical,n)||relative[n]!='\\')return 0;relative+=n+1;}
 if(!*relative)return 0;for(unsigned i=0;relative[i];++i)if(relative[i]=='\\')return 0;return 1;
}
static unsigned registry_name_output143(const char*name,const w8_registry_request143*request,w8_registry_result143*result){
 uint16_t text[768];unsigned at=0,used=0,bytes=length8(name);while(at<bytes){uint32_t scalar;if(!decode_utf8_143(name,bytes,&at,&scalar)||!encode_utf16_143(scalar,text,767,&used))return 13;}text[used]=0;result->name_units=used;
 if(request->name_capacity<=used)return 234;if(!request->name_output)return 87;return user8(request->name_output,text,(used+1)*2,1)?998:0;
}
static unsigned registry_enum143(unsigned operation,registry_object143*object,const w8_registry_request143*request,w8_registry_result143*result,void*scratch){
 char root[256];registry_root143(root);unsigned selected=0;v6_volume*volume=m6_volume();
 for(unsigned i=0;i<V6_ENTRIES;++i){const v6_entry*entry=volume->entries+i;if(entry->kind!=1)continue;
  const char *leaf=registry_leaf143(entry->path);
  if(operation==9){if(!prefix8(entry->path,root)||!registry_key_leaf143(leaf))continue;registry_key_record143*key=scratch;unsigned error=registry_key_entry143(entry,key);if(error)return error;if(!registry_child143(&object->record,key))continue;if(selected++!=request->index)continue;
   const char*name=key->display;for(unsigned n=0;key->display[n];++n)if(key->display[n]=='\\')name=key->display+n+1;result->time=key->time;return registry_name_output143(name,request,result);
  }
  if(!registry_value_entry143(entry->path,object->directory))continue;registry_value_record143*value=scratch;unsigned got=0;
  if(entry->size>sizeof(*value)||entry->size<offsetof(registry_value_record143,data)||v6_read(volume,entry->path,0,value,(unsigned)entry->size,&got)||got!=entry->size||!terminated142(value->name,256)||!terminated142(value->key,768)||!equal8(value->key,object->record.canonical))return 13;
  char expected[256];registry_value_path143(object->directory,value->name,expected);if(!equal8(expected,entry->path))return 13;
  unsigned error=registry_load_value143(entry->path,value);if(error)return error;if(selected++!=request->index)continue;result->type=value->type;result->bytes=value->bytes;
  error=registry_name_output143(value->display,request,result);if(error)return error;if(request->data){if(request->bytes<value->bytes)return 234;if(value->bytes&&user8(request->data,value->data,value->bytes,1))return 998;}return 0;
 }return 259;
}
static unsigned registry_delete_key143(const w8_registry_request143*request,void*scratch){
 char display[768],canonical[768];unsigned error=registry_full_key143(request->root,request->name,0,0,display,canonical);if(error)return error;if(!canonical[0])return 5;
#ifdef ENGINE_M14
 if(registry_profile_key1411(canonical))return 5;
#endif
 if(!registry_hkcu143(request->root)){int slot=registry_slot143(request->root);if(slot<0)return 6;if(!(spaces142[active_space142]->registry_handles[slot].access&0x10000u))return 5;}
 char directory[256];registry_directory143(canonical,directory);registry_key_record143*record=scratch;error=registry_load_key143(canonical,directory,record);if(error)return error;
 char root[256];registry_root143(root);v6_volume*volume=m6_volume();
 for(unsigned i=0;i<V6_ENTRIES;++i){const v6_entry*entry=volume->entries+i;if(entry->kind!=1||!prefix8(entry->path,root))continue;const char *leaf=registry_leaf143(entry->path);if(!registry_key_leaf143(leaf))continue;
  error=registry_key_entry143(entry,record);if(error)return error;unsigned n=length8(canonical);if(!memcmp(record->canonical,canonical,n)&&record->canonical[n]=='\\')return 5;
 }
#ifdef ENGINE_M14
 if(registry_flat143(directory)){
  if(v6_remove_registry_key1412(volume,directory))return 1117;
 }else
#endif
 {
#ifdef ENGINE_M11
 const unsigned length=length8(directory);
 for(unsigned i=0;i<V6_ENTRIES;++i){
  const v6_entry *entry=volume->entries+i;
  if(!entry->kind||!prefix8(entry->path,directory)||equal8(entry->path,directory))continue;
  const char *leaf=entry->path+length+1;
  if(entry->kind!=1||(!equal8(leaf,"$key")&&leaf[0]!='v'))return 13;
  for(const char *c=leaf;*c;++c)if(*c=='/')return 13;
 }
 /* Commit the flat backing key and its values together. */
 if(v6_remove_tree11(volume,directory))return 1117;
#else
 char path[256];
 for(unsigned i=0;i<V6_ENTRIES;++i){const v6_entry*entry=volume->entries+i;if(entry->kind==1&&prefix8(entry->path,directory)){const char *leaf=registry_leaf143(entry->path);if(equal8(leaf,"$key"))continue;if(leaf[0]!='v')return 13;copy8(path,entry->path,256);if(v6_remove(volume,path))return 1117;}}
 copy8(path,directory,256);path_append143(path,"/$key",256);if(v6_remove(volume,path))return 1117;
 if(v6_remove(volume,directory))return 1117;
#endif
 }
#ifdef ENGINE_M14
 registry_changed36(canonical,0);
#endif
 /* Invalidate all views of the deleted backing key, including other apps
  * using the legacy shared store. Private stores have distinct directories. */
 for(unsigned i=0;i<REGISTRY_KEYS143;++i){
  registry_object143*object=registry_objects143[i];
  if(object&&equal8(object->directory,directory))object->deleted=1;
 }
 return 0;
}
#include "registry-info148.inc"
#ifdef ENGINE_M14
static unsigned registry_profile_value1411(unsigned operation,const w8_registry_request143 *request,
                                           w8_registry_result143 *result){
 static const char name[]="ProfileImagePath";
 uint16_t path[260]={'C',':'};
 unsigned at=0,units=2,bytes=length8(input8.user_root);
 while(at<bytes){
  uint32_t scalar;
  if(!decode_utf8_143(input8.user_root,bytes,&at,&scalar)||
     !encode_utf16_143(scalar=='/'?'\\':scalar,path,259,&units))return 206;
 }
 path[units]=0;
 result->type=1;
 result->bytes=(units+1)*sizeof(*path);
 if(operation==12){
  if(!request->data||request->bytes!=sizeof(w8_registry_info148)||request->name||request->result)
   return 87;
  w8_registry_info148 info={0};
  info.values=1;
  info.max_value_name_units=sizeof(name)-1;
  info.max_value_bytes=result->bytes;
  return user8(request->data,&info,sizeof(info),1)?998:0;
 }
 if(operation==9||(operation==7&&request->index))return 259;
 if(operation==7){
  unsigned error=registry_name_output143(name,request,result);
  if(error)return error;
 }else{
  char value[256],canonical[256];
  if(!request->name)return 2;
  unsigned error=path_user_string143(request->name,value,sizeof(value));
  if(!error)error=registry_fold143(value,canonical,sizeof(canonical));
  if(error)return error;
  if(!equal8(canonical,"profileimagepath"))return 2;
 }
 if(!request->data)return 0;
 if(request->bytes<result->bytes)return 234;
 return user8(request->data,path,result->bytes,1)?998:0;
}
#endif
#ifdef ENGINE_M14
#include "registry-transaction36.inc"
#include "registry-rename36.inc"
#endif
static int64_t registry_request1410(uint64_t operation,w8_registry_request143 request,w8_registry_result143 *native_result){
 w8_registry_result143 result={0};
#ifdef ENGINE_M14
 registry_machine147=0;
 if(operation==15||operation==16||operation==17||(request.root>>48)==0x5452u)
  return -(int64_t)registry_transaction36(operation,&request);
 unsigned flags=request.access&0x300u;
 if(flags==0x300u)return -87;
 request.access&=~0x300u;
 unsigned requested=flags==0x200u?2:flags==0x100u?1:0;
 if(registry_hklm147(request.root)){
  registry_machine147=requested?requested:(spaces142[active_space142]->compat_x86?2:1);
 }else if(registry_hkcu143(request.root)){
  if(requested)return -50;
 }else{
  int selected=registry_slot143(request.root);
  if(selected<0)return -6;
  registry_cap143 *parent=spaces142[active_space142]->registry_handles+selected;
  const char *owner=registry_objects143[parent->object]->record.user;
  if(equal8(owner,"/Machine/64"))registry_machine147=1;
  else if(equal8(owner,"/Machine/32"))registry_machine147=2;
  /* A relative open may select the other machine namespace. The parent
   * stays bound to its original view and still limits granted access in
   * registry_full_key143. Value operations always follow their handle. */
  if(requested){
   if(!registry_machine147||(operation!=1&&operation!=2&&operation!=10))return -50;
   registry_machine147=requested;
  }
 }
 /* Machine writes require the owner-confirmed install/remove worker context.
  * Ordinary applications can read both views but cannot obtain write grants. */
 if(registry_machine147&&(!installer_authority147()||spaces142[active_space142]->exe_context148)){
  if(operation==2||operation==3||operation==6||operation==10||((operation==1)&&(request.access&~0x20019u)))return -5;
 }
#endif
 if(operation==11){if(request.flags||request.name||request.data||!request.result)return -87;result.type=registry_count143(0);result.bytes=registry_count143(1);result.name_units=REGISTRY_PERSISTED_KEYS148;result.disposition=REGISTRY_VALUES143;return user8(request.result,&result,sizeof(result),1)?-998:0;}
 if(operation==1||operation==2){if(!request.result&&!native_result)return -87;if(request.result&&user8(request.result,&result,sizeof(result),1))return -998;unsigned error=registry_open143(&request,operation==2,&result);if(error)return -(int64_t)error;if(request.result&&user8(request.result,&result,sizeof(result),1)){(void)registry_close143(result.handle);return -998;}if(native_result)*native_result=result;return 0;}
 if(request.flags)return -87;
#ifdef ENGINE_M14
 if(operation==14)return -(int64_t)registry_rename36(&request);
#endif
 if(operation==5)return -(int64_t)registry_close143(request.root);
 if(operation==10){uint64_t temporary=registry_page143();if(!temporary)return -8;unsigned error=registry_delete_key143(&request,(void*)(uintptr_t)temporary);registry_free143(temporary);return -(int64_t)error;}
 int slot=registry_slot143(request.root);if(slot<0)return -6;registry_cap143*cap=spaces142[active_space142]->registry_handles+slot;registry_object143*object=registry_objects143[cap->object];if(object->deleted)return -1018;
#ifdef ENGINE_M14
 if(operation==13)return registry_watch36((unsigned)slot,cap,&request);
#endif
 if(operation==8)return cap->access&1?0:-5;
#ifdef ENGINE_M14
 if(object->profile_key){
  if(operation!=4&&operation!=7&&operation!=9&&operation!=12)return -5;
  if(!(cap->access&(operation==9?8u:1u)))return -5;
  unsigned error=registry_profile_value1411((unsigned)operation,&request,&result);
  if(native_result)*native_result=result;
  if(request.result&&user8(request.result,&result,sizeof(result),1))return -998;
  return -(int64_t)error;
 }
#endif
 if(operation==12){if(!(cap->access&1))return -5;if(request.bytes!=sizeof(w8_registry_info148)||!request.data||request.name||request.result)return -87;uint64_t page=registry_page143();if(!page)return -8;w8_registry_info148 info;unsigned error=registry_info148(object,&info,(void*)(uintptr_t)page);registry_free143(page);if(!error&&user8(request.data,&info,sizeof(info),1))error=998;return -(int64_t)error;}
 if(operation==7||operation==9){if(!(cap->access&(operation==7?1u:8u)))return -5;uint64_t temporary=registry_page143();if(!temporary)return -8;unsigned error=registry_enum143((unsigned)operation,object,&request,&result,(void*)(uintptr_t)temporary);
  if(native_result)*native_result=result;
  if(request.result&&user8(request.result,&result,sizeof(result),1))error=998;registry_free143(temporary);return -(int64_t)error;}
 if(operation!=3&&operation!=4&&operation!=6)return -50;
 if(!(cap->access&(operation==4?1u:2u)))return -5;
 uint64_t page=registry_page143();if(!page)return -8;registry_value_record143*value=(void*)(uintptr_t)page;char path[256];unsigned error=registry_value_name143(object,request.name,value,path);
 if(!error&&operation==3){
  if(request.flags||(!request.data&&request.bytes))error=87;else if(request.bytes>sizeof(value->data))error=1450;
  else{const v6_entry*entry=find8(path);if(entry){error=registry_load_value143(path,value);if(!error)error=registry_value_name143(object,request.name,value,path);}else if(registry_count143(1)>=REGISTRY_VALUES143)error=1450;
   if(!error&&request.bytes&&user8(request.data,value->data,request.bytes,0))error=998;
   if(!error){value->type=request.type;value->bytes=request.bytes;error=registry_ensure_key143(object->record.canonical,object->record.display,(void*)value);
    /* Key serialization used the scratch page; rebuild value identity and bytes. */
    if(!error)error=registry_value_name143(object,request.name,value,path);if(!error&&request.bytes&&user8(request.data,value->data,request.bytes,0))error=998;
    if(!error){value->type=request.type;value->bytes=request.bytes;if(v6_put(m6_volume(),path,offsetof(registry_value_record143,data)+value->bytes,memory_source8,value))error=1117;}}
  }
 }else if(!error){error=registry_load_value143(path,value);if(!error&&operation==6){if(v6_remove(m6_volume(),path))error=1117;}
  else if(!error){result.type=value->type;result.bytes=value->bytes;if(native_result)*native_result=result;if(request.result&&user8(request.result,&result,sizeof(result),1))error=998;
   if(!error&&request.data){if(request.bytes<value->bytes)error=234;else if(value->bytes&&user8(request.data,value->data,value->bytes,1))error=998;}}
 }
#ifdef ENGINE_M14
 if(!error&&(operation==3||operation==6))registry_changed36(object->record.canonical,4);
#endif
 registry_free143(page);return -(int64_t)error;
}

static int64_t registry_syscall143(uint64_t operation,uint64_t address){
 w8_registry_request143 request;
 if(user8(address,&request,sizeof(request),0))return -998;
 return registry_request1410(operation,request,0);
}

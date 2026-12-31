/* New app-owned HKCU keys are staged in private pages until CommitTransaction.
 * Their aliases may close before the transaction. No disk record is created
 * by an aborted or abandoned enlistment. */
typedef struct staged_reg36 {
 struct staged_reg36 *next;
 v6_insert36 disk;
 uint64_t transaction,handle,deadline;
 unsigned access,value;
 union {registry_key_record143 key;registry_value_record143 data;};
} staged_reg36;
_Static_assert(sizeof(staged_reg36)<=4096,"staged record page");
static staged_reg36*stages36[SPACES142];
static uint64_t reg_serial36;
static void discard_reg36(uint64_t tx){
 staged_reg36**link=&stages36[active_space142];
 while(*link){
  staged_reg36*p=*link;
  if(!tx||p->transaction==tx){
   *link=p->next;registry_free143((uintptr_t)p);
  }else link=&p->next;
 }
}
static void registry_abort_all36(void){discard_reg36(0);}
static unsigned publish_reg36(uint64_t tx){
 const v6_insert36*head=0;unsigned keys=0,values=0;
 char root[256];registry_root143(root);
 for(staged_reg36*p=stages36[active_space142];p;p=p->next){
  if(p->transaction!=tx)continue;
  if(!prefix8(p->disk.path,root))return 5;
  if(p->deadline&&m3_clock_ticks()*W8_CLOCK_QUANTUM_MS>=p->deadline)return 6704;
  if(p->value)values++;else keys++;
  p->disk.next=head;head=&p->disk;
 }
 if(!head)return 0;
 if(registry_count143(0)+keys>REGISTRY_PERSISTED_KEYS148||
    registry_count143(1)+values>REGISTRY_VALUES143)return 1450;
 unsigned e=registry_prepare143(root);if(e)return e;
 e=v6_insert_records36(m6_volume(),head);
 if(e)return e==V6_EXISTS?6800:e==V6_ACCESS||e==V6_RO?5:e==V6_FULL?112:e==V6_INVALID?13:1117;
 for(staged_reg36*p=stages36[active_space142];p;p=p->next)
  if(p->transaction==tx)registry_changed36(p->value?p->data.key:p->key.canonical,p->value?4:1);
 discard_reg36(tx);return 0;
}
static unsigned create_stage36(const w8_registry_request143*q){
 if(!registry_hkcu143(q->root)||registry_hklm147(q->root)||!q->data||!q->name||!q->result)return 87;
 if(q->flags||q->access&~0xf003fu)return 50;
 if(!user_access142(q->result,sizeof(w8_registry_result143),2))return 998;
 char display[768],canonical[768];
 unsigned e=registry_full_key143(q->root,q->name,q->access,1,display,canonical);
 if(e)return e;
 if(!canonical[0]||registry_profile_key1411(canonical))return 5;
 if(reg_serial36==UINT64_C(0xffffffffffff))return 8;
 staged_reg36*head=0,*target=0;
 for(unsigned i=0;;i++){
  if(display[i]&&display[i]!='\\')continue;
  char saved=display[i];display[i]=0;char path[256];
  e=registry_fold143(display,canonical,768);if(e)break;
  registry_directory143(canonical,path);
  staged_reg36*existing=stages36[active_space142];
  while(existing&&(existing->transaction!=q->data||!equal8(existing->disk.path,path)))existing=existing->next;
  if(existing||find8(path)){
   if(!saved){e=50;break;}
   if(existing){
    if(existing->value||!equal8(existing->key.canonical,canonical)){e=13;break;}
   }else{
    uint64_t tmp=registry_page143();if(!tmp){e=8;break;}
    e=registry_load_key143(canonical,path,(void*)(uintptr_t)tmp);registry_free143(tmp);
    if(e)break;
   }
  }else{
   staged_reg36*p=(void*)(uintptr_t)registry_page143();if(!p){e=8;break;}
   p->next=head;head=p;p->transaction=q->data;p->deadline=q->name_output;
   p->disk.data=&p->key;p->disk.bytes=sizeof(p->key);
   copy8(p->disk.path,path,256);p->key.magic=REGISTRY_KEY_MAGIC143;p->key.time=now8();
   copy8(p->key.user,registry_owner147(),256);
   copy8(p->key.canonical,canonical,768);copy8(p->key.display,display,768);
   if(!saved)target=p;
  }
  display[i]=saved;if(!saved)break;
 }
 if(!e&&target){
  target->access=q->access;target->handle=UINT64_C(0x5452000000000000)|++reg_serial36;
  w8_registry_result143 result={.handle=target->handle,.disposition=1};
  if(user8(q->result,&result,sizeof(result),1))e=998;
  else{
   while(head){staged_reg36*p=head;head=p->next;p->next=stages36[active_space142];stages36[active_space142]=p;}
   return 0;
  }
 }
 while(head){staged_reg36*p=head;head=p->next;registry_free143((uintptr_t)p);}
 return e?e:87;
}
static unsigned registry_transaction36(uint64_t op,const w8_registry_request143*q){
 if(op==17){if(!q->data)return 87;discard_reg36(q->data);return 0;}
 if(setup_scope_active1412()||!app_context_current1410(spaces142[active_space142]))return 5;
 if(op==15)return create_stage36(q);
 if(op==16)return q->data?publish_reg36(q->data):87;
 staged_reg36*key=stages36[active_space142];
 while(key&&key->handle!=q->root)key=key->next;
 if(!key)return 6;
 if(op==5){key->handle=0;return 0;}
 if(key->deadline&&m3_clock_ticks()*W8_CLOCK_QUANTUM_MS>=key->deadline)return 6704;
 if(op!=3&&op!=4)return 50;
 if(!(key->access&(op==3?2u:1u)))return 5;
 char display[256]={0},name[256],hash[33],path[256];
 unsigned e=q->name?path_user_string143(q->name,display,256):0;if(e)return e;
 e=registry_fold143(display,name,256);if(e)return e;
 registry_hash143(name,hash);hash[29]=0;copy8(path,key->disk.path,256);
 if(path_append143(path,".",256)||path_append143(path,hash,256))return 206;
 staged_reg36*p=stages36[active_space142];
 while(p&&(p->transaction!=key->transaction||!equal8(p->disk.path,path)))p=p->next;
 if(p&&(!p->value||!equal8(p->data.name,name)))return 13;
 if(op==4){
  if(!p)return 2;
  w8_registry_result143 result={.type=p->data.type,.bytes=p->data.bytes};
  if(!q->result||user8(q->result,&result,sizeof(result),1))return 998;
  if(!q->data)return 0;
  if(q->bytes<p->data.bytes)return 234;
  return p->data.bytes&&user8(q->data,p->data.data,p->data.bytes,1)?998:0;
 }
 if(q->bytes>2048)return 1450;
 staged_reg36*fresh=(void*)(uintptr_t)registry_page143();if(!fresh)return 8;
 if(q->bytes&&user8(q->data,fresh->data.data,q->bytes,0)){registry_free143((uintptr_t)fresh);return 998;}
 fresh->transaction=key->transaction;fresh->value=1;fresh->deadline=key->deadline;
 fresh->data.magic=REGISTRY_VALUE_MAGIC143;fresh->data.type=q->type;fresh->data.bytes=q->bytes;
 copy8(fresh->data.user,registry_owner147(),256);copy8(fresh->data.key,key->key.canonical,768);
 copy8(fresh->data.name,name,256);copy8(fresh->data.display,display,256);
 copy8(fresh->disk.path,path,256);fresh->disk.data=&fresh->data;
 fresh->disk.bytes=offsetof(registry_value_record143,data)+q->bytes;
 if(p){memcpy(&p->data,&fresh->data,sizeof(p->data));p->disk.bytes=fresh->disk.bytes;registry_free143((uintptr_t)fresh);}
 else{fresh->next=stages36[active_space142];stages36[active_space142]=fresh;}
 return 0;
}

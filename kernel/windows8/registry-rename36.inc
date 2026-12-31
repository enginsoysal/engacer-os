/* App-owned HKCU records. Match a complete component, not a byte prefix. */
typedef struct {
 char root[256],old[768],next[768],display[768];
 unsigned components,error;
} rename_key36;
static int in_tree36(const char*key,const char*root){
 unsigned n=length8(root);
 return length8(key)>=n&&!memcmp(key,root,n)&&(!key[n]||key[n]=='\\');
}
static unsigned rebase_key36(rename_key36*r,char*key,char*display){
 char updated[768];copy8(updated,r->next,768);
 if(path_append143(updated,key+length8(r->old),768))return 206;
 copy8(key,updated,768);
 if(display){
  unsigned depth=1,i=0;
  while(display[i]){
   if(display[i]=='\\'&&depth++==r->components)break;
   ++i;
  }
  copy8(updated,r->display,768);
  if(path_append143(updated,display+i,768))return 206;
  copy8(display,updated,768);
 }
 return 0;
}
static unsigned transform_key36(void*ctx,const v6_entry*entry,char*path,void*scratch){
 rename_key36*r=ctx;
 if(!prefix8(entry->path,r->root))return 0;
 const char*leaf=registry_leaf143(entry->path);
 unsigned key=registry_key_leaf143(leaf);
 if(!key&&!registry_value_leaf143(leaf))return 0;
 unsigned got=0;
 if(entry->size>4096||v6_verify(m6_volume(),entry->path)||
    v6_read(m6_volume(),entry->path,0,scratch,(unsigned)entry->size,&got)||got!=entry->size){
  r->error=13;return V6_INVALID;
 }
 registry_key_record143*k=scratch;registry_value_record143*v=scratch;
 if((key&&got!=sizeof(*k))||(!key&&(got<offsetof(registry_value_record143,data)||got>sizeof(*v)))){
  r->error=13;return V6_INVALID;
 }
 char*canonical=key?k->canonical:v->key;
 if(!terminated142(canonical,768)){r->error=13;return V6_INVALID;}
 if(!in_tree36(canonical,r->old))return 0;
 char directory[256];registry_directory143(canonical,directory);
 if(!registry_flat143(directory)){r->error=50;return V6_INVALID;}
 if(key)r->error=registry_key_entry143(entry,k);
 else{
  if(!terminated142(v->name,256)){r->error=13;return V6_INVALID;}
  char expected[256];registry_value_path143(directory,v->name,expected);
  if(!equal8(expected,entry->path)){r->error=13;return V6_INVALID;}
  r->error=registry_load_value143(expected,v);
 }
 if(r->error)return V6_INVALID;
 r->error=rebase_key36(r,canonical,key?k->display:0);
 if(r->error)return V6_INVALID;
 registry_directory143(canonical,path);
 if(!key){
  char hash[33];registry_hash143(v->name,hash);hash[29]=0;
  if(path_append143(path,".",256)||path_append143(path,hash,256)){
   r->error=206;return V6_INVALID;
  }
 }
 return 0;
}
static unsigned registry_rename36(const w8_registry_request143*request){
 if(registry_machine147||setup_scope_active1412())return 5;
 rename_key36 r={0};
 unsigned error=registry_full_key143(request->root,request->name,0x10006,0,r.display,r.old);
 if(error)return error;
 if(!r.old[0]||registry_profile_key1411(r.old))return 5;
 char name[768];
 if(!request->data)return 87;
 error=path_user_string143(request->data,name,sizeof(name));if(error)return error;
 if(!name[0])return 87;
 for(unsigned i=0;name[i];i++)if(name[i]=='\\')return 87;
 unsigned leaf=0;r.components=1;
 for(unsigned i=0;r.display[i];i++)if(r.display[i]=='\\'){leaf=i+1;r.components++;}
 r.display[leaf]=0;
 if(path_append143(r.display,name,768)||registry_fold143(r.display,r.next,768))return 206;
 if(registry_profile_key1411(r.next))return 5;
 registry_root143(r.root);
 char oldpath[256],newpath[256];
 registry_directory143(r.old,oldpath);registry_directory143(r.next,newpath);
 if(!find8(oldpath))return 2;
 if(!equal8(r.next,r.old)&&find8(newpath))return 183;
 if(!registry_flat143(oldpath))return 50;
 uint64_t scratch=registry_page143();if(!scratch)return 8;
 error=registry_load_key143(r.old,oldpath,(void*)(uintptr_t)scratch);
 if(!error){
  unsigned s=v6_rewrite_records36(m6_volume(),transform_key36,&r,(void*)(uintptr_t)scratch);
  error=r.error?r.error:s==V6_EXISTS?183:s==V6_ACCESS||s==V6_RO?5:s==V6_FULL?112:s==V6_INVALID?13:s==V6_NOTFOUND?2:s?1117:0;
 }
 registry_free143(scratch);if(error)return error;
 registry_changed36(r.old,1);
 for(unsigned i=0;i<REGISTRY_KEYS143;i++){
  registry_object143*o=registry_objects143[i];
  if(!registry_object_owned143(o)||o->deleted||!prefix8(o->directory,r.root)||
     !in_tree36(o->record.canonical,r.old))continue;
  /* The exact records have passed the same transformation during preflight. */
  rebase_key36(&r,o->record.canonical,o->record.display);
  registry_directory143(o->record.canonical,o->directory);
 }
 registry_changed36(r.next,1);return 0;
}

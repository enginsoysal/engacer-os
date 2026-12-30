// One outstanding registration per open key. Both the key generation
// and the event capability are checked before dispatch.
typedef struct {
 uint64_t event,thread;
 unsigned generation,filter,tree;
} registry_watch_entry36;
static registry_watch_entry36 registry_watches36[SPACES142][32];

static void registry_signal36(unsigned space,unsigned slot){
 registry_watch_entry36 *watch=&registry_watches36[space][slot];
 uint64_t event=watch->event;
 if(!event)return;
 watch->event=0;
 if(!spaces142[space])return;
 registry_cap143 *cap=spaces142[space]->registry_handles+slot;
 if(!cap->live||watch->generation!=cap->generation)return;
 unsigned caller=active_space142;
 active_space142=space;
 operate_sync142(event,1,0,0);
 active_space142=caller;
}
static void registry_thread_exit36(unsigned index){
 uint64_t thread=thread_token142(index);
 for(unsigned i=0;i<32;i++){
  registry_watch_entry36 *w=&registry_watches36[active_space142][i];
  if(w->event&&w->thread==thread)registry_signal36(active_space142,i);
 }
}
static int64_t registry_watch36(unsigned slot,registry_cap143 *cap,const w8_registry_request143 *r){
 if(!(cap->access&16))return -5;
 if(r->index>1||!(r->bytes&15)||(r->bytes&~0x1000000fu))return -87;
 if(r->bytes&10)return -50;
 registry_watch_entry36 *w=&registry_watches36[active_space142][slot];
 if(w->event&&w->generation==cap->generation&&sync_slot142(w->event)>=0)return -170;
 int64_t result=operate_sync142(r->data,2,0,0);
 if(result<0)return result;
 *w=(registry_watch_entry36){r->data,(r->bytes&0x10000000u)?0:thread_token142(current142),
                             cap->generation,r->bytes&15,r->index};
 return 0;
}
static void registry_changed36(const char *canonical,unsigned filter){
 for(unsigned p=0;p<SPACES142;p++)if(spaces142[p])for(unsigned i=0;i<32;i++){
  registry_watch_entry36 *w=&registry_watches36[p][i];
  if(!w->event)continue;
  registry_cap143 *cap=spaces142[p]->registry_handles+i;
  if(!cap->live||cap->generation!=w->generation)continue;
  registry_object143 *o=registry_objects143[cap->object];
  if(!o||o->deleted||!equal8(o->app_owner,W8_NAMED_OWNER)||
     !equal8(o->record.user,registry_owner147()))continue;
  const char *name=o->record.canonical;
  char directory[256];registry_directory143(name,directory);
  if(!equal8(directory,o->directory))continue;
  if(equal8(name,canonical)){
   if(!filter||(filter==4&&(w->filter&4)))registry_signal36(p,i);
   continue;
  }
  if(!(w->filter&(filter?filter:1)))continue;
  unsigned n=length8(name);
  if(n&&(length8(canonical)<=n||memcmp(canonical,name,n)||canonical[n]!='\\'))continue;
  const char *suffix=canonical+n+(n!=0);
  if(!w->tree){
   if(filter==4)continue;
   while(*suffix&&*suffix!='\\')++suffix;
   if(*suffix)continue;
  }
  registry_signal36(p,i);
 }
}

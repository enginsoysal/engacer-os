/* One foreground review. The parser can offer data, never grant permission.
 * Until a desktop click, only a volatile snapshot exists. */
#define STAGE_DIR18 "/Data/Windows/InstallerStage"
typedef struct stage_page18 {
 struct stage_page18 *next;
 uint8_t data[4088];
} stage_page18;
static struct {
 unsigned job,bytes,received,ready;
 uint64_t generation;
 char source[256],user[256],root[256],file[256];
 uint8_t package[32],payload[32];
 stage_page18 *first,*last;
 engine_sha256_context hash;
} stage18;
static void release_pages18(void){
 while(stage18.first){
  stage_page18 *p=stage18.first;
  stage18.first=p->next;
  memset(p,0,4096);
  page_free((uintptr_t)p);
 }
 stage18.last=0;
}
unsigned w8_drop18(unsigned job){
 if(job&&job!=stage18.job)return V6_INVALID;
 release_pages18();
 if(stage18.file[0]&&find8(stage18.file)&&v6_remove(m6_volume(),stage18.file)){
  serial_text("MSI stage cleanup failed 1117\n");
  return V6_IO;
 }
 memset(&stage18,0,sizeof(stage18));
 return 0;
}
void w8_recover18(void){
 /* This directory belongs exclusively to the broker. Never resume a grant. */
 if(v6_remove_trees1412(m6_volume(),(const char*[]){STAGE_DIR18},1)&&find8(STAGE_DIR18))
  serial_text("MSI stage recovery failed 1117\n");
}
static int offer18(uint64_t request,uint64_t data,uint64_t bytes){
 if(active_space142||input8.command!=W8_PREVIEW||!input8.process_id||
    !prefix8(input8.source,input8.user_root)||stage18.file[0])return -5;
 if(request){
  w8_offer18 o;
  if(stage18.job||data||bytes||user8(request,&o,sizeof(o),0)||!o.bytes||
     o.code[38]||!win_product_make147(stage18.root,256,o.code)||
     find8(stage18.root)||app_generation1410(stage18.root,0,&stage18.generation))return -5;
  stage18.job=input8.process_id;
  copy8(stage18.source,input8.source,256);
  copy8(stage18.user,input8.user_root,256);
  memcpy(stage18.package,o.package,32);
  stage18.bytes=o.bytes;
  engine_sha256_init(&stage18.hash);
  return 0;
 }
 if(stage18.job!=input8.process_id||stage18.ready||!bytes||
    bytes>4088||bytes>stage18.bytes-stage18.received||
    (bytes<4088&&bytes!=stage18.bytes-stage18.received))return -5;
 stage_page18 *p=(void*)(uintptr_t)page_alloc();
 if(!p){w8_drop18(stage18.job);return -8;}
 p->next=0;
 if(stage18.last)stage18.last->next=p;else stage18.first=p;
 stage18.last=p;
 if(user8(data,p->data,(unsigned)bytes,0)||!engine_sha256_update(&stage18.hash,p->data,bytes)){
  w8_drop18(stage18.job);return -5;
 }
 stage18.received+=(unsigned)bytes;
 if(stage18.received==stage18.bytes)stage18.ready=engine_sha256_final(&stage18.hash,stage18.payload);
 return 0;
}
unsigned w8_stage_state18(unsigned job,const char *path){
 if(!job||job!=stage18.job||!equal8(path,stage18.source))return 0;
 return stage18.file[0]?2:stage18.ready&&root_info142->job_id147==job&&!w8_pending();
}
typedef struct {stage_page18 *page;uint64_t at;} cursor18;
static unsigned copy_stage18(void *ctx,uint64_t off,void *out,unsigned n){
 cursor18 *c=ctx;
 if(off!=c->at||off+n>stage18.bytes)return 1;
 while(n){
  if(!c->page)return 1;
  unsigned pos=c->at%4088,take=4088-pos;
  if(take>n)take=n;
  memcpy(out,c->page->data+pos,take);
  out=(uint8_t*)out+take;n-=take;c->at+=take;
  if(pos+take==4088)c->page=c->page->next;
 }
 return 0;
}
/* Desktop only. No grant, launch or impersonation syscall is exported. */
unsigned w8_stage18(unsigned job,const char *path,const char *user){
 if(w8_stage_state18(job,path)!=1||!equal8(stage18.user,user))return V6_INVALID;
 stage18.ready=0;
 const v6_entry *e=find8(path);
 uint64_t gen;
 uint8_t hash[32];
 if(!e||e->kind!=1||hash_file8(path,e->size,hash)||memcmp(hash,stage18.package,32)||
    find8(stage18.root)||app_generation1410(stage18.root,0,&gen)||gen!=stage18.generation){
  w8_drop18(job);return V6_INVALID;
 }
 if(protected_prepare143(STAGE_DIR18)||app_generation1410(stage18.root,1,&gen)){
  w8_drop18(job);return V6_IO;
 }
 char name[256]=STAGE_DIR18 "/",digits[24];
 unsigned k=sizeof(digits)-1;
 digits[k]=0;
 do{digits[--k]=(char)('0'+gen%10);gen/=10;}while(gen);
 path_append143(name,stage18.root+sizeof(WIN_PRODUCT_BASE147)-1,256);
 path_append143(name,"-",256);
 path_append143(name,digits+k,256);
 path_append143(name,".tmp",256);
 if(find8(name)){w8_drop18(job);return V6_EXISTS;}
 copy8(stage18.file,name,256);
 cursor18 cursor={stage18.first,0};
 unsigned status=v6_put(m6_volume(),name,stage18.bytes,copy_stage18,&cursor);
 release_pages18();
 if(status||cursor.at!=stage18.bytes||hash_file8(name,stage18.bytes,hash)||memcmp(hash,stage18.payload,32)){
  serial_text("MSI stage write or verification failed 1117\n");
  w8_drop18(job);return V6_IO;
 }
 return 0;
}

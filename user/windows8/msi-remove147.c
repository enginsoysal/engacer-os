/* Replayable ownership undo. Changed files survive outside the product root. */
#include "msi-remove147.h"
#include "msi-registry147.h"
#include "msi-condition147.h"
#include "msi-actions147.h"
static unsigned remove_path147(char out[256],const char*base,const char*tail){unsigned n=len8(base),m=len8(tail);if(n+m>=256)return 206;memcpy(out,base,n);memcpy(out+n,tail,m+1);return 0;}
static void hex_remove147(char*out,const uint8_t*bytes,unsigned n){const char*hex="0123456789abcdef";for(unsigned i=0;i<n;++i){out[i*2]=hex[bytes[i]>>4];out[i*2+1]=hex[bytes[i]&15];}out[n*2]=0;}
static void decimal_remove147(char out[24],uint64_t n){char reverse[24];unsigned count=0,at=0;do{reverse[count++]=(char)('0'+n%10);n/=10;}while(n);while(count)out[at++]=reverse[--count];out[at]=0;}
static unsigned preserve_remove147(const msia_plan147*p,const char*source,unsigned*kept){
 w8_file_info info;if(stat8(source,&info))return 0;if(info.kind!=1)return 87;uint64_t source_bytes=info.size;uint8_t sha[32],path_sha[32];unsigned status=msif_hash147(source,info.size,sha);if(status)return status;engine_sha256(source,len8(source),path_sha);
 char directory[256],target[256],buddy[256],leaf[64],full_sha[65],size[24];status=remove_path147(directory,job8->user_root,"/Documents/Recovered applications/");if(status)return status;char owner[39];if(win_component_owner1412(p->product_root,owner,0)){
  if(len8(directory)+len8(owner)+1+len8(p->code)>=sizeof(directory))return 206;
  append8(directory,owner,sizeof(directory));append8(directory,"/",sizeof(directory));
 }
 if(len8(directory)+len8(p->code)>=256)return 206;append8(directory,p->code,256);status=msif_directory147(directory);if(status)return status;
 hex_remove147(leaf,path_sha,8);leaf[16]='-';hex_remove147(leaf+17,sha,12);leaf[41]='-';const char*name=source;for(unsigned i=0;source[i];++i)if(source[i]=='/')name=source+i+1;unsigned safe=name[0]!=0;for(unsigned i=0;name[i];++i){unsigned c=(uint8_t)name[i];if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='.'||c=='_'||c=='-'))safe=0;}copy8(leaf+42,safe?name:"saved-file.dat",17);unsigned length=len8(leaf);if(leaf[length-1]=='.')leaf[length-1]='_';
 status=remove_path147(target,directory,"/");if(status||len8(target)+len8(leaf)>=256)return 206;append8(target,leaf,256);status=remove_path147(buddy,target,".txt");if(status)return status;
 hex_remove147(full_sha,sha,32);decimal_remove147(size,info.size);char description[1024];copy8(description,"Preserved application file\nProduct: ",sizeof(description));append8(description,p->code,sizeof(description));append8(description,"\nOriginal path: ",sizeof(description));append8(description,source,sizeof(description));append8(description,"\nBytes: ",sizeof(description));append8(description,size,sizeof(description));append8(description,"\nSHA-256: ",sizeof(description));append8(description,full_sha,sizeof(description));append8(description,"\n",sizeof(description));unsigned bytes=len8(description);
 if(!stat8(buddy,&info)){void*existing=0;unsigned n=load8(buddy,&existing,sizeof(description));unsigned equal=n==bytes&&!memcmp(existing,description,bytes);if(existing)free8(existing);if(!equal)return 183;}
 else{int handle=open8(buddy,2);if(handle<0)return 5;if(write8(handle,description,bytes)!=(int)bytes){(void)sys8(W8_SYS_CLOSE,(unsigned)handle,1,0,0,0);return 29;}if(close8(handle))return 1117;void*check=0;unsigned n=load8(buddy,&check,sizeof(description));unsigned equal=n==bytes&&!memcmp(check,description,bytes);if(check)free8(check);if(!equal)return 1117;}
 if(!stat8(target,&info)){uint8_t existing[32];status=msif_hash147(target,info.size,existing);if(status||info.size!=source_bytes||memcmp(existing,sha,32))return status?status:183;if(remove8(source))return 1117;}
 else{int64_t result=(int64_t)sys8(W8_SYS_MOVE,(uint64_t)(uintptr_t)source,(uint64_t)(uintptr_t)target,0,0,0);if(result<0)return 1117;uint8_t actual[32];if(stat8(target,&info))return 1117;status=msif_hash147(target,info.size,actual);if(status||info.size!=source_bytes||memcmp(actual,sha,32))return status?status:23;}
 ++*kept;return 0;
}
static unsigned owned_remove147(const msia_plan147*p,const win_tx_file147*f,unsigned link,unsigned*kept){
 const char*base=!link||f->flags==WIN_TX_LINK_PRIVATE1412?p->product_root:f->flags==WIN_TX_LINK_COMMON147?"/Data/Windows/Common/Programs":job8->user_root;char path[256],tail[257];tail[0]='/';copy8(tail+1,f->path,256);unsigned status=remove_path147(path,base,tail);if(status)return status;w8_file_info info;if(stat8(path,&info))return 0;if(info.kind!=1)return 183;
 uint8_t sha[32];if(info.size==f->bytes){status=msif_hash147(path,info.size,sha);if(status)return status;if(!memcmp(sha,f->sha,32))return remove8(path)?1117:0;}
 return preserve_remove147(p,path,kept);
}
static unsigned generated_before_body147(const msia_plan147*p,const msij147*j,unsigned*kept){
 for(unsigned at=1024;at<j->bytes;){const win_tx_record147*r=(const void*)(j->data+at);if(r->type==WIN_TX_FILE147){const win_tx_file147*f=(const void*)(r+1);if(f->flags==WIN_TX_GENERATED147){
   if(!equal8(f->path,"nativeLang.xml"))return 50;uint64_t cursor=0;for(;;){w8_file_info info;int64_t next=(int64_t)sys8(W8_SYS_ENUM,(uint64_t)(uintptr_t)p->product_root,(uint64_t)(uintptr_t)&info,cursor,0,0);if(next<0)return 5;if(!next)break;if((uint64_t)next<=cursor)return 13;cursor=(uint64_t)next;if(case8(info.name,f->path))continue;if(info.kind!=1)return 183;
    char path[256],tail[257];tail[0]='/';copy8(tail+1,info.name,256);unsigned status=remove_path147(path,p->product_root,tail);if(status)return status;unsigned same=0;if(equal8(info.name,f->path)&&info.size==f->bytes){uint8_t sha[32];status=msif_hash147(path,info.size,sha);if(status)return status;same=!memcmp(sha,f->sha,32);}if(!same){status=preserve_remove147(p,path,kept);if(status)return status;}
   }
  }}at+=r->bytes;
 }return 0;
}
static const win_tx_file147*record_file_remove147(const msij147*j,const char*relative){for(unsigned at=1024;at<j->bytes;){const win_tx_record147*r=(const void*)(j->data+at);if(r->type==WIN_TX_FILE147){const win_tx_file147*f=(const void*)(r+1);if(win_tx_equal147(f->path,relative))return f;}at+=r->bytes;}return 0;}
unsigned msir_is_appx1412(const msij147*j){
 const win_tx_file147*file=record_file_remove147(j,WIN_TX_MSIX_CACHE1412);
 return file&&file->flags==WIN_TX_APPX_CACHE1412;
}
static const win_tx_file147*stage_remove147(const msia_plan147*p,const msij147*j,const char*relative){
 const char*prefix=".EngacerMSI/stage/";unsigned n=len8(prefix);
 if(msir_is_appx1412(j)){
  if(len8(relative)<=n||memcmp(relative,prefix,n))return 0;
  const win_tx_file147 *file=record_file_remove147(j,relative+n);
  return file&&file->flags==WIN_TX_PAYLOAD147?file:0;
 }
 unsigned length=len8(relative);
 if(length<n+4||length>n+6||memcmp(relative,prefix,n))return 0;
 const char*name=relative+n;
 if(name[0]!='f'&&(name[0]!='s'||length!=n+4))return 0;
 if(length>n+4&&name[1]=='0')return 0;
 unsigned index=0;
 for(unsigned i=1;i<length-n;++i){
  if(name[i]<'0'||name[i]>'9')return 0;
  index=index*10+name[i]-'0';
 }
 if(name[0]=='f'){if(index>=p->file_count||!p->files[index].selected)return 0;char path[256];if(msia_file_path147(p,index,path))return 0;return record_file_remove147(j,path+len8(p->product_root)+1);}
 for(unsigned at=1024;at<j->bytes;){const win_tx_record147*r=(const void*)(j->data+at);if(r->type==WIN_TX_LINK147){if(!index)return(const void*)(r+1);--index;}at+=r->bytes;}return 0;
}
static unsigned tree_remove147(const msia_plan147*p,const msij147*j,const char*directory,unsigned depth,unsigned*kept){
 if(depth>32)return 206;uint64_t cursor=0;unsigned root=len8(p->product_root);for(;;){w8_file_info entry;int64_t next=(int64_t)sys8(W8_SYS_ENUM,(uint64_t)(uintptr_t)directory,(uint64_t)(uintptr_t)&entry,cursor,0,0);if(next<0)return 5;if(!next)return 0;if((uint64_t)next<=cursor)return 13;cursor=(uint64_t)next;char tail[257],path[256];tail[0]='/';copy8(tail+1,entry.name,256);unsigned status=remove_path147(path,directory,tail);if(status)return status;const char*relative=path+root+1;
  if(entry.kind==2){status=tree_remove147(p,j,path,depth+1,kept);if(status)return status;if(!equal8(relative,".EngacerMSI")&&remove8(path))return 1117;}
  else if(entry.kind==1){if(equal8(relative,".EngacerMSI/stage/action.dll")||equal8(relative,".EngacerMSI/stage/action.exe")){status=msica_clean147(p,path);if(status==2)status=preserve_remove147(p,path,kept);if(status)return status;continue;}if(equal8(relative,".EngacerMSI/transaction.bin")||equal8(relative,msir_is_appx1412(j)?WIN_TX_MSIX_CACHE1412:".EngacerMSI/source.msi"))continue;const win_tx_file147*f=stage_remove147(p,j,relative);if(f&&entry.size==f->bytes){uint8_t sha[32];status=msif_hash147(path,entry.size,sha);if(status)return status;if(!memcmp(sha,f->sha,32)){if(remove8(path))return 1117;continue;}}status=preserve_remove147(p,path,kept);if(status)return status;}
  else return 50;
 }
}
static unsigned link_parents_remove147(const msij147*j){
 for(unsigned at=1024;at<j->bytes;){const win_tx_record147*r=(const void*)(j->data+at);if(r->type==WIN_TX_LINK147){const win_tx_file147*f=(const void*)(r+1);if(f->flags==WIN_TX_LINK_PRIVATE1412){at+=r->bytes;continue;}char floor[256],path[256],tail[257];copy8(floor,f->flags?"/Data/Windows/Common/Programs":job8->user_root,256);if(!f->flags){if(len8(floor)+sizeof("/AppData/Roaming/Microsoft/Windows/Start Menu/Programs")>256)return 206;append8(floor,"/AppData/Roaming/Microsoft/Windows/Start Menu/Programs",256);}const char*base=f->flags?floor:job8->user_root;tail[0]='/';copy8(tail+1,f->path,256);unsigned status=remove_path147(path,base,tail);if(status)return status;unsigned boundary=len8(floor);if(len8(path)<=boundary||memcmp(path,floor,boundary)||path[boundary]!='/')return 87;
  for(;;){unsigned n=len8(path);while(n&&path[n-1]!='/')--n;if(!n)break;path[n-1]=0;if(len8(path)<=len8(floor))break;w8_file_info child;int64_t next=(int64_t)sys8(W8_SYS_ENUM,(uint64_t)(uintptr_t)path,(uint64_t)(uintptr_t)&child,0,0,0);if(next<0)return 5;if(next)break;w8_file_info info;if(!stat8(path,&info)&&remove8(path))return 1117;}
 }at+=r->bytes;}return 0;
}
static unsigned property_flag_remove147(const msij147*j,const char*requested){for(unsigned at=1024;at<j->bytes;){const win_tx_record147*r=(const void*)(j->data+at);if(r->type==WIN_TX_PROPERTY147){const win_tx_property147*q=(const void*)(r+1);const char*name=(const void*)(q+1);if(equal8(name,requested))return equal8(name+q->name_bytes,"1")?1:2;}at+=r->bytes;}return 0;}
static unsigned flag_remove147(const msij147*j){return property_flag_remove147(j,"_EngacerRemove147");}
static unsigned append_flag_remove147(msij147*j,const char*name){unsigned prior=property_flag_remove147(j,name);if(prior)return prior==1?0:13;struct {win_tx_property147 header;char data[80];}record={0};unsigned n=len8(name)+1;if(n>73)return 87;record.header.name_bytes=n;record.header.value_bytes=2;memcpy(record.data,name,n);memcpy(record.data+n,"1",2);return msij_append147(j,WIN_TX_PROPERTY147,&record,8+n+2);}
static unsigned finish_remove_root1412(const char *root,unsigned *kept){
 if(!kept||(job8->command!=W8_REMOVE&&job8->command!=W8_INSTALL))return 87;char done[256];if(!win_product_completion147(done,sizeof(done),root))return 87;w8_file_info info;if(stat8(done,&info))return 2;
 msij147*j=msij_read147(done,root,job8->user_root);if(!j)return 13;if(property_flag_remove147(j,"_EngacerRemoveDone147")!=1){msij_close147(j);return 13;}
 const win_tx_header147*h=(const void*)j->data;msia_plan147*p=calloc8(1,sizeof(*p));if(!p){msij_close147(j);return 8;}copy8(p->product_root,root,256);copy8(p->code,h->code,40);
 if(equal8(root,job8->product_root)){copy8(job8->product,h->product,sizeof(job8->product));copy8(job8->version,h->version,sizeof(job8->version));copy8(job8->publisher,h->publisher,sizeof(job8->publisher));copy8(job8->code,h->code,sizeof(job8->code));memcpy(job8->source_sha147,h->source_sha,32);}
 unsigned extra=0,status=0;if(!stat8(p->product_root,&info)){
  if(info.kind!=2)status=183;else status=tree_remove147(p,j,p->product_root,0,&extra);
  unsigned appx=msir_is_appx1412(j);
  const char *relative=appx?WIN_TX_MSIX_CACHE1412:".EngacerMSI/source.msi";
  const char *tail=appx?"/" WIN_TX_MSIX_CACHE1412:"/.EngacerMSI/source.msi";
  char cache[256],pending[256],private_dir[256];if(!status)status=remove_path147(cache,p->product_root,tail);if(!status)status=remove_path147(pending,p->product_root,"/.EngacerMSI/transaction.bin");if(!status)status=remove_path147(private_dir,p->product_root,"/.EngacerMSI");
  if(!status&&!stat8(cache,&info)){const win_tx_file147*f=record_file_remove147(j,relative);uint8_t sha[32];unsigned match=0;if(f&&f->flags==(appx?WIN_TX_APPX_CACHE1412:WIN_TX_CACHE147)&&info.kind==1&&info.size==f->bytes){status=msif_hash147(cache,info.size,sha);if(!status)match=!memcmp(sha,f->sha,32);}if(!status)status=match?(remove8(cache)?1117:0):preserve_remove147(p,cache,&extra);}
  if(!status&&!stat8(pending,&info)){msij147*old=msij_read147(pending,p->product_root,job8->user_root);unsigned match=old&&win_tx_bound147((const void*)old->data,p->product_root,job8->user_root,h->source_sha);msij_close147(old);status=match?(remove8(pending)?1117:0):preserve_remove147(p,pending,&extra);}
  if(!status&&!stat8(private_dir,&info)&&remove8(private_dir))status=1117;
  if(!status&&remove8(p->product_root))status=1117;
 }
 if(!status&&remove8(done))status=1117;if(!status)*kept+=extra;free8(p);msij_close147(j);return status;
}
unsigned msir_finish147(unsigned*kept){return finish_remove_root1412(job8->product_root,kept);}
static unsigned completion_remove147(const msia_plan147*p,msij147*j){
 char done[256],parent[256];unsigned status=0;if(!win_product_completion147(done,sizeof(done),p->product_root))return 87;copy8(parent,done,256);unsigned n=len8(parent);while(n&&parent[n-1]!='/')--n;if(!n)return 87;parent[n-1]=0;char owner[39];if(!win_component_owner1412(p->product_root,owner,0))status=msif_directory147(parent);if(status)return status;status=append_flag_remove147(j,"_EngacerRemoveDone147");if(!status)status=msij_write147(j,done);if(status)return status;
 return 0;
}
static unsigned execute_remove147(msia_plan147*p,msij147*j,unsigned*kept,msica147**actions){
 if(!p||!p->costed||!j||!kept||job8->command!=W8_REMOVE||!equal8(p->product_root,job8->product_root)||!win_tx_validate147(j->data,j->bytes)||!win_tx_bound147((const void*)j->data,p->product_root,job8->user_root,p->source_sha256))return 87;*kept=0;unsigned completed=msir_finish147(kept);if(completed!=2)return completed;if(property_flag_remove147(j,"_EngacerRemoveDone147"))return 13;
 char pending[256],product[256],cache[256];unsigned status=remove_path147(pending,p->product_root,"/.EngacerMSI/transaction.bin");if(!status)status=remove_path147(product,p->product_root,"/product.bin");if(!status)status=remove_path147(cache,p->product_root,"/.EngacerMSI/source.msi");if(status)return status;w8_file_info info;unsigned has_pending=!stat8(pending,&info),installed=!stat8(product,&info)||flag_remove147(j)==1;if(flag_remove147(j)==2)return 13;
 if(has_pending&&!stat8(product,&info)){msij147*registered=msij_read147(product,p->product_root,job8->user_root);if(!registered)return 13;const win_tx_header147*header=(const void*)registered->data;unsigned valid=win_tx_bound147(header,p->product_root,job8->user_root,p->source_sha256)&&equal8(header->alias,p->program_alias);msij_close147(registered);if(!valid)return 13;}
 uint8_t source_sha[32];if(stat8(cache,&info)||info.kind!=1)return 2;status=msif_hash147(cache,info.size,source_sha);if(status||memcmp(source_sha,p->source_sha256,32))return status?status:23;
 if(installed)status=msip_set147(&p->properties,"Installed","1");if(!status)status=msip_set147(&p->properties,"REMOVE","ALL");if(status)return status;
 if(p->service_actions){
  status=msireg_services147(p,0);
  if(!status)status=msireg_control147(p,0);
  if(status)return status;
 }
 unsigned file_action=0,link_action=0,registry_actions=0;for(unsigned i=0;i<p->action_count;++i){msia_action147*a=p->actions+i;int condition=msia_condition147(p,a->condition);if(condition==MSIC_ERROR147)return 87;if(installed&&a->kind==MSIA_PROPERTY147){status=msia_property_action147(p,i);if(status)return status;}else if(installed&&a->kind&&!msia_dll_type147(a->kind)&&condition!=MSIC_FALSE147)return 50;if(condition==MSIC_FALSE147)continue;if(equal8(a->name,"RemoveFiles"))file_action=1;if(equal8(a->name,"RemoveShortcuts"))link_action=1;if(equal8(a->name,"DeleteServices"))registry_actions|=MSIREG_SERVICE147;if(equal8(a->name,"RemoveRegistryValues"))registry_actions|=MSIREG_VALUES1412;if(equal8(a->name,"RemoveEnvironmentStrings"))registry_actions|=MSIREG_ENVIRONMENT1412;}
 const win_tx_header147*h=(const void*)j->data;unsigned required_effects=msireg_effects1412(j);if(!file_action||(h->links&&!link_action)||(required_effects&~registry_actions))return 50;
 if(installed){status=msica_prepare147(p,actions);if(status)return status;}
 if(!has_pending){if(installed&&!flag_remove147(j)){status=append_flag_remove147(j,"_EngacerRemove147");if(status)return status;}status=msij_write147(j,pending);if(status)return status;}
 if(!stat8(product,&info)&&remove8(product))return 1117;
 progress8(20,"Removing files and settings recorded for this app.");
 unsigned files_done=0,links_done=0,registry_done=0;for(unsigned i=0;i<p->action_count&&!status;++i){msia_action147*a=p->actions+i;int condition=msia_condition147(p,a->condition);if(condition==MSIC_FALSE147)continue;
  if(installed&&msia_dll_type147(a->kind)){
   status=generated_before_body147(p,j,kept);
   if(!status){msia_custom_result147 result;status=msica_run147(*actions,p,i,&result);}
  }
  else if(equal8(a->name,"DeleteServices")&&(required_effects&MSIREG_SERVICE147)){
   status=msireg_undo_effects1412(j,MSIREG_SERVICE147,0);
   if(!status)registry_done|=MSIREG_SERVICE147;
  }
  else if(equal8(a->name,"RemoveRegistryValues")||equal8(a->name,"RemoveEnvironmentStrings")){
   unsigned effect=equal8(a->name,"RemoveRegistryValues")?MSIREG_VALUES1412:MSIREG_ENVIRONMENT1412;
   if(required_effects&(MSIREG_ENVIRONMENT1412|MSIREG_SERVICE147)){
    if(required_effects&effect)status=msireg_undo_effects1412(j,effect,0);
   }else if(effect==MSIREG_VALUES1412)status=msireg_undo147(j);
   if(!status)registry_done|=effect;
  }
  else if(equal8(a->name,"RemoveShortcuts")||equal8(a->name,"RemoveFiles")){unsigned link=equal8(a->name,"RemoveShortcuts");for(unsigned at=1024;at<j->bytes&&!status;){const win_tx_record147*r=(const void*)(j->data+at);if(r->type==(link?WIN_TX_LINK147:WIN_TX_FILE147)){const win_tx_file147*f=(const void*)(r+1);if(link||(f->flags!=WIN_TX_CACHE147&&f->flags!=WIN_TX_DIRECTORY1412))status=owned_remove147(p,f,link,kept);}at+=r->bytes;}if(link)links_done=!status;else files_done=!status;}
  sys8(W8_SYS_YIELD,0,0,0,0,0);
 }
 h=(const void*)j->data;if(status)return status;if(!files_done||(h->links&&!links_done)||(required_effects&~registry_done))return 50;
 if(required_effects&(MSIREG_ENVIRONMENT1412|MSIREG_SERVICE147)){status=msireg_undo_effects1412(j,0,1);if(status)return status;}
 status=link_parents_remove147(j);if(status)return status;status=tree_remove147(p,j,p->product_root,0,kept);if(status)return status;
 if(stat8(cache,&info)||info.kind!=1)return 2;status=msif_hash147(cache,info.size,source_sha);if(status||memcmp(source_sha,p->source_sha256,32))return status?status:23;
 /* The last action has consumed its database streams. Release the read
  * handle before final cleanup deletes the verified source cache. */
 if(p->removal_source_handle&&*p->removal_source_handle>=0){
  if(close8(*p->removal_source_handle))return 1117;
  *p->removal_source_handle=-1;
 }
 status=completion_remove147(p,j);if(status)return status;
 return msir_finish147(kept);
}

unsigned msir_remove147(msia_plan147*p,msij147*j,unsigned*kept){msica147*actions=0;unsigned status=execute_remove147(p,j,kept,&actions);msica_close147(actions);return status;}

static unsigned validate_appx_removal1412(const char *root,const msij147 *j){
 if(!j||!win_tx_validate147(j->data,j->bytes)||
    !msir_is_appx1412(j))return 87;
 const win_tx_header147*h=(const void*)j->data;
 if(h->links||h->registry||h->keys||
    !win_tx_bound147(h,root,job8->user_root,0))return 13;
 for(unsigned at=sizeof(*h);at<j->bytes;){
  const win_tx_record147*r=(const void*)(j->data+at);
  const win_tx_file147*f=(const void*)(r+1);
  if(r->type==WIN_TX_FILE147&&f->flags!=WIN_TX_APPX_CACHE1412&&
     (f->flags!=WIN_TX_PAYLOAD147||memcmp(f->path,"Package/",sizeof("Package/")-1)))return 13;
  at+=r->bytes;
 }
 return 0;
}

static unsigned remove_appx_root1412(const char *root,msij147 *journal,unsigned cascade,unsigned *kept);

static unsigned remove_appx_dependencies1412(const char *owner,unsigned apply,unsigned *kept){
 char directory[256];
 unsigned status=remove_path147(directory,owner,"/Dependencies");
 if(status)return status;
 int64_t cursor=0;
 w8_file_info info;
 while((cursor=(int64_t)sys8(W8_SYS_ENUM,(uintptr_t)directory,(uintptr_t)&info,cursor,0,0))>0){
  char code[39],root[256],record[256];
  unsigned length=len8(info.name);
  if(length!=38&&(length!=43||!equal8(info.name+38,".done")))continue;
  memcpy(code,info.name,38);code[38]=0;
  if(!win_product_guid147(code,1))continue;
  if(!win_component_make1412(root,sizeof(root),owner+sizeof(WIN_PRODUCT_BASE147)-1,code)||
     !win_product_completion147(record,sizeof(record),root))return 13;
  unsigned completion=!stat8(record,&info);
  if(!completion){
   if(length==43)continue; /* Already consumed when visiting the component directory. */
   status=remove_path147(record,root,"/.EngacerMSI/transaction.bin");
   if(!status&&stat8(record,&info))status=remove_path147(record,root,"/product.bin");
   if(status)return status;
  }
  msij147 *journal=msij_read147(record,root,job8->user_root);
  status=validate_appx_removal1412(root,journal);
  if(!status&&completion&&property_flag_remove147(journal,"_EngacerRemoveDone147")!=1)status=13;
  if(!status&&apply)status=completion?finish_remove_root1412(root,kept):remove_appx_root1412(root,journal,0,kept);
  msij_close147(journal);
  if(status)return status;
  if(apply)progress8(30,"Removed a private framework from this MSIX app.");
 }
 return cursor<0?5:0;
}

static unsigned remove_appx_root1412(const char *root,msij147*j,unsigned cascade,unsigned*kept){
 unsigned status=validate_appx_removal1412(root,j);
 if(status)return status;
 if(cascade){status=remove_appx_dependencies1412(root,0,kept);if(status)return status;}
 const win_tx_header147*h=(const void*)j->data;
 char pending[256],product[256];
 status=remove_path147(pending,root,"/.EngacerMSI/transaction.bin");
 if(!status)status=remove_path147(product,root,"/product.bin");
 if(status)return status;
 msia_plan147*p=calloc8(1,sizeof(*p));
 if(!p)return 8;
 copy8(p->product_root,root,sizeof(p->product_root));
 copy8(p->code,h->code,sizeof(p->code));
 w8_file_info info;
 if(stat8(pending,&info))status=msij_write147(j,pending);
 if(!status&&!stat8(product,&info)&&remove8(product))status=1117;
 if(!status&&cascade)status=remove_appx_dependencies1412(root,1,kept);
 if(!status){
  progress8(20,"Removing files recorded for this MSIX app.");
  for(unsigned at=sizeof(*h);!status&&at<j->bytes;){
   const win_tx_record147*r=(const void*)(j->data+at);
   const win_tx_file147*f=(const void*)(r+1);
   if(r->type==WIN_TX_FILE147&&f->flags==WIN_TX_PAYLOAD147){
    status=owned_remove147(p,f,0,kept);
    if(status){print8("MSIX removal could not process ");print8(f->path);print8(". Status: ");number8(status);print8("\n");}
   }
   at+=r->bytes;
  }
 }
 if(!status){status=tree_remove147(p,j,p->product_root,0,kept);if(status)print8("MSIX removal stopped while preserving or cleaning remaining files.\n");}
 if(!status){status=completion_remove147(p,j);if(status)print8("MSIX removal could not write the completion record.\n");}
 free8(p);
 return status?status:finish_remove_root1412(root,kept);
}

unsigned msir_remove_appx1412(msij147*j,unsigned cascade,unsigned*kept){
 if(!kept||job8->command!=W8_REMOVE)return 87;
 return remove_appx_root1412(job8->product_root,j,cascade,kept);
}

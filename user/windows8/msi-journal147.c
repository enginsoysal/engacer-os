/* One immutable, bounded write-ahead image; no growing per-file disk rewrites. */
#include "msi-journal147.h"
static unsigned reserve_journal147(msij147*j,unsigned bytes){
 if(bytes>WIN_TX_LIMIT147)return 1816;if(bytes<=j->capacity)return 0;
 unsigned capacity=j->capacity?j->capacity:4096;while(capacity<bytes)capacity*=2;
 uint8_t*next=realloc8(j->data,capacity);if(!next)return 8;j->data=next;j->capacity=capacity;return 0;
}
msij147 *msij_create_bundle1412(const char *root,const char *code,const char *alias,
                               const char *name,const char *version,const char *publisher,
                               const uint8_t digest[32],const char *upgrade){
 if(!root||!win_product_guid147(code,1)||!win_tx_alias147(alias)||!name||!version||
    !publisher||!digest||!upgrade)return 0;
 msij147*j=calloc8(1,sizeof(*j));if(!j)return 0;
 if(reserve_journal147(j,sizeof(win_tx_header147))){msij_close147(j);return 0;}
 memset(j->data,0,sizeof(win_tx_header147));j->bytes=sizeof(win_tx_header147);win_tx_header147*h=(void*)j->data;
 h->magic=WIN_TX_MAGIC147;h->schema=1;h->bytes=j->bytes;
 h->install_generation=sys8(W8_SYS_INFO,W8_INFO_INSTALL_GENERATION1412,0,0,0,0);
 if(!h->install_generation||h->install_generation==UINT64_MAX){msij_close147(j);return 0;}
 const char *component=0;
 if(win_component_owner1412(root,h->dependency_owner,&component)){
  if(!equal8(component,code)){msij_close147(j);return 0;}
 }else memset(h->dependency_owner,0,sizeof(h->dependency_owner));
 memcpy(h->source_sha,digest,32);
 copy8(h->code,code,sizeof(h->code));copy8(h->user,job8->user_root,sizeof(h->user));copy8(h->alias,alias,sizeof(h->alias));copy8(h->product,name,sizeof(h->product));copy8(h->version,version,sizeof(h->version));copy8(h->publisher,publisher,sizeof(h->publisher));
 if(upgrade[0]){if(!win_product_guid147(upgrade,0)){msij_close147(j);return 0;}copy8(h->upgrade,upgrade,sizeof(h->upgrade));for(unsigned i=0;h->upgrade[i];++i)if(h->upgrade[i]>='a'&&h->upgrade[i]<='f')h->upgrade[i]-=32;}
 if(!win_tx_header_shape147(h,j->bytes)){msij_close147(j);return 0;}return j;
}
msij147 *msij_create147(const msia_plan147*p){
 if(!p||!p->costed)return 0;
 return msij_create_bundle1412(p->product_root,p->code,p->program_alias,p->product,p->version,
                               p->publisher,p->source_sha256,msip_get147(&p->properties,"UpgradeCode"));
}
void msij_close147(msij147*j){if(j){if(j->data)free8(j->data);free8(j);}}
unsigned msij_append147(msij147*j,unsigned kind,const void*value,unsigned bytes){
 if(!j||!j->data||kind<1||kind>5||(!value&&bytes)||bytes>WIN_TX_LIMIT147-8)return 87;
 unsigned total=(bytes+15)&~7u;if(j->bytes>WIN_TX_LIMIT147-total)return 1816;
 const win_tx_header147*old=(const void*)j->data;unsigned count=kind==1?old->files:kind==2?old->registry:kind==3?old->links:kind==4?old->keys:old->properties;
 unsigned limit=kind==1?WIN_TX_FILES147:kind==2?128:kind==3?32:kind==4?128:256;if(count==limit||old->records==WIN_TX_RECORDS147)return 1816;
 unsigned result=reserve_journal147(j,j->bytes+total);if(result)return result;
 win_tx_record147*r=(void*)(j->data+j->bytes);memset(r,0,total);r->type=kind;r->bytes=total;if(bytes)memcpy(r+1,value,bytes);j->bytes+=total;
 win_tx_header147*h=(void*)j->data;h->bytes=j->bytes;++h->records;
 if(kind==1)++h->files;else if(kind==2)++h->registry;else if(kind==3)++h->links;else if(kind==4)++h->keys;else ++h->properties;
 memset(h->checksum,0,32);return 0;
}
unsigned msij_file147(msij147*j,unsigned kind,const char*path,uint64_t bytes,const uint8_t hash[32],unsigned flags){
 if(!path||!hash||(kind!=1&&kind!=3)||len8(path)>=256)return 87;win_tx_file147 file={0};copy8(file.path,path,sizeof(file.path));file.bytes=bytes;file.flags=flags;memcpy(file.sha,hash,32);return msij_append147(j,kind,&file,sizeof(file));
}
unsigned msij_properties147(msij147*j,const msip_session147*s){
 if(!j||!s)return 87;uint8_t*buffer=alloc8(8+73+4097);if(!buffer)return 8;unsigned status=0;
 for(unsigned i=0;i<s->count;++i){const msip_item147*item=s->items+i;unsigned name=len8(item->block)+1,value=len8(item->value)+1;if(name<2||name>73||value>4097){status=87;break;}
  msij147*owner=j;win_tx_property147*p=(void*)buffer;p->name_bytes=name;p->value_bytes=value;memcpy(buffer+8,item->block,name);memcpy(buffer+8+name,item->value,value);status=msij_append147(owner,WIN_TX_PROPERTY147,buffer,8+name+value);if(status)break;
 }
 free8(buffer);return status;
}
unsigned msij_seal147(msij147*j){if(!j||!j->data||j->bytes<1024)return 87;win_tx_header147*h=(void*)j->data;if(!win_tx_digest147(j->data,j->bytes,h->checksum)||!win_tx_validate147(j->data,j->bytes))return 87;return 0;}
unsigned msij_prepare_patch1412(const msij147 *installed,const win_tx_file147 *cache,
                                  const win_tx_file147 *replacements,unsigned count,msij147 **out){
 if(!out)return 87;
 *out=0;
 if(!installed||!cache||!replacements||!count||count>256||
    !win_tx_validate147(installed->data,installed->bytes)||
    cache->flags!=WIN_TX_PATCH_CACHE1412||!win_tx_patch_path1412(cache->path))return 87;
 for(unsigned i=0;i<count;++i){
  if(replacements[i].flags!=WIN_TX_PAYLOAD147||!win_tx_relative147(replacements[i].path,'/'))
   return 87;
  for(unsigned j=0;j<i;++j)
   if(win_tx_equal147(replacements[i].path,replacements[j].path))return 87;
 }
 msij147 *next=calloc8(1,sizeof(*next));
 if(!next)return 8;
 unsigned status=reserve_journal147(next,installed->bytes);
 if(status){msij_close147(next);return status;}
 memcpy(next->data,installed->data,installed->bytes);
 next->bytes=installed->bytes;
 unsigned matched=0;
 for(unsigned at=sizeof(win_tx_header147);at<next->bytes;){
  win_tx_record147 *record=(void*)(next->data+at);
  if(record->type==WIN_TX_FILE147){
   win_tx_file147 *file=(void*)(record+1);
   if(file->flags==WIN_TX_PAYLOAD147){
    for(unsigned i=0;i<count;++i){
     if(!win_tx_equal147(file->path,replacements[i].path))continue;
     file->bytes=replacements[i].bytes;
     memcpy(file->sha,replacements[i].sha,sizeof(file->sha));
     ++matched;
     break;
    }
   }
  }
  at+=record->bytes;
 }
 status=matched==count?msij_append147(next,WIN_TX_FILE147,cache,sizeof(*cache)):1168;
 if(!status)status=msij_seal147(next);
 if(!status&&!win_tx_patch_transition1412(installed->data,installed->bytes,next->data,next->bytes,cache->sha))
  status=13;
 if(status){msij_close147(next);return status;}
 *out=next;
 return 0;
}
unsigned msij_write147(msij147*j,const char*path){
 unsigned status=msij_seal147(j);if(status)return status;
 /* Exclusive creation makes a stale/replaced recovery record a refusal. */
 int handle=open8(path,2);if(handle<0)return 5;
 if(write8(handle,j->data,j->bytes)!=(int)j->bytes){(void)sys8(W8_SYS_CLOSE,(unsigned)handle,1,0,0,0);return 29;}
 if(close8(handle))return 1117;
 void*check=0;unsigned bytes=load8(path,&check,WIN_TX_LIMIT147);if(!bytes)return 1117;
 status=bytes!=j->bytes||memcmp(check,j->data,bytes)||!win_tx_validate147(check,bytes)?1117:0;free8(check);return status;
}
msij147 *msij_read147(const char*path,const char*root,const char*user){
 void*data=0;unsigned bytes=load8(path,&data,WIN_TX_LIMIT147);if(!bytes)return 0;
 if(!win_tx_validate147(data,bytes)||!win_tx_bound147(data,root,user,0)||!win_tx_generation147(data,sys8(W8_SYS_INFO,W8_INFO_INSTALL_GENERATION1412,0,0,0,0))){free8(data);return 0;}
 msij147*j=calloc8(1,sizeof(*j));if(!j){free8(data);return 0;}j->data=data;j->bytes=bytes;j->capacity=bytes;return j;
}
unsigned msij_restore147(const msij147*j,msia_plan147*p){
 if(!j||!p||p->costed||!win_tx_validate147(j->data,j->bytes)||!win_tx_bound147((const void*)j->data,p->product_root,job8->user_root,p->source_sha256))return 87;
 const win_tx_header147*h=(const void*)j->data;if(!h->properties||!equal8(h->code,p->code)||!equal8(h->product,p->product)||!equal8(h->version,p->version)||!equal8(h->publisher,p->publisher))return 87;
 msip_session147 restored={.alloc=p->properties.alloc,.release=p->properties.release,.context=p->properties.context};unsigned status=0;
 for(unsigned at=1024;at<j->bytes&&!status;){const win_tx_record147*r=(const void*)(j->data+at);
  if(r->type==WIN_TX_PROPERTY147){const win_tx_property147*property=(const void*)(r+1);const char*name=(const void*)(property+1),*value=name+property->name_bytes;
   if(equal8(name,"_EngacerRemove147")||equal8(name,"_EngacerRemoveDone147")){if(!equal8(value,"1"))status=87;}
   else status=msip_set147(&restored,name,value);
  }at+=r->bytes;
 }
 if(!status&&(!win_tx_equal147(msip_get147(&restored,"ProductCode"),p->code)||!equal8(msip_get147(&restored,"ProductName"),p->product)||!equal8(msip_get147(&restored,"ProductVersion"),p->version)||!equal8(msip_get147(&restored,"Manufacturer"),p->publisher)))status=87;
 if(status){msip_destroy147(&restored);return status;}
 msip_session147 old=p->properties;p->properties=restored;msip_destroy147(&old);return 0;
}

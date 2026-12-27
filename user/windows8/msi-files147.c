/* One LZX pass, bounded disk streaming, and extent promotion after journaling. */
#include "msi-files147.h"
#include "version147.h"
#include "cab147.h"
static unsigned stream_status147(unsigned op,const void*data,uint64_t bytes){int64_t status=(int64_t)sys8(W8_SYS_STREAM147,op,(uint64_t)(uintptr_t)data,bytes,0,0);return status<0?(unsigned)-status:0;}
static unsigned stream_write147(const void*data,unsigned bytes){const uint8_t*p=data;while(bytes){unsigned n=bytes>4096?4096:bytes;unsigned status=stream_status147(2,p,n);if(status)return status;p+=n;bytes-=n;}return 0;}
static unsigned stream_end147(unsigned operation){
 unsigned status=stream_status147(3,0,0);if(status)return status;
 for(;;){int64_t done=(int64_t)sys8(W8_SYS_STREAM147,4,0,0,0,0);if(done<0)return (unsigned)-done;if(done)break;sys8(W8_SYS_YIELD,0,0,0,0,0);}
 return stream_status147(operation,0,0);
}
static unsigned stream_finish147(void){return stream_end147(5);}
static unsigned write_staged1412(const char *path,const void *data,unsigned bytes){
 unsigned status=stream_status147(1,path,bytes);
 if(!status)status=stream_write147(data,bytes);
 if(!status)status=stream_finish147();
 return status;
}
static unsigned make_path147(char out[256],const char*root,const char*tail){unsigned a=len8(root),b=len8(tail);if(a+b>=256)return 206;memcpy(out,root,a);memcpy(out+a,tail,b+1);return 0;}
static unsigned stage_path147(const msia_plan147*p,unsigned index,char out[256]){
 if(index>=p->file_count||index>=65535u)return 87;
 char tail[]="/.EngacerMSI/stage/f00000";
 unsigned digits=index<1000?3:index<10000?4:5;
 unsigned end=sizeof(tail)-6+digits;
 tail[end]=0;
 while(digits--){tail[--end]=(char)('0'+index%10);index/=10;}
 return make_path147(out,p->product_root,tail);
}
unsigned msif_directory147(const char*path){
 if(!path||path[0]!='/'||len8(path)>=256)return 87;char part[256];copy8(part,path,sizeof(part));
 unsigned start=1,root=len8(job8->product_root),user=len8(job8->user_root);
 if(root&&len8(path)>=root&&!memcmp(path,job8->product_root,root)&&(!path[root]||path[root]=='/'))start=root;
 else if(user&&len8(path)>=user&&!memcmp(path,job8->user_root,user)&&(!path[user]||path[user]=='/'))start=user;
 for(unsigned i=start;;++i)if(!part[i]||part[i]=='/'){char saved=part[i];part[i]=0;w8_file_info info;unsigned status=stat8(part,&info)?(mkdir8(part)?1117:0):info.kind==2?0:183;part[i]=saved;if(status)return status;if(!saved)break;}
 return 0;
}
static unsigned create_install_root1412(const char *root){
 char owner[39];
 if(win_component_owner1412(root,owner,0)){
  const unsigned length=WIN_PRODUCT_ROOT_BYTES147+sizeof(WIN_COMPONENT_DIR1412)-2;
  char directory[256];
  memcpy(directory,root,length);
  directory[length]=0;
  if(mkdir8(directory))return 1117;
 }
 return sys8(W8_SYS_MKDIR,(uintptr_t)root,1,0,0,0)?183:0;
}
static unsigned private_dll_conflict1412(const char *name,unsigned framework_only){
 unsigned bytes=len8(name);
 if(bytes<=4||case8(name+bytes-4,".dll"))return 0;
 for(unsigned i=0;i<bytes;++i)if(name[i]=='/')return 0;
 int64_t status=(int64_t)sys8(W8_SYS_DEPENDENCY1412,(uintptr_t)name,W8_DEPENDENCY_CONFLICT1412,framework_only,0,0);
 return status<0?(unsigned)-status:0;
}
unsigned msif_stage_appx1412(const appx_install_plan1412*plan,msij147*journal,
                             const void*source,unsigned bytes,void*payload,size_t capacity){
 if(!plan||!journal||!journal->data||journal->bytes!=sizeof(win_tx_header147)||
    job8->command!=W8_INSTALL||!source||!bytes||bytes>WIN_MSI_SOURCE_MAX1412||!payload||
    !plan->files||plan->files>256)return 87;
 const win_tx_header147 *header=(const void*)journal->data;
 char root[256],stage[256],cache[256];
 uint8_t digest[32];
 engine_sha256(source,bytes,digest);
 if(!win_tx_root1412(header,root,sizeof(root))||!equal8(root,job8->product_root)||
    !equal8(header->code,plan->desktop.code)||memcmp(digest,header->source_sha,32)||
    memcmp(digest,job8->source_sha147,32))return 13;
 unsigned status=make_path147(stage,root,"/.EngacerMSI/stage/Package");
 if(!status)status=make_path147(cache,root,"/" WIN_TX_MSIX_CACHE1412);
 if(status)return status;
 uint64_t required=((uint64_t)bytes+4095u)&~UINT64_C(4095);
 appx_archive1412 archive;
 if(!appx_open1412(&archive,source,bytes)||archive.remaining>256)return 13;
 status=msij_file147(journal,WIN_TX_FILE147,WIN_TX_MSIX_CACHE1412,bytes,digest,WIN_TX_APPX_CACHE1412);
 appx_archive1412 records=archive;
 unsigned files=0;
 uint64_t payload_bytes=0;
 while(!status&&records.remaining){
  appx_member1412 member;
  if(!appx_next1412(&records,&member))return 13;
  if(!appx_member_payload1412(&member))continue;
  if(++files>plan->files||!win_tx_relative147(member.name,'/')||
     member.bytes>capacity||member.bytes>WIN_MSI_SOURCE_MAX1412)return 13;
  status=plan->desktop.executable[0]?0:private_dll_conflict1412(member.name,0);
  if(status)return status;
  if(!appx_extract1412(&member,payload,capacity))return 13;
  char relative[256]="Package/";
  append8(relative,member.name,sizeof(relative));
  engine_sha256(payload,member.bytes,digest);
  status=msij_file147(journal,WIN_TX_FILE147,relative,member.bytes,digest,WIN_TX_PAYLOAD147);
  payload_bytes+=member.bytes;
  required+=((uint64_t)(member.bytes?member.bytes:1)+4095u)&~UINT64_C(4095);
 }
 if(status||files!=plan->files||payload_bytes!=plan->payload_bytes)return status?status:13;
 required+=((uint64_t)journal->bytes+4095u)&~UINT64_C(4095);
 if(sys8(W8_SYS_INFO,3,0,0,0,0)<required)return 112;
 char pending[256],private_dir[256];
 status=make_path147(pending,root,"/.EngacerMSI/transaction.bin");
 if(!status)status=make_path147(private_dir,root,"/.EngacerMSI");
 if(!status)status=create_install_root1412(root);
 if(!status)status=msif_directory147(private_dir);
 if(!status)status=msij_write147(journal,pending);
 if(!status)progress8(15,"MSIX recovery record saved. Staging private package files.");
 if(!status)status=write_staged1412(cache,source,bytes);
 if(!status)status=msif_directory147(stage);
 files=0;
 while(!status&&archive.remaining){
  appx_member1412 member;
  if(!appx_next1412(&archive,&member))return 13;
  if(!appx_member_payload1412(&member))continue;
  char path[256],tail[216]="/";
  ++files;
  if(!appx_extract1412(&member,payload,capacity))return 13;
  append8(tail,member.name,sizeof(tail));
  status=make_path147(path,stage,tail);
  if(status)return status;
  unsigned parent=len8(path);
  while(parent&&path[parent-1]!='/')--parent;
  if(!parent)return 87;
  path[parent-1]=0;
  status=msif_directory147(path);
  path[parent-1]='/';
  if(!status)status=write_staged1412(path,payload,(unsigned)member.bytes);
  if(!status)progress8(15+files*50/plan->files,"Staging and checking private package files.");
 }
 return status?status:files==plan->files?0:13;
}
unsigned msif_promote_appx1412(const msij147*journal){
 if(!journal||!win_tx_validate147(journal->data,journal->bytes)||job8->command!=W8_INSTALL)return 87;
 for(unsigned at=sizeof(win_tx_header147);at<journal->bytes;){
  const win_tx_record147 *record=(const void*)(journal->data+at);
  const win_tx_file147 *file=(const void*)(record+1);
  at+=record->bytes;
  if(record->type!=WIN_TX_FILE147||file->flags!=WIN_TX_PAYLOAD147)continue;
  char staged[256],target[256],tail[257]="/";
  append8(tail,file->path,sizeof(tail));
  unsigned status=make_path147(target,job8->product_root,tail);
  if(!status)status=make_path147(staged,job8->product_root,"/.EngacerMSI/stage");
  if(status||len8(staged)+len8(tail)>=sizeof(staged))return status?status:206;
  append8(staged,tail,sizeof(staged));
  unsigned parent=len8(target);
  while(parent&&target[parent-1]!='/')--parent;
  if(!parent)return 87;
  target[parent-1]=0;
  status=msif_directory147(target);
  target[parent-1]='/';
  if(status)return status;
  int64_t moved=(int64_t)sys8(W8_SYS_MOVE,(uintptr_t)staged,(uintptr_t)target,2,0,0);
  if(moved<0)return (unsigned)-moved;
 }
 return 0;
}
unsigned msif_hash147(const char*path,uint64_t bytes,uint8_t hash[32]){
 w8_file_info info={0};if(stat8(path,&info)||info.kind!=1||info.size!=bytes)return 2;
 /* Nested removal can call this after several worker frames. Keep syscall
  * output off a stack page the current thread has not committed yet. */
 const unsigned chunk=4096;
 uint8_t *buffer=alloc8(chunk);if(!buffer)return 8;
 int handle=open8(path,0);if(handle<0){free8(buffer);return 5;}
 engine_sha256_context context;engine_sha256_init(&context);unsigned status=0,blocks=0;
 while(bytes){unsigned n=bytes>chunk?chunk:(unsigned)bytes;if(read8(handle,buffer,n)!=(int)n||!engine_sha256_update(&context,buffer,n)){status=23;break;}bytes-=n;if(!(++blocks&127))sys8(W8_SYS_YIELD,0,0,0,0,0);}
 if(close8(handle))status=1117;free8(buffer);if(!status&&!engine_sha256_final(&context,hash))status=87;return status;
}
typedef struct {msia_plan147*plan;msij147*journal;const cab147_archive*archive;uint16_t *map;const win_tx_file147 *repair[256];unsigned maintenance,active,current,offset,completed,status;engine_sha256_context hash;} stage147;
static unsigned finish_file147(stage147*s){
 if(!s->active)return 0;msia_file147*f=s->plan->files+s->current;if(s->offset!=f->size)return 23;
 unsigned status=stream_end147(!s->maintenance&&s->plan->selected_files>256?7:5);if(status)return status;if(!engine_sha256_final(&s->hash,f->sha256))return 87;
 char path[256];status=msia_file_path147(s->plan,s->current,path);if(status)return status;
 if(s->maintenance==1){
  if(memcmp(f->sha256,s->repair[s->current]->sha,32))return 23;
 }else{
  status=msij_file147(s->journal,WIN_TX_FILE147,path+len8(s->plan->product_root)+1,f->size,f->sha256,WIN_TX_PAYLOAD147);
  if(status)return status;
 }
 s->active=0;++s->completed;progress8(15+s->completed*50/s->plan->selected_files,"Staging and checking original application files.");return 0;
}
static unsigned maintenance_file_path1410(const msia_plan147 *plan,unsigned index,char path[256]){
 char original[256];
 unsigned status=msia_file_path147(plan,index,original);
 if(status)return status;
 status=make_path147(path,plan->product_root,W8_MAINTAIN_STAGE1410);
 if(status)return status;
 unsigned base=len8(path);
 const char *suffix=original+len8(plan->product_root);
 if(base+len8(suffix)>=256)return 206;
 append8(path,suffix,256);
 unsigned parent=len8(path);
 while(parent&&path[parent-1]!='/')--parent;
 if(!parent)return 87;
 path[parent-1]=0;
 status=msif_directory147(path);
 path[parent-1]='/';
 return status;
}
static int stage_sink147(void*opaque,const cab147_file*file,unsigned offset,const void*data,unsigned bytes){
 stage147*s=opaque;unsigned index=(unsigned)(file-s->archive->files);if(index>=s->archive->count){s->status=87;return 1;}unsigned current=s->map[index];msia_file147*f=s->plan->files+current;
 if(!f->selected||(s->maintenance==1&&!s->repair[current]))return 0;
 if(!s->active||s->current!=current){
  s->status=finish_file147(s);if(s->status||offset)return 1;char path[256];s->status=s->maintenance?maintenance_file_path1410(s->plan,current,path):stage_path147(s->plan,current,path);if(!s->status)s->status=stream_status147(1,path,f->size);if(s->status)return 1;
  s->active=1;s->current=current;s->offset=0;engine_sha256_init(&s->hash);
 }
 if(offset!=s->offset||bytes>f->size-s->offset){s->status=23;return 1;}
 s->status=stream_write147(data,bytes);if(s->status)return 1;if(!engine_sha256_update(&s->hash,data,bytes)){s->status=87;return 1;}s->offset+=bytes;return 0;
}
static unsigned stage_map147(stage147 *s){
 const cab147_archive *archive=s->archive;
 const msia_plan147 *plan=s->plan;
 if(archive->count!=plan->file_count||archive->count>65535)return 13;
 unsigned capacity=2;
 while(capacity<2*plan->file_count)capacity*=2;
 unsigned *keys=calloc8(capacity,sizeof(unsigned));
 s->map=calloc8(archive->count,sizeof(*s->map));
 if(!keys||!s->map){free8(keys);return 8;}
 unsigned status=0;
 for(unsigned pass=0;pass<2&&!status;++pass){
  for(unsigned i=0;i<plan->file_count;++i){
   const char *name=pass?archive->files[i].name:plan->files[i].id;
   unsigned hash=2166136261u;
   for(unsigned k=0;name[k];++k)hash=(hash^(uint8_t)name[k])*16777619u;
   unsigned slot=hash&(capacity-1);
   while(keys[slot]&&!equal8(name,plan->files[keys[slot]-1].id))slot=(slot+1)&(capacity-1);
   if(!pass){
    if(keys[slot]){status=13;break;}
    keys[slot]=i+1;
   }else{
    /* Cabinet open has already checked unique member names. */
    if(!keys[slot]||archive->files[i].size!=plan->files[keys[slot]-1].size){status=13;break;}
    s->map[i]=(uint16_t)(keys[slot]-1);
   }
  }
 }
 free8(keys);
 return status;
}
typedef struct {
 const cab147_file *target;
 uint8_t *image;
 unsigned length;
} required_image1412;

static int required_image_sink1412(void *context,const cab147_file *file,unsigned offset,
                                   const void *data,unsigned bytes){
 required_image1412 *image=context;
 if(file!=image->target)return 0;
 if(offset!=image->length||!ver_span147(offset,bytes,file->size))return 1;
 memcpy(image->image+offset,data,bytes);
 image->length+=bytes;
 return 0;
}
static int required_image_read1412(void *context,uint64_t offset,void *out,unsigned bytes){
 const required_image1412 *image=context;
 if(!ver_span147(offset,bytes,image->length))return 1;
 memcpy(out,image->image+offset,bytes);
 return 0;
}
static unsigned check_required_image1412(const stage147 *stage,unsigned index){
 const cab147_archive *archive=stage->archive;
 unsigned row=0;
 while(row<archive->count&&stage->map[row]!=index)++row;
 if(row==archive->count||!archive->files[row].size)return 13;
 const cab147_file *target=archive->files+row;
 required_image1412 image={.target=target,.image=alloc8(target->size)};
 if(!image.image)return 8;
 unsigned status=13;
 if(!cab147_walk(archive,required_image_sink1412,&image)&&image.length==target->size){
  ver_file147 file;
  ver_resource147 version;
  ver_node147 root;
  const w8_dependency_request1412 *required=&job8->dependency_requirement1412;
  const uint8_t *pe=image.image;
  unsigned magic=required->machine==0x8664?0x020b:required->machine==0x014c?0x010b:0;
  if(w8_direct_import13(required)){
   /* The import does not specify a VERSIONINFO resource. Validate the
      candidate as an x64 DLL. Only actual runtime binding resolves it. */
   if(image.length>=64&&ver_u16_147(pe)==0x5a4d){
    uint32_t at=ver_u32_147(pe+60);
    if(ver_span147(at,26,image.length)&&ver_u32_147(pe+at)==0x4550&&
       ver_u16_147(pe+at+4)==required->machine&&(ver_u16_147(pe+at+22)&0x2002)==0x2002&&
       ver_u16_147(pe+at+24)==magic){
     unsigned sections=ver_u16_147(pe+at+6),options=ver_u16_147(pe+at+20);
     if(sections&&options>=112&&ver_span147((uint64_t)at+24,options+40u*sections,image.length))
      status=0;
    }
   }
  }else if(magic&&!ver_open147(&file,required_image_read1412,&image,image.length,&version)&&
     ver_u16_147(pe+ver_u32_147(pe+60)+4)==required->machine&&
     ver_u16_147(pe+ver_u32_147(pe+60)+24)==magic&&
     ver_root147(pe+version.offset,version.bytes,&root)&&root.value_bytes==52){
   uint32_t hi=ver_u32_147(pe+version.offset+root.value+8);
   uint32_t lo=ver_u32_147(pe+version.offset+root.value+12);
   if((hi>>16)==required->version[0]&&(hi&65535)==required->version[1]&&
      (lo>>16)==required->version[2]&&(lo&65535)==required->version[3])status=0;
  }
 }
 free8(image.image);
 return status;
}
static unsigned stage_source147(const char *path,unsigned bytes,const uint8_t expected[32]){
 unsigned status=stream_status147(1,path,bytes);
 engine_sha256_context hash;
 uint8_t buffer[4096],digest[32];
 engine_sha256_init(&hash);
 for(unsigned at=0;!status&&at<bytes;){
  unsigned count=bytes-at;
  if(count>sizeof(buffer))count=sizeof(buffer);
  if(!msi8_read_package(at,buffer,count)||!engine_sha256_update(&hash,buffer,count))return 13;
  status=stream_status147(2,buffer,count);
  at+=count;
 }
 if(status)return status;
 if(!engine_sha256_final(&hash,digest)||memcmp(digest,expected,32))return 13;
 return stream_finish147();
}
unsigned msif_stage147(msia_plan147*p,msij147*j){
 if(!p||!p->costed||!j||!p->source_bytes||!p->selected_files||job8->command!=W8_INSTALL||!equal8(p->product_root,job8->product_root)||memcmp(p->source_sha256,job8->source_sha147,32))return 87;
 unsigned bytes=p->source_bytes;
 w8_file_info existing;if(!stat8(p->product_root,&existing))return 183;
 uint64_t free_entries=sys8(W8_SYS_INFO,5,0,0,0,0);if(free_entries<p->selected_files+p->directory_count+8)return 1816;
 if(sys8(W8_SYS_INFO,3,0,0,0,0)<(uint64_t)bytes+p->selected_bytes+2u*WIN_TX_LIMIT147+1024u*1024u)return 112;
 for(unsigned i=0;i<p->file_count;++i)if(p->files[i].selected){char path[256];unsigned status=msia_file_path147(p,i,path);if(status)return status;const char*relative=path+len8(p->product_root)+1;if(!win_tx_relative147(relative,'/')||win_tx_equal147(relative,"product.bin"))return 50;char first[256];unsigned n=0;while(relative[n]&&relative[n]!='/'){first[n]=relative[n];++n;}first[n]=0;if(win_tx_equal147(first,".EngacerMSI"))return 50;}
 char owner[39];
 if(win_component_owner1412(p->product_root,owner,0)){
  unsigned root_bytes=len8(p->product_root);
  for(unsigned i=0;i<p->file_count;++i)if(p->files[i].selected){
   char path[256];
   unsigned status=msia_file_path147(p,i,path);
   if(!status)status=private_dll_conflict1412(path+root_bytes+1,1);
   if(status)return status;
  }
 }
 msi8_stream_reader cabinet;
 if(!msi8_open_stream(p->cabinet,&cabinet))return 13;
 cab147_archive *archive=0;
 unsigned status=cab147_open_read(msi8_read_stream,&cabinet,cabinet.bytes,&archive);
 if(status){msi8_close_stream(&cabinet);return status==CAB147_MEMORY?8:13;}
 stage147*s=calloc8(1,sizeof(*s));if(!s){cab147_close(archive);msi8_close_stream(&cabinet);return 8;}s->plan=p;s->journal=j;s->archive=archive;
 status=stage_map147(s);
 if(!status&&p->required_file1412)status=check_required_image1412(s,p->required_file1412-1);
 if(!status)status=create_install_root1412(p->product_root);
 char path[256];if(!status)status=make_path147(path,p->product_root,"/.EngacerMSI");if(!status&&mkdir8(path))status=1117;
 /* A separate, sealed intent covers staging until the complete undo journal
  * is durable. Never replay a partial set of registry or file actions. */
 if(!status&&win_product_root147(p->product_root)){
  msij147 *intent=msij_create147(p);
  if(!intent)status=8;
  if(!status)status=make_path147(path,p->product_root,"/.EngacerMSI/staging.bin");
  if(!status)status=msij_write147(intent,path);
  msij_close147(intent);
 }
 if(!status)status=make_path147(path,p->product_root,"/.EngacerMSI/stage");if(!status&&mkdir8(path))status=1117;
 if(!status)status=make_path147(path,p->product_root,"/.EngacerMSI/source.msi");if(!status)status=stage_source147(path,bytes,p->source_sha256);
 if(!status)status=msij_file147(j,WIN_TX_FILE147,".EngacerMSI/source.msi",bytes,p->source_sha256,WIN_TX_CACHE147);
 if(!status){unsigned walk=cab147_walk(archive,stage_sink147,s);status=s->status?s->status:walk?13:finish_file147(s);}
 if(!status&&s->completed!=p->selected_files)status=13;
 if(!status&&p->selected_files>256)status=stream_status147(8,0,0);
 if(status)(void)stream_status147(6,0,0);free8(s->map);free8(s);cab147_close(archive);msi8_close_stream(&cabinet);return status;
}
static const win_tx_file147 *repair_record1410(const msij147 *journal,const char *relative){
 for(unsigned at=sizeof(win_tx_header147);at<journal->bytes;){
  const win_tx_record147 *record=(const void*)(journal->data+at);
  if(record->type==WIN_TX_FILE147){
   const win_tx_file147 *file=(const void*)(record+1);
   if(file->flags==WIN_TX_PAYLOAD147&&equal8(file->path,relative))return file;
  }
  at+=record->bytes;
 }
 return 0;
}
unsigned msif_patch_target1412(const msia_plan147 *plan,const msij147 *journal,
                               const char *identifier,unsigned *index,const win_tx_file147 **out){
 if(!plan||!plan->costed||!journal||!identifier||!equal8(plan->product_root,job8->product_root))return 87;
 unsigned found=plan->file_count;
 for(unsigned i=0;i<plan->file_count;++i){
  if(case8(plan->files[i].id,identifier))continue;
  if(found!=plan->file_count)return 13;
  found=i;
 }
 if(found==plan->file_count)return 2;
 if(!plan->files[found].selected)return 5;
 char path[256];
 unsigned status=msia_file_path147(plan,found,path);
 if(status)return status;
 const char *relative=path+len8(plan->product_root)+1;
 const win_tx_file147 *record=repair_record1410(journal,relative);
 if(!record)return 13;
 *index=found;
 *out=record;
 return 0;
}
unsigned msif_check_patch_base1412(const msia_plan147 *plan,const msij147 *journal,
                                    const char *identifier,char relative_out[256]){
 unsigned index=0;
 const win_tx_file147 *record=0;
 unsigned status=msif_patch_target1412(plan,journal,identifier,&index,&record);
 if(status)return status;
 if(record->bytes!=plan->files[index].size)return 13;
 char path[256];
 status=msia_file_path147(plan,index,path);
 if(status)return status;
 uint8_t digest[32];
 status=msif_hash147(path,record->bytes,digest);
 if(status==2||status==23||(!status&&memcmp(digest,record->sha,sizeof(digest))))return 1306;
 if(!status&&relative_out)copy8(relative_out,record->path,256);
 return status;
}
typedef struct {
 const cab147_archive *archive;
 const win_tx_file147 *files;
 uint8_t *const *decoded;
 const char *stage;
 engine_sha256_context hash;
 unsigned status;
} patch_stage1412;
static unsigned patch_stage_path1412(char out[256],const char *stage,const char *relative){
 unsigned length=len8(stage);
 if(!win_tx_relative147(relative,'/')||length+1+len8(relative)>=256)return 206;
 copy8(out,stage,256);
 append8(out,"/",256);
 append8(out,relative,256);
 return 0;
}
static unsigned patch_stage_stream1412(const char *path,uint64_t size){
 char parent[256];
 copy8(parent,path,sizeof(parent));
 unsigned length=len8(parent);
 while(length&&parent[length-1]!='/')--length;
 if(length<=1)return 87;
 parent[length-1]=0;
 unsigned status=msif_directory147(parent);
 return status?status:stream_status147(1,path,size);
}
unsigned msif_repair_appx1412(const appx_install_plan1412 *plan,const msij147 *journal,
                              const void *source,unsigned bytes,void *payload,size_t capacity,
                              const uint8_t digest[32]){
 if(!plan||!journal||!win_tx_validate147(journal->data,journal->bytes)||
    job8->command!=W8_REPAIR1410)return 87;
 const win_tx_header147 *header=(const void*)journal->data;
 if(header->files!=plan->files+1||!equal8(header->code,plan->desktop.code)||
    !win_tx_bound147(header,job8->product_root,job8->user_root,digest))return 13;
 char stage[256];
 unsigned status=make_path147(stage,job8->product_root,W8_MAINTAIN_STAGE1410);
 if(status)return status;
 uint8_t changed[256]={0};
 unsigned count=0,damaged=0;
 uint64_t required=0;
 appx_archive1412 archive;
 if(!appx_open1412(&archive,source,bytes)||archive.remaining>256)return 13;
 appx_archive1412 scan=archive;
 while(scan.remaining){
  appx_member1412 member;
  if(!appx_next1412(&scan,&member))return 13;
  if(!appx_member_payload1412(&member))continue;
  if(count>=plan->files||!appx_extract1412(&member,payload,capacity))return 13;
  char relative[256]="Package/",target[256];
  append8(relative,member.name,sizeof(relative));
  const win_tx_file147 *file=repair_record1410(journal,relative);
  uint8_t hash[32];
  engine_sha256(payload,member.bytes,hash);
  if(!file||file->bytes!=member.bytes||memcmp(hash,file->sha,32))return 13;
  status=patch_stage_path1412(target,job8->product_root,relative);
  if(status)return status;
  status=msif_hash147(target,file->bytes,hash);
  if(status&&status!=2&&status!=23)return status;
  if(status||memcmp(hash,file->sha,32)){
   changed[count]=1;
   ++damaged;
   required+=((file->bytes?file->bytes:1)+4095u)&~UINT64_C(4095);
  }
  ++count;
 }
 if(count!=plan->files)return 13;
 int64_t clear=(int64_t)sys8(W8_SYS_MAINTAIN1410,1,0,0,0,0);
 if(clear<0)return (unsigned)-clear;
 if(!damaged)return 0;
 if(sys8(W8_SYS_INFO,3,0,0,0,0)<required)return 112;
 progress8(25,"Staging repair from the saved MSIX package.");
 count=0;
 status=0;
 while(!status&&archive.remaining){
  appx_member1412 member;
  if(!appx_next1412(&archive,&member)){status=13;break;}
  if(!appx_member_payload1412(&member)||!changed[count++])continue;
  char relative[256]="Package/",target[256];
  append8(relative,member.name,sizeof(relative));
  status=patch_stage_path1412(target,stage,relative);
  if(!status&&!appx_extract1412(&member,payload,capacity))status=13;
  if(!status)status=patch_stage_stream1412(target,member.bytes);
  if(!status)status=stream_write147(payload,(unsigned)member.bytes);
  if(!status)status=stream_finish147();
 }
 if(!status){
  int64_t published=(int64_t)sys8(W8_SYS_MAINTAIN1410,2,0,0,0,0);
  if(published<0)status=(unsigned)-published;
 }
 if(status){
  (void)stream_status147(6,0,0);
  (void)sys8(W8_SYS_MAINTAIN1410,1,0,0,0,0);
 }
 return status?status:msif_verify147(journal);
}
unsigned msif_update_appx1412(const appx_install_plan1412 *plan,const msij147 *old,
                              msij147 *next,const void *source,unsigned bytes,
                              void *payload,size_t capacity,const uint8_t digest[32]){
 if(!plan||!old||!next||!win_tx_validate147(old->data,old->bytes)||
    job8->command!=W8_UPDATE1410)return 87;
 const win_tx_header147 *before=(const void*)old->data,*after=(const void*)next->data;
 if(before->links||before->registry||before->keys||
    before->install_generation!=after->install_generation||
    !win_tx_bound147(before,job8->product_root,job8->user_root,0)||
    !win_tx_bound147(after,job8->product_root,job8->user_root,digest))return 13;
 unsigned status=msif_verify147(old);
 if(status)return status;
 char stage[256],target[256];
 status=make_path147(stage,job8->product_root,W8_MAINTAIN_STAGE1410);
 if(status)return status;
 uint64_t required=((uint64_t)bytes+4095u)&~UINT64_C(4095);
 appx_archive1412 archive;
 if(!appx_open1412(&archive,source,bytes)||archive.remaining>256)return 13;
 appx_archive1412 scan=archive;
 unsigned files=0;
 status=msij_file147(next,WIN_TX_FILE147,WIN_TX_MSIX_CACHE1412,bytes,digest,WIN_TX_APPX_CACHE1412);
 while(!status&&scan.remaining){
  appx_member1412 member;
  if(!appx_next1412(&scan,&member))return 13;
  if(!appx_member_payload1412(&member))continue;
  if(++files>plan->files||!appx_extract1412(&member,payload,capacity))return 13;
  status=plan->desktop.executable[0]?0:private_dll_conflict1412(member.name,0);
  if(status)return status;
  char relative[256]="Package/";
  append8(relative,member.name,sizeof(relative));
  uint8_t hash[32];
  engine_sha256(payload,member.bytes,hash);
  status=msij_file147(next,WIN_TX_FILE147,relative,member.bytes,hash,WIN_TX_PAYLOAD147);
  required+=((uint64_t)(member.bytes?member.bytes:1)+4095u)&~UINT64_C(4095);
 }
 if(status||files!=plan->files)return status?status:13;
 required+=((uint64_t)next->bytes+4095u)&~UINT64_C(4095);
 int64_t clear=(int64_t)sys8(W8_SYS_MAINTAIN1410,1,0,0,0,0);
 if(clear<0)return (unsigned)-clear;
 if(sys8(W8_SYS_INFO,3,0,0,0,0)<required)return 112;
 progress8(25,"Staging the verified MSIX update.");
 while(!status&&archive.remaining){
  appx_member1412 member;
  if(!appx_next1412(&archive,&member)){status=13;break;}
  if(!appx_member_payload1412(&member))continue;
  char relative[256]="Package/";
  append8(relative,member.name,sizeof(relative));
  status=patch_stage_path1412(target,stage,relative);
  if(!status&&!appx_extract1412(&member,payload,capacity))status=13;
  if(!status)status=patch_stage_stream1412(target,member.bytes);
  if(!status)status=stream_write147(payload,(unsigned)member.bytes);
  if(!status)status=stream_finish147();
 }
 if(!status)status=patch_stage_path1412(target,stage,WIN_TX_MSIX_CACHE1412);
 if(!status)status=patch_stage_stream1412(target,bytes);
 if(!status)status=stream_write147(source,bytes);
 if(!status)status=stream_finish147();
 if(!status)status=patch_stage_path1412(target,stage,"product.bin");
 if(!status)status=msij_write147(next,target);
 if(!status){
  int64_t published=(int64_t)sys8(W8_SYS_MAINTAIN1410,2,0,0,0,0);
  if(published<0)status=(unsigned)-published;
 }
 if(status){
  (void)stream_status147(6,0,0);
  (void)sys8(W8_SYS_MAINTAIN1410,1,0,0,0,0);
 }
 return status?status:msif_verify147(next);
}
static int patch_stage_sink1412(void *context,const cab147_file *member,unsigned offset,
                               const void *bytes,unsigned count){
 patch_stage1412 *work=context;
 unsigned index=(unsigned)(member-work->archive->files);
 const win_tx_file147 *file=work->files+index;
 if(!file->flags)return 0;
 const uint8_t *decoded=work->decoded?work->decoded[index]:0;
 if(decoded&&offset)return 0;
 if(decoded){bytes=decoded;count=(unsigned)file->bytes;}
 if(!offset){
  char path[256];
  work->status=patch_stage_path1412(path,work->stage,file->path);
  if(!work->status)work->status=patch_stage_stream1412(path,file->bytes);
  if(work->status)return 1;
  engine_sha256_init(&work->hash);
 }
 work->status=stream_write147(bytes,count);
 if(work->status)return 1;
 if(!engine_sha256_update(&work->hash,bytes,count)){work->status=13;return 1;}
 if(offset+count==file->bytes){
  uint8_t digest[32];
  if(!engine_sha256_final(&work->hash,digest)||memcmp(digest,file->sha,32))work->status=23;
  else work->status=stream_finish147();
 }
 return !!work->status;
}
unsigned msif_stage_patch1412(const cab147_archive *archive,const win_tx_file147 *files,
                              uint8_t *const decoded[256],
                              const void *source,unsigned bytes,const msij147 *installed,
                              msij147 *next){
 if(!archive||!files||!source||!installed||!next||!archive->count||
    job8->command!=W8_UPDATE1410)return 87;
 uint8_t digest[32];
 engine_sha256(source,bytes,digest);
 if(memcmp(job8->source_sha147,digest,32)||
    !win_tx_patch_transition1412(installed->data,installed->bytes,next->data,next->bytes,digest))return 13;
 const win_tx_header147 *header=(const void*)next->data;
 if(!win_tx_bound147(header,job8->product_root,job8->user_root,0)||
    header->install_generation!=sys8(W8_SYS_INFO,W8_INFO_INSTALL_GENERATION1412,0,0,0,0))return 13;
 const win_tx_record147 *last=(const void*)(next->data+installed->bytes);
 const win_tx_file147 *cache=(const void*)(last+1);
 if(cache->bytes!=bytes)return 13;
 uint64_t required=((uint64_t)bytes+4095u)&~UINT64_C(4095);
 required+=(next->bytes+4095u)&~UINT64_C(4095);
 for(unsigned i=0;i<archive->count;++i){
  if(files[i].flags!=WIN_TX_PAYLOAD147||((!decoded||!decoded[i])&&archive->files[i].size!=files[i].bytes)||
     !win_tx_relative147(files[i].path,'/'))return 13;
  const win_tx_file147 *record=repair_record1410(next,files[i].path);
  if(!record||record->bytes!=files[i].bytes||memcmp(record->sha,files[i].sha,32))return 13;
  required+=((files[i].bytes?files[i].bytes:1)+4095u)&~UINT64_C(4095);
 }
 int64_t cleared=(int64_t)sys8(W8_SYS_MAINTAIN1410,1,0,0,0,0);
 if(cleared<0)return (unsigned)-cleared;
 if(sys8(W8_SYS_INFO,3,0,0,0,0)<required)return 112;
 char stage[256],path[256];
 unsigned status=make_path147(stage,job8->product_root,W8_MAINTAIN_STAGE1410);
 patch_stage1412 work={.archive=archive,.files=files,.decoded=decoded,.stage=stage};
 if(!status)status=msif_directory147(stage);
 if(!status){
  progress8(25,"Staging verified patch replacements.");
  unsigned walk=cab147_walk(archive,patch_stage_sink1412,&work);
  status=work.status?work.status:walk?13:0;
 }
 if(!status)status=patch_stage_path1412(path,stage,cache->path);
 if(!status)status=patch_stage_stream1412(path,bytes);
 if(!status)status=stream_write147(source,bytes);
 if(!status)status=stream_finish147();
 if(!status)status=make_path147(path,stage,"/product.bin");
 if(!status)status=msij_write147(next,path);
 if(status){
  (void)stream_status147(6,0,0);
  (void)sys8(W8_SYS_MAINTAIN1410,1,0,0,0,0);
 }
 return status;
}
unsigned msif_repair_patch_files1412(const cab147_archive *archive,const win_tx_file147 *files,
                                     uint8_t *const decoded[256]){
 if(!archive||!files||job8->command!=W8_REPAIR1410)return 87;
 char stage[256],target[256];
 unsigned status=make_path147(stage,job8->product_root,W8_MAINTAIN_STAGE1410);
 win_tx_file147 *staged=calloc8(archive->count,sizeof(*staged));
 if(!staged)return 8;
 unsigned damaged=0;
 uint64_t required=0;
 for(unsigned i=0;!status&&i<archive->count;++i){
  if(!files[i].flags)continue;
  status=patch_stage_path1412(target,job8->product_root,files[i].path);
  if(status)break;
  uint8_t digest[32];
  status=msif_hash147(target,files[i].bytes,digest);
  if(status&&status!=2&&status!=23)break;
  if(status||memcmp(digest,files[i].sha,32)){
   staged[i]=files[i];
   required+=((files[i].bytes?files[i].bytes:1)+4095u)&~UINT64_C(4095);
   ++damaged;
  }
  status=0;
 }
 if(!status&&damaged){
  int64_t clear=(int64_t)sys8(W8_SYS_MAINTAIN1410,1,0,0,0,0);
  if(clear<0)status=(unsigned)-clear;
  else if(sys8(W8_SYS_INFO,3,0,0,0,0)<required)status=112;
  else{
   status=msif_directory147(stage);
   if(!status){
    progress8(25,"Staging repair from the saved patch.");
    patch_stage1412 work={.archive=archive,.files=staged,.decoded=decoded,.stage=stage};
    unsigned walk=cab147_walk(archive,patch_stage_sink1412,&work);
    status=work.status?work.status:walk?13:0;
   }
   if(!status){
    int64_t published=(int64_t)sys8(W8_SYS_MAINTAIN1410,2,0,0,0,0);
    if(published<0)status=(unsigned)-published;
   }
  }
  if(status){
   (void)stream_status147(6,0,0);
   (void)sys8(W8_SYS_MAINTAIN1410,1,0,0,0,0);
  }
 }
 free8(staged);
 return status;
}
static unsigned update_records1410(const msia_plan147 *plan,const msij147 *old,msij147 *next){
 unsigned status=msij_properties147(next,&plan->properties);
 for(unsigned at=sizeof(win_tx_header147);!status&&at<old->bytes;){
  const win_tx_record147 *record=(const void*)(old->data+at);
  if(record->type!=WIN_TX_PROPERTY147){
   const win_tx_file147 *file=(const void*)(record+1);
   if(record->type!=WIN_TX_FILE147||file->flags==WIN_TX_GENERATED147||file->flags==WIN_TX_DIRECTORY1412)
    status=msij_append147(next,record->type,record+1,record->bytes-sizeof(*record));
  }
  at+=record->bytes;
 }
 return status;
}
static unsigned update_cache1410(const msia_plan147 *plan,msij147 *journal,const void *source,unsigned bytes){
 char base[256],path[256];
 unsigned status=make_path147(base,plan->product_root,W8_MAINTAIN_STAGE1410);
 if(!status)status=make_path147(path,base,"/.EngacerMSI");
 if(!status)status=msif_directory147(path);
 if(!status)status=make_path147(path,base,"/.EngacerMSI/source.msi");
 if(!status)status=stream_status147(1,path,bytes);
 if(!status)status=stream_write147(source,bytes);
 if(!status)status=stream_finish147();
 if(!status)status=msij_file147(journal,WIN_TX_FILE147,".EngacerMSI/source.msi",bytes,
                                plan->source_sha256,WIN_TX_CACHE147);
 if(!status)status=make_path147(path,base,"/product.bin");
 if(!status)status=msij_write147(journal,path);
 return status;
}
static unsigned maintain_directories33(const msij147 *journal,unsigned create,unsigned *staged);
/* Once a file or directory was staged, require the kernel overlay to
 * succeed. A missing stage must never turn a failed repair into success. */
static unsigned maintain_finish33(unsigned status,unsigned staged){
 if(!status&&staged){
  int64_t published=(int64_t)sys8(W8_SYS_MAINTAIN1410,2,0,0,0,0);
  if(published<0)status=(unsigned)-published;
 }
 if(status){
  (void)stream_status147(6,0,0);
  int64_t cleanup=(int64_t)sys8(W8_SYS_MAINTAIN1410,1,0,0,0,0);
  if(cleanup<0&&status!=1117)status=(unsigned)-cleanup;
 }
 return status;
}
unsigned msif_maintain1410(msia_plan147 *plan,const msij147 *journal,const void *source,unsigned bytes,
                           const uint8_t patched[256]){
 unsigned update=job8->command==W8_UPDATE1410;
 if(!plan||!plan->costed||!journal||!win_tx_validate147(journal->data,journal->bytes)||
    (!update&&job8->command!=W8_REPAIR1410)||!equal8(plan->product_root,job8->product_root)||
    (update&&(!source||plan->source_bytes!=bytes||memcmp(job8->source_sha147,plan->source_sha256,32))))return 87;
 if(plan->file_count>256)return 50;
 stage147 *stage=calloc8(1,sizeof(*stage));
 if(!stage)return 8;
 stage->plan=plan;stage->maintenance=update?2:1;
 unsigned pending=0,status=update&&msif_directories1412(journal,0)?1306:0;
 uint64_t staged_bytes=0;
 for(unsigned i=0;!status&&i<plan->file_count;++i){
  if(!plan->files[i].selected||(patched&&patched[i]))continue;
  char path[256];uint8_t hash[32];
  status=msia_file_path147(plan,i,path);
  if(status)break;
  const win_tx_file147 *file=repair_record1410(journal,path+len8(plan->product_root)+1);
  if(!file||(!update&&file->bytes!=plan->files[i].size)){status=13;break;}
  unsigned existing=msif_hash147(path,file->bytes,hash);
  if(existing&&existing!=2&&existing!=23){status=existing;break;}
  unsigned damaged=existing||memcmp(hash,file->sha,32);
  if(update&&damaged){status=1306;break;}
  if(update||damaged){
   stage->repair[i]=file;
   ++pending;
   uint64_t size=plan->files[i].size;
   staged_bytes+=((size?size:1)+4095u)&~UINT64_C(4095);
  }
 }
 if(!status){
  /* Discard an interrupted scratch tree before costing the replacement. */
  int64_t cleared=(int64_t)sys8(W8_SYS_MAINTAIN1410,1,0,0,0,0);
  if(cleared<0)status=(unsigned)-cleared;
 }
 if(!status&&pending){
  unsigned entries=pending+plan->directory_count+1;
  if(update){
   entries+=3; /* Cached source, its directory, and the replacement journal. */
   staged_bytes+=(((uint64_t)bytes+4095u)&~UINT64_C(4095))+WIN_TX_LIMIT147;
  }
  if(sys8(W8_SYS_INFO,5,0,0,0,0)<entries)status=1816;
  else if(sys8(W8_SYS_INFO,3,0,0,0,0)<staged_bytes)status=112;
 }
 if(!status&&update){
  stage->journal=msij_create147(plan);
  status=stage->journal?update_records1410(plan,journal,stage->journal):8;
 }
 if(!status&&pending){
  msi8_blob blob=msi8_stream(plan->cabinet,0);
  cab147_archive *archive=0;
  if(cab147_open(blob,&archive))status=13;
  if(!status){stage->archive=archive;status=stage_map147(stage);}
  if(!status){
   unsigned walk=cab147_walk(archive,stage_sink147,stage);
   status=stage->status?stage->status:walk?13:finish_file147(stage);
  }
  if(!status&&stage->completed!=pending)status=13;
  if(!status&&update)status=update_cache1410(plan,stage->journal,source,bytes);
  if(archive)cab147_close(archive);
  if(blob.data)free8(blob.data);
 }else if(!status&&update)status=13;
 unsigned staged=pending;
 if(!status&&!update)status=maintain_directories33(journal,2,&staged);
 status=maintain_finish33(status,staged);
 msij_close147(stage->journal);free8(stage->map);free8(stage);
 return status;
}
unsigned msif_promote147(const msia_plan147*p){
 if(!p||!p->costed)return 87;
 typedef struct {char from[256],to[256];} move147;
 unsigned capacity=p->selected_files>256?128:1;
 move147 *moves=calloc8(capacity,sizeof(*moves));
 if(!moves)return 8;
 unsigned used=0,done=0,status=0;
 for(unsigned i=0;!status&&i<p->file_count;++i)if(p->files[i].selected){
  move147 *move=moves+used;
  status=stage_path147(p,i,move->from);
  if(!status)status=msia_file_path147(p,i,move->to);
  if(status)break;
  char parent[256];copy8(parent,move->to,sizeof(parent));
  unsigned n=len8(parent);while(n&&parent[n-1]!='/')--n;
  if(!n){status=87;break;}
  parent[n-1]=0;status=msif_directory147(parent);if(status)break;
  ++used;++done;
  if(used==capacity||done==p->selected_files){
   int64_t result=capacity==1?sys8(W8_SYS_MOVE,(uintptr_t)move->from,(uintptr_t)move->to,2,0,0):
                              sys8(W8_SYS_MOVE,(uintptr_t)moves,used,3,0,0);
   if(result<0)status=(unsigned)-result;
   used=0;
  }
 }
 free8(moves);
 return status?status:(used||done!=p->selected_files?13:0);
}
static unsigned maintain_directories33(const msij147 *journal,unsigned create,unsigned *staged){
 for(unsigned at=sizeof(win_tx_header147);at<journal->bytes;){
  const win_tx_record147 *record=(const void*)(journal->data+at);
  const win_tx_file147 *file=(const void*)(record+1);
  if(record->type==WIN_TX_FILE147&&file->flags==WIN_TX_DIRECTORY1412){
   char path[256],tail[257];tail[0]='/';copy8(tail+1,file->path,256);
   unsigned status=make_path147(path,job8->product_root,tail);
   if(status)return status;
   w8_file_info info;
   if(!stat8(path,&info)){if(info.kind!=2)return 23;}
   else if(!create)return 23;
   else{
    if(create==2){
     char stage[256];
     status=make_path147(stage,job8->product_root,W8_MAINTAIN_STAGE1410);
     if(!status)status=make_path147(path,stage,tail);
     if(status)return status;
    }
    status=msif_directory147(path);
    if(!status&&create==2)*staged=1;
    if(status)return status;
   }
  }
  at+=record->bytes;
 }
 return 0;
}
unsigned msif_directories1412(const msij147 *journal,unsigned create){
 unsigned staged=0;
 return maintain_directories33(journal,create,&staged);
}
unsigned msif_verify147(const msij147*j){
 if(!j||!win_tx_validate147(j->data,j->bytes))return 87;const win_tx_header147*h=(const void*)j->data;char root[256];if(!win_tx_root1412(h,root,sizeof(root)))return 87;
 unsigned checked=0;for(unsigned at=sizeof(*h);at<j->bytes;){const win_tx_record147*r=(const void*)(j->data+at);
  if(r->type==WIN_TX_FILE147||r->type==WIN_TX_LINK147){const win_tx_file147*f=(const void*)(r+1);if(r->type==WIN_TX_FILE147&&(f->flags==WIN_TX_GENERATED147||f->flags==WIN_TX_DIRECTORY1412)){at+=r->bytes;continue;}char path[256];const char*base=r->type==WIN_TX_FILE147||f->flags==WIN_TX_LINK_PRIVATE1412?root:f->flags==WIN_TX_LINK_COMMON147?"/Data/Windows/Common/Programs":h->user;unsigned a=len8(base),b=len8(f->path);if(a+b+1>=sizeof(path))return 206;copy8(path,base,sizeof(path));path[a++]='/';memcpy(path+a,f->path,b+1);uint8_t hash[32];unsigned status=msif_hash147(path,f->bytes,hash);if(status||memcmp(hash,f->sha,32))return status?status:23;++checked;progress8(85+checked*10/(h->files+h->links),"Verifying installed application ownership.");}
  at+=r->bytes;
 }return msif_directories1412(j,0);
}

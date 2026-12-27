/* Lazy native MSI entry: preview, fresh install, or cached-source ownership undo. */
#include "msi-plan147.h"
#include "msi-condition147.h"
#include "msi_db.h"
#include "cab147.h"
#include "appx-archive1412.h"
#include "pa19-patch1412.h"
#include "msi-install147.h"
#include "msi-files147.h"
#include "msi-remove147.h"
#include "msi-registry147.h"
#include <engine/sha256.h>
#include <engine/win-msi-command1412.h>
unsigned msi_bind147(msia_plan147*);
void msi_unbind147(void);
unsigned MsiGetActiveDatabase(unsigned);
unsigned MsiCloseHandle(unsigned);
unsigned msi_table147(unsigned,const char*,msi8_table*);
static unsigned table_count147(unsigned database,const char*name){msi8_table table;if(msi_table147(database,name,&table))fail8("The active MSI database handle is unavailable.");unsigned count=table.rows;if(table.data.data)free8(table.data.data);return count;}
static void service_path147(char out[256],const char*tail){char owner[39];if((!win_product_root147(job8->product_root)&&!win_component_owner1412(job8->product_root,owner,0))||len8(job8->product_root)+len8(tail)>=256)fail8("The product recovery path is invalid.");copy8(out,job8->product_root,256);append8(out,tail,256);}
static msij147*removal_journal147(char source[256]){
 char path[256];service_path147(path,"/.EngacerMSI/transaction.bin");w8_file_info info;
 if(stat8(path,&info))service_path147(path,"/product.bin");
 msij147*j=msij_read147(path,job8->product_root,job8->user_root);if(!j)fail8("No valid product or recovery record was found. No files were removed.");service_path147(source,"/.EngacerMSI/source.msi");return j;
}
static void user_alias147(char user[256]){
 const char*owner=job8->user_root;for(unsigned i=0;job8->user_root[i];++i)if(job8->user_root[i]=='/')owner=job8->user_root+i+1;copy8(user,"C:\\Users\\",256);if(!owner[0]||len8(owner)+len8(user)>=256)fail8("The MSI user alias exceeds its bound.");append8(user,owner,256);
}
/* The supported maintenance update retains the product, its install selection,
 * registry and shortcuts. A new code or changed authored effects need a
 * package-specific upgrade implementation. */
static int version1410(const char *text,unsigned parts[4]){
 unsigned index=0;
 while(*text){
  if(index==4||*text<'0'||*text>'9')return 0;
  unsigned value=0;
  do{
   if(value>6553)return 0;
   value=value*10+(unsigned)(*text++-'0');
  }while(*text>='0'&&*text<='9');
  if(value>65535)return 0;
  parts[index++]=value;
  if(!*text)return 1;
  if(*text++!='.'||!*text)return 0;
 }
 return 0;
}
static unsigned newer1410(const char *before,const char *after){
 unsigned old[4]={0},next[4]={0};
 if(!version1410(before,old)||!version1410(after,next))return 0;
 for(unsigned i=0;i<4;++i)if(old[i]!=next[i])return old[i]<next[i];
 return 0;
}
static unsigned service_requirement1412(msia_plan147 *plan,unsigned machine){
 const w8_dependency_request1412 *request=&job8->dependency_requirement1412;
 if(!request->error)return 1;
 if(request->machine!=machine)return 0;
 unsigned matches=0;
 for(unsigned i=0;i<plan->file_count;++i){
  const msia_file147 *file=plan->files+i;
  if(!file->selected)continue;
  char path[256];
  if(msia_file_path147(plan,i,path))return 0;
  const char *leaf=path;
  for(const char *scan=path;*scan;++scan)if(*scan=='/')leaf=scan+1;
  if(case8(leaf,request->component))continue;
  unsigned version[4]={0};
  if(w8_direct_import13(request)){
   if(leaf!=path+len8(plan->product_root)+1)return 0; /* The component resolver searches the package root. */
  }else if(!version1410(file->version,version)||memcmp(version,request->version,sizeof(version)))return 0;
  ++matches;
  plan->required_file1412=i+1;
 }
 return matches==1;
}
static unsigned service_component_plan1412(msia_plan147 *plan){
 char owner[39];const char *component=0;
 if(!win_component_owner1412(job8->product_root,owner,&component))return 0;
 if(!equal8(component,plan->code))return 13;
 copy8(plan->product_root,job8->product_root,sizeof(plan->product_root));
 return 0;
}
static unsigned previous_package1410(const msij147 *journal,const char *user,
                                     uint8_t shape[32],msip_session147 *properties,unsigned *machine){
 char cached[256];service_path147(cached,"/.EngacerMSI/source.msi");
 void *image=0;unsigned bytes=load8(cached,&image,WIN_MSI_SOURCE_MAX1412);
 if(!bytes)return 2;
 msia_plan147 *old=msia_prepare147(image,bytes);
 unsigned status=msi8_package_machine1412(machine);
 if(!status)status=service_component_plan1412(old);
 if(!status)status=msij_restore147(journal,old);
 if(!status){
  msia_cost147(old,user);
 if(old->file_count>256)fail8("Large MSI maintenance is unavailable.");
  status=msi8_update_shape1410(old->cabinet,shape);
 }
 if(!status){*properties=old->properties;old->properties=(msip_session147){0};}
 msia_close147(old);free8(image);
 return status;
}
typedef struct {msi8_table table;unsigned changes;} patch_table1412;
typedef struct {
 msi8_transform_target1412 target;
 patch_table1412 *tables;
 const msia_plan147 *installed;
 const msij147 *journal;
 const void *patch_source;
 const win_tx_file147 *repair_cache;
 uint8_t *covered;
 unsigned table_count,patch_bytes,apply,prepared;
} patch_review_context1412;
static unsigned patch_table_row1412(void *context,const msi8_transform_row1412 *row,
                                    const msi8_transform_text1412 text[32],unsigned codepage){
 patch_table1412 *staged=context;
 unsigned status=msi8_merge_transform_text1412(&staged->table,row,text,codepage);
 if(!status)++staged->changes;
 return status;
}
typedef struct {const char *name;uint8_t *bytes;unsigned size,used;} patch_base1412;
static int patch_base_chunk1412(void *context,const cab147_file *member,unsigned offset,
                                const void *bytes,unsigned count){
 patch_base1412 *base=context;
 if(case8(base->name,member->name))return 0;
 if(member->size!=base->size||offset!=base->used||count>base->size-offset)return 1;
 memcpy(base->bytes+offset,bytes,count);
 base->used+=count;
 return 0;
}
static unsigned patch_decode_delta1412(const msia_plan147 *plan,const char *name,
                                       const uint8_t *delta,unsigned delta_bytes,
                                       uint8_t *output,unsigned output_bytes){
 pa19_patch1412 patch;
 unsigned status=pa19_read1412(delta,delta_bytes,&patch);
 if(status)return status;
 if(patch.target_bytes!=output_bytes||patch.base_bytes>16u*1024u*1024u)return 13;
 msi8_blob blob=msi8_base_stream1412(plan->cabinet);
 cab147_archive *archive=0;
 if(cab147_open(blob,&archive))status=13;
 patch_base1412 base={.name=name,.size=patch.base_bytes};
 if(!status){
  unsigned matches=0;
  for(unsigned i=0;i<archive->count;++i)
   if(!case8(archive->files[i].name,name)&&archive->files[i].size==base.size)++matches;
  if(matches!=1)status=13;
  else if(!(base.bytes=alloc8(base.size?base.size:1)))status=8;
  else if(cab147_walk(archive,patch_base_chunk1412,&base)||base.used!=base.size)status=13;
  else status=pa19_decode1412(delta,delta_bytes,base.bytes,base.size,output,output_bytes);
 }
 if(base.bytes)free8(base.bytes);
 cab147_close(archive);
 if(blob.data)free8(blob.data);
 return status;
}
typedef struct {
 const cab147_archive *archive;
 const msia_plan147 *installed;
 win_tx_file147 *replacements;
 uint8_t **decoded_files,*delta_buffer;
 const uint8_t *delta_members;
 engine_sha256_context hash;
 unsigned decoded,status;
} patch_decode1412;
static int patch_verify_chunk1412(void *context,const cab147_file *member,unsigned offset,
                                  const void *bytes,unsigned count){
 patch_decode1412 *work=context;
 work->decoded+=count;
 unsigned index=(unsigned)(member-work->archive->files);
 win_tx_file147 *file=work->replacements+index;
 if(!file->flags)return 0;
 if(work->delta_members[index]){
  if(!offset){
   work->delta_buffer=alloc8(member->size?member->size:1);
   if(!work->delta_buffer){work->status=8;return 1;}
  }
  memcpy(work->delta_buffer+offset,bytes,count);
  if(offset+count!=member->size)return 0;
  uint8_t *decoded=work->decoded_files[index];
  work->status=patch_decode_delta1412(work->installed,member->name,work->delta_buffer,member->size,
                                     decoded,(unsigned)file->bytes);
  free8(work->delta_buffer);work->delta_buffer=0;
  if(work->status)return 1;
  engine_sha256(decoded,(unsigned)file->bytes,file->sha);
  return 0;
 }
 if(!offset)engine_sha256_init(&work->hash);
 if(!engine_sha256_update(&work->hash,bytes,count))return 1;
 return offset+count==member->size&&!engine_sha256_final(&work->hash,file->sha);
}
static unsigned patch_members1412(const cab147_archive *archive,const msi8_table *files,
                                   const msi8_table *patches,const patch_review_context1412 *review,
                                   win_tx_file147 *replacements,uint8_t *decoded_files[256],unsigned *replace_count){
 if(files->columns<4||!equal8(files->column[0].name,"File")||
    !equal8(files->column[3].name,"FileSize")||!(files->column[0].type&0x800)||
    (files->column[3].type&0x800))return 13;
 if(patches->rows&&(patches->columns<3||!equal8(patches->column[0].name,"File_")||
    !equal8(patches->column[2].name,"PatchSize")||!(patches->column[0].type&0x800)||
    (patches->column[2].type&0x800)))return 13;
 unsigned owned=0,delta_count=0;
 uint64_t delta_bytes=0;
 uint8_t delta_members[256]={0};
 for(unsigned member=0;member<archive->count;++member){
  const cab147_file *source=archive->files+member;
  unsigned matches=0;
  int32_t size=-1;
  for(unsigned row=0;row<files->rows;++row){
   if(case8(msi8_text(files,row,0),source->name))continue;
   ++matches;
   size=msi8_integer(files,row,3);
  }
  if(matches!=1||size<0)return 13;
  unsigned deltas=0,declared=0;
  for(unsigned row=0;row<patches->rows;++row){
   if(case8(msi8_text(patches,row,0),source->name))continue;
   ++declared;
   int32_t bytes=msi8_integer(patches,row,2);
   if(bytes>=0&&(unsigned)bytes==source->size)++deltas;
  }
  if(declared?deltas!=1:(unsigned)size!=source->size)return 13;
  win_tx_file147 *replacement=replacements+member;
  if(declared){
   delta_bytes+=(unsigned)size;
   if(delta_bytes>16u*1024u*1024u)return 1816;
   decoded_files[member]=alloc8(size?(unsigned)size:1);
   if(!decoded_files[member])return 8;
   delta_members[member]=1;
   ++delta_count;
  }
  if(review->repair_cache){
   const win_tx_file147 *record=0;
   unsigned index=0;
   unsigned status=msif_patch_target1412(review->installed,review->journal,source->name,&index,&record);
   if(status)return status;
   copy8(replacement->path,record->path,sizeof(replacement->path));
   replacement->bytes=(unsigned)size;
   replacement->flags=WIN_TX_PAYLOAD147;
   continue;
  }
  unsigned status=msif_check_patch_base1412(review->installed,review->journal,source->name,replacement->path);
  if(status!=2||declared){
   if(status)return status;
   ++owned;
   replacement->bytes=(unsigned)size;
   replacement->flags=WIN_TX_PAYLOAD147;
   ++*replace_count;
  }
 }
 patch_decode1412 work={.archive=archive,.installed=review->installed,.replacements=replacements,
                       .decoded_files=decoded_files,.delta_members=delta_members};
 unsigned walked=cab147_walk(archive,patch_verify_chunk1412,&work);
 if(work.delta_buffer)free8(work.delta_buffer);
 if(walked||work.decoded!=archive->bytes)return work.status?work.status:13;
 if(delta_count){print8("MSP reconstructed PA19 files: ");number8(delta_count);print8("\n");}
 print8("MSP decoded cabinet members: ");number8(archive->count);print8("\n");
 print8("MSP verified original private files: ");number8(owned);print8("\n");
 return 0;
}
static unsigned patch_media1412(const msi8_table *packages,const msi8_table *media,
                                const msi8_table *files,const msi8_table *patches,
                                patch_review_context1412 *review){
 if(!packages->rows)return 0;
 if(packages->columns!=2||media->columns<4||
    !equal8(packages->column[0].name,"PatchId")||!equal8(packages->column[1].name,"Media_")||
    !equal8(media->column[0].name,"DiskId")||!equal8(media->column[3].name,"Cabinet")||
    !(packages->column[0].type&0x800)||(packages->column[1].type&0x800)||
    (media->column[0].type&0x800)||!(media->column[3].type&0x800))return 13;
 char code[39];
 unsigned status=msi8_patch_code1412(code);
 if(status)return status;
 unsigned matches=0;
 int32_t disk=0;
 for(unsigned row=0;row<packages->rows;++row){
  if(case8(msi8_text(packages,row,0),code))continue;
  disk=msi8_integer(packages,row,1);
  ++matches;
 }
 if(matches!=1||disk<=0)return 13;
 const char *cabinet=0;
 for(unsigned row=0;row<media->rows;++row){
  if(msi8_integer(media,row,0)!=disk)continue;
  if(cabinet)return 13;
  cabinet=msi8_text(media,row,3);
 }
 if(!cabinet||cabinet[0]!='#'||!cabinet[1])return 50;
 msi8_blob file=msi8_stream(cabinet+1,0);
 cab147_archive *archive=0;
 unsigned opened=cab147_open(file,&archive);
 if(!opened){
  print8("MSP embedded cabinet members: ");number8(archive->count);print8("\n");
  win_tx_file147 *replacements=calloc8(archive->count,sizeof(*replacements));
  unsigned count=0;
  uint8_t *decoded_files[256]={0};
  status=replacements?patch_members1412(archive,files,patches,review,replacements,decoded_files,&count):8;
  if(!status&&review->repair_cache){
   char cache_code[39];
   memcpy(cache_code,review->repair_cache->path+sizeof(".EngacerMSI/")-1,38);cache_code[38]=0;
   if(case8(cache_code,code))status=13;
   for(unsigned i=0;!status&&i<archive->count;++i){
    const win_tx_file147 *record=0;
    unsigned index=0;
    status=msif_patch_target1412(review->installed,review->journal,archive->files[i].name,&index,&record);
    if(status)break;
    if(record->bytes==replacements[i].bytes&&!memcmp(record->sha,replacements[i].sha,32))
     review->covered[index]=1;
    else replacements[i].flags=0;
   }
   if(!status)status=msif_repair_patch_files1412(archive,replacements,decoded_files);
  }else if(!status&&count==archive->count){
   win_tx_file147 cache={.bytes=review->patch_bytes,.flags=WIN_TX_PATCH_CACHE1412};
   copy8(cache.path,".EngacerMSI/",sizeof(cache.path));
   for(unsigned i=0;code[i];++i)if(code[i]>='a'&&code[i]<='f')code[i]-=32;
   append8(cache.path,code,sizeof(cache.path));append8(cache.path,".msp",sizeof(cache.path));
   memcpy(cache.sha,job8->source_sha147,sizeof(cache.sha));
   msij147 *next=0;
   status=msij_prepare_patch1412(review->journal,&cache,replacements,count,&next);
   if(!status){
    print8("MSP prepared replacement journal records: ");number8(count);print8("\n");
    review->prepared=1;
    if(review->apply){
     status=msif_stage_patch1412(archive,replacements,decoded_files,review->patch_source,review->patch_bytes,
                                review->journal,next);
     if(!status){
      int64_t publish=(int64_t)sys8(W8_SYS_MAINTAIN1410,3,0,0,0,0);
      if(publish<0)status=(unsigned)-publish;
     }
    }
   }
   msij_close147(next);
  }
  for(unsigned i=0;i<archive->count;++i)if(decoded_files[i])free8(decoded_files[i]);
  if(replacements)free8(replacements);
  cab147_close(archive);
 }
 if(file.data)free8(file.data);
 return opened==CAB147_MEMORY?8:opened?13:status;
}
static unsigned patch_match_open1412(void *context){
 patch_review_context1412 *review=context;
 const msi8_transform_target1412 *target=&review->target;
 unsigned status=msi8_patch_target1412(target->product);
 if(status)return status;
 const unsigned capacity=255;
 msi8_transform1412 *transforms=alloc8(capacity*sizeof(*transforms));
 if(!transforms)return 8;
 unsigned count=0,pair=0;
 status=msi8_patch_transforms1412(transforms,capacity,&count);
 if(!status)status=msi8_patch_pair1412(transforms,count,target,&pair);
 if(!status){
  print8("MSP transform pair for the selected installed product: ");
  print8(transforms[pair].name);print8(" and ");print8(transforms[pair+1].name);print8("\n");
  for(unsigned i=pair;!status&&i<=pair+1;++i){
   for(unsigned table=0;!status&&table<review->table_count;++table){
    patch_table1412 *staged=review->tables+table;
    if(!staged->table.columns)
     status=msi8_transform_new_schema1412(transforms[i].name,&staged->table);
    if(!status&&staged->table.columns)
     status=msi8_visit_transform_table1412(transforms[i].name,&staged->table,
                                          patch_table_row1412,staged);
   }
  }
 }
 if(!status)status=patch_media1412(&review->tables[4].table,&review->tables[2].table,
                                  &review->tables[1].table,&review->tables[3].table,review);
 free8(transforms);
 return status;
}
static unsigned patch_review1412(const void *source,unsigned bytes,
                                const msia_plan147 *installed,const msij147 *journal,
                                const win_tx_file147 *repair_cache,uint8_t covered[256]){
 const msip_session147 *properties=&installed->properties;
 uint8_t digest[32];
 engine_sha256(source,bytes,digest);
 if(memcmp(repair_cache?repair_cache->sha:job8->source_sha147,digest,sizeof(digest)))return 13;
 msi8_transform_target1412 target={
  .product=msip_get147(properties,"ProductCode"),
  .upgrade=msip_get147(properties,"UpgradeCode")
 };
 unsigned version[4]={0};
 if(!version1410(msip_get147(properties,"ProductVersion"),version))return 13;
 memcpy(target.version,version,sizeof(target.version));
 const char *language=msip_get147(properties,"ProductLanguage");
 for(;*language;++language){
  if(*language<'0'||*language>'9')return 13;
  target.language=target.language*10+(unsigned)(*language-'0');
  if(target.language>65535)return 13;
 }
 const char *names[]={"Property","File","Media","Patch","PatchPackage"};
 const unsigned table_count=sizeof(names)/sizeof(*names);
 patch_table1412 tables[sizeof(names)/sizeof(*names)]={0};
 for(unsigned i=0;i<table_count;++i)tables[i].table=msi8_table_open(names[i]);
 patch_review_context1412 review={.target=target,.tables=tables,.installed=installed,
                                  .journal=journal,.patch_source=source,.repair_cache=repair_cache,.covered=covered,
                                  .table_count=table_count,.patch_bytes=bytes,
                                  .apply=equal8(job8->arguments,W8_PATCH_APPLY_ARGUMENT1412)};
 unsigned status=msi8_read_patch1412(source,bytes,patch_match_open1412,&review);
 if(!status&&review.apply&&!review.prepared)status=50;
 if(!status&&!review.apply&&review.prepared)job8->profile147=W8_PROFILE_MSP1412;
 if(!status){
  for(unsigned i=0;i<table_count;++i){
   if(!tables[i].changes)continue;
   print8("MSP staged ");print8(names[i]);print8(" changes: ");number8(tables[i].changes);print8("\n");
  }
  msi8_table *properties=&tables[0].table;
  if(tables[0].changes)for(unsigned row=0;row<properties->rows;++row){
   if(!equal8(msi8_text(properties,row,0),"ProductVersion"))continue;
   print8("MSP staged product version: ");print8(msi8_text(properties,row,1));print8("\n");
   break;
  }
 }
 for(unsigned i=0;i<table_count;++i)if(tables[i].table.data.data)free8(tables[i].table.data.data);
 return status;
}
static unsigned patch_review_installed1412(const void *source,unsigned bytes,const msij147 *journal,const char *user){
 char cached[256];service_path147(cached,"/.EngacerMSI/source.msi");
 void *image=0;unsigned size=load8(cached,&image,WIN_MSI_SOURCE_MAX1412);
 if(!size)return 2;
 msia_plan147 *installed=msia_prepare147(image,size);
 unsigned status=service_component_plan1412(installed);
 if(!status)status=msij_restore147(journal,installed);
 if(!status){
  msia_cost147(installed,user);
 if(installed->file_count>256)fail8("Large MSI maintenance is unavailable.");
  status=patch_review1412(source,bytes,installed,journal,0,0);
 }
 msia_close147(installed);
 free8(image);
 return status;
}
static unsigned repair_patch_cache1412(const msia_plan147 *installed,const msij147 *journal,
                                       uint8_t covered[256]){
 for(unsigned at=sizeof(win_tx_header147);at<journal->bytes;){
  const win_tx_record147 *record=(const void*)(journal->data+at);
  const win_tx_file147 *file=(const void*)(record+1);
  if(record->type==WIN_TX_FILE147&&file->flags==WIN_TX_PATCH_CACHE1412){
   char tail[257],path[256];
   tail[0]='/';copy8(tail+1,file->path,sizeof(tail)-1);
   service_path147(path,tail);
   void *source=0;
   unsigned bytes=load8(path,&source,WIN_MSI_SOURCE_MAX1412);
   if(!bytes)return 2;
   unsigned status=bytes==file->bytes?patch_review1412(source,bytes,installed,journal,file,covered):13;
   free8(source);
   if(status)return status;
  }
  at+=record->bytes;
 }
 return 0;
}
static unsigned read_msi_source147(void *context,uint64_t offset,void *out,unsigned bytes){
 int handle=*(const int *)context;
 return offset<=INT64_MAX&&bytes<=4096&&
        seek8(handle,(int64_t)offset,0)==(int64_t)offset&&read8(handle,out,bytes)==(int)bytes;
}

static unsigned digest_msi_source147(int handle,unsigned bytes,uint8_t digest[32]){
 engine_sha256_context hash;
 uint8_t buffer[4096];
 if(seek8(handle,0,0)!=0)return 0;
 engine_sha256_init(&hash);
 while(bytes){
  unsigned count=bytes>sizeof(buffer)?sizeof(buffer):bytes;
  if(read8(handle,buffer,count)!=(int)count||!engine_sha256_update(&hash,buffer,count))return 0;
  bytes-=count;
 }
 return read8(handle,buffer,1)==0&&engine_sha256_final(&hash,digest);
}
/* This worker runs InstallExecuteSequence only. The desktop review is not an
 * MSI UI sequence. Consume first-sequence assignments once per fresh session,
 * after AppSearch and before costing, so later passes cannot replay them. */
/* Apply immediate properties in the interval following CostFinalize once,
 * before dependent registry/shortcut planning. Leave other schedules alone. */
static void cost_properties147(msia_plan147 *p){
 unsigned after=0,kept=0;
 for(unsigned i=0;i<p->action_count;++i){
  msia_action147 a=p->actions[i];
  if(after&&a.kind==MSIA_PROPERTY147&&a.sequence>after){
   if(msia_property_action147(p,i))fail8("Invalid MSI property following directory costing.");
   continue;
  }
  after=equal8(a.name,"CostFinalize")?a.sequence:0;
  p->actions[kept++]=a;
 }
 p->action_count=kept;
}

static void first_properties147(msia_plan147*p){
 unsigned search=0,cost=0,kept=0,applied=0,skipped=0;
 for(unsigned i=0;i<p->action_count;i++){
  msia_action147*a=p->actions+i;
  if(equal8(a->name,"AppSearch"))search=a->sequence;
  if(equal8(a->name,"CostInitialize"))cost=a->sequence;
 }
 for(unsigned i=0;i<p->action_count;i++){
  msia_action147 a=p->actions[i];
  if(a.kind!=MSIA_FIRST_PROPERTY147){p->actions[kept++]=a;continue;}
  if(a.sequence<=search||!cost||a.sequence>=cost)
   fail8("First-sequence MSI properties require the interval after search and before costing.");
  for(unsigned j=0;j<kept;j++)if(p->actions[j].kind)
   fail8("Unsupported custom action before a first-sequence property.");
  int condition=msia_condition147(p,a.condition);
  if(condition==MSIC_ERROR147)fail8("Invalid first-sequence MSI condition.");
  if(condition==MSIC_FALSE147){skipped++;continue;}
  char value[4097];
  /* No file, component or environment resolution in the pre-cost phase. */
  if(msip_format147(&p->properties,equal8(a.target,"{}")?"":a.target,value,sizeof(value),0,0)||
     msip_set147(&p->properties,a.source,value))
   fail8("Invalid first-sequence MSI property assignment.");
  applied++;
 }
 p->action_count=kept;
 if(applied||skipped){
  print8("MSI first-sequence properties applied: ");number8(applied);
  print8(" skipped: ");number8(skipped);print8("\n");
 }
}

static void metadata_service147(msia_plan147*p,unsigned database){
 if(job8->command!=W8_INSTALL&&job8->command!=W8_UPDATE1410)memcpy(job8->source_sha147,p->source_sha256,32);job8->profile147=0;if(job8->command==W8_PREVIEW){unsigned admission=msia_admit147(p);if(!admission)job8->profile147=W8_PROFILE_GENERIC147;else{print8("MSI read-only admission status: ");number8(admission);print8("\n");}}
 copy8(job8->product,p->product,sizeof(job8->product));copy8(job8->version,p->version,sizeof(job8->version));copy8(job8->publisher,p->publisher,sizeof(job8->publisher));copy8(job8->code,p->code,sizeof(job8->code));job8->files=p->selected_files;job8->total_bytes=p->selected_bytes;job8->features=p->feature_count;job8->registry=table_count147(database,"Registry");job8->shortcuts=table_count147(database,"Shortcut");
}
#ifndef ENGINE_MSIX_PUBLISHERS
#define ENGINE_MSIX_PUBLISHERS {{0}}
#endif
static const uint8_t msix_publishers1412[][32]=ENGINE_MSIX_PUBLISHERS;
__declspec(dllimport) int FileTimeToSystemTime(const uint64_t*,uint16_t[8]);
static uint64_t appx_utc1412(void) {
 uint64_t time=sys8(W8_SYS_TIME,1,0,0,0,0);
 uint16_t utc[8];
 if(!time||!FileTimeToSystemTime(&time,utc))return 0;
 return ((((uint64_t)utc[0]*100+utc[1])*100+utc[3])*100+utc[4])*10000+utc[5]*100+utc[6];
}
static void appx_version1412(const appx_identity1412 *identity,char version[32]){
 unsigned out=0;
 for(unsigned i=0;i<4;++i){
  if(i)version[out++]='.';
  char digits[5];
  unsigned count=0,value=identity->version[i];
  do{digits[count++]=(char)('0'+value%10);value/=10;}while(value);
  while(count)version[out++]=digits[--count];
 }
 version[out]=0;
}
static unsigned install_appx1412(const appx_install_plan1412 *plan,const void *source,
                                 unsigned bytes,void *payload,size_t capacity,
                                 const uint8_t digest[32]){
 const appx_identity1412 *identity=&plan->desktop.identity;
 char root[256],alias[256]="C:\\Program Files\\",version[32];
 char owner[39];
 unsigned framework=!plan->desktop.executable[0];
 if(framework&&job8->dependency_requirement1412.error)return 50;
 unsigned valid=framework?
  win_component_owner1412(job8->product_root,owner,0)&&
    win_component_make1412(root,sizeof(root),owner,plan->desktop.code):
  win_product_make147(root,sizeof(root),plan->desktop.code);
 if(!valid||!equal8(root,job8->product_root)||
    memcmp(digest,job8->source_sha147,32)||len8(identity->publisher)>=sizeof(job8->publisher))return 13;
 append8(alias,identity->name,sizeof(alias));
 appx_version1412(identity,version);
 msij147 *journal=msij_create_bundle1412(root,plan->desktop.code,alias,identity->name,version,
                                        identity->publisher,digest,"");
 if(!journal)return 8;
 char pending[256],ready[256],product[256];
 service_path147(pending,"/.EngacerMSI/transaction.bin");
 service_path147(ready,WIN_TX_READY1412);
 service_path147(product,"/product.bin");
 int64_t result=(int64_t)sys8(W8_SYS_ALIAS147,(uintptr_t)alias,0,0,0,0);
 unsigned status=result<0?(unsigned)-result:0;
 if(!status)status=msif_stage_appx1412(plan,journal,source,bytes,payload,capacity);

 if(!status)status=msif_promote_appx1412(journal);
 if(!status)status=msif_verify147(journal);
 if(!status){
  result=(int64_t)sys8(W8_SYS_MOVE,(uintptr_t)pending,(uintptr_t)ready,2,0,0);
  if(result<0)status=(unsigned)-result;
 }
 if(!status){
  result=(int64_t)sys8(W8_SYS_MOVE,(uintptr_t)ready,(uintptr_t)product,2,0,0);
  if(result<0)status=(unsigned)-result;
 }
 msij_close147(journal);
 return status;
}
static unsigned update_appx1412(const appx_install_plan1412 *plan,const msij147 *old,
                                const void *source,unsigned bytes,void *payload,size_t capacity,
                                const uint8_t digest[32]){
 const win_tx_header147 *before=(const void*)old->data;
 const appx_identity1412 *identity=&plan->desktop.identity;
 char version[32];
 appx_version1412(identity,version);
 if(!!before->dependency_owner[0]!=!plan->desktop.executable[0]||
    !equal8(before->code,plan->desktop.code)||!equal8(before->product,identity->name)||
    !equal8(before->publisher,identity->publisher)||!newer1410(before->version,version)||
    memcmp(digest,job8->source_sha147,32))return 13;
 msij147 *next=msij_create_bundle1412(job8->product_root,before->code,before->alias,
                                     before->product,version,before->publisher,digest,"");
 if(!next)return 8;
 unsigned status=msif_update_appx1412(plan,old,next,source,bytes,payload,capacity,digest);
 msij_close147(next);
 return status;
}
static unsigned appx_source1412(const char *source){
 unsigned length=len8(source);
 return length>=5&&(!case8(source+length-5,".msix")||!case8(source+length-5,".appx"));
}
static unsigned appx_buffers1412(const void *source,unsigned bytes,size_t *largest,
                                 size_t *map_bytes,size_t *signature_bytes){
 appx_archive1412 archive;
 unsigned status=13;
 *largest=1;*map_bytes=0;*signature_bytes=0;
 if(appx_open1412(&archive,source,bytes)&&archive.remaining<=256){
  status=0;
  while(archive.remaining){
   appx_member1412 member;
   if(!appx_next1412(&archive,&member)){status=13;break;}
   if(equal8(member.name,"AppxBlockMap.xml"))*map_bytes=member.bytes;
   if(equal8(member.name,"AppxSignature.p7x"))*signature_bytes=member.bytes;
   if(member.bytes>*largest)*largest=member.bytes;
  }
 }
 if(!status&&(!*map_bytes||*map_bytes>1024u*1024u||*largest>WIN_MSI_SOURCE_MAX1412))status=13;
 return status;
}
static int appx_trust1412(const void *source,unsigned bytes,const appx_identity1412 *identity,
                          void *payload,size_t capacity,size_t signature_bytes){
 size_t envelope_capacity=signature_bytes?signature_bytes:1;
 if(envelope_capacity>1024u*1024u)return -1;
 void *envelope=alloc8(envelope_capacity);
 if(!envelope)return -1;
 size_t pins=sizeof(msix_publishers1412)/sizeof(*msix_publishers1412)-1;
 int signature=appx_check_signature_policy1412(source,bytes,identity->publisher,envelope,envelope_capacity,
                   payload,capacity,msix_publishers1412+1,pins,pins?appx_utc1412():0);
 free8(envelope);
 return signature;
}
#define APPX_GRAPH_LIMIT1412 W8_FRAMEWORK_GRAPH_LIMIT1412
#define APPX_GRAPH_DEPTH1412 6
typedef struct {
 const char *active[APPX_GRAPH_DEPTH1412];
 appx_identity1412 *selected;
 w8_framework_review1412 *review;
 char (*libraries)[64];
 engine_sha256_context receipt;
 uint64_t file_bytes;
 unsigned visits,blocked,count,library_count;
} appx_review_graph1412;

#define APPX_GRAPH_LIBRARY_LIMIT1412 ((APPX_GRAPH_LIMIT1412+1u)*256u)

static unsigned framework_libraries1412(const void *source,unsigned bytes,appx_review_graph1412 *graph){
 appx_archive1412 archive;
 if(!appx_open1412(&archive,source,bytes))return 0;
 while(archive.remaining){
  appx_member1412 member;
  if(!appx_next1412(&archive,&member))return 0;
  const unsigned length=len8(member.name);
  if(length<=4||case8(member.name+length-4,".dll")||!appx_member_payload1412(&member))continue;
  unsigned nested=0;
  for(unsigned i=0;i<length;++i)if(member.name[i]=='/')nested=1;
  if(nested)continue;
  for(unsigned i=0;i<graph->library_count;++i)if(!case8(graph->libraries[i],member.name)){
   print8("  Conflicting private framework DLL: ");print8(member.name);print8(".\n");
   return 0;
  }
  if(length>=sizeof(*graph->libraries)||graph->library_count==APPX_GRAPH_LIBRARY_LIMIT1412)return 0;
  copy8(graph->libraries[graph->library_count++],member.name,sizeof(*graph->libraries));
 }
 return 1;
}

static uint64_t framework_file_bytes1412(const void *source,unsigned bytes){
 appx_archive1412 archive;
 if(!appx_open1412(&archive,source,bytes))return 0;
 uint64_t total=((uint64_t)bytes+4095u)&~UINT64_C(4095);
 while(archive.remaining){
  appx_member1412 member;
  if(!appx_next1412(&archive,&member))return 0;
  if(appx_member_payload1412(&member))
   total+=((uint64_t)(member.bytes?member.bytes:1)+4095u)&~UINT64_C(4095);
 }
 return total;
}

static uint64_t appx_install_bytes1412(uint64_t file_bytes,unsigned files){
 const uint64_t journal=sizeof(win_tx_header147)+(files+1u)*
                        (sizeof(win_tx_record147)+sizeof(win_tx_file147));
 return file_bytes+((journal+4095u)&~UINT64_C(4095));
}

static void appx_review_framework1412(const char *package,const appx_identity1412 *requirement,
                                       appx_review_graph1412 *graph,unsigned depth){
 char version[32];
 appx_version1412(requirement,version);
 print8("MSIX framework dependency: ");print8(requirement->name);
 print8(" (minimum ");print8(version);print8("), publisher ");
 print8(requirement->publisher);print8("\n");
 if(depth>=APPX_GRAPH_DEPTH1412||graph->visits>=APPX_GRAPH_LIMIT1412){
  if(graph->visits<=APPX_GRAPH_LIMIT1412)print8("  Local candidate: dependency graph exceeds review limits.\n");
  graph->visits=APPX_GRAPH_LIMIT1412+1;
  graph->blocked=1;
  return;
 }
 ++graph->visits;
 for(unsigned i=0;i<depth;++i)if(!case8(graph->active[i],requirement->name)){
  print8("  Local candidate: dependency cycle.\n");
  graph->blocked=1;
  return;
 }
 for(unsigned i=0;i<graph->count;++i){
  const appx_identity1412 *selected=graph->selected+i;
  if(case8(selected->name,requirement->name))continue;
  const appx_dependencies1412 framework={.framework=1};
  if(appx_framework_matches1412(requirement,selected,&framework))
   print8("  Local candidate: reuses the already verified framework.\n");
  else{
   print8("  Local candidate: conflicts with a previously verified requirement.\n");
   graph->blocked=1;
  }
  return;
 }
 graph->active[depth]=requirement->name;
 char path[256];
 unsigned directory=len8(package);
 while(directory&&package[directory-1]!='/')--directory;
 if(!directory||directory+len8(requirement->name)+sizeof(".msix")>sizeof(path)){
  print8("  Local candidate: package path exceeds the supported bound.\n");
  graph->blocked=1;
  return;
 }
 memcpy(path,package,directory);
 path[directory]=0;
 append8(path,requirement->name,sizeof(path));
 append8(path,".msix",sizeof(path));
 if(!case8(path,package)){
  print8("  Local candidate: dependency cycle.\n");
  graph->blocked=1;
  return;
 }
 void *source=0;
 unsigned bytes=load8(path,&source,WIN_MSI_SOURCE_MAX1412);
 if(!bytes){
  if(source)free8(source);
  print8("  Local candidate: missing or unreadable.\n");
  graph->blocked=1;
  return;
 }
 size_t largest,map_bytes,signature_bytes;
 const char *result="invalid package";
 int signature=-1;
 appx_identity1412 candidate;
 uint8_t digest[32];
 uint64_t file_bytes=0,install_bytes=0;
 unsigned installable=0;
 appx_dependencies1412 manifest;
 if(!appx_buffers1412(source,bytes,&largest,&map_bytes,&signature_bytes)){
  void *map=alloc8(map_bytes),*payload=alloc8(largest);
  if(map&&payload&&appx_verify_dependencies1412(source,bytes,map,map_bytes,payload,largest,&candidate,&manifest)){
   if(appx_framework_matches1412(requirement,&candidate,&manifest)){
    signature=appx_trust1412(source,bytes,&candidate,payload,largest,signature_bytes);
    result=signature==2?"identity matches and publisher is trusted":
           signature<0?"identity matches but signature verification failed":
                       "identity matches but publisher is not trusted";
    if(signature==2){
     appx_install_plan1412 plan;
     installable=len8(candidate.publisher)<sizeof(job8->publisher)&&
                 appx_plan_framework1412(source,bytes,map,map_bytes,payload,largest,&plan);
     if(installable){
      engine_sha256(source,bytes,digest);
      file_bytes=framework_file_bytes1412(source,bytes);
      install_bytes=appx_install_bytes1412(file_bytes,plan.files);
      if(!framework_libraries1412(source,bytes,graph))graph->blocked=1;
     }else result="trusted publisher but unsupported framework layout";
    }
   }else result="framework identity or minimum version does not match";
  }
  if(payload)free8(payload);
  if(map)free8(map);
 }
 free8(source);
 print8("  Local candidate: ");print8(result);print8(".\n");
 if(!installable)graph->blocked=1;
 /* Unsigned candidates may be inspected for diagnostics. Invalid signatures
  * stop traversal, and only trusted candidates can satisfy the review. */
 if(signature>=0)
  for(unsigned i=0;i<manifest.count&&graph->visits<=APPX_GRAPH_LIMIT1412;++i)
   appx_review_framework1412(path,manifest.packages+i,graph,depth+1);
 if(installable){
  w8_framework_choice1412 *choice=graph->review->choices+graph->count;
  graph->selected[graph->count++]=candidate;
  copy8(choice->source_leaf,path+directory,sizeof(choice->source_leaf));
  appx_identity_code1412(&candidate,choice->code);
  memcpy(choice->digest,digest,sizeof(choice->digest));
  choice->install_bytes=install_bytes;
  if(!engine_sha256_update(&graph->receipt,digest,sizeof(digest)))graph->blocked=1;
  graph->file_bytes+=file_bytes;
 }
}
static unsigned installed_appx_manifest1412(const char *root,const msij147 *journal,
                                                  appx_identity1412 *identity,appx_dependencies1412 *manifest){
 const win_tx_header147 *header=(const void*)journal->data;
 const win_tx_file147 *owned=0;
 for(unsigned at=sizeof(*header);at<journal->bytes;){
  const win_tx_record147 *record=(const void*)(journal->data+at);
  const win_tx_file147 *file=(const void*)(record+1);
  if(record->type==WIN_TX_FILE147&&file->flags==WIN_TX_PAYLOAD147&&
     equal8(file->path,"Package/AppxManifest.xml"))owned=file;
  at+=record->bytes;
 }
 if(!owned||owned->bytes>1024u*1024u)return 0;
 char path[256];
 copy8(path,root,sizeof(path));
 append8(path,"/Package/AppxManifest.xml",sizeof(path));
 void *data=0;
 unsigned bytes=load8(path,&data,1024u*1024u);
 if(!bytes){if(data)free8(data);return 0;}
 uint8_t digest[32];
 engine_sha256(data,bytes,digest);
 unsigned ok=bytes==owned->bytes&&!memcmp(owned->sha,digest,32)&&
  appx_read_dependencies1412(data,bytes,identity,manifest)&&
  equal8(identity->name,header->product)&&equal8(identity->publisher,header->publisher);
 free8(data);
 if(!ok)return 0;
 char version[32];
 appx_version1412(identity,version);
 return equal8(version,header->version);
}
static unsigned installed_framework1412(const char *root,const appx_identity1412 *required,
                                         appx_dependencies1412 *manifest){
 char path[256];
 copy8(path,root,sizeof(path));
 append8(path,"/product.bin",sizeof(path));
 msij147 *journal=msij_read147(path,root,job8->user_root);
 if(!journal)return 0;
 appx_identity1412 identity;
 unsigned ok=msir_is_appx1412(journal)&&installed_appx_manifest1412(root,journal,&identity,manifest)&&
             appx_framework_matches1412(required,&identity,manifest);
 msij_close147(journal);
 return ok;
}
static unsigned installed_frameworks_ready1412(const char *directory,const appx_dependencies1412 *manifest,
                                                const char **active,unsigned depth,unsigned *remaining){
 if(!manifest->count)return 1;
 if(depth==APPX_GRAPH_DEPTH1412)return 0;
 for(unsigned i=0;i<manifest->count;++i){
  const appx_identity1412 *required=manifest->packages+i;
  if(!*remaining)return 0;
  --*remaining;
  for(unsigned j=0;j<depth;++j)if(!case8(active[j],required->name))return 0;
  active[depth]=required->name;
  w8_file_info info;
  int64_t cursor=0;
  unsigned found=0;
  appx_dependencies1412 nested;
  while((cursor=(int64_t)sys8(W8_SYS_ENUM,(uintptr_t)directory,(uintptr_t)&info,cursor,0,0))>0){
   if(info.kind!=2||!win_product_guid147(info.name,1))continue;
   char root[256];
   copy8(root,directory,sizeof(root));
   append8(root,"/",sizeof(root));
   append8(root,info.name,sizeof(root));
   if(equal8(root,job8->product_root)||!installed_framework1412(root,required,&nested))continue;
   if(found||!installed_frameworks_ready1412(directory,&nested,active,depth+1,remaining))return 0;
   found=1;
  }
  if(!found)return 0;
 }
 return 1;
}
static unsigned framework_sibling_directory1412(char directory[256]){
 char owner[39];
 if(!win_component_owner1412(job8->product_root,owner,0))return 0;
 const unsigned length=WIN_PRODUCT_ROOT_BYTES147+sizeof(WIN_COMPONENT_DIR1412)-2;
 memcpy(directory,job8->product_root,length);
 directory[length]=0;
 return 1;
}
static unsigned app_has_component_directories1412(void){
 if(!win_product_root147(job8->product_root))return 0;
 char directory[256];
 service_path147(directory,"/Dependencies");
 w8_file_info info;
 if(stat8(directory,&info))return 0;
 if(info.kind!=2)return 0;
 int64_t cursor=0;
 while((cursor=(int64_t)sys8(W8_SYS_ENUM,(uintptr_t)directory,(uintptr_t)&info,cursor,0,0))>0){
  if(info.kind==2&&win_product_guid147(info.name,1))return 1;
  if(info.kind==1&&len8(info.name)==43&&equal8(info.name+38,".done")){
   info.name[38]=0;
   if(win_product_guid147(info.name,1))return 1;
  }
 }
 return cursor<0;
}
static unsigned appx_requires_framework1412(const char *root,const msij147 *journal,const win_tx_header147 *framework){
 if(!msir_is_appx1412(journal))return 0;
 appx_identity1412 identity;
 appx_dependencies1412 manifest;
 if(!installed_appx_manifest1412(root,journal,&identity,&manifest))return 1;
 for(unsigned i=0;i<manifest.count;++i)
  if(!case8(manifest.packages[i].name,framework->product)&&
     equal8(manifest.packages[i].publisher,framework->publisher))return 1;
 return 0;
}
static unsigned framework_required1412(const msij147 *target){
 char directory[256];
 if(!framework_sibling_directory1412(directory))return 0;
 const win_tx_header147 *header=(const void*)target->data;
 char owner[256],registration[256];
 memcpy(owner,directory,WIN_PRODUCT_ROOT_BYTES147);owner[WIN_PRODUCT_ROOT_BYTES147]=0;
 copy8(registration,owner,sizeof(registration));append8(registration,"/product.bin",sizeof(registration));
 w8_file_info info;
 if(!stat8(registration,&info)){
  msij147 *application=msij_read147(registration,owner,job8->user_root);
  unsigned required=application?appx_requires_framework1412(owner,application,header):0;
  if(!application){
   uint64_t magic=0;
   int handle=open8(registration,0);
   if(handle>=0){(void)read8(handle,&magic,sizeof(magic));close8(handle);}
   required=magic!=UINT64_C(0x31494d38574f53); /* Legacy MSI has no AppX manifest. */
  }
  msij_close147(application);
  if(required)return 1;
 }
 int64_t cursor=0;
 while((cursor=(int64_t)sys8(W8_SYS_ENUM,(uintptr_t)directory,(uintptr_t)&info,cursor,0,0))>0){
  if(info.kind!=2||!win_product_guid147(info.name,1))continue;
  char root[256],path[256];
  copy8(root,directory,sizeof(root));append8(root,"/",sizeof(root));append8(root,info.name,sizeof(root));
  if(equal8(root,job8->product_root))continue;
  copy8(path,root,sizeof(path));append8(path,"/product.bin",sizeof(path));
  msij147 *sibling=msij_read147(path,root,job8->user_root);
  if(!sibling){if(!stat8(path,&info))return 1;continue;}
  unsigned required=appx_requires_framework1412(root,sibling,header);
  msij_close147(sibling);
  if(required)return 1;
 }
 return cursor<0;
}
static unsigned service_appx1412(const char *path,const msij147 *recovery) {
 progress8(2,"Reading the selected MSIX or AppX package.");
 void *source=0;
 unsigned bytes=load8(path,&source,WIN_MSI_SOURCE_MAX1412);
 if(!bytes)fail8("The package is missing or exceeds 16 MiB.");
 size_t largest,map_bytes,signature_bytes;
 unsigned status=appx_buffers1412(source,bytes,&largest,&map_bytes,&signature_bytes);
 appx_identity1412 identity;
 appx_dependencies1412 dependencies;
 int signed_package=0,planned=0;
 unsigned chain_app=0;
 appx_install_plan1412 plan;
 uint8_t digest[32],reviewed_package[32];
 uint64_t reviewed_install_bytes=0;
 appx_review_graph1412 graph={0};
 if(!status){
  void *map=alloc8(map_bytes),*payload=alloc8(largest);
  status=!map||!payload?8:appx_verify_dependencies1412(source,bytes,map,map_bytes,payload,largest,&identity,&dependencies)?0:13;
  if(!status){
   signed_package=appx_trust1412(source,bytes,&identity,payload,largest,signature_bytes);
   if(signed_package<0)status=13;
  }
  if(!status&&(signed_package==2||(job8->command==W8_REPAIR1410&&signed_package==1))&&len8(identity.publisher)<sizeof(job8->publisher)){
   chain_app=!dependencies.framework&&dependencies.count&&
    (job8->command==W8_PREVIEW||job8->command==W8_REPAIR1410||job8->command==W8_UPDATE1410||
     (job8->command==W8_INSTALL&&
                                 equal8(job8->arguments,W8_FRAMEWORK_CHAIN_APP1412)));
   planned=dependencies.framework?
    appx_plan_framework1412(source,bytes,map,map_bytes,payload,largest,&plan):
    chain_app?appx_plan_desktop_chain1412(source,bytes,map,map_bytes,payload,largest,&plan):
              appx_plan_desktop1412(source,bytes,map,map_bytes,payload,largest,&plan);
   if(planned)engine_sha256(source,bytes,digest);
  }
  if(!status&&planned&&dependencies.count&&
     ((dependencies.framework&&job8->command!=W8_PREVIEW)||
      (chain_app&&(job8->command==W8_REPAIR1410||job8->command==W8_UPDATE1410)))){
   char directory[256];
   const char *active[APPX_GRAPH_DEPTH1412]={identity.name};
   unsigned remaining=APPX_GRAPH_LIMIT1412;
   unsigned have_directory=1;
   if(dependencies.framework)have_directory=framework_sibling_directory1412(directory);
   else service_path147(directory,"/Dependencies");
   if(!have_directory||
      !installed_frameworks_ready1412(directory,&dependencies,active,1,&remaining)){
    status=50;
    copy8(job8->message,"Install the required matching frameworks for this app before continuing.",sizeof(job8->message));
   }
  }
  if(!status&&recovery&&job8->command==W8_REPAIR1410){
   status=planned?msif_repair_appx1412(&plan,recovery,source,bytes,payload,largest,digest):13;
   if(!status)progress8(100,"Repaired and verified the private MSIX desktop application.");
   else copy8(job8->message,"The saved MSIX package could not repair this installation.",sizeof(job8->message));
  }
  if(!status&&recovery&&job8->command==W8_UPDATE1410){
   status=planned?update_appx1412(&plan,recovery,source,bytes,payload,largest,digest):13;
   if(!status)progress8(100,"Updated and verified the private MSIX desktop application.");
   else copy8(job8->message,"The MSIX update could not be verified and applied.",sizeof(job8->message));
  }
  if(!status&&job8->command==W8_INSTALL){
   status=planned?install_appx1412(&plan,source,bytes,payload,largest,digest):50;
   if(!status)progress8(100,"Installed and verified the private MSIX desktop application.");
   else copy8(job8->message,"The private MSIX installation could not finish.",sizeof(job8->message));
  }
  if(!status&&job8->command==W8_PREVIEW&&dependencies.count){
   engine_sha256(source,bytes,reviewed_package);
   if(planned)reviewed_install_bytes=appx_install_bytes1412(framework_file_bytes1412(source,bytes),plan.files);
   graph.libraries=calloc8(APPX_GRAPH_LIBRARY_LIMIT1412,sizeof(*graph.libraries));
   if(graph.libraries&&planned&&dependencies.framework&&
      !framework_libraries1412(source,bytes,&graph))graph.blocked=1;
  }
  if(payload)free8(payload);
  if(map)free8(map);
 }
 free8(source);
 if(job8->command==W8_INSTALL||recovery)return status;
 if(status){
  copy8(job8->message,signed_package<0?"MSIX/AppX review could not verify the publisher signature.":"MSIX/AppX review could not verify the x64 identity and payload block map.",sizeof(job8->message));
  return status;
 }
 if(planned){
  char version[32];
  appx_version1412(&identity,version);
  job8->profile147=dependencies.framework?W8_PROFILE_FRAMEWORK1412:W8_PROFILE_APPX1412;
  copy8(job8->product,identity.name,sizeof(job8->product));
  copy8(job8->publisher,identity.publisher,sizeof(job8->publisher));
  copy8(job8->version,version,sizeof(job8->version));
  copy8(job8->code,plan.desktop.code,sizeof(job8->code));
  memcpy(job8->source_sha147,digest,32);
  job8->files=plan.files;
  job8->total_bytes=plan.payload_bytes;
 }
 if(dependencies.framework)print8("MSIX framework package.\n");
 if(dependencies.count){
  graph.selected=calloc8(APPX_GRAPH_LIMIT1412,sizeof(*graph.selected));
  graph.review=calloc8(1,sizeof(*graph.review));
  if(!graph.libraries||!graph.selected||!graph.review)print8("MSIX framework graph review ran out of memory.\n");
  else{
   static const char receipt_domain[]="Engacer OS MSIX framework graph";
   engine_sha256_init(&graph.receipt);
   if(!engine_sha256_update(&graph.receipt,receipt_domain,sizeof(receipt_domain))||
      !engine_sha256_update(&graph.receipt,reviewed_package,sizeof(reviewed_package)))graph.blocked=1;
   for(unsigned i=0;i<dependencies.count&&graph.visits<=APPX_GRAPH_LIMIT1412;++i)
    appx_review_framework1412(path,dependencies.packages+i,&graph,0);
   print8(graph.blocked?"MSIX framework graph has unresolved requirements.\n":
                        "All reviewed local framework candidates match and are trusted.\n");
   if(!graph.blocked){
    print8("Verified framework installation order:\n");
    for(unsigned i=0;i<graph.count;++i){
     print8("  ");print8(graph.selected[i].name);print8("\n");
    }
    uint8_t receipt[32];
    if(engine_sha256_final(&graph.receipt,receipt)){
     static const char hex[]="0123456789abcdef";
     char encoded[65];
     for(unsigned i=0;i<32;++i){
      encoded[i*2]=hex[receipt[i]>>4];encoded[i*2+1]=hex[receipt[i]&15];
     }
     encoded[64]=0;
     print8("Verified framework graph SHA-256: ");print8(encoded);print8("\n");
     graph.review->count=graph.count;
     graph.review->source_install_bytes=reviewed_install_bytes;
     memcpy(graph.review->source_digest,reviewed_package,sizeof(reviewed_package));
     memcpy(graph.review->graph_digest,receipt,sizeof(receipt));
     if(sys8(W8_SYS_DEPENDENCY1412,(uintptr_t)graph.review,W8_DEPENDENCY_GRAPH_REVIEW1412,0,0,0))
      print8("The framework review could not be retained by Windows Apps.\n");
     else if(chain_app&&planned)chain_app=0;
    }
   }
   if(graph.count){
    print8("Verified framework payload and source cache bytes: ");
    number8(graph.file_bytes);print8("\n");
    if(sys8(W8_SYS_INFO,3,0,0,0,0)<graph.file_bytes)
     print8("Available space is below the verified framework file cost.\n");
   }
  }
  if(graph.review)free8(graph.review);
  if(graph.selected)free8(graph.selected);
  if(graph.libraries)free8(graph.libraries);
 }
 if(chain_app)job8->profile147=0;
 char message[192]="Reviewed x64 package: ";
 append8(message,identity.name,sizeof(message));
 const char *result=signed_package==2?". Signature matches the distribution's trusted publisher.":
   signed_package==1?". Signature and payload match. Publisher trust is pending.":
                     ". Payload hashes match. The package is unsigned.";
 append8(message,result,sizeof(message));
 progress8(100,message);
 return 0;
}
static unsigned bootstrap_declared1412(const char *declared,const char *name,unsigned length){
 while(*declared){
  unsigned count=0;
  while(declared[count]&&declared[count]!=';')++count;
  if(count==length&&!memcmp(declared,name,length))return 1;
  declared+=count;
  if(*declared)++declared;
 }
 return 0;
}
static unsigned bootstrap_properties1412(msip_session147 *properties){
 if(!equal8(job8->arguments,W8_BOOTSTRAP_ARGS1412))return 0;
 const char *entry=job8->arguments+sizeof(W8_BOOTSTRAP_ARGS1412);
 for(;*entry;entry+=len8(entry)+1){
  const char *install_level="INSTALLLEVEL=",*reboot="REBOOT=ReallySuppress";
  unsigned length=len8(entry);
  if(equal8(entry,reboot)){
   if(msip_set147(properties,"REBOOT","ReallySuppress"))return 87;
  }else if(length>13&&!memcmp(entry,install_level,13)){
   unsigned value=0;
   for(unsigned i=13;i<length;++i){
    unsigned digit=(uint8_t)entry[i]-'0';
    if(digit>9||value>(32767u-digit)/10)return 87;
    value=value*10+digit;
   }
   if(msip_set147(properties,"INSTALLLEVEL",entry+13))return 87;
  }else{
   unsigned name_length=0;
   while(entry[name_length]&&entry[name_length]!='=')++name_length;
   if(!name_length||name_length>=73||entry[name_length]!='='||
      !bootstrap_declared1412(msip_get147(properties,"SecureCustomProperties"),entry,name_length))
    return 50;
   char name[73];
   memcpy(name,entry,name_length);
   name[name_length]=0;
   static const char *const managed[]={"ALLUSERS","ADDLOCAL","ADDSOURCE","ADVERTISE",
    "REMOVE","REINSTALL","REINSTALLMODE","REBOOT","ACTION","TARGETDIR","ROOTDRIVE"};
   for(unsigned i=0;i<sizeof(managed)/sizeof(managed[0]);++i)
    if(equal8(name,managed[i]))return 50;
   if(msip_set147(properties,name,entry+name_length+1))return 87;
  }
 }
 return 0;
}
__declspec(dllexport) unsigned EngacerMsiRun147(void){
 if(job8->magic!=W8_MAGIC)exit8(87);
 if(job8->command==W8_RUN){
  win_msi_command1412 request;
  if(!win_msi_install_command1412(job8->startup_command,sizeof(job8->startup_command),&request)){
   copy8(job8->message,"This Windows Installer command is not supported.",sizeof(job8->message));
   return 87;
  }
  copy8(job8->message,"The bootstrapper has no approved app-bound installer grant.",sizeof(job8->message));
  return 5;
 }
 if(job8->command!=W8_PREVIEW&&job8->command!=W8_INSTALL&&job8->command!=W8_REMOVE&&job8->command!=W8_REPAIR1410&&job8->command!=W8_UPDATE1410)fail8("This MSI operation is not supported.");
 if(job8->command==W8_PREVIEW||job8->command==W8_INSTALL){
  if(appx_source1412(job8->source))return service_appx1412(job8->source,0);
 }
 if(job8->command==W8_REMOVE){unsigned kept=0,status=msir_finish147(&kept);if(status!=2){if(status){print8("MSI final cleanup status: ");number8(status);print8("\n");copy8(job8->message,status==13?"The completion record needs inspection. Your saved files were kept. Open Details before retrying.":"Final removal cleanup could not finish. Its completion record and your files were kept; choose Recover / remove.",sizeof(job8->message));return status;}progress8(100,"Removal finished. Any saved application files remain in Documents > Recovered applications.");return 0;}}
 if(job8->command==W8_REMOVE){
  unsigned status=msia_finalize_interrupted1412();
  if(status!=2){
   if(!status){progress8(100,"The verified installation was published.");return 0;}
   copy8(job8->message,"Installation publication needs inspection. The recovery record and your files were kept.",sizeof(job8->message));
   return status;
  }
 }
 if(job8->command==W8_REMOVE&&win_product_root147(job8->product_root)){
  char path[256];w8_file_info file;
  service_path147(path,"/product.bin");
  if(stat8(path,&file)){
   service_path147(path,"/.EngacerMSI/transaction.bin");
   if(stat8(path,&file)){
    int64_t result=(int64_t)sys8(W8_SYS_MAINTAIN1410,4,0,0,0,0);
    if(result){
     copy8(job8->message,"Recovery could not verify or preserve the interrupted installation. Files were kept.",sizeof(job8->message));
     return (unsigned)-result;
    }
    progress8(100,"Interrupted installation moved to Documents > Recovered applications. Open the installer again.");
    return 0;
   }
  }
 }
 unsigned cascade=job8->command==W8_REMOVE&&app_has_component_directories1412();
 char source_path[256];copy8(source_path,job8->source,256);msij147*recovery=job8->command==W8_REMOVE?removal_journal147(source_path):0;
 if(cascade){
  appx_identity1412 identity;
  appx_dependencies1412 manifest;
  if(!recovery||!msir_is_appx1412(recovery)||
     !installed_appx_manifest1412(job8->product_root,recovery,&identity,&manifest)||!manifest.count){
   msij_close147(recovery);
   copy8(job8->message,"Remove this app's private dependencies before removing the app.",sizeof(job8->message));
   return 50;
  }
 }
 if(recovery&&msir_is_appx1412(recovery)){
  if(framework_required1412(recovery)){
   msij_close147(recovery);
   copy8(job8->message,"This app or another framework requires this dependency. Remove the dependent app or framework first.",sizeof(job8->message));
   return 50;
  }
  unsigned kept=0,status=msir_remove_appx1412(recovery,cascade,&kept);
  msij_close147(recovery);
  if(status)copy8(job8->message,"MSIX removal needs recovery. Open Windows Apps to retry.",sizeof(job8->message));
  else progress8(100,"MSIX removal finished. Changed files were kept in Documents when needed.");
  return status;
 }
 unsigned repairing=job8->command==W8_REPAIR1410,updating=job8->command==W8_UPDATE1410;
 if(repairing||updating){
  char record[256];w8_file_info pending;
  service_path147(record,"/.EngacerMSI/transaction.bin");
  if(!stat8(record,&pending))return 1618;
  service_path147(record,"/product.bin");
  recovery=msij_read147(record,job8->product_root,job8->user_root);
  if(!recovery)return 13;
  if(repairing&&msir_is_appx1412(recovery)){
   service_path147(source_path,"/" WIN_TX_MSIX_CACHE1412);
   unsigned status=service_appx1412(source_path,recovery);
   msij_close147(recovery);
   return status;
  }
  if(updating&&(msir_is_appx1412(recovery)||appx_source1412(source_path))){
   unsigned status=msir_is_appx1412(recovery)&&appx_source1412(source_path)?
       service_appx1412(source_path,recovery):13;
   msij_close147(recovery);
   return status;
  }
  unsigned length=len8(source_path);
  unsigned is_patch=updating&&length>=4&&!case8(source_path+length-4,".msp");
  if(updating&&!is_patch)for(unsigned at=sizeof(win_tx_header147);at<recovery->bytes;){
   const win_tx_record147 *record=(const void*)(recovery->data+at);
   const win_tx_file147 *file=(const void*)(record+1);
   if(record->type==WIN_TX_FILE147&&file->flags==WIN_TX_PATCH_CACHE1412){
    msij_close147(recovery);
    copy8(job8->message,"This app has a cached patch. Installing a newer MSI over a patched app is still in development.",sizeof(job8->message));
    return 50;
   }
   at+=record->bytes;
  }
 }
 char user[256];user_alias147(user);
 uint8_t old_shape[32];msip_session147 old_properties={0};unsigned old_machine=0;
 unsigned source_length=len8(source_path);
 unsigned patch=updating&&source_length>=4&&!case8(source_path+source_length-4,".msp");
 if(updating&&!patch){
  unsigned status=previous_package1410(recovery,user,old_shape,&old_properties,&old_machine);
  if(status)return status;
 }
 progress8(2,recovery&&!updating?"Reading the application's saved original installer.":"Reading the selected original MSI package.");
 void *source=0;
 int source_handle=-1;
 uint8_t input_digest[32];
 unsigned bytes;
 if(job8->command==W8_PREVIEW||job8->command==W8_INSTALL||job8->command==W8_REMOVE){
  w8_file_info info;
  if(stat8(source_path,&info)||info.kind!=1||!info.size||info.size>WIN_MSI_FILE_MAX147||
     (source_handle=open8(source_path,0))<0)
   fail8("The original installer is missing or exceeds its input bound.");
  bytes=(unsigned)info.size;
  if(!digest_msi_source147(source_handle,bytes,input_digest))
   fail8("The installer could not be read completely.");
 }else{
  bytes=load8(source_path,&source,WIN_MSI_SOURCE_MAX1412);
  if(!bytes)fail8("The original installer is missing or exceeds its input bound. No installation or removal was started.");
 }
 if(patch){
  unsigned status=patch_review_installed1412(source,bytes,recovery,user);
  unsigned apply=equal8(job8->arguments,W8_PATCH_APPLY_ARGUMENT1412);
  if(!status&&apply){
   msij_close147(recovery);free8(source);
   progress8(100,"Patch file replacements and the recovery record were saved.");
   return 0;
  }
  msij_close147(recovery);free8(source);
  const char *message=status==1306?"An installed file changed or is missing. Repair the app before patching.":
   status==1642?"The patch does not target this installed application or version.":
   status?"The patch metadata could not be verified.":"A transform matches this installed version. Review the available actions.";
  copy8(job8->message,message,sizeof(job8->message));
  return status?status:50;
 }
 msia_plan147*p=source_handle>=0?msia_prepare_read147(read_msi_source147,&source_handle,bytes,input_digest):msia_prepare147(source,bytes);
 if(job8->command!=W8_PREVIEW&&service_component_plan1412(p))
  fail8("The selected dependency does not match the reviewed package.");
 if((job8->command==W8_INSTALL||updating)&&memcmp(job8->source_sha147,p->source_sha256,32))fail8("The reviewed MSI source changed. No installation was started.");
 char dependency_owner[39];
 unsigned component=win_component_owner1412(job8->product_root,dependency_owner,0);
 unsigned machine=0;
 if(job8->command==W8_PREVIEW||job8->command==W8_INSTALL||updating){
  unsigned architecture=msi8_package_machine1412(&machine);
  if(architecture==1633)fail8("Choose a Windows x64 or x86 MSI installer.");
  if(architecture)fail8("The MSI platform declaration is missing or invalid.");
  /* Standalone Intel packages follow the same transaction plan and action checks. */
  if(updating&&machine!=old_machine)
   fail8("Choose an MSI with the same platform as the installed package.");
 }
 if(updating){
  const win_tx_header147 *header=(const void*)recovery->data;
  if(!equal8(header->code,p->code)||!equal8(header->product,p->product)||
     !equal8(header->publisher,p->publisher)||!newer1410(header->version,p->version))
   fail8("Choose a newer installer for this application from the same publisher.");
  msip_destroy147(&p->properties);p->properties=old_properties;
  if(msip_set147(&p->properties,"ProductVersion",p->version))
   fail8("The new version could not be stored in the installer session.");
 }else if(recovery){if(msij_restore147(recovery,p))fail8("The saved installer or original selection no longer matches its recovery record. No files were removed.");}
 else{
  if(msip_set147(&p->properties,"Privileged","1"))fail8("The MSI privilege property exceeds its bound.");
  if(equal8(msip_get147(&p->properties,"ALLUSERS"),"2")&&msip_set147(&p->properties,"ALLUSERS","1"))fail8("The MSI installation-context property exceeds its bound.");
  if(bootstrap_properties1412(&p->properties))fail8("A setup MSI property is unsupported or invalid.");
  /* Unbound previews use a placeholder app grant. Its hive is not the package's. */
  unsigned search_registry=job8->command!=W8_PREVIEW||equal8(job8->product_root,p->product_root);
  unsigned search_error=msireg_appsearch147(p,search_registry,!component);
  if(search_error){
   print8("MSI AppSearch error: ");number8(search_error);print8("\n");
   fail8("The MSI registry search is outside the supported profile. No installation was started.");
  }
  first_properties147(p);
 }
 if(p->wrapper36){
  if(component||recovery||updating||(job8->command!=W8_PREVIEW&&job8->command!=W8_INSTALL))
   fail8("This executable package requires a fresh installation.");
  msia_validate_inputs147(p);
  unsigned result=msia_wrapper36(p);
  if(!result&&source_handle>=0){
   uint8_t actual[32];
   if(!digest_msi_source147(source_handle,bytes,actual)||memcmp(actual,input_digest,32))
    fail8("The installer changed while being read. Review it again.");
  }
  if(!result){
   if(job8->command==W8_PREVIEW)result=msia_review_wrapper36(p);
   else result=50;
  }
  if(!job8->message[0]||result!=50)
   copy8(job8->message,result==193?"Invalid embedded executable. No installation was started.":
         "Executable package is unsupported. No installation was started.",sizeof(job8->message));
  msia_close147(p);
  if(source_handle>=0)close8(source_handle);
  free8(source);
  return result;
 }
 msia_cost147(p,user);
 if(!recovery&&!updating)cost_properties147(p);
 /* Bootstrap, AppSearch and costing may supply a previously absent key. */
 if(job8->command==W8_PREVIEW||job8->command==W8_INSTALL||updating)
  msia_validate_inputs147(p);
 if((repairing||updating)&&p->file_count>256)fail8("Large MSI maintenance is unavailable.");
 if(p->selected_files+2>WIN_TX_FILES147)fail8("MSI file records exceed journal capacity.");
 if(!recovery&&sys8(W8_SYS_INFO,5,0,0,0,0)<p->selected_files+p->directory_count+8)
  fail8("Insufficient free filesystem entries for the selected MSI files and directories.");
 if(job8->command==W8_PREVIEW)msia_service_review147(p);
 if(job8->command==W8_INSTALL&&component&&!service_requirement1412(p,machine))
  fail8("This MSI does not select exactly one file matching the requested dependency and version.");
 if(updating){
  uint8_t shape[32];
  if(msi8_update_shape1410(p->cabinet,shape)||memcmp(shape,old_shape,32))
   fail8("This installer changes the application's authored layout or registration. The current version was kept.");
 }
 if(recovery&&!equal8(((const win_tx_header147*)(const void*)recovery->data)->alias,p->program_alias))fail8("The saved program location no longer matches the original installer. No files were removed.");
 if(source_handle>=0){
  uint8_t final_digest[32];
  if(!digest_msi_source147(source_handle,bytes,final_digest)||memcmp(final_digest,input_digest,sizeof(final_digest)))
   fail8("The installer changed while being read. Review it again.");
 }
 unsigned install=msi_bind147(p);if(!install)fail8("The native MSI session could not be bound.");unsigned database=MsiGetActiveDatabase(install);if(!database)fail8("The active MSI database could not be acquired.");metadata_service147(p,database);if(MsiCloseHandle(database))fail8("The active MSI database could not be closed.");database=0;
 unsigned status=0,kept=0;
 if(job8->command==W8_INSTALL)status=msia_install147(p);
 else if(repairing||updating){
  uint8_t covered[256]={0};
  if(repairing)status=repair_patch_cache1412(p,recovery,covered);
  if(!status)status=msif_maintain1410(p,recovery,source,bytes,repairing?covered:0);
 }
 else if(recovery){
  int64_t alias=(int64_t)sys8(W8_SYS_ALIAS147,(uint64_t)(uintptr_t)p->program_alias,0,0,0,0);
  int64_t clean=alias<0?alias:(int64_t)sys8(W8_SYS_MAINTAIN1410,1,0,0,0,0);
  p->removal_source_handle=&source_handle;
  status=clean<0?(unsigned)-clean:msir_remove147(p,recovery,&kept);
 }
 else{
  if(equal8(job8->arguments,W8_BOOTSTRAP_ARGS1412)){
   const char *entry=job8->arguments+sizeof(W8_BOOTSTRAP_ARGS1412);
   if(*entry)print8("Requested MSI properties:\n");
   for(;*entry;entry+=len8(entry)+1){
    print8("  ");print8(entry);print8("\n");
   }
  }
  print8("MSI original product: ");print8(p->product);print8("\nSelected original files: ");number8(p->selected_files);print8(" bytes: ");number8(p->selected_bytes);print8("\nAuthored registry entries: ");number8(job8->registry);print8(" shortcuts: ");number8(job8->shortcuts);print8("\nMSI execute actions: ");number8(p->action_count);print8(" custom-action metadata: ");number8(p->custom_count);print8("\nM147_NATIVE_MSI_READ_ONLY_PLAN_PASS\n");
 }
 if(database&&MsiCloseHandle(database))fail8("The active MSI database could not be closed.");msi_unbind147();msia_close147(p);if(source_handle>=0)close8(source_handle);msij_close147(recovery);free8(source);
 if(status==1306){copy8(job8->message,"An installed file has changed or is missing. Repair the application before updating.",sizeof(job8->message));return status;}
 if(status==1618){copy8(job8->message,"Finish the previous removal with Recover / remove before installing.",sizeof(job8->message));return status;}
 if(status){print8("MSI operation status: ");number8(status);print8("\n");copy8(job8->message,"The operation could not finish. Recovery records and your files were kept; inspect Details before retrying.",sizeof(job8->message));return status;}
 if(job8->command==W8_INSTALL)progress8(100,"Application files, registry values and shortcuts were installed and verified.");
 else if(updating)progress8(100,"The new application version was installed and verified.");
 else if(repairing)progress8(100,"Application files were verified and repaired from the saved sources.");
 else if(job8->command==W8_REMOVE)progress8(100,kept?"Removed. Changed files were saved in Documents > Recovered applications.":"Removed. Your personal files are unchanged.");
 else progress8(100,"Read-only MSI preview complete. No installation was performed.");return 0;
}

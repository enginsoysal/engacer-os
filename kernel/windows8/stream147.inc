/* One owner of the existing V6 staged extent; no whole-file dirty allocation. */
static uint32_t stream_owner147,stream_phase147;
static uint64_t stream_expected147,stream_received147;
static uint32_t collection_owner147;
static void stream_release147(void){
 if(collection_owner147&&collection_owner147==input8.process_id){
  v6_discard(m6_volume());collection_owner147=0;
 }
 if(stream_owner147&&stream_owner147==input8.process_id){v6_stream_abort(m6_volume());stream_owner147=stream_phase147=0;stream_expected147=stream_received147=0;}}
static void maintenance_stage1410(char path[256]){
 copy8(path,input8.product_root,256);
 path_append143(path,W8_MAINTAIN_STAGE1410,256);
}
static unsigned maintenance_authority1410(void){
 return active_space142==0&&(input8.command==W8_REPAIR1410||input8.command==W8_UPDATE1410);
}
static unsigned maintenance_discard1412(void){
 char stage[256];maintenance_stage1410(stage);
 const v6_entry *directory=find8(stage);
 if(!directory)return V6_OK;
 if(directory->kind!=2)return V6_INVALID;
 return v6_remove_tree11(m6_volume(),stage);
}
static unsigned journal_checksum1412(const char *path,const win_tx_header147 *header){
 engine_sha256_context hash;
 engine_sha256_init(&hash);
 for(unsigned at=0;at<header->bytes;){
  unsigned count=header->bytes-at;
  if(count>sizeof(io8))count=sizeof(io8);
  if(exact8(path,at,io8,count))return 23;
  if(!at)memset(io8+offsetof(win_tx_header147,checksum),0,32);
  if(!engine_sha256_update(&hash,io8,count))return 23;
  at+=count;
 }
 uint8_t digest[32];
 return !engine_sha256_final(&hash,digest)||memcmp(digest,header->checksum,32)?23:0;
}
static unsigned patch_journal_header1412(const char *path,win_tx_header147 *header){
 const v6_entry *file=find8(path);
 if(!file||file->kind!=1||file->size<sizeof(*header)||file->size>WIN_TX_LIMIT147||
    exact8(path,0,header,sizeof(*header))||!win_tx_header_shape147(header,(unsigned)file->size)||
    !win_tx_bound147(header,input8.product_root,input8.user_root,0)||
    !header->install_generation||header->install_generation!=spaces142[0]->app_generation1410)return 13;
 return journal_checksum1412(path,header);
}
static unsigned patch_file_path1412(char out[256],const char *base,const char *relative){
 copy8(out,base,256);
 return !win_tx_relative147(relative,'/')||path_append143(out,"/",256)||
        path_append143(out,relative,256);
}
static unsigned patch_records_equal1412(const char *before,const char *after,unsigned at,unsigned length){
 uint8_t left[256],right[256];
 while(length){
  unsigned count=length>sizeof(left)?sizeof(left):length;
  if(exact8(before,at,left,count)||exact8(after,at,right,count)||memcmp(left,right,count))return 0;
  at+=count;length-=count;
 }
 return 1;
}
static unsigned patch_stage_verify1412(const char *stage,unsigned staged_files){
 char before[256],after[256];
 if(patch_file_path1412(before,input8.product_root,"product.bin")||
    patch_file_path1412(after,stage,"product.bin"))return 206;
 win_tx_header147 original,next;
 unsigned status=patch_journal_header1412(before,&original);
 if(status)return status;
 status=patch_journal_header1412(after,&next);
 if(status)return status;
 unsigned original_bytes=original.bytes;
 original.bytes+=sizeof(win_tx_record147)+sizeof(win_tx_file147);
 ++original.files;++original.records;
 memcpy(original.checksum,next.checksum,sizeof(original.checksum));
 if(memcmp(&original,&next,sizeof(original)))return 13;
 unsigned expected=2;
 for(unsigned at=sizeof(original);at<original_bytes;){
  win_tx_record147 old_record,new_record;
  if(original_bytes-at<sizeof(old_record)||exact8(before,at,&old_record,sizeof(old_record))||
     exact8(after,at,&new_record,sizeof(new_record))||memcmp(&old_record,&new_record,sizeof(old_record))||
     old_record.bytes<sizeof(old_record)||old_record.bytes>original_bytes-at)return 13;
  if(old_record.type==WIN_TX_FILE147&&old_record.bytes==sizeof(old_record)+sizeof(win_tx_file147)){
   win_tx_file147 old_file,new_file;
   unsigned offset=at+sizeof(old_record);
   if(exact8(before,offset,&old_file,sizeof(old_file))||exact8(after,offset,&new_file,sizeof(new_file)))return 23;
   if(old_file.flags==WIN_TX_PAYLOAD147){
    char path[256];
    if(patch_file_path1412(path,stage,old_file.path))return 13;
    if(find8(path)){
     uint8_t digest[32];
     if(memcmp(old_file.path,new_file.path,sizeof(old_file.path))||
        new_file.flags!=WIN_TX_PAYLOAD147||new_file.reserved||
        hash_file8(path,new_file.bytes,digest)||memcmp(digest,new_file.sha,32))return 13;
     if(patch_file_path1412(path,input8.product_root,old_file.path)||
        hash_file8(path,old_file.bytes,digest)||memcmp(digest,old_file.sha,32))return 1306;
     ++expected;
    }else if(memcmp(&old_file,&new_file,sizeof(old_file)))return 13;
   }else if(memcmp(&old_file,&new_file,sizeof(old_file)))return 13;
  }else if(!patch_records_equal1412(before,after,at,old_record.bytes))return 13;
  at+=old_record.bytes;
 }
 win_tx_record147 record;
 win_tx_file147 cache;
 if(exact8(after,original_bytes,&record,sizeof(record))||record.type!=WIN_TX_FILE147||
    record.bytes!=sizeof(record)+sizeof(cache)||exact8(after,original_bytes+sizeof(record),&cache,sizeof(cache))||
    cache.flags!=WIN_TX_PATCH_CACHE1412||cache.reserved||!win_tx_patch_path1412(cache.path)||
    !cache.bytes||cache.bytes>WIN_MSI_SOURCE_MAX1412||memcmp(cache.sha,input8.source_sha147,32))return 13;
 char path[256];
 uint8_t digest[32];
 if(patch_file_path1412(path,input8.product_root,cache.path)||find8(path)||
    patch_file_path1412(path,stage,cache.path)||hash_file8(path,cache.bytes,digest)||
    memcmp(digest,cache.sha,32))return 13;
 return expected>2&&expected==staged_files?0:13;
}
static unsigned appx_record1412(const char *journal,const win_tx_header147 *header,
                                 unsigned at,win_tx_file147 *file){
 win_tx_record147 record;
 if(header->bytes-at<sizeof(record)+sizeof(*file)||exact8(journal,at,&record,sizeof(record))||
    record.type!=WIN_TX_FILE147||record.bytes!=sizeof(record)+sizeof(*file)||
    exact8(journal,at+sizeof(record),file,sizeof(*file))||file->reserved||
    !win_tx_relative147(file->path,'/'))return 0;
 if(file->flags==WIN_TX_APPX_CACHE1412)
  return equal8(file->path,WIN_TX_MSIX_CACHE1412)&&!memcmp(file->sha,header->source_sha,32);
 return file->flags==WIN_TX_PAYLOAD147&&!memcmp(file->path,"Package/",sizeof("Package/")-1);
}
static unsigned appx_stage_verify1412(const char *stage,unsigned staged_files,uint8_t remove[V6_ENTRIES/8]){
 char before[256],after[256],path[256];
 if(patch_file_path1412(before,input8.product_root,"product.bin")||
    patch_file_path1412(after,stage,"product.bin"))return 13;
 win_tx_header147 original,next;
 unsigned status=patch_journal_header1412(before,&original);
 if(!status)status=patch_journal_header1412(after,&next);
 if(status)return status;
 if(memcmp(original.alias,next.alias,sizeof(original.alias))||
    memcmp(original.publisher,next.publisher,sizeof(original.publisher))||
    memcmp(original.product,next.product,sizeof(original.product))||
    memcmp(input8.source_sha147,next.source_sha,32)||
    original.records!=original.files||next.records!=next.files||next.files+1!=staged_files)return 13;
 const v6_volume *volume=m6_volume();
 const unsigned record_bytes=sizeof(win_tx_record147)+sizeof(win_tx_file147);
 if(original.bytes!=sizeof(original)+original.files*record_bytes||
    next.bytes!=sizeof(next)+next.files*record_bytes)return 13;
 unsigned caches=0;
 uint8_t seen[V6_ENTRIES/8]={0};
 for(unsigned at=sizeof(original);at<original.bytes;at+=record_bytes){
  win_tx_file147 file;
  if(!appx_record1412(before,&original,at,&file)||
     patch_file_path1412(path,input8.product_root,file.path))return 13;
  const v6_entry *current=find8(path);
  if(!current||current->kind!=1)return 1306;
  unsigned index=(unsigned)(current-volume->entries),bit=1u<<(index%8);
  if(remove[index/8]&bit)return 13;
  uint8_t digest[32];
  if(hash_file8(path,file.bytes,digest)||memcmp(digest,file.sha,32))return 1306;
  remove[index/8]|=(uint8_t)bit;
  if(file.flags==WIN_TX_APPX_CACHE1412)++caches;
 }
 if(caches!=1)return 13;
 caches=0;
 for(unsigned at=sizeof(next);at<next.bytes;at+=record_bytes){
  win_tx_file147 file;
  if(!appx_record1412(after,&next,at,&file)||patch_file_path1412(path,stage,file.path))return 13;
  const v6_entry *staged=find8(path);
  if(!staged||staged->kind!=1)return 13;
  unsigned index=(unsigned)(staged-volume->entries),bit=1u<<(index%8);
  if(seen[index/8]&bit)return 13;
  seen[index/8]|=(uint8_t)bit;
  uint8_t digest[32];
  if(hash_file8(path,file.bytes,digest)||memcmp(digest,file.sha,32))return 23;
  if(patch_file_path1412(path,input8.product_root,file.path))return 13;
  const v6_entry *target=find8(path);
  if(target){
   index=(unsigned)(target-volume->entries);
   bit=1u<<(index%8);
   if(!(remove[index/8]&bit))return 183;
   remove[index/8]&=(uint8_t)~bit;
  }
  if(file.flags==WIN_TX_APPX_CACHE1412)++caches;
 }
 for(unsigned i=0;i<V6_ENTRIES;++i)
  if((remove[i/8]&(1u<<(i%8)))&&file_object_slot143(volume->entries[i].path)<FILE_OBJECTS143)return 32;
 return caches==1?0:13;
}
/* Before publication there are no installed effects to undo. Preserve the
 * complete private staging tree in a single non-replacing catalog commit. */
static int64_t archive_staging147(void){
 const char *root=input8.product_root;
 uint64_t generation=spaces142[0]->app_generation1410,current=0;
 if(!win_product_root147(root)||!generation||app_generation1410(root,0,&current)||
    current!=generation||collection_owner147)return -5;
 char marker[256],cache[256],target[256];
 copy8(marker,root,256);copy8(cache,root,256);
 if(path_append143(marker,"/.EngacerMSI/staging.bin",256)||
    path_append143(cache,"/.EngacerMSI/source.msi",256))return -206;
 unsigned recorded=find8(marker)!=0;
 if(recorded){
  win_tx_header147 header;
  if(patch_journal_header1412(marker,&header)||header.bytes!=sizeof(header)||header.records||
     (!win_tx_zero147(input8.source_sha147,32)&&memcmp(header.source_sha,input8.source_sha147,32)))return -13;
 }
 v6_volume *volume=m6_volume();
 for(unsigned i=0;i<V6_ENTRIES;++i){
  const v6_entry *e=volume->entries+i;
  if(!e->kind||!prefix8(e->path,root)||equal8(e->path,root))continue;
  const char *tail=e->path+length8(root);
  if(e->kind==2&&(equal8(tail,"/.EngacerMSI")||equal8(tail,"/.EngacerMSI/stage")))continue;
  if(e->kind==1&&equal8(e->path,cache))continue;
  if(recorded&&(equal8(e->path,marker)||prefix8(tail,"/.EngacerMSI/stage")))continue;
  return -13;
 }
 if(!recorded){
  /* Legacy disks have no owner record. Only accept an otherwise empty
   * staging layout with a byte-identical copy of the user's reviewed MSI. */
  const v6_entry *file=find8(cache);
  if(!file||file->kind!=1||!file->size||file->size>WIN_MSI_FILE_MAX147||
     win_tx_zero147(input8.source_sha147,32))return -13;
  engine_sha256_context hash;engine_sha256_init(&hash);
  for(uint64_t at=0;at<file->size;){
   unsigned n=file->size-at>sizeof(io8)?sizeof(io8):(unsigned)(file->size-at);
   if(exact8(cache,at,io8,n)||!engine_sha256_update(&hash,io8,n))return -1117;
   at+=n;
  }
  uint8_t digest[32];
  if(!engine_sha256_final(&hash,digest)||memcmp(digest,input8.source_sha147,32))return -23;
 }
 copy8(target,input8.user_root,256);
 if(path_append143(target,"/Documents/Recovered applications",256))return -206;
 unsigned status=v6_mkdir(volume,target);
 if(status&&status!=V6_EXISTS)return -1117;
 char suffix[18]="-";
 for(unsigned i=0;i<16;++i)suffix[i+1]="0123456789abcdef"[(generation>>(60-i*4))&15];
 if(path_append143(target,"/",256)||path_append143(target,root+sizeof(WIN_PRODUCT_BASE147)-1,256)||
    path_append143(target,suffix,256))return -206;
 if(find8(target))return -183;
 return v6_move_tree11(volume,root,target,0)?-1117:0;
}
static int64_t maintain_call1410(uint64_t operation){
 if(operation==4){
  if(active_space142||input8.command!=W8_REMOVE||!installer_authority147()||
     spaces142[0]->exe_context148||stream_owner147)return -5;
  return archive_staging147();
 }
 unsigned removing=operation==1&&active_space142==0&&input8.command==W8_REMOVE&&
                   installer_authority147()&&!spaces142[0]->exe_context148;
 if((!maintenance_authority1410()&&!removing)||stream_owner147)return -5;
 char stage[256];maintenance_stage1410(stage);
 const v6_entry *directory=find8(stage);
 if(directory&&directory->kind!=2)return -13;
 if(operation==1)return maintenance_discard1412()?-1117:0;
 unsigned patch=operation==3&&input8.command==W8_UPDATE1410&&patch_source1412(input8.source)&&
                equal8(input8.arguments,W8_PATCH_APPLY_ARGUMENT1412);
 if((operation!=2&&!patch)||!directory)return -87;
 if(operation==2&&input8.command==W8_UPDATE1410&&patch_source1412(input8.source))return -5;
 const v6_volume *volume=m6_volume();
 unsigned stage_bytes=length8(stage),control=0,staged_files=0;
 for(unsigned i=0;i<V6_ENTRIES;++i){
  const v6_entry *entry=volume->entries+i;
  if(!entry->kind||!prefix8(entry->path,stage)||equal8(entry->path,stage))continue;
  const char *relative=entry->path+stage_bytes+1;
  char item[64];unsigned j=0;
  for(;relative[j]&&relative[j]!='/'&&j<sizeof(item)-1;++j)item[j]=relative[j];
  item[j]=0;
  if(!win_tx_relative147(relative,'/')||win_tx_equal147(item,".Engacer"))return -5;
  if(entry->kind==1)++staged_files;
  if(win_tx_equal147(item,".EngacerMSI")||win_tx_equal147(item,"product.bin")){
   if(input8.command!=W8_UPDATE1410)return -5;
   if(equal8(relative,"product.bin")&&entry->kind==1)control|=1;
   else if(equal8(relative,".EngacerMSI/source.msi")&&entry->kind==1)control|=2;
   else if(patch&&entry->kind==1&&win_tx_patch_path1412(relative))control|=4;
   else if(!patch&&entry->kind==1&&equal8(relative,WIN_TX_MSIX_CACHE1412))control|=8;
   else if(!equal8(relative,".EngacerMSI")||entry->kind!=2)return -5;
  }
  char target[256];copy8(target,input8.product_root,256);
  if(path_append143(target,entry->path+stage_bytes,256))return -206;
  if(patch&&entry->kind==2){
   const v6_entry *current=find8(target);
   if(!current||current->kind!=2)return -13;
  }
  if(file_object_slot143(target)<FILE_OBJECTS143)return -32;
 }
 if(patch){
  if(control!=5)return -13;
  unsigned status=patch_stage_verify1412(stage,staged_files);
  if(status)return -(int64_t)status;
 }else if(input8.command==W8_UPDATE1410){
  if(control==9){
   uint8_t remove[V6_ENTRIES/8]={0};
   unsigned status=appx_stage_verify1412(stage,staged_files,remove);
   if(status)return -(int64_t)status;
   return v6_overlay_files1412(m6_volume(),stage,input8.product_root,remove)?-1117:0;
  }else if(control!=3)return -13;
 }
 return v6_overlay_tree1410(m6_volume(),stage,input8.product_root)?-1117:0;
}
static int64_t stream_call147(uint64_t operation,uint64_t address,uint64_t bytes,uint64_t d,uint64_t e){
 unsigned repairing=maintenance_authority1410();
 if(d||e||(!repairing&&(input8.command!=W8_INSTALL||!installer_authority147())))return -5;
 if(operation==8){
  if(address||bytes||repairing||stream_owner147)return -87;
  if(!collection_owner147)return 0;
  if(collection_owner147!=input8.process_id)return -5;
  unsigned status=v6_publish(m6_volume());
  if(status)stream_release147();else collection_owner147=0;
  return status?-1117:0;
 }
 if(operation==6&&collection_owner147==input8.process_id&&!stream_owner147){
  stream_release147();return 0;
 }
 if(operation==1){
  if(stream_owner147)return -170;if(bytes>WIN_MSI_FILE_MAX147)return -1816;char path[256];if(string8(address,path,sizeof(path))||!path8(path,1))return -5;
  unsigned root=length8(input8.product_root);if(memcmp(path,input8.product_root,root)||path[root]!='/')return -5;
  const char*relative=path+root+1;unsigned prefix=sizeof(".EngacerMSI/stage/")-1;
  if(bytes>32u*1024u*1024u){
   unsigned payload=!repairing&&bytes<=INT32_MAX&&length8(relative)>prefix&&!memcmp(relative,".EngacerMSI/stage/",prefix);
   if(!payload&&(repairing||!equal8(relative,".EngacerMSI/source.msi")))return -1816;
  }
  if(repairing){char stage[256];maintenance_stage1410(stage);if(!prefix8(path,stage)||equal8(path,stage))return -5;}
  else if((length8(relative)<=prefix||memcmp(relative,".EngacerMSI/stage/",prefix))&&!equal8(relative,".EngacerMSI/source.msi")&&!equal8(relative,WIN_TX_MSIX_CACHE1412))return -5;
  if(find8(path)||file_object_slot143(path)<FILE_OBJECTS143)return -80;
  unsigned status=v6_stream_begin(m6_volume(),path,bytes?bytes:1);if(status)return status==V6_LIMIT?-170:status==V6_FULL?-112:-1117;
  stream_owner147=input8.process_id;stream_phase147=0;stream_expected147=bytes;stream_received147=0;return 0;
 }
 if(!stream_owner147||stream_owner147!=input8.process_id)return -6;
 if(operation==2){
  if(stream_phase147||bytes>4096||bytes>stream_expected147-stream_received147)return -87;
  unsigned done=0;while(done<bytes){unsigned part=4096-(unsigned)(stream_received147&4095);if(part>bytes-done)part=(unsigned)bytes-done;
   if(user8(address+done,io8,part,0))return -998;
   if(v6_stream_append(m6_volume(),io8,part)){stream_release147();return -1117;}done+=part;stream_received147+=part;
  }return 0;
 }
 if(address||bytes)return -87;
 if(operation==6){stream_release147();return 0;}
 if(stream_received147!=stream_expected147)return -87;
 if(operation==3){if(stream_phase147)return -87;if(v6_stream_seal11(m6_volume())){stream_release147();return -1117;}stream_phase147=1;return 0;}
 if(operation==4){if(stream_phase147!=1)return -87;unsigned done=0;for(unsigned i=0;i<128&&!done;++i)if(v6_stream_check11(m6_volume(),&done)){stream_release147();return -1117;}if(done)stream_phase147=2;return done;}
 if(operation==7){
  if(stream_phase147!=2||repairing||(collection_owner147&&collection_owner147!=input8.process_id))return -87;
  collection_owner147=input8.process_id;
  if(v6_collect(m6_volume())){stream_release147();return -1117;}
  stream_owner147=stream_phase147=0;stream_expected147=stream_received147=0;
  return 0;
 }
 if(operation==5){if(stream_phase147!=2)return -87;unsigned status=v6_stream_finish(m6_volume());stream_owner147=stream_phase147=0;stream_expected147=stream_received147=0;return status?-1117:0;}
 return -87;
}

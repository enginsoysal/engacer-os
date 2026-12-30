static unsigned framework_library1412(const char *journal,const win_tx_header147 *header,
                                      const v6_entry *entry,const char *relative){
 const unsigned stride=sizeof(win_tx_record147)+sizeof(win_tx_file147);
 if(header->records!=header->files||header->bytes!=sizeof(*header)+header->files*stride)return 0;
 unsigned cache=0,owned=0;
 uint8_t expected[32];
 for(unsigned at=sizeof(*header);at<header->bytes;at+=stride){
  win_tx_file147 file;
  if(!appx_record1412(journal,header,at,&file))return 0;
  if(file.flags==WIN_TX_APPX_CACHE1412)++cache;
  else if(equal8(file.path,relative)&&file.bytes==entry->size){
   ++owned;memcpy(expected,file.sha,sizeof(expected));
  }
 }
 if(cache!=1||owned!=1)return 0;
 uint8_t actual[32];
 return !hash_file8(entry->path,entry->size,actual)&&!memcmp(expected,actual,32);
}
/* MSI journals interleave files and variable length registry/link records.
   A loose DLL in a component directory is not an installed payload. */
static unsigned msi_library1412(const char *journal,const win_tx_header147 *header,
                                 const v6_entry *entry,const char *relative){
 if(journal_checksum1412(journal,header))return 0;
 unsigned at=sizeof(*header),files=0,owned=0;
 uint8_t expected[32]={0};
 for(unsigned i=0;i<header->records;++i){
  win_tx_record147 record;
  if(header->bytes-at<sizeof(record)||exact8(journal,at,&record,sizeof(record))||
     record.bytes<sizeof(record)||(record.bytes&7)||record.bytes>header->bytes-at||
     record.type<WIN_TX_FILE147||record.type>WIN_TX_PROPERTY147)return 0;
  if(record.type==WIN_TX_FILE147){
   win_tx_file147 file;
   if(record.bytes!=sizeof(record)+sizeof(file)||exact8(journal,at+sizeof(record),&file,sizeof(file))||
      !win_tx_relative147(file.path,'/'))return 0;
   ++files;
   if(win_tx_equal147(file.path,relative)){
    if(file.flags!=WIN_TX_PAYLOAD147||file.bytes!=entry->size||owned)return 0;
    owned=1;memcpy(expected,file.sha,sizeof(expected));
   }
  }
  at+=record.bytes;
 }
 if(at!=header->bytes||files!=header->files||!owned)return 0;
 uint8_t actual[32];
 return !hash_file8(entry->path,entry->size,actual)&&!memcmp(expected,actual,32);
}
/* Resolve a DLL only from a published package inside this app's bundle. */
static int64_t dependency_library1412(uint64_t address,uint64_t output,unsigned checking_conflict){
 const private_space142 *space=spaces142[active_space142];
 if(!space->app_generation1410)return -5;
 char component_owner[39];
 if(checking_conflict){
  unsigned allowed=input8.command==W8_INSTALL?installer_authority147():
                   input8.command==W8_UPDATE1410&&maintenance_authority1410();
  if(!allowed||!win_component_owner1412(input8.product_root,component_owner,0))return -5;
 }else if(input8.command!=W8_RUN||installer_authority147())return -5;
 char name[64],owner[256];
 if(string8(address,name,sizeof(name))||!win_tx_relative147(name,'/')||
    !app_owner_root1412(space,owner))return -87;
 for(const char *p=name;*p;++p)if(*p=='/')return -87;
 const unsigned owner_bytes=length8(owner),dir_bytes=sizeof(WIN_COMPONENT_DIR1412)-1;
 const unsigned root_bytes=owner_bytes+dir_bytes+38;
 const v6_volume *volume=m6_volume();
 const char *selected=0;
 for(unsigned i=0;i<V6_ENTRIES;++i){
  const v6_entry *entry=volume->entries+i;
  if(entry->kind!=1||length8(entry->path)<=root_bytes||entry->path[root_bytes]!='/'||
     memcmp(entry->path,owner,owner_bytes)||memcmp(entry->path+owner_bytes,WIN_COMPONENT_DIR1412,dir_bytes))continue;
  const char *relative=entry->path+root_bytes+1;
  const unsigned framework_prefix=sizeof("Package/")-1;
  unsigned framework=!memcmp(relative,"Package/",framework_prefix)&&
                     win_tx_equal147(relative+framework_prefix,name);
  if(!framework&&(checking_conflict==2||!win_tx_equal147(relative,name)))continue;
  char root[256],journal[256],app[39];
  memcpy(root,entry->path,root_bytes);root[root_bytes]=0;
  if(!win_component_owner1412(root,app,0)||(checking_conflict&&equal8(root,input8.product_root)))continue;
  copy8(journal,root,sizeof(journal));path_append143(journal,"/.EngacerMSI/transaction.bin",sizeof(journal));
  if(find8(journal))continue;
  copy8(journal,root,sizeof(journal));path_append143(journal,WIN_TX_READY1412,sizeof(journal));
  if(find8(journal))continue;
  copy8(journal,root,sizeof(journal));path_append143(journal,"/product.bin",sizeof(journal));
  const v6_entry *record=find8(journal);
  win_tx_header147 header;
  if(!record||record->kind!=1||record->size<sizeof(header)||record->size>WIN_TX_LIMIT147||
     exact8(journal,0,&header,sizeof(header))||!win_tx_header_shape147(&header,(unsigned)record->size)||
     !win_tx_bound147(&header,root,input8.user_root,0)||
     !win_tx_generation147(&header,space->app_generation1410)||v6_verify(m6_volume(),journal))continue;
  if(framework){
   if(!framework_library1412(journal,&header,entry,relative))continue;
  }else if(!msi_library1412(journal,&header,entry,relative))continue;
  if(checking_conflict||selected)return -183;
  selected=entry->path;
 }
 if(checking_conflict)return 0;
 if(!selected)return -2;
 return user8(output,(void *)selected,length8(selected)+1,1)?-998:0;
}

/* Only a committed package journal for the calling installation can
 * identify an AppX process. A loose XML file never establishes identity. */
static int64_t current_manifest36(uint64_t output){
 private_space142 *space=spaces142[active_space142];
 if(!space||!space->app_admission1410||!space->app_generation1410)return 0;
 if(!app_context_matches1410(space,0))return -5;
 char journal[256];
 if(!win_product_make147(journal,sizeof(journal),space->app_id1410)||
    !equal8(journal,input8.product_root))return 0;
 path_append143(journal,"/product.bin",sizeof(journal));
 const v6_entry *entry=find8(journal);
 if(!entry)return 0;
 win_tx_header147 header;
 if(entry->kind!=1||entry->size<sizeof(header)||entry->size>WIN_TX_LIMIT147||
    exact8(journal,0,&header,sizeof(header))||
    !win_tx_header_shape147(&header,(unsigned)entry->size)||
    !win_tx_bound147(&header,input8.product_root,input8.user_root,0)||
    !win_tx_generation147(&header,space->app_generation1410))return -13;
 unsigned stride=sizeof(win_tx_record147)+sizeof(win_tx_file147);
 if(header.records!=header.files||header.bytes!=sizeof(header)+header.files*stride)return 0;
 if(v6_verify(m6_volume(),journal))return -1117;
 unsigned caches=0,manifests=0;
 uint8_t digest[32];
 uint64_t bytes=0;
 for(unsigned at=sizeof(header);at<header.bytes;at+=stride){
  win_tx_file147 file;
  if(!appx_record1412(journal,&header,at,&file))return 0;
  if(file.flags==WIN_TX_APPX_CACHE1412)++caches;
  if(equal8(file.path,"Package/AppxManifest.xml")){
   ++manifests;bytes=file.bytes;
   memcpy(digest,file.sha,32);
  }
 }
 if(!caches)return 0;
 if(caches!=1||manifests!=1||!bytes||bytes>1024*1024)return -13;
 return user8(output,digest,sizeof(digest),1)?-998:(int64_t)bytes;
}

typedef struct {
 uint8_t revision,reserved;
 uint16_t bytes,count,padding;
} acl1411;
typedef struct {uint8_t type,flags;uint16_t bytes;} ace1411;

static unsigned acl_scan1411(const acl1411 *acl,unsigned index,
                             unsigned *offset,unsigned *used){
 if(!acl||sys8(W8_SYS_ACCESS,(uintptr_t)acl,sizeof(*acl),1,0,0))return 87;
 unsigned bytes=acl->bytes;
 if((acl->revision!=2&&acl->revision!=4)||bytes<sizeof(*acl)||
    sys8(W8_SYS_ACCESS,(uintptr_t)acl,bytes,1,0,0))return 1336;
 unsigned at=sizeof(*acl);
 for(unsigned i=0;i<acl->count;++i){
  if(bytes-at<sizeof(ace1411))return 1336;
  ace1411 entry;
  memcpy(&entry,(const uint8_t *)acl+at,sizeof(entry));
  if(entry.bytes<sizeof(entry)||(entry.bytes&3)||entry.bytes>bytes-at)return 1336;
  if(i==index)*offset=at;
  at+=entry.bytes;
 }
 *used=at;
 return 0;
}
static int MS f_DeleteAce(acl1411 *acl,unsigned index){
 unsigned offset=0,used;
 unsigned error=acl_scan1411(acl,index,&offset,&used);
 if(!error&&!offset)error=87;
 if(!error&&sys8(W8_SYS_ACCESS,(uintptr_t)acl,used,2,0,0))error=998;
 if(error){last8(error);return 0;}
 uint8_t *entry=(uint8_t *)acl+offset;
 ace1411 header;
 memcpy(&header,entry,sizeof(header));
 memmove(entry,entry+header.bytes,used-offset-header.bytes);
 memset((uint8_t *)acl+used-header.bytes,0,header.bytes);
 --acl->count;
 return 1;
}
static int MS f_GetAce(const acl1411 *acl,unsigned index,void **out){
 unsigned offset=0,used;
 unsigned error=acl_scan1411(acl,index,&offset,&used);
 if(!error&&(!offset||!out))error=87;
 if(!error&&sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0))error=998;
 if(error){last8(error);return 0;}
 *out=(uint8_t *)acl+offset;
 return 1;
}
static int MS f_InitializeAcl(acl1411 *acl,unsigned bytes,unsigned revision){
 if(!acl||bytes<sizeof(*acl)||bytes>UINT16_MAX||(revision!=2&&revision!=4)){
  last8(87);return 0;
 }
 if(sys8(W8_SYS_ACCESS,(uintptr_t)acl,bytes,2,0,0)){last8(998);return 0;}
 *acl=(acl1411){.revision=(uint8_t)revision,.bytes=(uint16_t)(bytes&~3u)};
 return 1;
}
static int MS f_AddAccessAllowedAceEx(acl1411 *acl,unsigned revision,
                                      unsigned flags,uint32_t mask,const void *sid){
 unsigned offset=0,used;
 unsigned error=acl_scan1411(acl,UINT32_MAX,&offset,&used);
 unsigned sid_bytes=sid_size148(sid);
 unsigned bytes=sizeof(ace1411)+sizeof(mask)+sid_bytes;
 if(!error&&(revision!=2&&revision!=4))error=1306;
 if(!error&&(flags&~0x1fu))error=1004;
 if(!error&&!sid_bytes)error=1337;
 if(!error&&bytes>acl->bytes-used)error=1344;
 if(!error&&sys8(W8_SYS_ACCESS,(uintptr_t)acl,used+bytes,2,0,0))error=998;
 if(error){last8(error);return 0;}
 uint8_t *entry=(uint8_t *)acl+used;
 ace1411 header={.flags=(uint8_t)flags,.bytes=(uint16_t)bytes};
 memmove(entry+sizeof(header)+sizeof(mask),sid,sid_bytes);
 memcpy(entry,&header,sizeof(header));
 memcpy(entry+sizeof(header),&mask,sizeof(mask));
 if(revision>acl->revision)acl->revision=(uint8_t)revision;
 ++acl->count;
 return 1;
}
static int MS f_AddAccessAllowedAce(acl1411 *acl,unsigned revision,
                                    uint32_t mask,const void *sid){
 return f_AddAccessAllowedAceEx(acl,revision,0,mask,sid);
}

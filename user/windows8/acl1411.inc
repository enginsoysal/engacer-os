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
typedef struct {
 uint8_t revision,reserved;
 uint16_t control;
 void *owner,*group,*sacl;
 acl1411 *dacl;
} security_descriptor1411;

static int MS f_InitializeSecurityDescriptor(security_descriptor1411 *descriptor,
                                             unsigned revision){
 if(revision!=1){last8(1306);return 0;}
 if(!descriptor||sys8(W8_SYS_ACCESS,(uintptr_t)descriptor,sizeof(*descriptor),2,0,0)){
  last8(998);return 0;
 }
 memset(descriptor,0,sizeof(*descriptor));
 descriptor->revision=1;
 return 1;
}
/* Construct data for Win32 callers. Neither building a SID nor setting
 * fields in an absolute descriptor changes the caller's native rights. */
static int MS f_CreateWellKnownSid(unsigned kind,const void *domain,void *out,unsigned *bytes){
 if(!bytes||sys8(W8_SYS_ACCESS,(uintptr_t)bytes,sizeof(*bytes),3,0,0)){
  last8(87);return 0;
 }
 if(domain){last8(50);return 0;} /* domain-relative forms not implemented */
 uint8_t sid[16]={1,1,0,0,0,0,0,5};
 uint32_t first=0,second=0;
 if(kind<=2)sid[7]=(uint8_t)kind;
 else if(kind<=6){sid[7]=3;first=kind-3;}
 else if(kind==7)sid[1]=0;
 else if(kind<=11)first=kind-7;
 else if(kind<=20)first=kind-6;
 else if(kind==21){last8(87);return 0;}
 else if(kind<=24)first=kind-4;
 else if(kind==25)first=32;
 else if(kind<=37){sid[1]=2;first=32;second=544+kind-26+(kind>=35);}
 else if(kind>=65&&kind<=69){sid[7]=16;first=(kind-65)*4096;}
 else if(kind==70)first=33;
 else if(kind==71){sid[7]=3;first=4;}
 else if(kind==79){sid[7]=16;first=8448;}
 else if(kind==81){sid[7]=2;first=1;}
 else if(kind==84){sid[7]=15;sid[1]=2;first=2;second=1;}
 else{last8(kind>255?87:50);return 0;}
 unsigned needed=8+4*sid[1],cap=*bytes;
 if(cap<needed||!out){*bytes=needed;last8(122);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)out,needed,2,0,0)){last8(998);return 0;}
 memcpy(sid+8,&first,4);memcpy(sid+12,&second,4);
 memcpy(out,sid,needed);*bytes=needed;return 1;
}
static int descriptor_identity36(security_descriptor1411 *d,void *sid,int defaulted,unsigned group){
 if(!d||sys8(W8_SYS_ACCESS,(uintptr_t)d,sizeof(*d),3,0,0)||
    d->revision!=1||(d->control&0x8000u)){last8(1338);return 0;}
 if(sid&&!sid_size148(sid)){last8(1337);return 0;}
 unsigned flag=group?2:1;
 if(group)d->group=sid;else d->owner=sid;
 d->control=(uint16_t)((d->control&~flag)|(defaulted?flag:0));
 return 1;
}
static int MS f_SetSecurityDescriptorOwner(security_descriptor1411 *d,void *owner,int defaulted){
 return descriptor_identity36(d,owner,defaulted,0);
}
static int MS f_SetSecurityDescriptorGroup(security_descriptor1411 *d,void *group,int defaulted){
 return descriptor_identity36(d,group,defaulted,1);
}
static int MS f_SetSecurityDescriptorDacl(security_descriptor1411 *descriptor,
                                          int present,acl1411 *dacl,int defaulted){
 if(!descriptor||sys8(W8_SYS_ACCESS,(uintptr_t)descriptor,sizeof(*descriptor),3,0,0)||
    descriptor->revision!=1||(descriptor->control&0x8000u)){
  last8(1338);return 0;
 }
 descriptor->control&=~0xcu;
 if(present){
  descriptor->dacl=dacl;
  descriptor->control|=defaulted?0xcu:4u;
 }
 return 1;
}
static int MS f_GetSecurityDescriptorDacl(const security_descriptor1411 *descriptor,
                                          int *present,acl1411 **dacl,int *defaulted){
 uintptr_t base=(uintptr_t)descriptor;
 if(!descriptor||sys8(W8_SYS_ACCESS,base,4,1,0,0)||descriptor->revision!=1){
  last8(1338);return 0;
 }
 if(!present||!dacl||!defaulted||
    sys8(W8_SYS_ACCESS,(uintptr_t)present,sizeof(*present),2,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)dacl,sizeof(*dacl),2,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)defaulted,sizeof(*defaulted),2,0,0)){
  last8(998);return 0;
 }
 unsigned control=descriptor->control;
 acl1411 *value=0;
 if(control&4u){
  if(control&0x8000u){
   if(sys8(W8_SYS_ACCESS,base,20,1,0,0)){last8(1338);return 0;}
   uint32_t offset;
   memcpy(&offset,(const uint8_t *)descriptor+16,sizeof(offset));
   if(offset){
    if(offset<20||(offset&3)||base>UINTPTR_MAX-offset||
       sys8(W8_SYS_ACCESS,base+offset,sizeof(*value),1,0,0)){last8(1338);return 0;}
    value=(acl1411 *)(base+offset);
   }
  }else{
   if(sys8(W8_SYS_ACCESS,base,sizeof(*descriptor),1,0,0)){last8(1338);return 0;}
   value=descriptor->dacl;
  }
  *dacl=value;
  *defaulted=!!(control&8u);
 }
 *present=!!(control&4u);
 return 1;
}
static int MS f_SetKernelObjectSecurity(HANDLE object,unsigned info,const void *descriptor){
 (void)object;(void)info;(void)descriptor;
 last8(50);
 return 0;
}

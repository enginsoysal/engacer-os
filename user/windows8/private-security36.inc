/* Private object descriptors are caller data. They never confer kernel
 * privileges. Support explicit owner/group and basic allow/deny ACLs. */
typedef struct private_sd36 {struct private_sd36*next;uint32_t words[5];} private_sd36;
static lock142 sd_lock36;
static private_sd36 *owned_sd36;
typedef struct {const void*owner,*group;const acl1411*acl;unsigned control;} sd_parts36;
static unsigned parse_private36(const security_descriptor1411*sd,sd_parts36*out){
 if(!sd)return 0;
 uintptr_t p=(uintptr_t)sd;
 if(sys8(W8_SYS_ACCESS,p,4,1,0,0)||sd->revision!=1)return 1338;
 unsigned c=out->control=sd->control;
 if(c&0x10)return 50;
 if(c&0x8000){
  uint32_t h[5];if(sys8(W8_SYS_ACCESS,p,20,1,0,0))return 1338;
  memcpy(h,sd,20);
  for(unsigned i=1;i<=4;i++)if(h[i]&&(h[i]<20||(h[i]&3)||p>UINTPTR_MAX-h[i]))return 1338;
  if(h[1])out->owner=(void*)(p+h[1]);
  if(h[2])out->group=(void*)(p+h[2]);
  if((c&4)&&h[4])out->acl=(void*)(p+h[4]);
 }else{
  if(sys8(W8_SYS_ACCESS,p,sizeof(*sd),1,0,0))return 1338;
  out->owner=sd->owner;out->group=sd->group;if(c&4)out->acl=sd->dacl;
 }
 if((out->owner&&!sid_size148(out->owner))||(out->group&&!sid_size148(out->group)))return 1337;
 return 0;
}
static unsigned merge_acl36(const acl1411*src,unsigned inherited,unsigned container,
                             const unsigned*map,acl1411*dst,unsigned*length,unsigned*entries){
 if(!src)return 0;
 unsigned ignored=0,used=0;
 if(acl_scan1411(src,UINT32_MAX,&ignored,&used))return 1336;
 unsigned pos=8;
 while(pos<used){
  const uint8_t*data=(const uint8_t*)src+pos;
  ace1411 a;memcpy(&a,data,4);
  if(a.type>1||(a.flags&~31u))return 50;
  if(a.bytes<16||a.bytes>used-pos||a.bytes!=8+sid_size148(data+8))return 1336;
  pos+=a.bytes;
  unsigned flags=a.flags;
  if(inherited){
   if(container){
    if(!(flags&2)&&(!(flags&1)||(flags&4)))continue;
    if(flags&2)flags&=~8u;else flags|=8;
    if(flags&4)flags&=~7u;
   }else{
    if(!(flags&1))continue;
    flags=0;
   }
   flags|=16;
  }
  if(*length>65535u-a.bytes)return 1336;
  if(dst){
   if(*length+a.bytes>dst->bytes)return 1336;
   uint8_t*target=(uint8_t*)dst+*length;
   memcpy(target,data,a.bytes);target[1]=(uint8_t)flags;
   unsigned mask;memcpy(&mask,data+4,4);
   if(!(flags&8)){
    if(container&&(flags&3)&&(mask&0xf0000000u))return 50;
    unsigned expanded=mask&0x0fffffffu;
    for(unsigned j=0;j<4;j++)if(mask&(0x80000000u>>j))expanded|=map[j];
    memcpy(target+4,&expanded,4);
   }
  }
  *length+=a.bytes;(*entries)++;
 }
 return 0;
}
static int MS f_CreatePrivateObjectSecurityEx(const security_descriptor1411*parent,
 const security_descriptor1411*creator,void**out,const void*object_type,uint8_t container,
 unsigned flags,HANDLE token,const unsigned*map){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,8,2,0,0)){last8(87);return 0;}
 *out=0;
 if(!map||sys8(W8_SYS_ACCESS,(uintptr_t)map,16,1,0,0)){last8(87);return 0;}
 if(object_type||(flags&~0x79u)){last8(50);return 0;}
 if(!token&&(flags&0x18)!=0x18){last8(87);return 0;}
 sd_parts36 a={0},b={0};
 unsigned err=parse_private36(parent,&a);if(!err)err=parse_private36(creator,&b);
 if(err){last8(err);return 0;}
 const void*owner=b.owner?b.owner:(flags&0x20)?a.owner:0;
 const void*group=b.group?b.group:(flags&0x40)?a.group:0;
 uint64_t identity[8];unsigned required;
 if(token){
  if(!f_GetTokenInformation(token,1,identity,sizeof(identity),&required))return 0;
  const void*user=(void*)(uintptr_t)identity[0];
  if(!owner)owner=user;
  if(!(flags&16)&&!f_EqualSid(owner,user)){last8(1307);return 0;}
 }
 if(!owner||!group){last8(50);return 0;}
 unsigned os=sid_size148(owner),gs=sid_size148(group);
 if(!os||!gs){last8(1337);return 0;}
 unsigned inherit=!(b.control&0x1000)&&((flags&1)||!(b.control&4));
 if(((b.control&4)&&!b.acl)||(!b.acl&&(!inherit||!a.acl))){last8(50);return 0;}
 unsigned length=8,entries=0;
 err=merge_acl36(b.acl,0,container,map,0,&length,&entries);
 if(!err&&inherit)err=merge_acl36(a.acl,1,container,map,0,&length,&entries);
 if(err||(!b.acl&&!entries)){last8(err?err:50);return 0;}
 private_sd36*p=alloc8(sizeof(*p)+os+gs+length);
 if(!p){last8(8);return 0;}
 unsigned control=0x8004|(b.control&0x1000)|((flags&1)?0x400:0);
 p->words[0]=1|(control<<16);p->words[1]=20;p->words[2]=20+os;p->words[3]=0;p->words[4]=20+os+gs;
 uint8_t*base=(uint8_t*)p+offsetof(private_sd36,words);
 memcpy(base+20,owner,os);memcpy(base+20+os,group,gs);
 acl1411*acl=(acl1411*)(base+20+os+gs);
 *acl=(acl1411){.revision=2,.bytes=(uint16_t)length,.count=(uint16_t)entries};
 unsigned written=8,n=0;
 err=merge_acl36(b.acl,0,container,map,acl,&written,&n);
 if(!err&&inherit)err=merge_acl36(a.acl,1,container,map,acl,&written,&n);
 if(err||written!=length||n!=entries){free8(p);last8(err?err:1336);return 0;}
 lock_enter142(&sd_lock36);p->next=owned_sd36;owned_sd36=p;lock_leave142(&sd_lock36);
 *out=base;return 1;
}
static int MS f_DestroyPrivateObjectSecurity(void**out){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,8,3,0,0)){last8(87);return 0;}
 lock_enter142(&sd_lock36);
 private_sd36**link=&owned_sd36;
 while(*link&&(*link)->words!=*out)link=&(*link)->next;
 private_sd36*p=*link;
 if(p){*link=p->next;*out=0;}
 lock_leave142(&sd_lock36);
 if(!p){last8(87);return 0;}free8(p);return 1;
}

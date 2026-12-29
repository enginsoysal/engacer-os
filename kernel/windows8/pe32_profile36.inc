#include <engine/profile36.h>
static unsigned pe32_profile36(unsigned api,const uint32_t *a){
 private_space142 *space=spaces142[active_space142];
 if(api==X86_LOOKUP_PRIV36){
  uint16_t name[64],first=0;
  if(!a[1]||!a[2])return pe32_error1410(87,0);
  if(a[0]&&user8(a[0],&first,2,0))return pe32_error1410(998,0);
  if(first)return pe32_error1410(50,0);
  for(unsigned j=0;j<64;++j){
   if(user8((uint64_t)a[1]+j*2,name+j,2,0))return pe32_error1410(998,0);
   if(!name[j])break;
   if(j==63)return pe32_error1410(1313,0);
  }
  uint64_t id=profile_luid36(name);
  if(!id)return pe32_error1410(1313,0);
  return user8(a[2],&id,8,1)?pe32_error1410(998,0):1;
 }
 if(api==X86_OPEN_TOKEN36){
  unsigned zero=0;
  if(!a[2]||user8(a[2],&zero,4,1))return pe32_error1410(87,0);
  if(a[0]!=UINT32_MAX)return pe32_error1410(6,0);
  if(a[1]&~0x20028u)return pe32_error1410(5,0);
  const v6_entry *owner=find8(input8.user_root);
  if(!owner||owner->kind!=2)return pe32_error1410(1008,0);
  unsigned i=0;
  while(i<32&&space->profile_tokens36[i].handle)++i;
  if(i==32||space->profile_generation36>=0x7fffff)return pe32_error1410(8,0);
  unsigned handle=0x30000000u|(++space->profile_generation36<<5)|i;
  if(user8(a[2],&handle,4,1))return pe32_error1410(998,0);
  space->profile_tokens36[i].handle=handle;
  space->profile_tokens36[i].access=a[1];
  return 1;
 }
 unsigned i=a[0]&31;
 if(!a[0]||space->profile_tokens36[i].handle!=a[0])return pe32_error1410(6,0);
 unsigned access=space->profile_tokens36[i].access;
 if(api==X86_CLOSE_HANDLE1410){
  space->profile_tokens36[i].handle=0;
  return 1;
 }
 if(api==X86_TOKEN_INFO36){
  if(!(access&8))return pe32_error1410(5,0);
  if(a[1]!=1&&a[1]!=3&&a[1]!=8)return pe32_error1410(a[1]==9?1349:50,0);
  struct {uint32_t sid,attrs;uint8_t data[W8_PROFILE_SID_BYTES1411];} user={0};
  unsigned required=a[1]==1?sizeof(user):4,value=a[1]==8?1:PROFILE_PRIVILEGE_COUNT36;
  if(!a[4]||user8(a[4],&required,4,1))return pe32_error1410(87,0);
  if(a[3]<required)return pe32_error1410(122,0);
  if(a[1]==1){user.sid=a[2]+8;profile_sid1411(user.data);}
  return user8(a[2],a[1]==1?(void*)&user:(void*)&value,required,1)?pe32_error1410(998,0):1;
 }
 unsigned count=0,changed=0,required=4;
 if(!a[1]){
  if(!a[2])return pe32_error1410(87,0);
  if(user8(a[2],&count,4,0)||count>(UINT32_MAX-4)/12||
     !user_access142(a[2],4u+12u*count,1))return pe32_error1410(998,0);
 }
 unsigned status=profile_adjust36(access,a[4]!=0,a[1],count,a[3],&changed);
 if(status==5)return pe32_error1410(status,0);
 if(a[4]){
  if(!a[5]||user8(a[5],&required,4,1))return pe32_error1410(998,0);
  if(status==122)return pe32_error1410(122,0);
  if(user8(a[4],&changed,4,1))return pe32_error1410(998,0);
 }
 return pe32_error1410(status,1);
}

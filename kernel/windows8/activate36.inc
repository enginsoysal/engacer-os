/* Per-process i386 ShellLink. The object holds only guest values. No
 * vtable entry points into kernel memory. Serialized by the Windows worker. */
#include <engine/linkids36.h>
typedef struct {
 uint32_t table,methods[21],refs,show,icon;
 uint16_t text[5][260];
} guest_link36;
_Static_assert(sizeof(guest_link36)>2048&&sizeof(guest_link36)<=4096,"one private link allocation");
static unsigned link_iid36(const uint8_t*iid){
 return !memcmp(iid,shell_iid148,16)||!memcmp(iid,unknown_iid148,16);
}
static uint32_t activate36(const uint32_t*a){
 uint32_t zero=0;
 uint8_t cls[16],iid[16];
 if(!a[4]||user8(a[4],&zero,4,1)||user8(a[0],cls,16,0)||user8(a[3],iid,16,0))return 0x80004003u;
 if(a[1])return 0x80040110u;
 if(!threads142[current142].apartment_refs36)return 0x800401f0u;
 if(!(a[2]&1u)||(a[2]&~0x17u)||memcmp(cls,shell_clsid148,16))return 0x80040154u;
 if(!link_iid36(iid))return 0x80004002u;
 uint32_t address=slab_alloc36(sizeof(guest_link36),3);
 if(!address)return 0x8007000eu;
 guest_link36 object={.table=address+4,.refs=1,.show=1};
 for(unsigned i=0;i<21;++i)object.methods[i]=PE32_THUNKS1410+16u*(X86_LINK36+i);
 if(user8(address,&object,sizeof(object),1)||user8(a[4],&address,4,1)){
  slab_release36(address,3);return 0x80004003u;
 }
 return 0;
}
static uint32_t link_method36(unsigned slot,const uint32_t*a){
 uint32_t self=a[0];
 crt_slab36*owner=crt_owner36(self);
 guest_link36 obj;
 if((self&65535u)||!owner||owner->local!=3||owner->stride!=sizeof(obj)||
    user8(self,&obj,sizeof(obj),0)||!obj.refs)
  return slot==1||slot==2?0:0x80070006u;
 if(slot==0){
  uint32_t nil=0;uint8_t iid[16];
  if(user8(a[2],&nil,4,1)||user8(a[1],iid,16,0))return 0x80004003u;
  if(!link_iid36(iid))return 0x80004002u;
  if(obj.refs==UINT32_MAX)return 0x8007000eu;
  if(user8(a[2],&self,4,1))return 0x80004003u;
 }
 if(slot<=2){
  if(slot==2){
   if(!--obj.refs){slab_release36(self,3);return 0;}
  }else if(obj.refs!=UINT32_MAX)++obj.refs;
  if(user8(self,&obj,sizeof(obj),1))return slot?0:0x80004003u;
  return slot?obj.refs:0;
 }
 if(slot==14)return user8(a[1],&obj.show,4,1)?0x80004003u:0;
 if(slot==15){
  if(a[1]!=1&&a[1]!=3&&a[1]!=7)return 0x80070057u;
  obj.show=a[1];
 }else{
  unsigned field,set;
  switch(slot){
   case 3:if(a[3]||a[4])return 0x80004001u;field=0;set=0;break;
   case 20:field=0;set=1;break;
   case 6:case 7:field=3;set=slot&1;break;
   case 8:case 9:field=1;set=slot&1;break;
   case 10:case 11:field=2;set=slot&1;break;
   case 16:case 17:field=4;set=slot&1;break;
   default:return 0x80004001u;
  }
  uint16_t*text=obj.text[field];
  if(set){
   if(!a[1])return 0x80070057u;
   unsigned n=0;
   for(;n<260;++n){
    if(user8((uint64_t)a[1]+2*n,text+n,2,0))return 0x80004003u;
    if(!text[n])break;
   }
   if(n==260)return 0x800700ceu;
   for(unsigned at=0;at<n;){uint32_t cp;if(!decode_utf16_143(text,n,&at,&cp))return 0x80070459u;}
   if(!field&&(n<3||n>255||(text[0]!='C'&&text[0]!='c')||text[1]!=':'||text[2]!='\\'))return 0x80070032u;
   if(slot==17)obj.icon=a[2];
  }else{
   if(!a[2]||a[2]>32768||!user_access142(a[1],a[2]*2,2))return 0x80070057u;
   unsigned n=0;while(n<260&&text[n])++n;
   if(n==260||n>=a[2])return 0x8007007au;
   if(slot==16&&user8(a[3],&obj.icon,4,1))return 0x80004003u;
   return user8(a[1],text,2*(n+1),1)?0x80004003u:(!field&&!n);
  }
 }
 return user8(self,&obj,sizeof(obj),1)?0x80004003u:0;
}

#include <engine/wintext36.h>
/* Never pass a guest pointer to the shared codecs. A bounded local
 * input window can span guest pages and preserves embedded NULs. */
static uint32_t pe32_convert36(unsigned wide,const uint32_t *a){
 unsigned cp=a[0],flags=a[1],width=wide?2:1,step=wide?1:2;
 int count=(int32_t)a[3],cap=(int32_t)a[5];
 if(!a[2]||!count||count< -1||cap<0||(cap&&!a[4])||(cap&&a[2]==a[4])||
    (cp!=0&&cp!=1&&cp!=1252&&cp!=65001))return pe32_error1410(87,0);
 if(!wide&&(flags&~8u))return pe32_error1410(87,0);
 if(wide&&cp==65001&&(a[6]||a[7]))return pe32_error1410(87,0);
 if(wide&&(flags&~(cp==65001?0x80u:0x400u)))return pe32_error1410(cp==65001?1004:87,0);
 unsigned n=(unsigned)count;
 if(count==-1){
  n=pe32_measure36(a[2],width);
  if(n>=INT32_MAX)return pe32_error1410(998,0);
  ++n;
 }
 if(!user_access142(a[2],(uint64_t)n*width,1))return pe32_error1410(998,0);
 char fallback='?';int replaced=0;
 if(wide&&a[6]&&user8(a[6],&fallback,1,0))return pe32_error1410(998,0);
 if(wide&&a[7]&&!user_access142(a[7],4,2))return pe32_error1410(998,0);
 unsigned used=0;
 for(unsigned i=0;i<n;){
  uint16_t src[2]={0},dst[2];
  unsigned avail=n-i;
  if(avail>4/width)avail=4/width;
  if(user8(a[2]+(uint64_t)i*width,src,avail*width,0))return pe32_error1410(998,0);
  unsigned consumed=1,produced;
  if(wide){
   if(avail>1&&src[0]>=0xd800&&src[0]<=0xdbff&&src[1]>=0xdc00&&src[1]<=0xdfff)consumed=2;
   unsigned error=0;int changed=0;
   produced=win_wc36(&error,cp,flags,src,(int)consumed,(char*)dst,4,
                     a[6]?&fallback:0,a[7]?&changed:0);
   if(error)return pe32_error1410(error,0);
   replaced|=changed;
  }else{
   unsigned value;
   consumed=win_decode36(cp,flags,(const uint8_t*)src,avail,&value);
   if(!consumed)return pe32_error1410(1113,0);
   produced=win_units_out36(value,dst);
  }
  if(produced>INT32_MAX-used||(cap&&used+produced>(unsigned)cap)){
   /* The substitution flag includes the scalar that did not fit. */
   if(wide&&a[7]&&user8(a[7],&replaced,4,1))return pe32_error1410(998,0);
   return pe32_error1410(122,0);
  }
  if(cap&&user8(a[4]+(uint64_t)used*step,dst,produced*step,1))return pe32_error1410(998,0);
  i+=consumed;used+=produced;
 }
 if(wide&&a[7]&&user8(a[7],&replaced,4,1))return pe32_error1410(998,0);
 return used;
}
static uint32_t pe32_text36(unsigned api,const uint32_t *a){
 if(api==X86_MB36||api==X86_WC36)return pe32_convert36(api==X86_WC36,a);
 if(api==X86_CMPTIME36){
  uint64_t left,right;
  if(user8(a[0],&left,8,0)||user8(a[1],&right,8,0))return pe32_error1410(998,0);
  return (uint32_t)win_compare36(left,right);
 }
 if(!a[0]||!a[1])return pe32_error1410(87,api==X86_STRCMP36?(a[0]?1u:a[1]?UINT32_MAX:0):0);
 if(api==X86_STRCMP36){
  for(uint64_t off=0;;off+=2){
   uint16_t left,right;
   if(user8(a[0]+off,&left,2,0)||user8(a[1]+off,&right,2,0))return pe32_error1410(998,0);
   if(left!=right||!left)return (uint32_t)win_compare36(left,right);
  }
 }
 unsigned length=pe32_measure36(a[1],2);
 unsigned prefix=api==X86_STRCAT36?pe32_measure36(a[0],2):0;
 if(length==UINT32_MAX||prefix==UINT32_MAX)return pe32_error1410(998,0);
 uint64_t target=a[0]+(uint64_t)prefix*2,bytes=((uint64_t)length+1)*2;
 if(!user_access142(target,bytes,2))return pe32_error1410(998,0);
 unsigned reverse=target>a[1]&&target<a[1]+bytes;
 while(bytes){
  uint8_t block[128];
  unsigned take=bytes>sizeof(block)?sizeof(block):(unsigned)bytes;
  uint64_t off=reverse?bytes-take:((uint64_t)length+1)*2-bytes;
  if(user8(a[1]+off,block,take,0)||user8(target+off,block,take,1))return pe32_error1410(998,0);
  bytes-=take;
 }
 return a[0];
}

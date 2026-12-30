/* Translate only the i386 call frame. Keep the existing file grants,
 * generation checks, sharing rules, metadata and V6 operations. */
static uint32_t pe32_full_path36(const uint32_t *args){
 uint32_t size=args[1],out=args[2],part=args[3],position=0;
 if(part&&user8(part,&position,4,1))return pe32_error1410(998,0);
 if(!args[0]||(size&&!out))return pe32_error1410(87,0);
 w8_path_result143 path;
 int64_t rc=path_user_resolve1410(args[0],0,&path,3);
 if(rc<0)return pe32_error1410((unsigned)-rc,0);
 unsigned n=0;while(n<512&&path.windows[n])n++;
 if(n==512)return pe32_error1410(206,0);
 if(size<=n)return n+1;
 if(out>UINT32_MAX-2*(n+1)+1||user8(out,path.windows,2*(n+1),1))return pe32_error1410(998,0);
 if(part&&n&&path.windows[n-1]!='\\'){
  unsigned i=n;while(i&&path.windows[i-1]!='\\')i--;
  position=out+2*i;
  if(user8(part,&position,4,1))return pe32_error1410(998,0);
 }
 return n;
}
static unsigned pe32_volume_path36(uint32_t name){
 if(!name)return 0;
 uint16_t first;
 if(user8(name,&first,2,0))return 998;
 if(!first)return 3;
 w8_path_result143 path;
 int64_t rc=path_user_resolve1410(name,0,&path,3);
 if(rc<0)return rc==-15?3:(unsigned)-rc;
 const uint16_t *root=path.windows;
 if(root[0]=='C'&&root[1]==':'&&root[2]=='\\'&&!root[3])return 0;
 rc=path_user_resolve1410(name,0,&path,0);
 if(rc<0)return (unsigned)-rc;
 if(!path8(path.native,0))return 5;
 const v6_entry *entry=find8(path.native);
 if(!entry){
  unsigned end=length8(path.native);
  while(end&&path.native[end-1]!='/')--end;
  if(end<=1)return 3;
  path.native[end-1]=0;
  const v6_entry *parent=find8(path.native);
  return parent&&parent->kind==2?2:3;
 }
 w8_file_info info;
 unsigned error=information8(entry,&info);
 if(error)return error;
 return info.kind==2?0:267;
}
static uint32_t pe32_diskfree36(const uint32_t *args){
 unsigned error=pe32_volume_path36(args[0]);
 if(error)return pe32_error1410(error,0);
 for(unsigned i=1;i<=4;i++)if(args[i]&&!user_access142(args[i],4,2))return pe32_error1410(998,0);
 const v6_volume *v=m6_volume();
 if(!v)return pe32_error1410(21,0);
 uint64_t capacity=v6_capacity(v),used=v6_used(v);
 if(used>capacity)return pe32_error1410(1117,0);
 /* Same 512-byte logical sectors as the AMD64 interface. */
 uint32_t values[]={V6_PAGE/512,512,(uint32_t)((capacity-used)/V6_PAGE),(uint32_t)(capacity/V6_PAGE)};
 for(unsigned i=0;i<4;i++)if(args[i+1]&&user8(args[i+1],values+i,4,1))return pe32_error1410(998,0);
 return 1;
}
static uint32_t pe32_path_op36(unsigned api,const uint32_t *args){
 unsigned narrow=1;
 switch(api){
 case X86_GETATTR_A36:api=X86_GETATTR36;break;
 case X86_SETATTR_A36:api=X86_SETATTR36;break;
 case X86_MKDIR_A36:api=X86_MKDIR36;break;
 case X86_RMDIR_A36:api=X86_RMDIR36;break;
 case X86_DELETE_A36:api=X86_DELETE36;break;
 case X86_MOVE_A36:api=X86_MOVE36;break;
 case X86_MOVEEX_A36:api=X86_MOVEEX36;break;
 default:narrow=0;break;
 }
 uint32_t failure=api==X86_GETATTR36?UINT32_MAX:0;
#ifdef ENGINE_TRACE_FILE_OPERATIONS
 if(api==X86_MOVEEX36){
  serial_text("WIN32_MOVE flags=");serial_hex(args[2]);serial_text("\n");
 }
#endif
 /* Both native paths resolve inside V6. COPY_ALLOWED permits a fallback
  * for a different volume, but never forces a copy on the same one. */
 if((api==X86_MKDIR36&&args[1])||(api==X86_MOVEEX36&&(args[2]&~3u)))
  return pe32_error1410(50,failure);
 w8_path_result143 source;
 if(narrow&&!args[0])return pe32_error1410(87,failure);
 unsigned lookup=(api==X86_GETATTR36||api==X86_MKDIR36)?8:0;
 int64_t status=narrow?path_ansi_mode36(args[0],&source,lookup):path_user_resolve1410(args[0],0,&source,lookup);
 if(status)return pe32_error1410((unsigned)-status,failure);
 const char *path=source.native;
 unsigned error=0;
 switch(api){
 case X86_MKDIR36:case X86_RMDIR36:
  status=directory_change36(path,api==X86_MKDIR36?16:17);
  if(status<0)error=(unsigned)-status;
  break;
 case X86_MOVE36:case X86_MOVEEX36:{
  w8_path_result143 destination;
  if(narrow&&!args[1])return pe32_error1410(87,0);
  status=narrow?path_ansi_mode36(args[1],&destination,4):path_user_resolve1410(args[1],0,&destination,4);
  if(status)return pe32_error1410((unsigned)-status,0);
  error=file_move143(path,destination.native,api==X86_MOVE36?0:(args[2]&1u));
  break;
 }
 case X86_SETATTR36:error=file_attributes143(path,args[1]);break;
 case X86_GETATTR36:case X86_DELETE36:{
  if(!path8(path,0)&&!(api==X86_GETATTR36&&profile_ancestor36(path)))return pe32_error1410(5,failure);
  const v6_entry *entry=find8(path);
  if(!entry)return pe32_error1410(2,failure);
  w8_file_info info;
  error=information8(entry,&info);
  if(error)break;
  if(api==X86_GETATTR36)return info.attributes;
  error=info.kind==1?file_delete143(path):5;
  break;
 }
 default:return pe32_error1410(50,failure);
 }
 return error?pe32_error1410(error,failure):1;
}

#include <engine/winfilelabel36.h>
static uint32_t pe32_file_info36(const uint32_t*a){
 struct {uint32_t icon,index,attributes;uint16_t name[260],type[80];} result={0};
 _Static_assert(sizeof(result)==692,"i386 SHFILEINFOW");
 if(!a[0]||!a[2]||a[3]<sizeof(result))return pe32_error1410(87,0);
 unsigned flags=a[4];
 if((flags&~0x610u)||!(flags&0x600u))return pe32_error1410(50,0);
 if(!user_access142(a[2],sizeof(result),2))return pe32_error1410(998,0);
 uint16_t path[1024];
 unsigned i=0;
 for(;i<1024;++i){
  if(user8((uint64_t)a[0]+2*i,path+i,2,0))return pe32_error1410(998,0);
  if(!path[i])break;
 }
 if(i==1024)return pe32_error1410(206,0);
 unsigned attributes=a[1];
 if(!(flags&0x10)){
  attributes=pe32_path_op36(X86_GETATTR36,a);
  if(attributes==UINT32_MAX)return 0;
 }
 unsigned folder=!!(attributes&0x10);
 result.index=folder;
 unsigned error=shell_label36(path,folder,flags,result.name,result.type);
 if(error)return pe32_error1410(error,0);
 if(user8(a[2],&result,sizeof(result),1))return pe32_error1410(998,0);
 return 1;
}

/* OPEN_ALWAYS preserves the target until the shared V6 copy commits. */
static uint32_t pe32_copyfile36(const uint32_t *args){
 w8_path_result143 source,dest;
 int64_t rc=path_user_resolve1410(args[1],0,&dest,4);
 if(rc>=0)rc=path_user_resolve1410(args[0],0,&source,0);
 if(rc<0)return pe32_error1410((unsigned)-rc,0);
 if(!path8(dest.native,1))return pe32_error1410(5,0);
 int64_t input=file_open143(source.native,9,1,3,128,0);
 if(input<0)return pe32_error1410((unsigned)-input,0);
 file_object143 *from=file_objects143[files8[input].object];
 const v6_entry *previous=find8(dest.native);
 unsigned error=0;
 if(previous){
  w8_file_info target;
  error=information8(previous,&target);
  if(!error){
   if(args[2])error=80;
   else if(target.kind!=1||(target.attributes&3))error=5;
   else if(previous==find8(source.native))error=32;
  }
 }
 if(!error){
  int64_t output=file_open143(dest.native,18,0,args[2]?1:4,128,0);
  if(output<0)error=(unsigned)-output;
  else{
   file_object143 *to=file_objects143[files8[output].object];
   rc=file_copy148(output,file_token143(input));
   if(rc<0)error=(unsigned)-rc;
   else{
    w8_file_info completed={0};
    completed.attributes=from->metadata.attributes;
    completed.time[0]=to->metadata.times[0];
    completed.time[1]=now8();
    completed.time[2]=from->metadata.times[2];
    error=file_set_metadata143(to,&completed);
   }
   unsigned closed=close8(output,1);
   if(!error)error=closed;
   if(error&&!previous&&file_delete143(dest.native))error=1117;
  }
 }
 unsigned closed=close8(input,1);
 if(!error)error=closed;
 return error?pe32_error1410(error,0):1;
}

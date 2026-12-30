/* Ordinary silent FO_DELETE. Snapshot and validate all selected objects
 * before changing the volume. The desktop recycle bin and dialogs are
 * separate operations. Never turn a recycle request into a permanent delete. */
typedef struct {
 uint8_t selected[V6_ENTRIES/8];
 char path[1024];
} shell_selection36;
_Static_assert(sizeof(shell_selection36)<=4096,"one owned page");
static unsigned shell_select36(shell_selection36 *work,uint64_t cursor){
 const v6_volume *v=m6_volume();
 for(unsigned count=0;count<=V6_ENTRIES;++count){
  char *name=work->path;
  unsigned error=path_user_string143(cursor,name,sizeof(work->path));
  if(error)return error;
  if(!name[0])return count?0:87;
  if(count==V6_ENTRIES)return 4;
  if(length8(name)<4||name[1]!=':'||name[2]!='\\')return 87;
  unsigned at=0,units=0,n=length8(name);
  while(at<n){
   uint32_t cp;
   if(!decode_utf8_143(name,n,&at,&cp))return 1113;
   if(cp=='*'||cp=='?')return 50;
   units+=cp>65535?2:1;
  }
  cursor+=2u*(units+1);
  /* Disallow traversal components even when normalization would resolve them. */
  for(unsigned j=3;j<=n;++j)if(!name[j]||name[j]=='\\'||name[j]=='/'){
   if(name[j-1]=='.')return 87;
  }
  w8_path_result143 path;
  int64_t result=path_text26(name,0,&path,0);
  if(result)return (unsigned)-result;
  if(!path8(path.native,1)||equal8(path.native,input8.product_root)||
     equal8(path.native,input8.user_root))return 5;
  if(!find8(path.native))return 2;
  for(unsigned i=0;i<V6_ENTRIES;++i){
   const v6_entry *file=v->entries+i;
   if(!file->kind||!prefix8(file->path,path.native))continue;
   if(!path_content1410(file->path)||!path8(file->path,1)||
      exe_image_pinned148(file->path)||file_denied36(file->path,V6_DENY_WRITE))return 5;
   if(file_object_slot143(file->path)<FILE_OBJECTS143)return 32;
   w8_file_info info;
   error=information8(file,&info);
   if(error)return error;
   if(info.attributes&0x400)return 50;
   if(file->kind==1&&(info.attributes&1))return 5;
   work->selected[i/8]|=(uint8_t)(1u<<(i%8));
  }
 }
 return 87;
}
/* CopyFile and shell copies use the same V6 permissions, sharing,
 * metadata and transfer implementation. No host paths or shell callbacks. */
static unsigned copy_native36(const char *source,const char *dest,unsigned exclusive){
 if(!path8(dest,1))return 5;
 int64_t input=file_open143(source,9,1,3,128,0);
 if(input<0)return (unsigned)-input;
 file_object143 *from=file_objects143[files8[input].object];
 const v6_entry *previous=find8(dest);
 unsigned error=0;
 if(previous){
  w8_file_info target;
  error=information8(previous,&target);
  if(!error){
   if(exclusive)error=80;
   else if(target.kind!=1||(target.attributes&3))error=5;
   else if(previous==find8(source))error=32;
  }
 }
 if(!error){
  int64_t output=file_open143(dest,18,0,exclusive?1:4,128,0);
  if(output<0)error=(unsigned)-output;
  else{
   file_object143 *to=file_objects143[files8[output].object];
   int64_t rc=file_copy148(output,file_token143(input));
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
   if(error&&!previous&&file_delete143(dest))error=1117;
  }
 }
 unsigned closed=close8(input,1);
 if(!error)error=closed;
 return error;
}
static unsigned shell_single36(uint64_t list,char *name,unsigned capacity){
 if(!list)return 87;
 unsigned error=path_user_string143(list,name,capacity);
 if(error)return error;
 unsigned n=length8(name),at=0,units=0;
 if(n<3||name[1]!=':'||(name[2]!='\\'&&name[2]!='/'))return 87;
 while(at<n){
  uint32_t cp;
  if(!decode_utf8_143(name,n,&at,&cp))return 1113;
  if(cp=='*'||cp=='?')return 50;
  units+=cp>65535?2:1;
 }
 uint16_t next;
 uint64_t tail=list+2u*(units+1);
 if(tail<list||user8(tail,&next,sizeof(next),0))return 998;
 return next?50:0;
}
/* One absolute regular source and one existing destination directory.
 * Reject unsupported multiple selections before making any change. */
static unsigned shell_copy36(uint64_t from,uint64_t to,uint16_t flags){
 if((flags&~0x614u)||(flags&0x14u)!=0x14u)return 50;
 char name[1024],dir[1024];
 unsigned error=shell_single36(from,name,sizeof(name));
 if(!error)error=shell_single36(to,dir,sizeof(dir));
 if(error)return error;
 w8_path_result143 source,target;
 int64_t rc=path_text26(name,0,&source,0);
 if(rc)return (unsigned)-rc;
 const v6_entry *input=find8(source.native);
 if(!input)return 2;
 if(input->kind!=1)return 50;
 unsigned n=length8(dir);
 while(n>3&&(dir[n-1]=='\\'||dir[n-1]=='/'))dir[--n]=0;
 rc=path_text26(dir,0,&target,0);
 if(rc)return (unsigned)-rc;
 const v6_entry *folder=find8(target.native);
 if(!folder||folder->kind!=2)return 3;
 const char *leaf=name;
 for(const char *c=name;*c;c++)if(*c=='\\'||*c=='/')leaf=c+1;
 if(!*leaf||equal8(leaf,".")||equal8(leaf,".."))return 87;
 if(dir[n-1]!='\\'&&dir[n-1]!='/'&&path_append143(dir,"\\",sizeof(dir)))return 206;
 if(path_append143(dir,leaf,sizeof(dir)))return 206;
 rc=path_text26(dir,0,&target,4);
 if(rc)return (unsigned)-rc;
 return copy_native36(source.native,target.native,0);
}
static unsigned shell_operation36(uint64_t request,unsigned narrow){
 /* SDK shellapi.h uses byte packing for x86. Its BOOL starts at 18.
  * The naturally aligned Win64 structure puts the BOOL at 36. */
 uint8_t record[56];
 unsigned aborted=1,op=0,offset=narrow?18:36;
 uint16_t flags=0;uint64_t from=0,to=0,mappings=0;
 if(!request||user8(request,record,narrow?30:56,0)||
    user8(request+offset,&aborted,4,1))return 87;
 memcpy(&op,record+(narrow?4:8),4);
 memcpy(&from,record+(narrow?8:16),narrow?4:8);
 memcpy(&to,record+(narrow?12:24),narrow?4:8);
 memcpy(&flags,record+(narrow?16:32),2);
 memcpy(&mappings,record+(narrow?22:40),narrow?4:8);
 if(op==2){
  unsigned result=shell_copy36(from,to,flags);
#ifdef ENGINE_TRACE_FILE_OPERATIONS
  serial_text("SHELL_COPY flags=");serial_hex(flags);
  serial_text(" status=");serial_hex(result);serial_text("\n");
#endif
  if(result)return result;
  aborted=0;
  return user8(request+offset,&aborted,4,1)?998:0;
 }
 if(op!=3||flags!=0x614||to||mappings)return 50;
 if(!from)return 87;
 shell_selection36 *work=(shell_selection36*)(uintptr_t)allocate8();
 if(!work)return 8;
 memset(work,0,sizeof(*work));
 unsigned error=shell_select36(work,from);
 const v6_volume *v=m6_volume();
 while(!error){
  unsigned longest=0,index=V6_ENTRIES;
  for(unsigned j=0;j<V6_ENTRIES/8;++j){
   unsigned bits=work->selected[j];
   while(bits){
    unsigned i=8*j+(unsigned)__builtin_ctz(bits);
    bits&=bits-1;
    unsigned length=length8(v->entries[i].path);
    if(length>longest){longest=length;index=i;}
   }
  }
  if(index==V6_ENTRIES)break;
  work->selected[index/8]&=(uint8_t)~(1u<<(index%8));
  /* file_delete143 also removes metadata after the catalog slot is cleared. */
  copy8(work->path,v->entries[index].path,sizeof(work->path));
  error=file_delete143(work->path);
 }
 free_owned8((uintptr_t)work);
 if(error)return error;
 aborted=0;
 return user8(request+offset,&aborted,4,1)?998:0;
}

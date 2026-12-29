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

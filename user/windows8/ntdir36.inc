// Read-only per-process file namespace. The two paths are those accepted
// by NtOpenFile. Device and link names come from the active drive mapping.
typedef struct object_directory36 {
 struct object_directory36 *next;
 HANDLE handle;
 unsigned kind,access;
} object_directory36;
typedef struct {nt_text36 name,type;} object_entry36;
static object_directory36 *directories36;
static lock142 directory_lock36;
static uint64_t directory_serial36;
static int directory_close36(HANDLE handle){
 lock_enter142(&directory_lock36);
 object_directory36 **link=&directories36;
 while(*link&&(*link)->handle!=handle)link=&(*link)->next;
 object_directory36 *d=*link;
 if(d)*link=d->next;
 lock_leave142(&directory_lock36);
 if(!d){last8(6);return 0;}
 free8(d);return 1;
}
static unsigned MS nt_open_dir36(HANDLE *out,unsigned access,const nt_attributes36 *attrs){
 if(!out||!attrs||sys8(W8_SYS_ACCESS,(uintptr_t)out,8,2,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)attrs,sizeof(*attrs),1,0,0))return 0xc0000005u;
 nt_attributes36 a=*attrs;
 if(a.length!=sizeof(a))return 0xc000000du;
 if(a.root||a.flags&~0x40u||a.descriptor||a.quality)return 0xc00000bbu;
 if(access&~0x80020003u)return 0xc0000022u;
 if(!a.name||sys8(W8_SYS_ACCESS,(uintptr_t)a.name,sizeof(*a.name),1,0,0))return 0xc0000005u;
 nt_text36 name=*a.name;
 if((name.length&1)||name.length>name.capacity||!name.length)return 0xc0000033u;
 if(!name.buffer||sys8(W8_SYS_ACCESS,(uintptr_t)name.buffer,name.length,1,0,0))return 0xc0000005u;
 const WCHAR *dirs[]={u"\\",u"\\??",u"\\Device"};
 unsigned kind=0;
 for(;kind<3;kind++){
  const WCHAR *pattern=dirs[kind];
  if(wlen8(pattern)*2!=name.length)continue;
  unsigned i=0;
  for(;pattern[i];++i){
   WCHAR x=name.buffer[i],y=pattern[i];
   if(a.flags&0x40){
    if(x>='A'&&x<='Z')x+=32;
    if(y>='A'&&y<='Z')y+=32;
   }
   if(x!=y)break;
  }
  if(!pattern[i])break;
 }
 if(kind==3)return 0xc0000034u;
 unsigned saved=f_GetLastError();
 object_directory36 *d=alloc8(sizeof(*d));
 last8(saved);
 if(!d)return 0xc0000017u;
 lock_enter142(&directory_lock36);
 if(directory_serial36>=UINT64_C(0xffffffffffff)){
  lock_leave142(&directory_lock36);free8(d);return 0xc000009au;
 }
 HANDLE handle=UINT64_C(0x4f44000000000000)|++directory_serial36;
 *d=(object_directory36){directories36,handle,kind,access};
 directories36=d;
 lock_leave142(&directory_lock36);
 *out=handle;
 return 0;
}
static unsigned MS nt_query_dir36(HANDLE handle,object_entry36 *buffer,unsigned capacity,
                                   unsigned char single,unsigned char restart,unsigned *context,
                                   unsigned *used){
 lock_enter142(&directory_lock36);
 object_directory36 *d=directories36;
 while(d&&d->handle!=handle)d=d->next;
 unsigned kind=d?d->kind:3,access=d?d->access:0;
 lock_leave142(&directory_lock36);
 if(kind==3)return 0xc0000008u;
 if(!(access&0x80000001u))return 0xc0000022u;
 if(!context||sys8(W8_SYS_ACCESS,(uintptr_t)context,4,3,0,0)||
    (used&&sys8(W8_SYS_ACCESS,(uintptr_t)used,4,2,0,0)))return 0xc0000005u;
 unsigned start=restart?0:*context,total=kind?1:2;
 if(start>=total){if(used)*used=0;return 0x8000001au;}
 const WCHAR *names[2]={u"??",u"Device"};
 const WCHAR *type=u"Directory";
 WCHAR drive[8],device[128];
 if(kind){
  unsigned saved=f_GetLastError();
  int ok=f_GetVolumeInformationW(0,0,0,0,0,0,0,0)&&
         f_QueryDosDeviceW(0,drive,8)&&f_QueryDosDeviceW(drive,device,128);
  last8(saved);
  if(!ok)return 0xc00000a3u;
  const WCHAR *leaf=device;
  for(unsigned i=0;device[i];i++)if(device[i]=='\\')leaf=device+i+1;
  names[0]=kind==1?drive:leaf;
  type=kind==1?u"SymbolicLink":u"Device";
 }
 unsigned count=0,bytes=sizeof(*buffer);
 for(unsigned i=start;i<total;i++){
  unsigned extra=sizeof(*buffer)+2*(wlen8(names[i])+wlen8(type)+2);
  if(bytes+extra>capacity){
   if(!count){if(used)*used=bytes+extra;return 0xc0000023u;}
   break;
  }
  bytes+=extra;++count;
  if(single)break;
 }
 if(!buffer||sys8(W8_SYS_ACCESS,(uintptr_t)buffer,bytes,2,0,0))return 0xc0000005u;
 memset(buffer,0,bytes);
 WCHAR *cursor=(WCHAR *)(buffer+count+1);
 for(unsigned i=0;i<count;i++){
  unsigned n=wlen8(names[start+i])+1;
  memcpy(cursor,names[start+i],n*2);nt_init_text36(&buffer[i].name,cursor);
  cursor+=n;
  n=wlen8(type)+1;
  memcpy(cursor,type,n*2);nt_init_text36(&buffer[i].type,cursor);
  cursor+=n;
 }
 *context=start+count;
 if(used)*used=bytes;
 return !single&&start+count<total?0x105u:0;
}

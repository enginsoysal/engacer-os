/* NT counted strings use byte lengths. Initialization borrows the source;
 * converted paths instead own their buffers on the process heap. */
typedef struct {uint16_t length,capacity;WCHAR *buffer;} nt_text36;
static void MS nt_init_text36(nt_text36 *out,WCHAR *source){
 if(!out)return;
 unsigned n=0;
 if(source)while(n<32766&&source[n])++n;
 out->length=(uint16_t)(n*2);out->capacity=source?(uint16_t)(n*2+2):0;
 out->buffer=source;
}
static unsigned char MS nt_free_heap36(HANDLE heap,unsigned flags,void *p){
 unsigned saved=f_GetLastError();
 int ok=f_HeapFree(heap,flags,p);
 last8(saved);return (unsigned char)ok;
}
static void MS nt_free_text36(nt_text36 *out){
 if(!out)return;
 if(out->buffer)nt_free_heap36(f_GetProcessHeap(),0,out->buffer);
 *out=(nt_text36){0};
}
static unsigned MS nt_close36(HANDLE h){
 unsigned saved=f_GetLastError();
 int ok=f_CloseHandle(h);
 unsigned error=f_GetLastError();last8(saved);
 if(ok)return 0;
 if(error==5)return 0xc0000022u;
 if(error==1117)return 0xc0000185u;
 return 0xc0000008u;
}
static unsigned MS nt_dospath36(const WCHAR *name,nt_text36 *out,WCHAR **part,void *relative){
 if(!out||!name)return 0xc000000du;
 if(part)*part=0;
 *out=(nt_text36){0};
 if(relative)memset(relative,0,32);
 if(!*name)return 0xc0000033u;
 const WCHAR *prefix=u"\\??\\",*tail=name;
 WCHAR *scratch=0;
 unsigned saved=f_GetLastError();
 if(name[0]=='\\'&&name[1]=='\\'&&(name[2]=='?'||name[2]=='.')&&name[3]=='\\'){
  tail=name+4;
  if(!*tail)return 0xc0000033u;
 }else if(name[0]=='\\'&&name[1]=='\\'){
  scratch=alloc8(32768*sizeof(WCHAR));
  if(!scratch)return 0xc0000017u;
  unsigned hr=path_canon36(scratch,32768,name);
  if(hr||scratch[0]!='\\'||scratch[1]!='\\'||!scratch[2]){
   free8(scratch);return 0xc0000033u;
  }
  prefix=u"\\??\\UNC\\";tail=scratch+2;
 }else{
  unsigned n=f_GetFullPathNameW(name,0,0,0);
  if(!n){last8(saved);return 0xc0000033u;}
  scratch=alloc8((n+1)*sizeof(WCHAR));
  if(!scratch){last8(saved);return 0xc0000017u;}
  unsigned got=f_GetFullPathNameW(name,n,scratch,0);
  last8(saved);
  if(!got||got>=n){free8(scratch);return 0xc0000033u;}
  unsigned original=wlen8(name);
  if((name[original-1]=='\\'||name[original-1]=='/')&&scratch[got-1]!='\\'){
   scratch[got++]='\\';scratch[got]=0;
  }
  tail=scratch;
 }
 size_t base=wlen8(prefix),units=wlen8(tail);
 if(units>32766-base){if(scratch)free8(scratch);return 0xc0000106u;}
 WCHAR *buf=f_HeapAlloc(f_GetProcessHeap(),0,(base+units+1)*sizeof(WCHAR));
 if(buf){
  memcpy(buf,prefix,base*sizeof(WCHAR));
  memcpy(buf+base,tail,(units+1)*sizeof(WCHAR));
  nt_init_text36(out,buf);
  if(part&&units&&tail[units-1]!='\\'){
   while(units&&tail[units-1]!='\\')--units;
   *part=buf+base+units;
  }
 }
 if(scratch)free8(scratch);
 last8(saved);return buf?0:0xc0000017u;
}

typedef struct {
 unsigned length;
 HANDLE root;
 const nt_text36 *name;
 unsigned flags;
 void *descriptor,*quality;
} nt_attributes36;
_Static_assert(sizeof(nt_attributes36)==48,"OBJECT_ATTRIBUTES AMD64");
static unsigned MS nt_open_file36(HANDLE *out,unsigned access,const nt_attributes36 *attrs,
                                   uint64_t *ios,unsigned share,unsigned opts){
 if(!out||!attrs||!ios||sys8(W8_SYS_ACCESS,(uintptr_t)out,8,2,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)attrs,sizeof(*attrs),1,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)ios,16,2,0,0))return 0xc0000005u;
 nt_attributes36 a=*attrs;
 if(a.length!=sizeof(a)||share&~7u)return 0xc000000du;
 if(a.root||a.flags&~0x42u||a.descriptor||a.quality)return 0xc00000bbu;
 if(!a.name||sys8(W8_SYS_ACCESS,(uintptr_t)a.name,sizeof(*a.name),1,0,0))return 0xc0000005u;
 nt_text36 name=*a.name;
 if((name.length&1)||name.length>name.capacity||!name.length)return 0xc0000033u;
 if(!name.buffer||sys8(W8_SYS_ACCESS,(uintptr_t)name.buffer,name.length,1,0,0))return 0xc0000005u;
 unsigned n=name.length/2;
 if(n>=512)return 0xc0000106u;
 WCHAR path[514];memcpy(path,name.buffer,name.length);path[n]=0;
 if(wlen8(path)!=n)return 0xc0000033u;
 const WCHAR *dos=0;
 unsigned base=wlen8(device_root36);
 if(n>=7&&!memcmp(path,u"\\??\\",8)&&path[5]==':'&&path[6]=='\\'&&
    (path[4]=='C'||path[4]=='c'))dos=path+4;
 else if(n>base&&!memcmp(path,device_root36,base*2)&&path[base]=='\\'){
  path[base-2]='C';path[base-1]=':';dos=path+base-2;
 }else return 0xc000003au;
 if((opts&0x30)==0x30||((opts&0x30)&&!(access&0xc0100000u)))
  return 0xc000000du;
 if(opts&~0x864u||access&~0xe01701a3u)return 0xc00000bbu;
 unsigned flags=(opts&0x30)?0:0x40000000u;
 w8_file_request143 r=file_request36(access,share,3,flags,a.flags&2);
 r.access|=access&3;
 unsigned saved=f_GetLastError(),status=0;
 if(!nativepath8(dos,r.path)){
  unsigned error=f_GetLastError();last8(saved);
  return error==5?0xc0000022u:0xc000003au;
 }
 int64_t result=(int64_t)sys8(W8_SYS_FILE_OPEN143,(uintptr_t)&r,0,0,0,0);
 if(result<0){
  unsigned error=(unsigned)-result;
  status=error==2?0xc0000034u:error==3?0xc000003au:error==32?0xc0000043u:
         error==303?0xc0000056u:nt_io_status36(error);
 }else *out=(HANDLE)result;
 ios[0]=status;ios[1]=status?0:1;
 last8(saved);
 return status;
}

static unsigned MS nt_query_object36(HANDLE file,unsigned cls,nt_text36 *out,unsigned capacity,
                                      unsigned *required){
 if(cls!=1)return 0xc00000bbu;
 if(required&&sys8(W8_SYS_ACCESS,(uintptr_t)required,4,2,0,0))return 0xc0000005u;
 WCHAR name[544];
 unsigned saved=f_GetLastError();
 unsigned n=f_GetFinalPathNameByHandleW(file,name,544,2);
 unsigned error=f_GetLastError();
 last8(saved);
 if(!n)return nt_io_status36(error);
 if(n>=544)return 0xc0000106u;
 unsigned bytes=sizeof(*out)+2*(n+1);
 if(required)*required=bytes;
 if(capacity<bytes)return 0xc0000004u;
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,bytes,2,0,0))return 0xc0000005u;
 WCHAR *text=(WCHAR *)(out+1);
 memcpy(text,name,(n+1)*2);
 nt_init_text36(out,text);
 return 0;
}

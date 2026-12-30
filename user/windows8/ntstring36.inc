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

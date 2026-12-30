/* Private sibling and architecture-specific system DLLs. A page of kernel metadata per address space holds
 * the dependency graph and the original caller across user-mode DllMain.
 * Direct references and dependency edges have distinct lifetimes. */
#define DLL_COUNT25 3u
/* Opaque per-loader references to the system API groups. No file
 * is opened for these bare module names. Qualified paths retain the
 * normal private DLL lookup. Only actual registered exports resolve. */
static const char *const builtin_names36[]={
 "kernel32.dll","kernelbase.dll","advapi32.dll","msvcrt.dll","oleaut32.dll","shell32.dll","ole32.dll","comctl32.dll","user32.dll","gdi32.dll","version.dll"
};
#define BUILTIN_COUNT36 (sizeof(builtin_names36)/sizeof(builtin_names36[0]))
_Static_assert(PE32_THUNKS1410+BUILTIN_COUNT36*0x10000u<CONTROLS_BASE36,"module token overlaps i386 client");
static uint32_t builtin_handle36(unsigned i){
 return PE32_THUNKS1410+0x10000u*(i+1);
}
typedef struct {
 win_pe32_image1410 image;
 char path[256];
 uint32_t base,refs,deps,binding,attached;
} module25;
typedef struct {
 module25 modules[DLL_COUNT25];
 unsigned order[DLL_COUNT25],count;
 unsigned busy,owner,loading,root,error,callback,expected;
 /* Valid only while binding the current graph, before user callbacks. */
 unsigned search36;
 const char *root_path36;
 uint32_t builtin_refs36[BUILTIN_COUNT36],builtin_borrowed36;
 trap_frame caller;
} loader25;
_Static_assert(sizeof(loader25)<=4096,"DLL metadata must fit in an owned page");

static unsigned read25(module25 *m,uint32_t rva,void *out,unsigned bytes){
 return !win_pe32_mapped1410(&m->image,rva,bytes)||user8(m->base+rva,out,bytes,0);
}
static uint32_t export25(module25 *m,const char *name){
 win_pe32_directory1410 dir=m->image.directories[0];
 uint32_t d[10];
 if(dir.bytes<sizeof(d)||read25(m,dir.rva,d,sizeof(d))||d[6]>65536||d[5]>65536||
    !win_pe32_mapped1410(&m->image,d[7],4*d[5])||
    !win_pe32_mapped1410(&m->image,d[8],4*d[6])||
    !win_pe32_mapped1410(&m->image,d[9],2*d[6]))return 0;
 for(unsigned i=0;i<d[6];++i){
  uint32_t rva;uint16_t index;char symbol[160];
  if(read25(m,d[8]+4*i,&rva,4)||pe32_string25(m->base,&m->image,rva,symbol,sizeof(symbol)))return 0;
  if(!equal8(symbol,name))continue;
  if(read25(m,d[9]+2*i,&index,2)||index>=d[5]||read25(m,d[7]+4*index,&rva,4)||
     !rva||!win_pe32_mapped1410(&m->image,rva,1)||
     (rva>=dir.rva&&rva-dir.rva<dir.bytes))return 0;
  return m->base+rva;
 }
 return 0;
}
static void unmap25(module25 *m){
 unsigned pages=m->image.bytes/4096;
 serial_text("PE32_DLL_UNMAP base=");serial_hex(m->base);serial_text("\n");
 for(unsigned i=0;i<pages;++i){
  uint64_t va=m->base+i*4096u,*p=pte8(va,0),physical=*p&UINT64_C(0x000ffffffffff000);
  *p=0;
  __asm__ volatile("invlpg (%0)"::"r"(va):"memory");
  free_owned8(physical);
 }
 virtual_pages141-=pages;
 account_memory1411(-(int)pages,-(int)pages);
 memset(m,0,sizeof(*m));
}
static unsigned module_path29(loader25 *l,const char *name,unsigned qualified,char path[256]){
 if(!input8.product_root[0]||!prefix8(input8.source,input8.product_root))return 5;
 private_space142 *space=spaces142[active_space142];
 unsigned search=l->search36?l->search36:space->search_flags36?space->search_flags36:0xe00;
 /* Search only the directories requested for this binding operation.
  * The first two candidates are image paths, the last is a directory. */
 const char *roots[]={l->root_path36,input8.source,space->search_dir36};
 for(unsigned i=0;!qualified&&i<3;i++){
  const char *root=roots[i];
  if(!(search&(0x100u<<i))||!root||!*root)continue;
  unsigned n=length8(root);
  if(i<2){
   while(n&&root[n-1]!='/')--n;
   if(!n)return 126;
   --n;
  }
  if(n+1+length8(name)>=256)return 126;
  char directory[256],tail[256]="\\";
  memcpy(directory,root,n);directory[n]=0;
  if(path_append143(tail,name,sizeof(tail)))return 126;
  v6_volume *v=m6_volume();
  if(!v)return 1117;
  path_context143 ctx={input8.user_root,input8.product_root,input8.windows_root,v->entries,V6_ENTRIES};
  unsigned err=path_resolve143(&ctx,directory,tail,0,path);
  if(err)return err;
  if(!prefix8(path,input8.product_root)||!path8(path,0))return 5;
  if(find8(path))return 0;
 }
 if(!qualified&&!(search&0x800))return 126;
 char system[288]="C:\\Windows\\System32\\";
 if(!qualified&&path_append143(system,name,sizeof(system)))return 126;
 w8_path_result143 resolved;
 int64_t status=path_text26(qualified?name:system,0,&resolved,0);
 if(status)return status==-2||status==-3?126:(unsigned)-status;
 if(!prefix8(resolved.native,input8.product_root))return 5;
 return path_copy143(path,resolved.native,256);
}
static unsigned load25(loader25 *l,const char *name,unsigned *slot);
static unsigned resolve_import25(void *owner,const char *library,const char *name,uint32_t *target){
 /* A known system module was already searched by pe32_find_api1410.
    A missing export is not a request for a second DLL of the same name. */
 for(unsigned i=0;i<BUILTIN_COUNT36;++i)
  if(pe32_name_equal1410(library,builtin_names36[i]))return 127;
 loader25 *l=spaces142[active_space142]->dll25;
 unsigned i,error=load25(l,library,&i);
 if(error)return error;
 ((module25*)owner)->deps|=1u<<i;
 *target=export25(l->modules+i,name);
 return *target?0:127;
}
static unsigned load25(loader25 *l,const char *name,unsigned *slot){
 unsigned n=length8(name),qualified=0;
 if(n<5||n>=256||!pe32_name_equal1410(name+n-4,".dll"))return 126;
 for(unsigned i=0;i<n;++i){
  if((uint8_t)name[i]<32)return 126;
  if(name[i]=='/'||name[i]=='\\'||name[i]==':')qualified=1;
 }
 /* Always resolve before consulting the cache. An explicit path must
  * never acquire a loaded DLL merely by matching its base name. */
 char path[256];
 unsigned lookup=module_path29(l,name,qualified,path);
 if(lookup)return lookup;
 unsigned free_slot=DLL_COUNT25;
 for(unsigned i=0;i<DLL_COUNT25;++i){
  module25 *m=l->modules+i;
  if(!m->base){if(free_slot==DLL_COUNT25)free_slot=i;continue;}
  if(equal8(m->path,path)){
   if(m->binding)return 193;
   *slot=i;return 0;
  }
 }
 if(free_slot==DLL_COUNT25)return 8;
 const v6_entry *file=find8(path);
 if(!file)return 126;
 if(file->kind!=1||file->size>UINT32_MAX)return 193;
 if(v6_verify(m6_volume(),path))return 1117;
 module25 *m=l->modules+free_slot;
 memset(m,0,sizeof(*m));
 win_pe32_image1410 *im=&m->image;
 if(!win_pe32_parse_kind25(pe32_file_read1410,path,(uint32_t)file->size,im,1)||
    im->directories[9].bytes||im->directories[14].bytes)return 193;
 uint32_t base=0x50000000u+free_slot*0x2000000u;
 if(map8(base,im->bytes,3))return 8;
 m->base=base;m->binding=1;copy8(m->path,path,sizeof(m->path));
 serial_text("PE32_DLL_MAP path=");serial_text(path);serial_text(" base=");serial_hex(base);serial_text("\n");
 unsigned root=!l->root_path36;
 if(root)l->root_path36=m->path;
 unsigned error=pe32_fill25(path,im,base)?193:pe32_bind_at25(base,im,resolve_import25,m);
 if(root)l->root_path36=0;
 if(error||pe32_protect1410(base,im)){unmap25(m);return error>1?error:193;}
 m->binding=0;l->order[l->count++]=free_slot;
 *slot=free_slot;
 return 0;
}
/* Retain dependencies reachable from any outstanding LoadLibrary. */
static unsigned retained25(loader25 *l){
 unsigned mask=0;
 for(unsigned j=l->count;j;--j){
  unsigned i=l->order[j-1];
  module25 *m=l->modules+i;
  if(m->refs||(mask&(1u<<i)))mask|=(1u<<i)|m->deps;
 }
 return mask;
}
static uint32_t advance25(loader25 *l,trap_frame *frame){
 for(;;){
  unsigned index=DLL_COUNT25,attach=l->loading&&!l->error;
  if(attach){
   for(unsigned j=0;j<l->count;++j){
    unsigned i=l->order[j];
    if(!l->modules[i].attached){index=i;break;}
   }
   if(index==DLL_COUNT25)++l->modules[l->root].refs;
  }else{
   unsigned keep=retained25(l);
   for(unsigned j=l->count;j;--j){
    unsigned i=l->order[j-1];
    if(keep&(1u<<i))continue;
    if(l->modules[i].attached){index=i;break;}
    unmap25(l->modules+i);
    --l->count;
    for(unsigned k=j-1;k<l->count;++k)l->order[k]=l->order[k+1];
   }
  }
  *frame=l->caller;
  if(index==DLL_COUNT25){
   l->busy=0;
   if(l->error)return pe32_error1410(l->error,0);
   return l->loading?l->modules[l->root].base:1;
  }
  module25 *m=l->modules+index;
  if(!m->image.entry){m->attached=attach;continue;}
  uint32_t args[4]={PE32_DLL_RETURN25,m->base,attach,0};
  uint32_t stack=((uint32_t)frame->rsp-16u)&~15u;
  stack-=4;
  if(frame->rsp<36||!user_access142(stack,sizeof(args),2)||user8(stack,args,sizeof(args),1)){
   l->error=998;
   if(!attach)m->attached=0;
   continue;
  }
  l->callback=index;l->expected=stack+8;
  frame->rsp=stack;frame->rip=m->base+m->image.entry;
  return 0;
 }
}
static uint32_t pe32_dll25(trap_frame *frame,unsigned api,const uint32_t *a){
 private_space142 *space=spaces142[active_space142];
 loader25 *l=space->dll25;
 if(api==X86_RESUME25){
  if(!l||!l->busy||l->owner!=thread_token142(current142)||frame->rsp!=l->expected){
   finish8(0xc0000005u);return 0;
  }
  module25 *m=l->modules+l->callback;
  if(l->loading&&!l->error){
   /* Even an unsuccessful process attach requires a matching detach. */
   m->attached=1;
   if(!a[0])l->error=1114;
  }else m->attached=0;
  return advance25(l,frame);
 }
 if(l&&l->busy)return pe32_error1410(170,0);
 if(api==X86_LOAD25||api==X86_LOAD_A36||api==X86_LOADEX36){
  unsigned flags=api==X86_LOADEX36?a[2]:0,search=flags&0x1f00u;
  if(api==X86_LOADEX36&&(a[1]||(flags&~0x1f08u)||((flags&8u)&&search)))
   return pe32_error1410(50,0);
  if(search&0x1000u)search=(search&0x100u)|0xe00u;
  if(flags&8u)search=0xd00u;
  char name[256];
  unsigned error=0;
  if(api==X86_LOAD_A36){
   /* Same ASCII subset as CreateFileA. Do not guess the code page. */
   if(string8(a[0],name,sizeof(name)))return pe32_error1410(998,0);
   for(unsigned j=0;name[j];++j)
    if((uint8_t)name[j]>=128)return pe32_error1410(1113,0);
  }else error=path_user_string143(a[0],name,sizeof(name));
  if(error)return pe32_error1410(error,0);
  unsigned sep=0,dot=0,n=0;
  for(;name[n];++n){
   if(name[n]=='/'||name[n]=='\\'||name[n]==':'){sep=1;dot=0;}
   else if(name[n]=='.')dot=1;
  }
  if((search&0x100u)&&(n<3||name[1]!=':'||(name[2]!='/'&&name[2]!='\\')))
   return pe32_error1410(87,0);
  if(!sep&&!dot&&n&&path_append143(name,".dll",sizeof(name)))return pe32_error1410(206,0);
  if(!l){
   l=(loader25*)(uintptr_t)allocate8();
   if(!l)return pe32_error1410(8,0);
   memset(l,0,sizeof(*l));space->dll25=l;
  }
  /* A fully qualified path in this process's system directory is
   * equivalent to the built-in name. Other paths retain file lookup. */
  const char *system_name=name;
  static const char system_dir[]="C:\\Windows\\SysWOW64\\";
  if(n>sizeof(system_dir)-1){
   char prefix[sizeof(system_dir)];
   memcpy(prefix,name,sizeof(system_dir)-1);
   prefix[sizeof(system_dir)-1]=0;
   if(pe32_name_equal1410(prefix,system_dir))system_name+=sizeof(system_dir)-1;
  }
  for(unsigned i=0;i<BUILTIN_COUNT36;++i){
   if(!pe32_name_equal1410(system_name,builtin_names36[i]))continue;
   if(l->builtin_refs36[i]==UINT32_MAX)return pe32_error1410(8,0);
   ++l->builtin_refs36[i];
   return builtin_handle36(i);
  }
  l->loading=1;l->search36=search;
  l->error=load25(l,name,&l->root);
  l->search36=0;
  /* Development trace also covers child processes. Only report an
   * ASCII basename and the actual loader status, never a command line. */
#ifdef ENGINE_TRACE_MODULE_FAILURE
  if(l->error){
#else
  if(space->seal_mask36&&l->error){
#endif
   const char *leaf=name;
   for(const char *p=name;*p;++p)if(*p=='/'||*p=='\\')leaf=p+1;
   unsigned n=0;
   while((leaf[n]>='A'&&leaf[n]<='Z')||(leaf[n]>='a'&&leaf[n]<='z')||
         (leaf[n]>='0'&&leaf[n]<='9')||leaf[n]=='_'||leaf[n]=='-'||leaf[n]=='.')++n;
   if(n&&!leaf[n]){
    serial_text("PE32_MODULE_FAILURE name=");serial_text(leaf);
    serial_text(" error=");serial_hex(l->error);serial_text("\n");
   }
  }
  if(!l->error&&l->modules[l->root].refs==UINT32_MAX)l->error=8;
 }else{
  unsigned i=0;
  if(!l||!a[0])return pe32_error1410(126,0);
  for(unsigned k=0;k<BUILTIN_COUNT36;++k){
   if(a[0]!=builtin_handle36(k))continue;
   if(!l->builtin_refs36[k]&&(api==X86_FREE25||!(l->builtin_borrowed36&(1u<<k))))
    return pe32_error1410(126,0);
   if(api==X86_FREE25){--l->builtin_refs36[k];return 1;}
   if(api!=X86_PROC25)return pe32_error1410(6,0);
   if(a[1]<=65535){
    const char *symbol=pe32_ordinal36(builtin_names36[k],a[1]);
    if(symbol)return pe32_find_api1410(builtin_names36[k],symbol);
    serial_text("PE32_EXPORT_ORDINAL library=");serial_text(builtin_names36[k]);
    serial_text(" ordinal=");serial_hex(a[1]);serial_text("\n");
    return pe32_error1410(127,0);
   }
   char symbol[160];
   if(string8(a[1],symbol,sizeof(symbol))){
    serial_text("PE32_EXPORT_NAME_UNREADABLE library=");serial_text(builtin_names36[k]);serial_text("\n");
    return pe32_error1410(998,0);
   }
   uint32_t address=pe32_find_api1410(builtin_names36[k],symbol);
   if(!address){
    unsigned n=0;
    while(symbol[n]&&n<sizeof(symbol)-1&&((symbol[n]>='A'&&symbol[n]<='Z')||
          (symbol[n]>='a'&&symbol[n]<='z')||(symbol[n]>='0'&&symbol[n]<='9')||symbol[n]=='_'||
          symbol[n]=='?'||symbol[n]=='@'||symbol[n]=='$'||symbol[n]=='.'))++n;
    if(n&&!symbol[n]){
     serial_text("PE32_MISSING_EXPORT library=");serial_text(builtin_names36[k]);
     serial_text(" symbol=");serial_text(symbol);serial_text("\n");
    }else{
     serial_text("PE32_EXPORT_NAME_REDACTED library=");serial_text(builtin_names36[k]);serial_text("\n");
    }
   }
   return address?address:pe32_error1410(127,0);
  }
  while(i<DLL_COUNT25&&l->modules[i].base!=a[0])++i;
  if(i==DLL_COUNT25)return pe32_error1410(126,0);
  module25 *m=l->modules+i;
  if(api==X86_PROC25){
   char name[160];
   if(a[1]<=65535)return pe32_error1410(50,0);
   if(string8(a[1],name,sizeof(name)))return pe32_error1410(998,0);
   uint32_t result=export25(m,name);
   return result?result:pe32_error1410(127,0);
  }
  if(api!=X86_FREE25||!m->refs)return pe32_error1410(6,0);
  --m->refs;l->loading=0;l->error=0;
 }
 l->caller=*frame;l->owner=(uint32_t)thread_token142(current142);l->busy=1;
 return advance25(l,frame);
}

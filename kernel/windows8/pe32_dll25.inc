/* Private sibling DLLs. A page of kernel metadata per address space holds
 * the dependency graph and the original caller across user-mode DllMain.
 * Direct references and dependency edges have distinct lifetimes. */
#define DLL_COUNT25 3u
typedef struct {
 win_pe32_image1410 image;
 char name[64];
 uint32_t base,refs,deps,binding,attached;
} module25;
typedef struct {
 module25 modules[DLL_COUNT25];
 unsigned order[DLL_COUNT25],count;
 unsigned busy,owner,loading,root,error,callback,expected;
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
static unsigned load25(loader25 *l,const char *name,unsigned *slot);
static unsigned resolve_import25(void *owner,const char *library,const char *name,uint32_t *target){
 if(pe32_name_equal1410(library,"kernel32.dll")||pe32_name_equal1410(library,"kernelbase.dll")||
    pe32_name_equal1410(library,"advapi32.dll"))return 127;
 loader25 *l=spaces142[active_space142]->dll25;
 unsigned i,error=load25(l,library,&i);
 if(error)return error;
 ((module25*)owner)->deps|=1u<<i;
 *target=export25(l->modules+i,name);
 return *target?0:127;
}
static unsigned load25(loader25 *l,const char *name,unsigned *slot){
 unsigned n=length8(name);
 if(n<5||n>=64||!pe32_name_equal1410(name+n-4,".dll"))return 126;
 for(unsigned i=0;i<n;++i)
  if((uint8_t)name[i]<32||name[i]=='/'||name[i]=='\\'||name[i]==':')return 126;
 unsigned free_slot=DLL_COUNT25;
 for(unsigned i=0;i<DLL_COUNT25;++i){
  module25 *m=l->modules+i;
  if(!m->base){if(free_slot==DLL_COUNT25)free_slot=i;continue;}
  if(pe32_name_equal1410(m->name,name)){
   if(m->binding)return 193;
   *slot=i;return 0;
  }
 }
 if(free_slot==DLL_COUNT25)return 8;
 unsigned len=length8(input8.source);
 while(len&&input8.source[len-1]!='/')--len;
 char path[256]={0};
 if(!len||len+n>=sizeof(path))return 126;
 memcpy(path,input8.source,len);memcpy(path+len,name,n+1);
 if(!prefix8(path,input8.product_root)||!path8(path,0))return 5;
 const v6_entry *file=find8(path);
 if(!file){
  v6_volume *v=m6_volume();
  if(!v)return 1117;
  for(unsigned j=0;j<V6_ENTRIES;++j){
   const v6_entry *e=v->entries+j;
   if(e->kind&&length8(e->path)==len+n&&!memcmp(e->path,path,len)&&pe32_name_equal1410(e->path+len,name)){
    if(file)return 126;
    file=e;
   }
  }
  if(!file||!path8(file->path,0))return 126;
  copy8(path,file->path,sizeof(path));
 }
 if(file->kind!=1||file->size>WIN_PE32_FILE_LIMIT1410)return 193;
 if(v6_verify(m6_volume(),path))return 1117;
 module25 *m=l->modules+free_slot;
 memset(m,0,sizeof(*m));
 win_pe32_image1410 *im=&m->image;
 if(!win_pe32_parse_kind25(pe32_file_read1410,path,(uint32_t)file->size,im,1)||
    im->directories[9].bytes||im->directories[13].bytes||im->directories[14].bytes)return 193;
 uint32_t base=0x50000000u+free_slot*0x2000000u;
 if(map8(base,im->bytes,3))return 8;
 m->base=base;m->binding=1;copy8(m->name,name,sizeof(m->name));
 serial_text("PE32_DLL_MAP path=");serial_text(path);serial_text(" base=");serial_hex(base);serial_text("\n");
 unsigned error=pe32_fill25(path,im,base)?193:pe32_bind_at25(base,im,resolve_import25,m);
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
 if(api==X86_LOAD25){
  char name[64];
  for(unsigned i=0;;++i){
   uint16_t c;
   if(i>=sizeof(name))return pe32_error1410(126,0);
   if(user8((uint64_t)a[0]+2*i,&c,2,0))return pe32_error1410(998,0);
   if(c>127)return pe32_error1410(50,0);
   name[i]=(char)c;
   if(!c)break;
  }
  if(!l){
   l=(loader25*)(uintptr_t)allocate8();
   if(!l)return pe32_error1410(8,0);
   memset(l,0,sizeof(*l));space->dll25=l;
  }
  l->loading=1;l->error=load25(l,name,&l->root);
  if(!l->error&&l->modules[l->root].refs==UINT32_MAX)l->error=8;
 }else{
  unsigned i=0;
  if(!l||!a[0])return pe32_error1410(126,0);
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

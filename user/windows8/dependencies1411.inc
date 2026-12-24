/* Each image may declare exact app-local dependencies in its .deps sidecar. */
#include "version147.h"
#define DEPTH1411 12u
#define DEP_BYTES1411 2048u
#define DEP_NODES1411 64u

typedef struct {
 unsigned count, remaining, search_flags;
 struct { char path[256]; unsigned machine, version[4]; } nodes[DEP_NODES1411];
} dependency_paths1412;

static int dependency_read1411(void *context,uint64_t offset,void *out,unsigned bytes){
 int file=*(int *)context;
 return seek8(file,(int64_t)offset,0)!=(int64_t)offset||read8(file,out,bytes)!=(int)bytes;
}
static unsigned dependency_version1411(const char *path,unsigned machine,const unsigned expected[4]){
 w8_file_info info;
 if(stat8(path,&info)||info.kind!=1)return 2;
 int file=open8(path,0);
 if(file<0)return 5;
 unsigned error=193;
 uint8_t dos[64],pe[26];
 if(info.size>=64&&!dependency_read1411(&file,0,dos,sizeof(dos))&&u16(dos)==0x5a4d&&
    range141(u32(dos+60),sizeof(pe),info.size)&&
    !dependency_read1411(&file,u32(dos+60),pe,sizeof(pe))&&u32(pe)==0x4550){
  if(u16(pe+4)!=machine||u16(pe+24)!=(machine==0x8664?0x20b:0x10b))error=216;
  else{
   ver_file147 input;
   ver_resource147 resource;
   error=ver_open147(&input,dependency_read1411,&file,info.size,&resource);
   if(!error){
    uint8_t *blob=alloc8(resource.bytes);
    if(!blob)error=8;
    else{
     ver_node147 root;
     if(dependency_read1411(&file,resource.offset,blob,resource.bytes)||
        !ver_root147(blob,resource.bytes,&root)||root.value_bytes!=52)error=13;
     else{
      uint32_t hi=u32(blob+root.value+8),lo=u32(blob+root.value+12);
      if((hi>>16)!=expected[0]||(hi&65535)!=expected[1]||
         (lo>>16)!=expected[2]||(lo&65535)!=expected[3])error=1150;
     }
     free8(blob);
    }
   }
  }
 }
 if(close8(file)&&!error)error=30;
 return error;
}
static unsigned dependency_spec1411(char *line,unsigned *machine,unsigned version[4],char **leaf){
 if(!memcmp(line,"x64 ",4))*machine=0x8664;
 else if(!memcmp(line,"x86 ",4))*machine=0x14c;
 else return 13;
 line+=4;
 for(unsigned i=0;i<4;++i){
  unsigned digits=0,value=0;
  while(*line>='0'&&*line<='9'){
   value=value*10+(unsigned)(*line++-'0');
   if(++digits>5||value>65535)return 13;
  }
  if(!digits||*line++!=(i==3?' ':'.'))return 13;
  version[i]=value;
 }
 if(!leaf141(line))return 13;
 for(const char *c=line;*c;++c)if(*c==' '||*c==9)return 13;
 *leaf=line;
 return 0;
}

static void dependency_failure1412(const char *image,const char *leaf,unsigned machine,
                                   const unsigned version[4],unsigned error){
 w8_dependency_request1412 request={.machine=machine,.error=error};
 copy8(request.component,leaf,sizeof(request.component));
 for(unsigned i=0;i<4;++i)request.version[i]=version[i];
 (void)sys8(W8_SYS_DEPENDENCY1412,(uintptr_t)&request,W8_DEPENDENCY_MISSING1412,0,0,0);
 print8("App dependency request: ");print8(job8->product_root);
 print8(" image=");print8(basename141(image));
 print8(" component=");print8(leaf);
 if(version[0]==W8_IMPORT_MAJOR13){
  print8(" architecture=x64 required PE import, version unspecified error=");number8(error);print8("\n");
  return;
 }
 print8(machine==0x8664?" architecture=x64 version=":" architecture=x86 version=");
 for(unsigned i=0;i<4;++i){if(i)print8(".");number8(version[i]);}
 print8(" error=");number8(error);print8("\n");
}

static void dependency_resolution1412(const char *leaf,unsigned machine,const unsigned version[4]){
 w8_dependency_request1412 resolved={.machine=machine};
 copy8(resolved.component,leaf,sizeof(resolved.component));
 for(unsigned i=0;i<4;++i)resolved.version[i]=version[i];
 (void)sys8(W8_SYS_DEPENDENCY1412,(uintptr_t)&resolved,W8_DEPENDENCY_VERIFIED1412,0,0,0);
}

static unsigned dependency_sidecar1411(const char *path,char sidecar[256],w8_file_info *info){
 if(len8(path)+sizeof(".deps")>256)return 206;
 copy8(sidecar,path,256);append8(sidecar,".deps",256);
 int64_t status=(int64_t)sys8(W8_SYS_FILE_OP143,0,15,(uintptr_t)sidecar,(uintptr_t)info,0);
 if(status==-2||status==-3)return 2;
 if(status<0)return (unsigned)-status;
 return info->kind!=1||info->size>DEP_BYTES1411?13:0;
}

static unsigned dependency_graph1411(const char *path,unsigned machine,const char **ancestors,
                                     unsigned depth,const unsigned required_version[4],dependency_paths1412 *visited){
 if(depth==DEPTH1411||!visited->remaining)return 1450;
 --visited->remaining;
 for(unsigned i=0;i<depth;++i)if(!case8(ancestors[i],path))return 1059;
 const char *name=basename141(path);
 for(unsigned i=0;i<visited->count;++i){
  const char *previous=visited->nodes[i].path;
  if(!case8(previous,path))return 0;
  /* The loader cannot map the same module name from different folders. */
  if(machine&&visited->nodes[i].machine==machine&&!case8(basename141(previous),name))return 14001;
 }
 unsigned index=visited->count++;
 copy8(visited->nodes[index].path,path,sizeof(visited->nodes[index].path));
 visited->nodes[index].machine=machine;
 if(required_version)
  for(unsigned i=0;i<4;++i)visited->nodes[index].version[i]=required_version[i];
 ancestors[depth]=path;
 char sidecar[256];
 w8_file_info info;
 unsigned probe=dependency_sidecar1411(path,sidecar,&info);
 if(probe)return probe==2&&depth?0:probe;
 int file=open8(sidecar,0);
 if(file<0)return 5;
 char text[DEP_BYTES1411+5]={0};
 int read=read8(file,text,(unsigned)info.size),closed=close8(file);
 if(read!=(int)info.size||closed)return 30;
 for(unsigned i=0;i<info.size;++i)if(!text[i])return 13;
 for(char *line=text;*line;){
  char *next=line;
  while(*next&&*next!=10)++next;
  char *end=next;
  if(*next)*next++=0;
  if(end>line&&end[-1]==13)*--end=0;
  if(end==line){line=next;continue;}
  unsigned optional=*line=='?';
  if(optional)++line;
  unsigned machine=0,version[4];
  char *leaf=0;
  unsigned error=dependency_spec1411(line,&machine,version,&leaf);
  if(error)return error;
  char directory[256],candidate[256];
  copy8(directory,path,sizeof(directory));
  unsigned slash=len8(directory);
  while(slash&&directory[slash-1]!='/')--slash;
  if(!slash)return 13;
  directory[slash-1]=0;
  unsigned located=candidate141(directory,leaf,candidate);
  if(!located&&machine==0x8664&&(!visited->search_flags||(visited->search_flags&0x800u)))
   located=system_candidate141(leaf,candidate,0);
  if(!located||!dependency_path_owned141(candidate)){
   if(!optional){
    dependency_failure1412(path,leaf,machine,version,126);
    return 126;
   }
  }else{
   error=dependency_version1411(candidate,machine,version);
   if(error){
    dependency_failure1412(path,leaf,machine,version,error);
    return error;
   }
   error=dependency_graph1411(candidate,machine,ancestors,depth+1,version,visited);
   if(error)return error;
  }
  line=next;
 }
 return 0;
}

static unsigned dependency_check1412(const char *path,unsigned search_flags){
 char sidecar[256];
 w8_file_info info;
 unsigned status=dependency_sidecar1411(path,sidecar,&info);
 if(status)return status==2?0:status;
 dependency_paths1412 *visited=alloc8(sizeof(*visited));
 if(!visited)return 8;
 visited->count=0;
 visited->remaining=DEP_NODES1411;
 visited->search_flags=search_flags;
 const char *ancestors[DEPTH1411];
 status=dependency_graph1411(path,0,ancestors,0,0,visited);
 if(!status)for(unsigned i=1;i<visited->count;++i)
  dependency_resolution1412(basename141(visited->nodes[i].path),
                            visited->nodes[i].machine,visited->nodes[i].version);
 free8(visited);
 return status;
}

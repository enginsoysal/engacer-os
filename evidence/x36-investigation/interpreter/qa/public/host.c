/* Independent host-only observations. No host LoadLibrary or PE dispatch. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "interpret36.h"
static unsigned allocs,live,fail_at,mode,calls,short_count,read_failures;
static char trace[1024];
void *calloc8(size_t n,size_t size){
 if(++allocs==fail_at)return NULL;
 void *p=calloc(n,size);if(p)live++;return p;
}
void free8(void*p){if(p){if(!live)abort();live--;free(p);}}
void exit8(unsigned code){fprintf(stderr,"unexpected extension %u\n",code);abort();}
static unsigned reader(void *f,unsigned pos,void*out,unsigned size){
 if(mode==3&&pos==0&&size>64){read_failures++;return 1;}
 return fseek(f,pos,SEEK_SET)||fread(out,1,size,f)!=size;
}
static unsigned observe(interp36 *p,const char*module,const char*symbol){
 ++calls;
 if(strlen(trace)+strlen(symbol)+2>sizeof(trace))abort();
 if(calls>1)strcat(trace,",");
 strcat(trace,symbol);
 if(mode==1)return 50;
 if(mode==2)return 0; /* no guest progress, interpreter must reject */
 if(strcmp(module,"KERNEL32.dll"))return 50;
 unsigned arg,ptr;
 if(load_word36(p,1,&arg))return 998;
 char text[128];
 if(!strcmp(symbol,"ExitProcess")){
  terminate36(p,arg);return 0;
 }
 if(!strcmp(symbol,"GetProcAddress")){
  if(arg!=37||load_word36(p,2,&ptr)||string36(p,ptr,0,text,sizeof(text)))return 87;
  if(strcmp(text,"lstrlenW"))return 50;
  unsigned entry=gate36(p,module,text);
  if(!entry||entry!=gate36(p,module,text))return 13;
  return return36(p,2,entry);
 }
 unsigned wide=!strcmp(symbol,"lstrlenW");
 if(!wide&&strcmp(symbol,"lstrlenA"))return 50;
 char tiny[2];
 if(string36(p,arg,wide,tiny,sizeof(tiny))!=206)return 13;
 ++short_count;
 unsigned status=string36(p,arg,wide,text,sizeof(text));
 if(status)return status;
 unsigned bytes=((unsigned)strlen(text)+1)*(1u+wide);
 unsigned char *view=span36(p,arg,bytes,0);
 if(!view||span36(p,arg,bytes,1)||span36(p,arg,0,0))return 13;
 for(unsigned i=0;i<bytes;i+=wide+1){
  if(view[i]!=(unsigned char)text[i/(1+wide)]||(wide&&view[i+1]))return 13;
 }
 return return36(p,1,(unsigned)strlen(text));
}
int main(int argc,char **argv){
 if(argc!=4)return 2;
 FILE *f=fopen(argv[1],"rb");if(!f)return 3;
 fseek(f,0,SEEK_END);unsigned bytes=(unsigned)ftell(f);
 win_pe32_image1410 meta;
 unsigned native=win_pe32_parse1410(reader,f,bytes,&meta);
 unsigned data=win_pe32_layout36(reader,f,bytes,&meta,0,1);
 unsigned mixed=0;
 if(data)for(unsigned i=0;i<meta.sections;i++)mixed+=(meta.section[i].flags&0xa0000000u)==0xa0000000u;
 mode=(unsigned)atoi(argv[2]);
 if(mode==5){
  unsigned dll=win_pe32_parse_kind25(reader,f,bytes,&meta,1);
  printf("{\"nativeDll\":%u,\"nativeExe\":%u}\n",dll,native);
  fclose(f);return 0;
 }
 fail_at=(unsigned)atoi(argv[3]);
 result36 r={0};
 unsigned rc=interpret36(reader,f,bytes,mode==4?NULL:observe,&r);
 printf("{\"native\":%u,\"data\":%u,\"mixed\":%u,\"status\":%u,\"steps\":%llu,\"exit\":%u,\"module\":\"%s\",\"symbol\":\"%s\",\"fault\":%u,\"calls\":%u,\"trace\":\"%s\",\"short\":%u,\"injectedRead\":%u,\"allocs\":%u,\"live\":%u}\n",
 native,data,mixed,rc,(unsigned long long)r.steps,r.exit_code,r.module,r.symbol,r.fault,calls,trace,short_count,read_failures,allocs,live);
 fclose(f);return 0;
}

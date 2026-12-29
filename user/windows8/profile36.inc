/* File-backed profile strings. Encoding follows the volume's UTF-8 ACP
 * unless an existing BOM selects UTF-16LE. No in-memory success cache. */
#ifdef __i386__
#define INICALL WINAPI
#define INIERR bridge.error
#define INILAST bridge.last
#define INIOPEN bridge.createfile
#define INIREAD bridge.readfile
#define INIWRITE bridge.writefile
#define INICLOSE bridge.closefile
#define INIMOVE bridge.movefile
#define INIDEL bridge.deletefile
#define INIALLOC bridge.allocate
#define INIFREE bridge.release
typedef uint32_t ini_handle36;
#else
#define INICALL MS
#define INIERR last8
#define INILAST f_GetLastError
#define INIOPEN f_CreateFileW
#define INIREAD f_ReadFile
#define INIWRITE f_WriteFile
#define INICLOSE f_CloseHandle
#define INIMOVE f_MoveFileExW
#define INIDEL f_DeleteFileW
#define INIALLOC f_VirtualAlloc
#define INIFREE f_VirtualFree
typedef HANDLE ini_handle36;
#endif
typedef uint16_t iw36;
typedef struct {iw36 *p;unsigned n,cap,bom;} ini36;
static void ini_free36(void *p){if(p)INIFREE(p,0,0x8000);}
static unsigned ini_len36(const iw36 *s){unsigned n=0;if(s)while(s[n])n++;return n;}
static unsigned ini_add36(ini36 *b,const iw36 *s,unsigned n){
 if(n>0x3fffffffu-b->n)return 8;
 if(b->n+n>b->cap){
  unsigned cap=b->cap?b->cap:256;
  while(cap<b->n+n)cap*=2;
  iw36 *p=INIALLOC(0,cap*2,0x3000,4);
  if(!p)return 8;
  for(unsigned i=0;i<b->n;i++)p[i]=b->p[i];
  ini_free36(b->p);b->p=p;b->cap=cap;
 }
 for(unsigned i=0;i<n;i++)b->p[b->n++]=s[i];
 return 0;
}
static unsigned ini_path36(const iw36 *name,iw36 *path){
 unsigned n=ini_len36(name),at=0,qualified=0;
 if(!n)return 87;
 for(unsigned i=0;i<n;i++)if(name[i]==':'||name[i]=='/'||name[i]=='\\')qualified=1;
 if(!qualified){
  while(windows_directory1411[at]){path[at]=windows_directory1411[at];at++;}
  path[at++]='\\';
 }
 if(n>=512-at)return 206;
 for(unsigned i=0;i<=n;i++)path[at+i]=name[i];
 return 0;
}
static unsigned ini_read36(const iw36 *path,ini36 *b){
 ini_handle36 h=INIOPEN(path,0x80000000u,1,0,3,128,0);
 if(h==(ini_handle36)-1)return INILAST();
 unsigned n=0,cap=0,error=0;char *raw=0;
 for(;;){
  if(cap-n<4096){
   if(cap>=0x40000000u){error=8;break;}
   cap=cap?cap*2:4096;
   char *p=INIALLOC(0,cap,0x3000,4);
   if(!p){error=8;break;}
   for(unsigned i=0;i<n;i++)p[i]=raw[i];
   ini_free36(raw);raw=p;
  }
  unsigned got=0;
  if(!INIREAD(h,raw+n,4096,&got,0)){error=INILAST();break;}
  if(!got)break;
  n+=got;
 }
 if(!INICLOSE(h)&&!error)error=INILAST();
 if(!error&&n){
  const uint8_t *u=(const uint8_t *)raw;
  if(n>=2&&u[0]==255&&u[1]==254){
   b->bom=2;
   error=(n&1)?1113:ini_add36(b,(const iw36 *)(raw+2),(n-2)/2);
  }else{
   if(n>=3&&u[0]==239&&u[1]==187&&u[2]==191)b->bom=3;
   unsigned bytes=n-b->bom;
   if(bytes){
    b->p=INIALLOC(0,bytes*2,0x3000,4);
    if(!b->p)error=8;
    else{b->cap=bytes;b->n=win_mb36(&error,65001,8,raw+b->bom,bytes,b->p,bytes);}
   }
  }
  for(unsigned i=0;i<b->n;i++)if(!b->p[i]){error=13;break;}
 }
 ini_free36(raw);return error;
}
static unsigned ini_save36(const iw36 *path,const ini36 *b){
 unsigned error=0,n=b->n*2;
 if(b->bom!=2&&n)n=win_wc36(&error,65001,128,b->p,b->n,0,0,0,0);
 if(error)return error;
 char *data=INIALLOC(0,n+b->bom+1,0x3000,4);
 if(!data)return 8;
 if(b->bom==2){
  data[0]=(char)255;data[1]=(char)254;
  for(unsigned i=0;i<n;i++)data[i+2]=((const char *)b->p)[i];
 }else{
  if(b->bom){data[0]=(char)239;data[1]=(char)187;data[2]=(char)191;}
  if(n)win_wc36(&error,65001,128,b->p,b->n,data+b->bom,n,0,0);
 }
 n+=b->bom;
 iw36 tmp[512];unsigned pos=ini_len36(path);
 while(pos&&path[pos-1]!='\\'&&path[pos-1]!='/')pos--;
 if(pos>500)error=206;
 if(!error){
  for(unsigned i=0;i<pos;i++)tmp[i]=path[i];
  ini_handle36 h=(ini_handle36)-1;
  for(unsigned id=0;id<65536;id++){
   for(unsigned i=0;i<9;i++)tmp[pos+i]=u"~0000.tmp"[i];
   tmp[pos+9]=0;
   for(unsigned i=0;i<4;i++)tmp[pos+1+i]=u"0123456789ABCDEF"[(id>>(4*i))&15];
   if(ini_len36(path)==pos+9){
    unsigned j=0;while(j<9&&fold143(tmp[pos+j])==fold143(path[pos+j]))j++;
    if(j==9)continue;
   }
   h=INIOPEN(tmp,0x40000000u,0,0,1,128,0);
   if(h!=(ini_handle36)-1)break;
   error=INILAST();if(error!=80)break;
  }
  if(h!=(ini_handle36)-1){
   error=0;
   for(unsigned at=0;at<n;){
    unsigned put=0,want=n-at>4096?4096:n-at;
    if(!INIWRITE(h,data+at,want,&put,0)){error=INILAST();break;}
    if(!put){error=29;break;}
    at+=put;
   }
   if(!INICLOSE(h)&&!error)error=INILAST();
   if(!error&&!INIMOVE(tmp,path,1))error=INILAST();
   if(error)INIDEL(tmp);
  }
 }
 ini_free36(data);return error;
}
static int ini_space36(iw36 c){return c==' '||c=='\t';}
static int ini_equal36(const iw36 *s,unsigned n,const iw36 *z){
 if(!z)return 0;
 for(unsigned i=0;i<n;i++)if(!z[i]||fold143(s[i])!=fold143(z[i]))return 0;
 return !z[n];
}
typedef struct {unsigned start,end,at,count,value,length,kind;} ini_line36;
static ini_line36 ini_next36(const ini36 *b,unsigned at){
 const iw36 *s=b->p;
 ini_line36 r={0};r.start=at;
 unsigned end=at;
 while(end<b->n&&s[end]!='\r'&&s[end]!='\n')end++;
 r.end=end;
 if(r.end<b->n&&s[r.end]=='\r')r.end++;
 if(r.end<b->n&&s[r.end]=='\n')r.end++;
 while(at<end&&ini_space36(s[at]))at++;
 while(end>at&&ini_space36(s[end-1]))end--;
 if(at==end||s[at]==';')return r;
 if(s[at]=='['&&s[end-1]==']'){
  at++;end--;r.kind=1;
 }else{
  unsigned eq=at;while(eq<end&&s[eq]!='=')eq++;
  if(eq==end)return r;
  unsigned v=eq+1;while(v<end&&ini_space36(s[v]))v++;
  if(end-v>=2&&(s[v]=='"'||s[v]==39)&&s[end-1]==s[v]){v++;end--;}
  r.value=v;r.length=end-v;end=eq;r.kind=2;
 }
 while(at<end&&ini_space36(s[at]))at++;
 while(end>at&&ini_space36(s[end-1]))end--;
 r.at=at;r.count=end-at;
 if(!r.count)r.kind=0;
 return r;
}
/* Interpret a bounded UTF-16 value directly from the decoded INI.
 * Unsigned arithmetic keeps negative values and overflow modulo 2^32. */
static unsigned ini_integer36(const iw36 *s,unsigned n){
 unsigned i=0,base=10,value=0,negative=0;
 while(i<n&&ini_space36(s[i]))++i;
 if(i<n&&(s[i]=='+'||s[i]=='-'))negative=s[i++]=='-';
 if(n-i>=2&&s[i]=='0'){
  unsigned prefix=s[i+1]|32u;
  if(prefix=='x')base=16;
  else if(prefix=='b')base=2;
  else if(prefix=='o')base=8;
  if(base!=10)i+=2;
 }
 for(;i<n;++i){
  unsigned c=s[i],lower=c|32u;
  unsigned digit=c>='0'&&c<='9'?c-'0':lower>='a'&&lower<='f'?lower-'a'+10u:16u;
  if(digit>=base)break;
  value=value*base+digit;
 }
 return negative?0u-value:value;
}
static unsigned INICALL f_GetPrivateProfileIntW(const iw36 *section,const iw36 *key,int fallback,const iw36 *name){
 if(!section||!key){INIERR(87);return (unsigned)fallback;}
 iw36 path[512];ini36 b={0};unsigned e=ini_path36(name,path);
 if(!e)e=ini_read36(path,&b);
 unsigned value=(unsigned)fallback,active=0;
 for(unsigned p=0;!e&&p<b.n;){
  ini_line36 line=ini_next36(&b,p);p=line.end;
  if(line.kind==1)active=ini_equal36(b.p+line.at,line.count,section);
  else if(active&&line.kind==2&&ini_equal36(b.p+line.at,line.count,key)){
   if(line.length)value=ini_integer36(b.p+line.value,line.length);
   break;
  }
 }
 ini_free36(b.p);if(e)INIERR(e);return value;
}
static unsigned INICALL f_GetPrivateProfileStringW(const iw36 *section,const iw36 *key,const iw36 *fallback,iw36 *out,unsigned cap,const iw36 *name){
 if(!out||!cap){INIERR(87);return 0;}
 iw36 path[512];ini36 b={0};unsigned e=ini_path36(name,path);
 if(!e)e=ini_read36(path,&b);
 unsigned n=0,active=0,list=!section||!key;
 const iw36 *value=fallback;unsigned count=ini_len36(value);
 while(count&&value[count-1]==' ')count--;
 for(unsigned p=0;!e&&p<b.n;){
  ini_line36 line=ini_next36(&b,p);p=line.end;
  if(line.kind==1)active=ini_equal36(b.p+line.at,line.count,section);
  else if(line.kind!=2||!active)continue;
  if(list){
   if((!section)!=(line.kind==1))continue;
   /* Truncation needs two distinct NULs. The common epilogue writes
    * the lower one after adjusting the count. */
   if(n==cap-1){if(n){out[n]=0;--n;}break;}
   unsigned jlimit=line.count>=cap-n-1;
   for(unsigned j=0;j<=line.count&&n<cap-1;j++)out[n++]=j<line.count?b.p[line.at+j]:0;
   if(jlimit){if(n){out[n]=0;--n;}break;}
  }else if(line.kind==2&&ini_equal36(b.p+line.at,line.count,key)){
   value=b.p+line.value;count=line.length;break;
  }
 }
 if(!list){n=count<cap?count:cap-1;for(unsigned i=0;i<n;i++)out[i]=value[i];}
 out[n]=0;if(list&&!n&&cap>1)out[1]=0;
 ini_free36(b.p);if(e)INIERR(e);return n;
}
static int INICALL f_WritePrivateProfileStringW(const iw36 *section,const iw36 *key,const iw36 *value,const iw36 *name){
 /* No registry mapping cache to flush. */
 if(!section&&!key&&!value)return 0;
 if(!section||!*section||(key&&!*key)){INIERR(87);return 0;}
 iw36 path[512];ini36 b={0},result={0};
 unsigned e=ini_path36(name,path);
 if(!e)e=ini_read36(path,&b);
 if(e==2)e=0;
 result.bom=b.bom;
 unsigned active=0,found=0,written=0;
 for(unsigned p=0;!e;){
  ini_line36 line={0};
  if(p<b.n)line=ini_next36(&b,p);
  if(p==b.n||line.kind==1){
   if(!written&&key&&value&&(active||(p==b.n&&!found))){
    if(result.n&&result.p[result.n-1]!='\n'&&result.p[result.n-1]!='\r')e=ini_add36(&result,u"\r\n",2);
    if(!found){
     if(!e)e=ini_add36(&result,u"[",1);
     if(!e)e=ini_add36(&result,section,ini_len36(section));
     if(!e)e=ini_add36(&result,u"]\r\n",3);
    }
    if(!e)e=ini_add36(&result,key,ini_len36(key));
    if(!e)e=ini_add36(&result,u"=",1);
    if(!e)e=ini_add36(&result,value,ini_len36(value));
    if(!e)e=ini_add36(&result,u"\r\n",2);
    written=1;
   }
   if(e||p==b.n)break;
   active=ini_equal36(b.p+line.at,line.count,section);
   if(active)found=1;
  }
  p=line.end;
  if(active&&!key){written=1;continue;}
  if(active&&line.kind==2&&ini_equal36(b.p+line.at,line.count,key)){
   if(!written&&value){
    e=ini_add36(&result,b.p+line.start,line.at+line.count-line.start);
    if(!e)e=ini_add36(&result,u"=",1);
    if(!e)e=ini_add36(&result,value,ini_len36(value));
    if(!e)e=ini_add36(&result,u"\r\n",2);
   }
   written=1;continue;
  }
  e=ini_add36(&result,b.p+line.start,line.end-line.start);
 }
 if(!e&&written)e=ini_save36(path,&result);
 ini_free36(b.p);ini_free36(result.p);
 if(e){INIERR(e);return 0;}
 return 1;
}
#undef INICALL
#undef INIERR
#undef INILAST
#undef INIOPEN
#undef INIREAD
#undef INIWRITE
#undef INICLOSE
#undef INIMOVE
#undef INIDEL
#undef INIALLOC
#undef INIFREE

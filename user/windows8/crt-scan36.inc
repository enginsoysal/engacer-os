/* Narrow UCRT scanf contract, C locale. Bound all input including lookahead. */
static int scan_space36(unsigned c){return c==32||(c>=9&&c<=13);}
static int scan_set36(const char **format,uint8_t set[256]){
 const unsigned char *p=(const unsigned char *)*format;
 unsigned invert=*p=='^';p+=invert;
 memset(set,invert,256);
 if(*p==']')set[*p++]=!invert;
 while(*p&&*p!=']'){
  unsigned a=*p++,b=a;
  if(*p=='-'&&p[1]&&p[1]!=']'){b=p[1];p+=2;}
  if(a>b){unsigned t=a;a=b;b=t;}
  for(unsigned i=a;i<=b;++i)set[i]=!invert;
 }
 if(!*p)return 0;
 *format=(const char *)(p+1);return 1;
}
static int MS crt_scan36(uint64_t options,const char *input,size_t count,const char *fmt,
                         void *locale,__builtin_ms_va_list args){
 if(!input||!fmt||locale||(options&~UINT64_C(7))){*f__errno()=22;return -1;}
 const unsigned char *src=(const unsigned char*)input;
 size_t pos=0;int assigned=0;
#define INPUT36 (pos<count?src[pos]:0)
 while(*fmt){
  unsigned c=(unsigned char)*fmt++;
  if(scan_space36(c)){while(scan_space36(INPUT36))++pos;continue;}
  if(c!='%'||*fmt=='%'){
   if(c=='%')++fmt;
   if(!INPUT36)goto exhausted;
   if(INPUT36!=c)break;
   ++pos;continue;
  }
  int skip=*fmt=='*';fmt+=skip;
  size_t width=0;
  while(*fmt>='0'&&*fmt<='9'){
   unsigned digit=*fmt++-'0';
   if(width>(SIZE_MAX-digit)/10)goto invalid;
   width=width*10+digit;
  }
  unsigned len=4,wide=0,shortform=0;
  if(*fmt=='h'){++fmt;shortform=1;len=2;if(*fmt=='h'){++fmt;len=1;}}
  else if(*fmt=='l'){++fmt;wide=1;if(*fmt=='l'){++fmt;len=8;}}
  else if(*fmt=='L'||*fmt=='w'){++fmt;wide=1;}
  else if(*fmt=='I'){
   ++fmt;len=8;
   if(*fmt=='3'&&fmt[1]=='2'){fmt+=2;len=4;}
   else if(*fmt=='6'&&fmt[1]=='4')fmt+=2;
  }else if(*fmt=='j'||*fmt=='z'||*fmt=='t'){++fmt;len=8;}
  c=(unsigned char)*fmt++;
  if(!c)goto invalid;
  if(c=='n'){
   if(!skip){void *out=__builtin_va_arg(args,void *);if(!out)goto invalid;memcpy(out,&pos,len);}
   continue;
  }
  if(c!='c'&&c!='C'&&c!='[')while(scan_space36(INPUT36))++pos;
  if(!INPUT36)goto exhausted;
  size_t limit=count-pos;
  if(width&&width<limit)limit=width;
  size_t start=pos;
  if(c=='s'||c=='S'||c=='c'||c=='C'||c=='['){
   int chars=c=='c'||c=='C';
   if((c=='S'||c=='C')&&!shortform)wide=1;
   uint8_t set[256];
   if(c=='['&&!scan_set36(&fmt,set))goto invalid;
   if(chars&&!width)limit=1;
   while(pos-start<limit&&INPUT36){
    if(c=='['?!set[INPUT36]:!chars&&scan_space36(INPUT36))break;
    ++pos;
   }
   size_t n=pos-start;
   if(!n)break;
   if(!skip){
    void *out=__builtin_va_arg(args,void *);if(!out)goto invalid;
    if(options&1){
     unsigned cap=__builtin_va_arg(args,unsigned);
     if(!cap||n+(unsigned)!chars>cap){
      if(cap){
       size_t copied=cap-(unsigned)!chars;
       if(wide){for(size_t i=0;i<copied;i++)((WCHAR*)out)[i]=src[start+i];}
       else memcpy(out,src+start,copied);
       memset(out,0,wide?2:1);
      }
      *f__errno()=12;
      pos=start+(size_t)cap+!!chars;
      return !assigned&&!INPUT36?-1:assigned;
     }
    }
    if(wide){
     WCHAR *w=out;
     for(size_t i=0;i<n;++i)w[i]=src[start+i];
     if(!chars)w[n]=0;
    }else{
     memcpy(out,src+start,n);
     if(!chars)((char*)out)[n]=0;
    }
    ++assigned;
   }
   continue;
  }
  uint64_t value=0;
  unsigned lower=c|32;
  if(lower=='e'||lower=='f'||lower=='a'||lower=='g'){
   size_t n=0;value=parse_value36(src+pos,0,&n,!wide,limit);
   if(!n)break;
   pos+=n;len=wide?8:4;
  }else{
   unsigned base=c=='o'?8:lower=='x'||c=='p'?16:c=='i'?0:c=='d'||c=='u'?10:99;
   if(base==99)goto invalid;
   if(c=='p')len=8;
   int neg=INPUT36=='-';
   if(neg||INPUT36=='+')++pos;
   if(pos-start>=limit)break;
   if((!base||base==16)&&INPUT36=='0'){
    if(limit-(pos-start)>=2&&(src[pos+1]|32)=='x'){pos+=2;base=16;}
    else if(!base)base=8;
   }
   if(!base)base=10;
   size_t first=pos;int overflow=0;
   while(pos-start<limit){
    unsigned d=parse_digit36(INPUT36);
    if(d>=base)break;
    if(value>(UINT64_MAX-d)/base)overflow=1;
    value=value*base+d;++pos;
   }
   if(pos==first)break;
   if(overflow){value=UINT64_MAX;*f__errno()=34;}
   else if(neg)value=0-value;
  }
  if(!skip){
   void *out=__builtin_va_arg(args,void *);
   if(!out)goto invalid;
   memcpy(out,&value,len);++assigned;
  }
 }
#undef INPUT36
 return assigned;
exhausted:return assigned?assigned:-1;
invalid:*f__errno()=22;return assigned;
}

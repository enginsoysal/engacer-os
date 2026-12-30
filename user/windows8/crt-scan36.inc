/* Shared narrow and UTF-16 UCRT scanf contract, C locale. Bound all input including lookahead. */
static int scan_space36(unsigned c){return c==32||(c>=9&&c<=13);}
/* Keep the set as ranges so UTF-16 does not require a large stack table. */
static int scan_match36(const WCHAR *p,const WCHAR *end,unsigned c){
 int invert=*p=='^';p+=invert;
 while(p<end){
  unsigned a=*p++,b=a;
  if(end-p>=2&&*p=='-'){b=p[1];p+=2;}
  if((a<=c&&c<=b)||(b<=c&&c<=a))return !invert;
 }
 return invert;
}
/* Retain only the current field and one lookahead character. */
typedef struct {
 crt_stream1413 *file;
 const unsigned char *text;
 const WCHAR *units;
 size_t count,pos,start,used,capacity;
 unsigned char *buf;
 int error;
} scan_source36;
static int scan_peek36(scan_source36 *in,size_t at){
 if(at>=in->count)return -1;
 if(in->units)return in->units[at]?in->units[at]:-1;
 if(!in->file)return in->text[at]?in->text[at]:-1;
 while(at-in->start>=in->used){
  if(in->used==in->capacity){
   size_t n=in->capacity?in->capacity*2:128;
   unsigned char *buf=n>in->capacity?f_realloc(in->buf,n):0;
   if(!buf){in->error=12;return -1;}
   in->buf=buf;in->capacity=n;
  }
  int ch=crt_stream_get1413(in->file);
  if(ch<0){in->count=in->start+in->used;return -1;}
  in->buf[in->used++]=(uint8_t)ch;
 }
 return in->buf[at-in->start];
}
static void scan_drop36(scan_source36 *in){
 if(!in->file)return;
 size_t n=in->pos-in->start;
 if(n&&n<=in->used){
  in->used-=n;
  if(in->used)memmove(in->buf,in->buf+n,in->used);
  in->start=in->pos;
 }
}
static size_t scan_float_token36(scan_source36 *in,size_t limit){
 size_t i=0;
#define PEEK36 (i<limit?scan_peek36(in,in->pos+i):-1)
 if(PEEK36=='+'||PEEK36=='-')++i;
 if((PEEK36|32)=='i'||(PEEK36|32)=='n'){
  const char *word=(PEEK36|32)=='i'?"infinity":"nan";
  while(*word&&(PEEK36|32)==*word){++i;++word;}
  return i;
 }
 int hex=0;
 if(PEEK36=='0'){++i;if((PEEK36|32)=='x'){++i;hex=1;}}
 unsigned base=hex?16:10;
 while(parse_digit36(PEEK36)<base)++i;
 if(PEEK36=='.'){++i;while(parse_digit36(PEEK36)<base)++i;}
 if((PEEK36|32)==(hex?'p':'e')){
  ++i;
  if(PEEK36=='+'||PEEK36=='-')++i;
  while(parse_digit36(PEEK36)<10)++i;
 }
#undef PEEK36
 return i;
}
static int scan_core36(uint64_t options,scan_source36 *in,const WCHAR *fmt,
                       void *locale,__builtin_ms_va_list args){
 if(!fmt||locale||(options&~UINT64_C(7))){*f__errno()=22;return -1;}
 int assigned=0;
#define INPUT36 scan_peek36(in,in->pos)
 while(*fmt){
  scan_drop36(in);
  unsigned c=*fmt++;
  if(scan_space36(c)){while(scan_space36(INPUT36)){++in->pos;scan_drop36(in);}continue;}
  if(c!='%'||*fmt=='%'){
   if(c=='%')++fmt;
   if(INPUT36<0)goto exhausted;
   if((unsigned)INPUT36!=c)break;
   ++in->pos;continue;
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
  c=*fmt++;
  if(!c)goto invalid;
  if(c=='n'){
   if(!skip){void *out=__builtin_va_arg(args,void *);if(!out)goto invalid;memcpy(out,&in->pos,len);}
   continue;
  }
  if(c!='c'&&c!='C'&&c!='[')while(scan_space36(INPUT36)){++in->pos;scan_drop36(in);}
  if(INPUT36<0)goto exhausted;
  size_t limit=in->count-in->pos;
  if(width&&width<limit)limit=width;
  size_t start=in->pos;
  if(c=='s'||c=='S'||c=='c'||c=='C'||c=='['){
   int chars=c=='c'||c=='C';
   if(!shortform&&!wide){
    int upper=c=='S'||c=='C';
    wide=in->units?(!upper&&(options&2)!=0):upper;
   }
   const WCHAR *set=fmt;
   if(c=='['){
    if(*fmt=='^')++fmt;
    if(*fmt==']')++fmt;
    while(*fmt&&*fmt!=']')++fmt;
    if(!*fmt)goto invalid;
    ++fmt;
   }
   if(chars&&!width)limit=1;
   void *out=skip?0:__builtin_va_arg(args,void *);
   if(!skip&&!out)goto invalid;
   size_t cap=(!skip&&(options&1))?__builtin_va_arg(args,unsigned):SIZE_MAX;
   if(!cap){*f__errno()=12;return assigned;}
   while(in->pos-start<limit&&INPUT36>=0){
    if(c=='['?!scan_match36(set,fmt-1,INPUT36):!chars&&scan_space36(INPUT36))break;
    ++in->pos;
    if(in->pos-start>cap-(unsigned)!chars)break;
   }
   size_t n=in->pos-start;
   const unsigned char *src=in->file?in->buf:in->units?0:in->text+start;
   if(!n)break;
   if(!skip){
    if(options&1){
     if(!cap||n+(unsigned)!chars>cap){
      if(cap){
       size_t copied=cap-(unsigned)!chars;
       if(wide){for(size_t i=0;i<copied;i++)((WCHAR*)out)[i]=in->units?in->units[start+i]:src[i];}
       else if(in->units){for(size_t i=0;i<copied;i++)((char*)out)[i]=(char)in->units[start+i];}
       else memcpy(out,src,copied);
       memset(out,0,wide?2:1);
      }
      *f__errno()=12;
      in->pos=start+(size_t)cap+!!chars;
      return !assigned&&INPUT36<0?-1:assigned;
     }
    }
    if(wide){
     WCHAR *w=out;
     for(size_t i=0;i<n;++i)w[i]=in->units?in->units[start+i]:src[i];
     if(!chars)w[n]=0;
    }else{
     if(in->units){
      for(size_t i=0;i<n;++i){
       unsigned ch=in->units[start+i];
       if(ch>255){*f__errno()=42;return assigned;}
       ((unsigned char*)out)[i]=(unsigned char)ch;
      }
     }else memcpy(out,src,n);
     if(!chars)((char*)out)[n]=0;
    }
    /* A partial character field writes its input but does not count
     * as an assignment unless legacy partial matching is requested. */
    if(chars&&n<width&&!(options&4))goto exhausted;
    ++assigned;
   }
   continue;
  }
  uint64_t value=0;
  unsigned lower=c|32;
  if(lower=='e'||lower=='f'||lower=='a'||lower=='g'){
   if(in->file)limit=scan_float_token36(in,limit);
   size_t n=0;
   const void *token=in->units?(const void *)(in->units+in->pos):
                     in->file?in->buf:in->text+in->pos;
   value=parse_value36(token,in->units!=0,&n,!wide,limit);
   if(in->file&&n!=limit){in->pos+=limit;break;}
   if(!n)break;
   in->pos+=n;len=wide?8:4;
  }else{
   unsigned base=c=='o'?8:lower=='x'||c=='p'?16:c=='i'?0:c=='d'||c=='u'?10:99;
   if(base==99)goto invalid;
   if(c=='p')len=8;
   int neg=INPUT36=='-';
   if(neg||INPUT36=='+')++in->pos;
   if(in->pos-start>=limit)break;
   if((!base||base==16)&&INPUT36=='0'){
    if(limit-(in->pos-start)>=2&&(scan_peek36(in,in->pos+1)|32)=='x'){in->pos+=2;base=16;}
    else if(!base)base=8;
   }
   if(!base)base=10;
   size_t first=in->pos;int overflow=0;
   while(in->pos-start<limit){
    unsigned d=parse_digit36(INPUT36);
    if(d>=base)break;
    if(value>(UINT64_MAX-d)/base)overflow=1;
    value=value*base+d;++in->pos;
   }
   if(in->pos==first)break;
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

static int MS crt_wscan36(uint64_t options,const WCHAR *input,size_t count,const WCHAR *fmt,
                          void *locale,__builtin_ms_va_list args){
 if(!input){*f__errno()=22;return -1;}
 scan_source36 in={.units=input,.count=count};
 return scan_core36(options,&in,fmt,locale,args);
}
static int scan_bytes36(uint64_t options,scan_source36 *in,const char *fmt,
                        void *locale,__builtin_ms_va_list args){
 if(!fmt){*f__errno()=22;return -1;}
 size_t n=len8(fmt);
 WCHAR local[128],*wide=n<128?local:alloc8((n+1)*sizeof(WCHAR));
 if(!wide){*f__errno()=12;return -1;}
 for(size_t i=0;i<=n;++i)wide[i]=(unsigned char)fmt[i];
 int result=scan_core36(options,in,wide,locale,args);
 if(wide!=local)free8(wide);
 return result;
}
static int MS crt_scan36(uint64_t options,const char *input,size_t count,const char *fmt,
                         void *locale,__builtin_ms_va_list args){
 if(!input){*f__errno()=22;return -1;}
 scan_source36 in={.text=(const unsigned char*)input,.count=count};
 return scan_bytes36(options,&in,fmt,locale,args);
}
static int MS crt_filescan36(uint64_t options,crt_file8 *file,const char *fmt,
                             void *locale,__builtin_ms_va_list args){
 crt_stream1413 *s=crt_stream_lookup1413(file);
 if(!s){*f__errno()=22;return -1;}
 lock_enter142(&s->lock);
 scan_source36 in={.file=s,.count=SIZE_MAX};
 int result=scan_bytes36(options,&in,fmt,locale,args);
 scan_drop36(&in);
 if(in.used){
  if(in.used==1&&s->pushed<sizeof(s->push)){
   s->push[s->pushed++]=in.buf[0];file->flags&=~CRT_EOF8;
  }else in.error=5;
 }
 if(in.buf)free8(in.buf);
 if(in.error){*f__errno()=in.error;file->flags|=CRT_ERROR8;result=-1;}
 lock_leave142(&s->lock);
 return result;
}

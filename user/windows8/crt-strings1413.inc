/* Bounded narrow-string operations for the Windows CRT provider. */
enum { CRT_INVALID_STRING1413=22, CRT_STRING_RANGE1413=34, CRT_STRING_TRUNCATED1413=80 };

static int crt_string_error1413(char *destination,size_t capacity,int error)
{
 if(destination&&capacity)destination[0]=0;
 *f__errno()=error;
 return error;
}

static int crt_string_copy1413(char *destination,size_t capacity,const char *source,
                               size_t count,size_t start,int truncate)
{
 size_t copied=0,available=capacity-start-1;
 while(copied<count&&copied<available&&source[copied]){
  destination[start+copied]=source[copied];
  ++copied;
 }
 if(copied<count&&source[copied]){
  if(!truncate)return crt_string_error1413(destination,capacity,CRT_STRING_RANGE1413);
  destination[start+copied]=0;
  return CRT_STRING_TRUNCATED1413;
 }
 destination[start+copied]=0;
 return 0;
}

static int MS f_strcpy_s(char *destination,size_t capacity,const char *source)
{
 if(!destination||!capacity||!source)
  return crt_string_error1413(destination,capacity,CRT_INVALID_STRING1413);
 return crt_string_copy1413(destination,capacity,source,SIZE_MAX,0,0);
}

static int MS f_strncpy_s(char *destination,size_t capacity,const char *source,size_t count)
{
 if(!count&&!destination&&!capacity)return 0;
 if(!destination||!capacity||(!source&&count))
  return crt_string_error1413(destination,capacity,CRT_INVALID_STRING1413);
 return crt_string_copy1413(destination,capacity,source,count,0,count==SIZE_MAX);
}

static int MS f_strcat_s(char *destination,size_t capacity,const char *source)
{
 if(!destination||!capacity||!source)
  return crt_string_error1413(destination,capacity,CRT_INVALID_STRING1413);
 size_t start=0;
 while(start<capacity&&destination[start])++start;
 if(start==capacity)
  return crt_string_error1413(destination,capacity,CRT_INVALID_STRING1413);
 return crt_string_copy1413(destination,capacity,source,SIZE_MAX,start,0);
}

#ifdef ENGINE_M14
static int MS f__ismbblead(unsigned value);
#endif

/* Split a narrow path in the current CRT multibyte code page. */
static int MS f__splitpath_s(const char *path,char *drive,size_t drive_capacity,
                             char *directory,size_t directory_capacity,
                             char *name,size_t name_capacity,char *extension,size_t extension_capacity)
{
 char *outputs[]={drive,directory,name,extension};
 const size_t capacities[]={drive_capacity,directory_capacity,name_capacity,extension_capacity};
 int error=path?0:CRT_INVALID_STRING1413;
 for(unsigned i=0;i<4;++i)
  if((outputs[i]!=0)!=(capacities[i]!=0))error=CRT_INVALID_STRING1413;
 if(!error){
  const char *relative=path+(path[0]&&path[1]==':'?2:0);
  const char *filename=relative,*dot=0,*end=relative;
  for(;*end;++end){
#ifdef ENGINE_M14
   if(f__ismbblead((uint8_t)*end)&&end[1]){++end;continue;}
#endif
   if(*end=='/'||*end=='\\'){filename=end+1;dot=0;}
   else if(*end=='.')dot=end;
  }
  if(!dot)dot=end;
  const char *components[]={path,relative,filename,dot};
  const size_t lengths[]={relative-path,filename-relative,dot-filename,end-dot};
  for(unsigned i=0;i<4;++i)
   if(outputs[i]&&lengths[i]>=capacities[i])error=CRT_STRING_RANGE1413;
  if(!error){
   for(unsigned i=0;i<4;++i)if(outputs[i]){
    memcpy(outputs[i],components[i],lengths[i]);
    outputs[i][lengths[i]]=0;
   }
   return 0;
  }
 }
 for(unsigned i=0;i<4;++i)if(outputs[i]&&capacities[i])outputs[i][0]=0;
 *f__errno()=error;
 return error;
}

#ifdef ENGINE_M14
static size_t MS crt_strncnt36(const char *text,size_t cap){
 size_t n=0;while(n<cap&&text[n])++n;return n;
}
static size_t MS crt_wcsnlen36(const WCHAR *text,size_t cap){
 size_t n=0;while(n<cap&&text[n])++n;return n;
}
static int MS crt_space36(int ch){
 return (ch==' '||(ch>='\t'&&ch<='\r'))?8:0;
}
static WCHAR *MS crt_wcsdup36(const WCHAR *text){
 if(!text)return 0;
 size_t n=crt_wcsnlen36(text,SIZE_MAX/sizeof(WCHAR));
 if(n>=SIZE_MAX/sizeof(WCHAR)){*f__errno()=12;return 0;}
 size_t bytes=(n+1)*sizeof(WCHAR);
 WCHAR *copy=alloc8(bytes);
 if(!copy){*f__errno()=12;return 0;}
 memcpy(copy,text,bytes);return copy;
}
static WCHAR *MS crt_wcspbrk36(const WCHAR *text,const WCHAR *set){
 for(;*text;++text)
  for(const WCHAR *p=set;*p;++p)if(*p==*text)return (WCHAR*)text;
 return 0;
}
static int MS crt_wcsupr_s36(WCHAR *text,size_t cap){
 if(!text||!cap||crt_wcsnlen36(text,cap)==cap){
  if(text&&cap)*text=0;
  *f__errno()=22;return 22;
 }
 /* C locale conversion does not change non-ASCII UTF-16 units. */
 for(;*text;++text)if(*text>='a'&&*text<='z')*text-='a'-'A';
 return 0;
}
static int MS crt_wcscat_s36(WCHAR *out,size_t cap,const WCHAR *text){
 if(!out||!cap||!text){if(out&&cap)*out=0;*f__errno()=22;return 22;}
 size_t n=crt_wcsnlen36(out,cap);
 if(n==cap){*out=0;*f__errno()=22;return 22;}
 while(n<cap){
  out[n++]=*text;
  if(!*text++)return 0;
 }
 *out=0;*f__errno()=34;return 34;
}
/* Single-unit C locale operations. This is ordinal lowercase, not a
 * normalization or a multi-character case fold. */
static WCHAR MS crt_lower36(WCHAR c){
 if((c>='A'&&c<='Z')||(c>=0xc0&&c<=0xd6)||(c>=0xd8&&c<=0xde)||
    (c>=0x391&&c<=0x3a1)||(c>=0x3a3&&c<=0x3ab)||(c>=0x410&&c<=0x42f)||
    (c>=0xff21&&c<=0xff3a))return c+32;
 if(c>=0x400&&c<=0x40f)return c+80;
 if(c>=0x531&&c<=0x556)return c+48;
 if(c==0x178)return 0xff;
 if((!(c&1)&&((c>=0x100&&c<=0x12e)||(c>=0x132&&c<=0x136)||
     (c>=0x14a&&c<=0x176)||(c>=0x460&&c<=0x480)))||
    ((c&1)&&((c>=0x139&&c<=0x147)||(c>=0x179&&c<=0x17d))))return c+1;
 return c;
}
static int MS crt_wcsncmp36(const WCHAR *a,const WCHAR *b,size_t n){
 while(n--){
  unsigned x=*a++,y=*b++;
  if(!x||x!=y)return (x>y)-(x<y);
 }
 return 0;
}
static int MS crt_wcsnicmp36(const WCHAR *a,const WCHAR *b,size_t n){
 if(n&&(!a||!b)){*f__errno()=22;return INT32_MAX;}
 while(n--){
  int x=crt_lower36(*a++),y=crt_lower36(*b++);
  if(!x||x!=y)return x-y;
 }
 return 0;
}
static int crt_delimiter36(WCHAR c,const WCHAR *set){
 while(*set)if(*set++==c)return 1;
 return 0;
}
static WCHAR *MS crt_wcstok_s36(WCHAR *text,const WCHAR *set,WCHAR **next){
 if(!set||!next||(!text&&!*next)){*f__errno()=22;return 0;}
 if(!text)text=*next;
 while(*text&&crt_delimiter36(*text,set))++text;
 WCHAR *start=text;
 while(*text&&!crt_delimiter36(*text,set))++text;
 if(*text)*text++=0;
 *next=text;
 return text==start?0:start;
}
static int MS crt_wcsncpy_s36(WCHAR *out,size_t cap,const WCHAR *text,size_t count){
 if(!out&&!cap&&!count)return 0;
 if(!out||!cap||(!text&&count)){
  if(out&&cap)*out=0;
  *f__errno()=22;return 22;
 }
 size_t n=0;
 while(n<count&&n<cap){
  out[n]=text[n];
  if(!out[n])return 0;
  ++n;
 }
 if(n<cap){out[n]=0;return 0;}
 if(count==SIZE_MAX){out[cap-1]=0;return 80;}
 *out=0;*f__errno()=34;return 34;
}
static int MS crt_wcscpy_s36(WCHAR *out,size_t cap,const WCHAR *text){
 if(!out||!cap||!text){
  if(out&&cap)*out=0;
  *f__errno()=22;return 22;
 }
 size_t n=crt_wcsnlen36(text,cap);
 if(n==cap){memcpy(out,text,cap*sizeof(WCHAR));*out=0;*f__errno()=34;return 34;}
 memcpy(out,text,(n+1)*sizeof(WCHAR));return 0;
}
#endif

/* Narrow classification follows the default C locale and MSVCRT bit masks. */
static int MS f_isupper(int value){return value>='A'&&value<='Z';}
static int MS f_islower(int value){return value>='a'&&value<='z'?2:0;}
static int MS f_isalpha(int value){return f_isupper(value)|f_islower(value);}
static int crt_digit1413(int value){return value>='0'&&value<='9'?4:0;}
static int MS f_isalnum(int value){return f_isalpha(value)|crt_digit1413(value);}
static int MS f_tolower(int value){return f_isupper(value)?value+('a'-'A'):value;}
static int MS f_isxdigit(int value){
 int lower=f_tolower(value);
 return crt_digit1413(value)||(lower>='a'&&lower<='f')?128:0;
}

static char *MS f__strlwr(char *text){
 for(char *at=text;*at;++at)*at=(char)f_tolower((uint8_t)*at);
 return text;
}

static char *MS f__strupr(char *text){
 for(char *at=text;*at;++at)if(f_islower((uint8_t)*at))*at-='a'-'A';
 return text;
}

static size_t MS f_strcspn(const char *text,const char *reject){
 const char *at=text;
 while(*at){
  const char *candidate=reject;
  while(*candidate&&*candidate!=*at)++candidate;
  if(*candidate)break;
  ++at;
 }
 return (size_t)(at-text);
}

static int MS f_strcoll(const char *left,const char *right){
 while(*left&&*left==*right){++left;++right;}
 return ((uint8_t)*left>(uint8_t)*right)-((uint8_t)*left<(uint8_t)*right);
}

static int MS f__strnicoll(const char *left,const char *right,size_t count){
 while(count--){
  int a=f_tolower((uint8_t)*left++),b=f_tolower((uint8_t)*right++);
  if(a!=b||!a)return a-b;
 }
 return 0;
}

static int MS f__stricmp(const char *left,const char *right){
 return f__strnicoll(left,right,SIZE_MAX);
}

static unsigned crt_unsigned_digits1413(uint32_t value,unsigned radix,char reverse[32]){
 static const char digits[]="0123456789abcdefghijklmnopqrstuvwxyz";
 unsigned length=0;
 do{reverse[length++]=digits[value%radix];value/=radix;}while(value);
 return length;
}

static int MS f__itoa_s(int32_t value,char *destination,size_t capacity,int radix){
 if(!destination||!capacity)
  return crt_string_error1413(destination,capacity,CRT_INVALID_STRING1413);
 if(capacity==1)return crt_string_error1413(destination,capacity,CRT_STRING_RANGE1413);
 if(radix<2||radix>36)
  return crt_string_error1413(destination,capacity,CRT_INVALID_STRING1413);
 unsigned negative=value<0&&radix==10;
 uint32_t magnitude=negative?0u-(uint32_t)value:(uint32_t)value;
 /* Generate digits from the least significant end directly in the
  * caller buffer. A range error clears the first byte only. */
 /* Reserve room for the sign, at least one digit and the NUL
  * before starting conversion, even on the range-error path. */
 if(capacity<negative+2)return crt_string_error1413(destination,capacity,CRT_STRING_RANGE1413);
 size_t used=0;
 if(negative)destination[used++]='-';
 do{
  unsigned digit=magnitude%(unsigned)radix;
  destination[used++]=(char)(digit<10?'0'+digit:'a'+digit-10);
  magnitude/=(unsigned)radix;
  if(used==capacity)return crt_string_error1413(destination,capacity,CRT_STRING_RANGE1413);
 }while(magnitude);
 destination[used]=0;
 for(size_t left=negative,right=used-1;left<right;++left,--right){
  char tmp=destination[left];destination[left]=destination[right];destination[right]=tmp;
 }
 return 0;
}

static char *MS f__ultoa(uint32_t value,char *destination,int radix){
 if(!destination||radix<2||radix>36){*f__errno()=CRT_INVALID_STRING1413;return 0;}
 char reverse[32];
 unsigned digits=crt_unsigned_digits1413(value,(unsigned)radix,reverse);
 for(unsigned i=0;i<digits;++i)destination[i]=reverse[digits-i-1];
 destination[digits]=0;
 return destination;
}

static int MS f__strncoll(const char *left,const char *right,size_t count){
 while(count--){
  uint8_t a=(uint8_t)*left++,b=(uint8_t)*right++;
  if(a!=b||!a)return (a>b)-(a<b);
 }
 return 0;
}

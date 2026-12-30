/* Date and time formatting for the native en-US and invariant profiles.
 * Format into private storage so a short destination is never overrun. */
typedef struct {WCHAR *text;unsigned len,cap;} date_buffer36;
static int date_put36(date_buffer36 *b,WCHAR c){
 if(b->len==b->cap){
  if(b->cap>=INT32_MAX/2){last8(8);return 0;}
  unsigned cap=b->cap?b->cap*2:64;
  WCHAR *p=realloc8(b->text,cap*sizeof(*p));
  if(!p){last8(8);return 0;}
  b->text=p;b->cap=cap;
 }
 b->text[b->len++]=c;return 1;
}
static int date_number36(date_buffer36 *b,unsigned n,unsigned width){
 WCHAR digits[10];unsigned count=0;
 do{digits[count++]=(WCHAR)('0'+n%10);n/=10;}while(n);
 while(count<width)digits[count++]='0';
 while(count)if(!date_put36(b,digits[--count]))return 0;
 return 1;
}
static int date_parse36(date_buffer36 *b,int date,unsigned locale,unsigned flags,
                        const uint16_t *input,const WCHAR *fmt){
 static const WCHAR *const days[]={u"Sunday",u"Monday",u"Tuesday",u"Wednesday",u"Thursday",u"Friday",u"Saturday"};
 static const WCHAR *const months[]={u"January",u"February",u"March",u"April",u"May",u"June",
                                     u"July",u"August",u"September",u"October",u"November",u"December"};
 uint16_t t[8];
 if(input){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)input,16,1,0,0)){last8(998);return 0;}
  memcpy(t,input,16);
 }else f_GetLocalTime(t);
 int invariant=locale==0x7f;
 if(date){
  t[4]=t[5]=t[6]=t[7]=0;
  uint64_t ticks;
  if(!f_SystemTimeToFileTime(t,&ticks))return 0;
  t[2]=(uint16_t)((ticks/UINT64_C(864000000000)+1)%7);
  if((fmt&&flags)||(flags&&flags!=1&&flags!=2&&flags!=8)){last8(1004);return 0;}
  if(!fmt){
   if(flags==2)fmt=invariant?u"dddd, dd MMMM yyyy":u"dddd, MMMM d, yyyy";
   else if(flags==8)fmt=invariant?u"yyyy MMMM":u"MMMM yyyy";
   else fmt=invariant?u"MM/dd/yyyy":u"M/d/yyyy";
  }
 }else{
  if(t[4]>23||t[5]>59||t[6]>59){last8(87);return 0;}
  if(flags&~15u){last8(1004);return 0;}
  if(!fmt)fmt=invariant?u"HH:mm:ss":u"h:mm:ss tt";
 }
 unsigned quoted=0,last=0;
 for(unsigned i=0;fmt[i];){
  unsigned c=fmt[i++],n=1;
  if(c==39){
   if(quoted&&fmt[i]==39){++i;if(!date_put36(b,39))return 0;}
   else quoted=!quoted;
   continue;
  }
  if(quoted){if(!date_put36(b,(WCHAR)c))return 0;continue;}
  while(fmt[i]==c){++i;++n;}
  unsigned number=0,width=n==1?1:2,limit=UINT32_MAX;
  const WCHAR *word=0;
  if(date&&c=='y'){
   number=n<3?t[0]%100:t[0];
   if(n>=3)width=4;
  }else if(date&&(c=='M'||c=='d')){
   if(n<3)number=c=='M'?t[1]:t[3];
   else{word=c=='M'?months[t[1]-1]:days[t[2]];if(n==3)limit=3;}
  }else if(date&&c=='g')word=u"A.D.";
  else if(!date&&(c=='h'||c=='H')){
   number=t[4];if(c=='h'&&!(flags&8))number=number%12?number%12:12;
  }else if(!date&&(c=='m'||c=='s'||c=='t')){
   if((c=='m'&&(flags&1))||(c=='s'&&(flags&3))||(c=='t'&&(flags&4))){
    b->len=last;continue;
   }
   if(c=='t'){word=t[4]>=12?u"PM":u"AM";if(n==1)limit=1;}
   else number=c=='m'?t[5]:t[6];
  }else{
   while(n--)if(!date_put36(b,(WCHAR)c))return 0;
   continue;
  }
  if(word){
   for(unsigned j=0;j<limit&&word[j];++j)if(!date_put36(b,word[j]))return 0;
  }else if(!date_number36(b,number,width))return 0;
  last=b->len;
 }
 return date_put36(b,0);
}
static int date_ex36(int date,const WCHAR *locale,unsigned flags,const uint16_t *input,
                     const WCHAR *pattern,WCHAR *out,int capacity){
 unsigned id=f_LocaleNameToLCID(locale,0);
 if(!id)return 0;
 date_buffer36 b={0};int n=0;
 if(date_parse36(&b,date,id,flags&~0x80000000u,input,pattern))
  n=locale_copy1411(b.text,b.len,out,capacity);
 unsigned error=f_GetLastError();free8(b.text);last8(error);return n;
}
static int MS f_GetDateFormatEx(const WCHAR *locale,unsigned flags,const uint16_t *input,
                                const WCHAR *pattern,WCHAR *out,int capacity,const WCHAR *calendar){
 if(calendar){last8(87);return 0;}
 return date_ex36(1,locale,flags,input,pattern,out,capacity);
}
static int MS f_GetTimeFormatEx(const WCHAR *locale,unsigned flags,const uint16_t *input,
                                const WCHAR *pattern,WCHAR *out,int capacity){
 return date_ex36(0,locale,flags,input,pattern,out,capacity);
}
static int date_ansi36(int date,unsigned locale,unsigned flags,const uint16_t *input,
                       const char *pattern,char *out,int capacity){
 unsigned id=locale_profile1411(locale);
 if((id!=0x409&&id!=0x7f)||capacity<0||(!out&&capacity)){last8(87);return 0;}
 WCHAR *fmt=0;
 if(pattern){
  int units=f_MultiByteToWideChar(0,0,pattern,-1,0,0);
  if(!units)return 0;
  fmt=alloc8(sizeof(*fmt)*(size_t)units);
  if(!fmt){last8(8);return 0;}
  if(!f_MultiByteToWideChar(0,0,pattern,-1,fmt,units)){free8(fmt);return 0;}
 }
 date_buffer36 b={0};int n=0;
 if(date_parse36(&b,date,id,flags&~0x90000000u,input,fmt))
  n=f_WideCharToMultiByte(0,0,b.text,-1,out,capacity,0,0);
 unsigned error=f_GetLastError();free8(fmt);free8(b.text);last8(error);return n;
}
static int MS f_GetDateFormatA(unsigned locale,unsigned flags,const uint16_t *input,
                               const char *pattern,char *out,int capacity){
 return date_ansi36(1,locale,flags,input,pattern,out,capacity);
}
static int MS f_GetTimeFormatA(unsigned locale,unsigned flags,const uint16_t *input,
                               const char *pattern,char *out,int capacity){
 return date_ansi36(0,locale,flags,input,pattern,out,capacity);
}

typedef struct {
 unsigned size,version,defined_version,effective_id;
 uint8_t sort_id[16];
} NlsVersion1411;

static int MS f_GetNLSVersionEx(unsigned function,const WCHAR *name,NlsVersion1411 *out){
 if(function!=1){last8(1004);return 0;}
 if(!out){last8(87);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(out->size),1,0,0)){last8(998);return 0;}
 unsigned size=out->size;
 if(size!=12&&size!=sizeof(*out)){last8(122);return 0;}

 unsigned locale=f_GetUserDefaultLCID();
 if(name){
  WCHAR normalized[85];
  unsigned n;
  for(n=0;n<85;++n){
   if(sys8(W8_SYS_ACCESS,(uintptr_t)(name+n),sizeof(*name),1,0,0)){last8(998);return 0;}
   WCHAR c=name[n];
   normalized[n]=c>=u'A'&&c<=u'Z'?c+(u'a'-u'A'):c;
   if(!c)break;
  }
  if(n==85){last8(87);return 0;}
  if(!n)locale=0x7f;
  else if(n==5&&!memcmp(normalized,u"en-us",6*sizeof(WCHAR)))locale=0x409;
  else if(n==21&&!memcmp(normalized,u"!x-sys-default-locale",22*sizeof(WCHAR)))
   locale=f_GetSystemDefaultLCID();
  else{last8(87);return 0;}
 }
 if(sys8(W8_SYS_ACCESS,(uintptr_t)out,size,2,0,0)){last8(998);return 0;}
 // Identify Engacer's locale profile independently of Windows sorting data.
 NlsVersion1411 version={size,0x00010000,0x00010000,locale,
                         {0x63,0xbf,0x92,0xe5,0x19,0x52,0x3a,0x46,
                          0xae,0x19,0x48,0xd1,0x14,0xe3,0x2b,0x67}};
 memcpy(out,&version,size);
 return 1;
}

static unsigned locale_profile1411(unsigned locale){
 if(locale==0x400||locale==0xc00||locale==0x1000||locale==0x1400)return f_GetUserDefaultLCID();
 if(locale==0x800)return f_GetSystemDefaultLCID();
 return locale;
}

static unsigned MS f_GetThreadLocale(void){
 unsigned locale=*(volatile uint32_t*)(uintptr_t)(teb142()+0x108);
 return locale?locale:f_GetUserDefaultLCID();
}

static int MS f_SetThreadLocale(unsigned locale){
 locale=locale_profile1411(locale);
 if(locale!=0x409&&locale!=0x7f){last8(87);return 0;}
 *(volatile uint32_t*)(uintptr_t)(teb142()+0x108)=locale;
 return 1;
}

static const WCHAR *const *calendar_values1411(unsigned profile,unsigned type,const WCHAR **single){
 static const WCHAR *const common[0x3b]={
  [2]=u"Gregorian Calendar",[4]=u"A.D.",
  [7]=u"Monday",u"Tuesday",u"Wednesday",u"Thursday",u"Friday",u"Saturday",u"Sunday",
  [0xe]=u"Mon",u"Tue",u"Wed",u"Thu",u"Fri",u"Sat",u"Sun",
  [0x15]=u"January",u"February",u"March",u"April",u"May",u"June",u"July",u"August",
          u"September",u"October",u"November",u"December",
  [0x22]=u"Jan",u"Feb",u"Mar",u"Apr",u"May",u"Jun",u"Jul",u"Aug",u"Sep",u"Oct",u"Nov",u"Dec",
  [0x30]=u"2049",[0x31]=u"Mo",u"Tu",u"We",u"Th",u"Fr",u"Sa",u"Su",
  [0x39]=u"AD"
 };
 static const WCHAR *const short_dates[][8]={
  {u"M/d/yyyy",u"M/d/yy",u"MM/dd/yy",u"MM/dd/yyyy",u"yy/MM/dd",u"yyyy-MM-dd",u"dd-MMM-yy"},
  {u"M/d/yyyy",u"M/d/yy",u"MM/dd/yy",u"MM/dd/yyyy"},
  {u"MM/dd/yyyy",u"yyyy-MM-dd"}
 };
 static const WCHAR *const long_dates[][5]={
  {u"dddd, MMMM d, yyyy",u"MMMM d, yyyy",u"dddd, d MMMM, yyyy",u"d MMMM, yyyy"},
  {u"dddd, MMMM dd, yyyy",u"MMMM dd, yyyy"},
  {u"dddd, dd MMMM yyyy"}
 };
 static const WCHAR *const month_days[][5]={
  {u"MMMM d",u"M/d",u"MMM d"}, {u"MMMM dd",u"M/d"},
  {u"MMMM dd",u"MMMM d",u"M/d",u"MMM d"}
 };
 single[0]=common[type];
 single[1]=0;
 switch(type){
  case 1:single[0]=profile==1?u"2":u"1";break;
  case 5:return short_dates[profile];
  case 6:return long_dates[profile];
  case 0x2f:single[0]=profile==0?u"MMMM yyyy":profile==1?u"MMMM, yyyy":u"yyyy MMMM";break;
  case 0x38:return month_days[profile];
  case 0x3a:single[0]=profile==0?u"dddd, MMMM d":u"dddd, MMMM dd";break;
 }
 return single;
}

static int MS f_EnumCalendarInfoExW(int(MS *callback)(WCHAR*,unsigned),
                                    unsigned locale,unsigned calendar,unsigned type){
 locale=locale_profile1411(locale);
 unsigned last=locale==0x409?2:1;
 if(!callback||sys8(W8_SYS_ACCESS,(uintptr_t)callback,1,5,0,0)||
    (locale!=0x409&&locale!=0x7f)||(!calendar||(calendar!=UINT32_MAX&&calendar>last))){
  last8(87);return 0;
 }
 type&=~0xf0000000u;
 if(!type||type>0x3a){last8(1004);return 0;}
 unsigned first=calendar==UINT32_MAX?1:calendar;
 if(calendar!=UINT32_MAX)last=calendar;
 for(unsigned id=first;id<=last;++id){
  unsigned profile=locale==0x7f?2:id-1;
  const WCHAR *single[2];
  const WCHAR *const *values=calendar_values1411(profile,type,single);
  for(unsigned n=0;values[n];++n){
   WCHAR value[32];
   widecopy8(value,values[n],32);
   if(!callback(value,id))return 1;
  }
 }
 return 1;
}

static int MS f_GetCalendarInfoW(unsigned locale,unsigned calendar,unsigned type,
                                 WCHAR *out,int capacity,unsigned *number){
 locale=locale_profile1411(locale);
 unsigned numeric=type&0x20000000u;
 if((locale!=0x409&&locale!=0x7f)||!calendar||calendar>(locale==0x409?2u:1u)||
    capacity<0||(numeric?out||capacity||!number:number!=0||(capacity&&!out))){
  last8(87);return 0;
 }
 type&=~0xf0000000u;
 if(!type||type>0x3a||(numeric&&type!=1&&type!=3&&type!=0x30)){last8(1004);return 0;}
 if(numeric){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)number,sizeof(*number),2,0,0)){last8(998);return 0;}
  *number=type==1?calendar:type==3?0:2049;
  return 2;
 }
 const WCHAR *single[2];
 const WCHAR *value=calendar_values1411(locale==0x7f?2:calendar-1,type,single)[0];
 if(!value)value=type==3?u"0":u"";
 unsigned needed=wlen8(value)+1;
 if(!capacity)return (int)needed;
 if((unsigned)capacity<needed){last8(122);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)out,needed*sizeof(*out),2,0,0)){last8(998);return 0;}
 memcpy(out,value,needed*sizeof(*out));
 return (int)needed;
}

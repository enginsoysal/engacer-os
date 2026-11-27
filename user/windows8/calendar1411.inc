static unsigned locale_profile1411(unsigned locale){
 if(locale==0x400||locale==0xc00||locale==0x1000||locale==0x1400)return f_GetUserDefaultLCID();
 if(locale==0x800)return f_GetSystemDefaultLCID();
 return locale;
}

static int MS f_EnumCalendarInfoExW(int(MS *callback)(WCHAR*,unsigned),
                                    unsigned locale,unsigned calendar,unsigned type){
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
 locale=locale_profile1411(locale);
 unsigned last=locale==0x409?2:1;
 if(!callback||sys8(W8_SYS_ACCESS,(uintptr_t)callback,1,5,0,0)||
    (locale!=0x409&&locale!=0x7f)||(!calendar||(calendar!=UINT32_MAX&&calendar>last))){
  last8(87);return 0;
 }
 type&=~0xf0000000u;
 if(!type||type>=sizeof(common)/sizeof(common[0])){last8(1004);return 0;}
 unsigned first=calendar==UINT32_MAX?1:calendar;
 if(calendar!=UINT32_MAX)last=calendar;
 for(unsigned id=first;id<=last;++id){
  unsigned profile=locale==0x7f?2:id-1;
  const WCHAR *single[2]={common[type],0};
  const WCHAR *const *values=single;
  switch(type){
   case 1:single[0]=id==1?u"1":u"2";break;
   case 5:values=short_dates[profile];break;
   case 6:values=long_dates[profile];break;
   case 0x2f:single[0]=profile==0?u"MMMM yyyy":profile==1?u"MMMM, yyyy":u"yyyy MMMM";break;
   case 0x38:values=month_days[profile];break;
   case 0x3a:single[0]=profile==0?u"dddd, MMMM d":u"dddd, MMMM dd";break;
  }
  for(unsigned n=0;values[n];++n){
   WCHAR value[32];
   widecopy8(value,values[n],32);
   if(!callback(value,id))return 1;
  }
 }
 return 1;
}

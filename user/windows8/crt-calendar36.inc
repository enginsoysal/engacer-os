/* C locale calendar data. The opaque time argument is an owned snapshot
 * of references to process-lifetime C locale strings. */
typedef struct {
 const char *days[7],*months[12],*half[2];
} calendar_names36;
static const calendar_names36 calendar_c36={
 {"Sunday","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday"},
 {"January","February","March","April","May","June","July","August","September","October","November","December"},
 {"AM","PM"}
};
typedef struct {int second,minute,hour,day,month,year,weekday,yearday,dst;} calendar_tm36;
typedef struct {void *dest;size_t capacity,used;unsigned wide;int error;} calendar_out36;
static void calendar_put36(calendar_out36 *out,unsigned ch){
 if(out->used>=out->capacity-1){out->error=34;return;}
 if(out->wide)((WCHAR*)out->dest)[out->used]=(WCHAR)ch;
 else ((char*)out->dest)[out->used]=(char)ch;
 ++out->used;
}
static void calendar_text36(calendar_out36 *out,const char *s,unsigned max){
 while(*s&&max--&&!out->error)calendar_put36(out,(unsigned char)*s++);
}
static void calendar_number36(calendar_out36 *out,unsigned n,unsigned width,char pad){
 char digits[12];unsigned used=0;
 do{digits[used++]=(char)('0'+n%10);n/=10;}while(n);
 while(used<width){calendar_put36(out,pad);--width;}
 while(used)calendar_put36(out,digits[--used]);
}
static void *calendar_list36(const char *const *items,unsigned n,unsigned wide){
 size_t count=1;
 for(unsigned i=0;i<n;++i)count+=5+strlen(items[i]);
 void *p=alloc8(count*(wide?sizeof(WCHAR):1));
 if(!p){*f__errno()=12;return 0;}
 calendar_out36 out={p,count,0,wide,0};
 for(unsigned i=0;i<n;++i){
  calendar_put36(&out,':');calendar_text36(&out,items[i],3);
  calendar_put36(&out,':');calendar_text36(&out,items[i],UINT32_MAX);
 }
 if(wide)((WCHAR*)p)[out.used]=0;else ((char*)p)[out.used]=0;
 return p;
}
static void *MS crt_days36(void){return calendar_list36(calendar_c36.days,7,0);}
static void *MS crt_months36(void){return calendar_list36(calendar_c36.months,12,0);}
static void *MS crt_wdays36(void){return calendar_list36(calendar_c36.days,7,1);}
static void *MS crt_wmonths36(void){return calendar_list36(calendar_c36.months,12,1);}
static void *MS crt_tnames36(void){
 calendar_names36 *p=alloc8(sizeof(*p));
 if(!p){*f__errno()=12;return 0;}
 *p=calendar_c36;return p;
}
static unsigned calendar_unit36(const void *p,unsigned wide,size_t i){
 return wide?((const WCHAR*)p)[i]:((const uint8_t*)p)[i];
}
static int calendar_iso_weeks36(int year,int jan){
 int leap=year%4==0&&(year%100!=0||year%400==0);
 return jan==4||(jan==3&&leap)?53:52;
}
static void calendar_format36(calendar_out36 *o,const void *format,unsigned wide,
                              const calendar_tm36 *t,const calendar_names36 *names){
 for(size_t i=0;!o->error;){
  unsigned c=calendar_unit36(format,wide,i++);
  if(!c)break;
  if(c!='%'){calendar_put36(o,c);continue;}
  c=calendar_unit36(format,wide,i++);
  unsigned alt=c=='#';
  if(alt)c=calendar_unit36(format,wide,i++);
  if(c=='%'){calendar_put36(o,c);continue;}
  if(c=='n'||c=='t'){calendar_put36(o,c=='n'?'\n':'\t');continue;}
  if(!t){o->error=22;break;}
  int value=0,width=2;
  const char *sub=0,*text=0;
  char pad='0';
  if((unsigned)(t->year+1900u)>9999){o->error=22;break;}
  int y=t->year+1900;
  switch(c){
   case 'a':case 'A':
    if((unsigned)t->weekday>6){o->error=22;break;}
    text=names->days[t->weekday];break;
   case 'b':case 'B':case 'h':case 'm':
    if((unsigned)t->month>11){o->error=22;break;}
    if(c=='m')value=t->month+1;else text=names->months[t->month];break;
   case 'd':case 'e':
    if(t->day<1||t->day>31){o->error=22;break;}
    value=t->day;if(c=='e')pad=' ';break;
   case 'H':case 'I':case 'p':
    if((unsigned)t->hour>23){o->error=22;break;}
    if(c=='p')text=names->half[t->hour>=12];
    else value=c=='I'?(t->hour+11)%12+1:t->hour;
    break;
   case 'M':value=t->minute;if((unsigned)value>59)o->error=22;break;
   case 'S':value=t->second;if((unsigned)value>60)o->error=22;break;
   case 'j':
    if((unsigned)t->yearday>365){o->error=22;break;}
    width=3;value=t->yearday+1;break;
   case 'Y':width=4;value=y;break;
   case 'y':value=y%100;break;
   case 'C':value=y/100;break;
   case 'u':case 'w':case 'W':case 'U':case 'V':case 'G':case 'g':{
    if((unsigned)t->weekday>6){o->error=22;break;}
    int weekday=t->weekday?t->weekday:7;
    if(c=='u'||c=='w'){value=c=='u'?weekday:t->weekday;width=1;break;}
    if((unsigned)t->yearday>365){o->error=22;break;}
    if(c=='W'||c=='U'){value=(t->yearday+7-(c=='W'?weekday-1:t->weekday))/7;break;}
    int jan=(weekday-1+371-t->yearday)%7+1;
    int week=(t->yearday+11-weekday)/7;
    if(!week){
     --y;
     int days=365+(y%4==0&&(y%100!=0||y%400==0));
     week=calendar_iso_weeks36(y,(jan-1+371-days)%7+1);
    }else if(week>calendar_iso_weeks36(y,jan)){++y;week=1;}
    if((unsigned)y>9999){o->error=22;break;}
    value=c=='V'?week:c=='g'?y%100:y;if(c=='G')width=4;
    break;
   }
   /* An explicit locale snapshot uses its short date and time patterns. */
   case 'c':sub=alt?"%A, %B %d, %Y %T":names==&calendar_c36?"%a %b %e %T %Y":"%x %T";break;
   case 'x':sub=alt?"%A, %B %d, %Y":"%m/%d/%y";break;
   case 'X':case 'T':sub="%H:%M:%S";break;
   case 'D':sub="%m/%d/%y";break;
   case 'R':sub="%H:%M";break;
   case 'r':sub=names==&calendar_c36?"%I:%M:%S %p":"%T";break;
   case 'Z':case 'z':{
    zone36 zone=zone_read36();
    if(c=='Z')calendar_text36(o,zone.names[t->dst!=0],3);
    else{
     int east=(t->dst?3600:0)-zone.west;
     calendar_put36(o,east<0?'-':'+');
     unsigned minutes=(unsigned)(east<0?-east:east)/60;
     calendar_number36(o,minutes/60,2,'0');
     calendar_number36(o,minutes%60,2,'0');
    }
    continue;
   }
   case 'F':sub="%Y-%m-%d";break;
   default:o->error=22;break;
  }
  if(o->error)break;
  if(sub)calendar_format36(o,sub,0,t,names);
  else if(text)calendar_text36(o,text,c=='a'||c=='b'||c=='h'?3:UINT32_MAX);
  else calendar_number36(o,(unsigned)value,alt?0:(unsigned)width,pad);
 }
}
static size_t calendar_write36(void *dest,size_t cap,const void *fmt,const calendar_tm36 *t,
                               const calendar_names36 *names,unsigned wide){
 if(!dest||!cap){*f__errno()=22;return 0;}
 calendar_out36 o={dest,cap,0,wide,0};
 if(!fmt)o.error=22;
 else calendar_format36(&o,fmt,wide,t,names?names:&calendar_c36);
 if(o.error){*f__errno()=o.error;o.used=0;}
 if(wide)((WCHAR*)dest)[o.used]=0;else ((char*)dest)[o.used]=0;
 return o.used;
}
static size_t MS crt_strftime36(char *dest,size_t cap,const char *fmt,const calendar_tm36 *t,const calendar_names36 *names){
 return calendar_write36(dest,cap,fmt,t,names,0);
}
static size_t MS crt_wcsftime36(WCHAR *dest,size_t cap,const WCHAR *fmt,const calendar_tm36 *t,const calendar_names36 *names){
 return calendar_write36(dest,cap,fmt,t,names,1);
}

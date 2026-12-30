static unsigned month_days36(int year,int month){
 static const unsigned days[]={31,28,31,30,31,30,31,31,30,31,30,31};
 return days[month]+(month==1&&year%4==0&&(year%100!=0||year%400==0));
}
static void clock_break36(calendar_tm36 *t,int64_t n){
 int d=(int)(n/86400),year=1970,month=0;
 int part=(int)(n%86400);
 if(part<0){part+=86400;--d;}
 *t=(calendar_tm36){.second=part%60,.minute=part/60%60,.hour=part/3600,.weekday=(4+d)%7};
 if(d<0){--year;d+=365;}
 while(d>=337+(int)month_days36(year,1)){d-=337+(int)month_days36(year,1);++year;}
 t->year=year-1900;t->yearday=d;
 while(d>=(int)month_days36(year,month)){d-=(int)month_days36(year,month);++month;}
 t->month=month;t->day=d+1;
}
static int clock_dst36(const calendar_tm36 *t,zone36 z){
 if(!z.names[1][0])return 0;
 int modern=t->year>=107,begin=modern?2:3,end=modern?10:9;
 if(t->month<begin||t->month>end)return 0;
 if(t->month!=begin&&t->month!=end)return 1;
 int sunday=t->day-t->weekday;
 int threshold=t->month==begin?(modern?8:1):(modern?1:25);
 if(sunday<threshold)return t->month==end;
 int after=t->weekday!=0||t->hour>=(t->month==begin?2:1)||sunday>=threshold+7;
 return t->month==begin?after:!after;
}
static int clock_error36(calendar_tm36 *t){
 if(t)memset(t,0xff,sizeof(*t));
 *f__errno()=22;return 22;
}
static int MS clock_gmt36(calendar_tm36 *t,const int64_t *seconds){
 if(!t||!seconds||*seconds< -43200||*seconds>INT64_C(32536850399))return clock_error36(t);
 clock_break36(t,*seconds);
 /* CRT computes weekday by division toward zero for the partial day before epoch. */
 if(*seconds<0)t->weekday=(int)(4+*seconds/86400);
 return 0;
}
static int clock_in_zone36(calendar_tm36 *t,int64_t n,zone36 z){
 if(!t||n<0||n>INT64_C(32536799999))return clock_error36(t);
 n-=z.west;
 clock_break36(t,n);
 if(clock_dst36(t,z)){clock_break36(t,n+3600);t->dst=1;}
 return 0;
}
static int MS clock_local36(calendar_tm36 *t,const int64_t *seconds){
 return clock_in_zone36(t,seconds?*seconds:-1,zone_read36());
}
static calendar_tm36 clock_buffers36[256];
static calendar_tm36 *MS clock_utcptr36(const int64_t *seconds){
 calendar_tm36 *t=&clock_buffers36[tid142()&255];
 return clock_gmt36(t,seconds)?0:t;
}
static calendar_tm36 *MS clock_localptr36(const int64_t *seconds){
 calendar_tm36 *t=&clock_buffers36[tid142()&255];
 return clock_local36(t,seconds)?0:t;
}
typedef struct {int64_t time;uint16_t millis;int16_t timezone,dst;} clock_timeb36;
static void MS clock_ftime36(clock_timeb36 *out){
 if(!out){*f__errno()=22;return;}
 uint64_t ticks=sys8(W8_SYS_TIME,1,0,0,0,0);
 if(ticks<UINT64_C(116444736000000000)){*f__errno()=22;return;}
 ticks-=UINT64_C(116444736000000000);
 zone36 z=zone_read36();
 calendar_tm36 local;
 if(clock_in_zone36(&local,ticks/10000000,z))return;
 out->time=ticks/10000000;out->millis=ticks/10000%1000;
 out->timezone=(int16_t)(z.west/60);out->dst=(int16_t)local.dst;
}
static size_t MS clock_wformat36(WCHAR *dest,size_t cap,const WCHAR *fmt,const calendar_tm36 *t){
 return crt_wcsftime36(dest,cap,fmt,t,0);
}
static int64_t MS clock_make36(calendar_tm36 *t){
 if(!t||t->year<69||t->year>1101){*f__errno()=22;return -1;}
 int64_t y=1900+(int64_t)t->year+t->month/12;
 int m=t->month%12;
 if(m<0){--y;m+=12;}
 if(y<1969||y>3001){*f__errno()=22;return -1;}
 int64_t days=(int64_t)t->day-1;
 if(y==1969)days-=365;
 for(int i=1970;i<y;++i)days+=337+month_days36(i,1);
 for(int i=0;i<m;++i)days+=month_days36((int)y,i);
 int64_t n=((days*24+t->hour)*60+t->minute)*60+t->second;
 zone36 z=zone_read36();
 n+=z.west;
 if(t->dst>0)n-=3600;
 else if(t->dst<0&&n>=0&&n<=INT64_C(32536799999)){
  calendar_tm36 normalized;
  if(!clock_in_zone36(&normalized,n,z)&&normalized.dst)n-=3600;
 }
 if(n<0||n>INT64_C(32536799999)){*f__errno()=22;return -1;}
 return clock_in_zone36(t,n,z)?-1:n;
}
static size_t MS clock_format36(char *dest,size_t cap,const char *format,const calendar_tm36 *t){
 return crt_strftime36(dest,cap,format,t,0);
}
typedef struct {
 uint32_t dev;uint16_t ino,mode;int16_t links,uid,gid,pad;
 uint32_t rdev;int32_t size;int64_t access,modified,created;
} stat_record36;
_Static_assert(sizeof(stat_record36)==48,"_stat64i32 layout");
static int64_t stat_seconds36(uint64_t ticks){
 return ticks?(int64_t)(ticks/10000000)-INT64_C(11644473600):0;
}
typedef struct {
 uint32_t dev;uint16_t ino,mode;int16_t links,uid,gid,pad;
 uint32_t rdev;int64_t size,access,modified,created;
} stat_record64_36;
_Static_assert(sizeof(stat_record64_36)==56,"_stat64 layout");
static int MS crt_wstat64_36(const WCHAR *name,stat_record64_36 *out){
 if(!name||!out){*f__errno()=22;return -1;}
 w8_file_info info={0};
 if(!file_path_api143(15,name,&info,0)){*f__errno()=crt_file_error1413(f_GetLastError());return -1;}
 unsigned drive=2,letter=name[0]|32;
 if(letter>='a'&&letter<='z'&&name[1]==':')drive=letter-'a';
 int dir=(info.attributes&16)!=0,exec=dir;
 const WCHAR *dot=0;
 for(const WCHAR *p=name;*p;++p){
  if(*p=='.')dot=p;
  if(*p=='/'||*p=='\\')dot=0;
 }
 if(dot&&dot[1]&&dot[2]&&dot[3]&&!dot[4]){
  unsigned ext=((unsigned)dot[1]<<16)|((unsigned)dot[2]<<8)|dot[3]|0x202020;
  exec|=ext==0x657865||ext==0x626174||ext==0x636d64||ext==0x636f6d;
 }
 *out=(stat_record64_36){.dev=drive,.rdev=drive,.links=1,.size=dir?0:(int64_t)info.size,
  .mode=(dir?0040000:0100000)|0444|((info.attributes&1)?0:0222)|(exec?0111:0),
  .access=stat_seconds36(info.time[1]),.modified=stat_seconds36(info.time[2]),.created=stat_seconds36(info.time[0])};
 return 0;
}
static int MS crt_wstat36(const WCHAR *name,stat_record36 *out){
 if(!out){*f__errno()=22;return -1;}
 stat_record64_36 v;
 if(crt_wstat64_36(name,&v))return -1;
 *out=(stat_record36){.dev=v.dev,.mode=v.mode,.links=v.links,.rdev=v.rdev,.size=(int32_t)v.size,
  .access=v.access,.modified=v.modified,.created=v.created};
 return 0;
}
static const unsigned char *MS mb_next36(const unsigned char *p){
 if(!p){*f__errno()=22;return 0;}
 return p+1+!!f__ismbblead(*p);
}
static const unsigned char *MS mb_back36(const unsigned char *start,const unsigned char *p){
 if(!start||!p){*f__errno()=22;return 0;}
 if(start>=p)return 0;
 const unsigned char *prev=start;
 while(start<p){prev=start;start=mb_next36(start);}
 return prev;
}
static const char *MS crt_error_text36(int error){
 static const char *const msg[]={
  "No error","Operation not permitted","No such file or directory","No such process",
  "Interrupted function call","Input/output error","No such device or address","Arg list too long",
  "Exec format error","Bad file descriptor","No child processes","Resource temporarily unavailable",
  "Not enough space","Permission denied","Bad address",0,"Resource device","File exists","Improper link",
  "No such device","Not a directory","Is a directory","Invalid argument","Too many open files in system",
  "Too many open files","Inappropriate I/O control operation",0,"File too large","No space left on device",
  "Invalid seek","Read-only file system","Too many links","Broken pipe","Domain error","Result too large",
  0,"Resource deadlock avoided",0,"Filename too long","No locks available","Function not implemented",
  "Directory not empty","Illegal byte sequence",
  [100]="address in use","address not available","address family not supported",
  "connection already in progress","bad message","operation canceled","connection aborted",
  "connection refused","connection reset","destination address required","host unreachable",
  "identifier removed","operation in progress","already connected","too many symbolic link levels",
  "message size","network down","network reset","network unreachable","no buffer space",
  "no message available","no link","no message","no protocol option","no stream resources",
  "not a stream","not connected","state not recoverable","not a socket","not supported",
  "operation not supported",0,"value too large","owner dead","protocol error","protocol not supported",
  "wrong protocol type","stream timeout","timed out","text file busy","operation would block"
 };
 return (unsigned)error<sizeof(msg)/sizeof(msg[0])&&msg[error]?msg[error]:"Unknown error";
}

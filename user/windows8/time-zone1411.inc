/* The native Windows compatibility clock uses UTC. */
typedef struct {
 int32_t bias;
 WCHAR standard_name[32];
 uint16_t standard_date[8];
 int32_t standard_bias;
 WCHAR daylight_name[32];
 uint16_t daylight_date[8];
 int32_t daylight_bias;
} time_zone1411;

static int MS f_SystemTimeToFileTime(const uint16_t *time,uint64_t *out){
 if(!time||!out||sys8(W8_SYS_ACCESS,(uintptr_t)time,16,1,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)){
  last8(998);return 0;
 }
 static const unsigned months[]={31,28,31,30,31,30,31,31,30,31,30,31};
 unsigned year=time[0],month=time[1],day=time[3],hour=time[4],minute=time[5],
          second=time[6],millisecond=time[7];
 if(year<1601||year>9999||month<1||month>12||!day||
    day>months[month-1]+(month==2&&leap8(year))||hour>23||minute>59||
    second>59||millisecond>999){
  last8(87);return 0;
 }
 uint64_t days=day-1;
 for(unsigned y=1601;y<year;++y)days+=365+(unsigned)leap8(y);
 for(unsigned m=1;m<month;++m)days+=months[m-1]+(m==2&&leap8(year));
 *out=(days*86400+hour*3600+minute*60+second)*UINT64_C(10000000)+millisecond*10000u;
 return 1;
}
static void MS f_GetLocalTime(uint16_t *out){f_GetSystemTime(out);}
static void MS f_GetSystemTimePreciseAsFileTime(uint64_t *out){f_GetSystemTimeAsFileTime(out);}
static unsigned MS f_GetTimeZoneInformation(time_zone1411 *out){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)){
  last8(998);return UINT32_MAX;
 }
 memset(out,0,sizeof(*out));
 memcpy(out->standard_name,u"UTC",sizeof(u"UTC"));
 return 0;
}
static int convert_time_zone1411(const time_zone1411 *zone,const uint16_t *input,
                                 uint16_t *out,unsigned to_utc){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,16,2,0,0)||
    (zone&&sys8(W8_SYS_ACCESS,(uintptr_t)zone,sizeof(*zone),1,0,0))){
  last8(998);return 0;
 }
 uint64_t time;
 if(!f_SystemTimeToFileTime(input,&time))return 0;
 if(zone&&(zone->standard_date[1]||zone->daylight_date[1])){
  last8(50);return 0;
 }
 int64_t offset=zone?(int64_t)zone->bias*600000000:0;
 int64_t adjusted=(int64_t)time+(to_utc?offset:-offset);
 if(adjusted<0){last8(87);return 0;}
 uint64_t result=(uint64_t)adjusted;
 return f_FileTimeToSystemTime(&result,out);
}
static int MS f_SystemTimeToTzSpecificLocalTime(const time_zone1411 *zone,
                                               const uint16_t *utc,uint16_t *local){
 return convert_time_zone1411(zone,utc,local,0);
}
static int MS f_TzSpecificLocalTimeToSystemTime(const time_zone1411 *zone,
                                               const uint16_t *local,uint16_t *utc){
 return convert_time_zone1411(zone,local,utc,1);
}

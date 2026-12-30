// Explicitly supported nation records in the English locale profile.
// GEOID values: Microsoft Table of Geographical Locations. No inferred
// physical location or network service. Settings follow the active HKCU.
typedef struct {
 int id;
 const WCHAR *number,*alpha2,*alpha3,*english,*numeric,*dial,*currency;
} nation36;
static const nation36 nations36[]={
 {21,u"21",u"BE",u"BEL",u"Belgium",u"056",u"32",u"EUR"},
 {39,u"39",u"CA",u"CAN",u"Canada",u"124",u"1",u"CAD"},
 {84,u"84",u"FR",u"FRA",u"France",u"250",u"33",u"EUR"},
 {94,u"94",u"DE",u"DEU",u"Germany",u"276",u"49",u"EUR"},
 {122,u"122",u"JP",u"JPN",u"Japan",u"392",u"81",u"JPY"},
 {176,u"176",u"NL",u"NLD",u"Netherlands",u"528",u"31",u"EUR"},
 {235,u"235",u"TR",u"TUR",u"T\u00fcrkiye",u"792",u"90",u"TRY"},
 {242,u"242",u"GB",u"GBR",u"United Kingdom",u"826",u"44",u"GBP"},
 {244,u"244",u"US",u"USA",u"United States",u"840",u"1",u"USD"}
};
static const nation36 *nation_by_id36(int id){
 for(unsigned i=0;i<sizeof(nations36)/sizeof(*nations36);i++)
  if(nations36[i].id==id)return nations36+i;
 return 0;
}
static int MS f_GetUserGeoID(unsigned kind){
 if(kind!=16){if(kind!=14)last8(87);return -1;}
 unsigned saved=f_GetLastError(),bytes=24,type=0;
 WCHAR text[12]={0};
 int status=f_RegGetValueW(0x80000001u,u"Control Panel\\International\\Geo",u"Nation",
                            2,&type,text,&bytes);
 last8(saved);
 if(status||type!=1||bytes<4||bytes>sizeof(text)||(bytes&1)||text[bytes/2-1])return -1;
 unsigned id=0;
 for(unsigned i=0;i+1<bytes/2;i++){
  if(text[i]<'0'||text[i]>'9'||id>(INT32_MAX-(text[i]-'0'))/10u)return -1;
  id=id*10+text[i]-'0';
 }
 return nation_by_id36((int)id)?(int)id:-1;
}
static int MS f_GetGeoInfoW(int id,unsigned field,WCHAR *out,int capacity,unsigned short language){
 const nation36 *n=nation_by_id36(id);
 if(!n){last8(87);return 0;}
 const WCHAR *value;
 switch(field){
  case 1:case 18:value=n->number;break;
  case 4:case 17:value=n->alpha2;break;
  case 5:value=n->alpha3;break;
  case 8:
   if(language&&language!=0x409){last8(50);return 0;}
   value=n->english;break;
  case 12:value=n->numeric;break;
  case 14:value=n->dial;break;
  case 15:value=n->currency;break;
  default:last8(field&&field<=18?50:1004);return 0;
 }
 return locale_copy1411(value,wlen8(value)+1,out,capacity);
}

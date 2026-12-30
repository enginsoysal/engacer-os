/* C locale for the AMD64 CRT. Do not select system or named locales until
 * their classification, numeric and monetary conventions can be provided. */
typedef struct {
 const char *decimal,*thousands,*grouping,*iso,*currency,*mon_decimal,
            *mon_thousands,*mon_grouping,*positive,*negative;
 char rules[8];
 const WCHAR *wdecimal,*wthousands,*wiso,*wcurrency,*wmon_decimal,
             *wmon_thousands,*wpositive,*wnegative;
} crt_conventions36;
_Static_assert(sizeof(crt_conventions36)==152,"AMD64 lconv");
typedef struct {
 char name[2];
 WCHAR wname[2];
 unsigned cp,collation,multibyte;
 const WCHAR *names[6];
 uint16_t classes[257]; /* [0] is the EOF slot */
 crt_conventions36 conventions;
} crt_locale36;
static lock142 crt_locale_lock36;
static crt_locale36 crt_c_locale36;
/* Only the C locale is currently supported. Give a thread that opts out
 * of shared locale updates a private copy, including classification and
 * lconv storage. A reused thread slot must never inherit the old mode. */
typedef struct {uint32_t owner;int local;crt_locale36 data;} crt_local_state36;
static crt_local_state36 crt_thread_locale36[256];
static crt_local_state36 *crt_locale_slot36(void){
 uint32_t id=tid142();
 crt_local_state36 *slot=crt_thread_locale36+(id&255);
 if(slot->owner!=id){slot->owner=id;slot->local=0;}
 return slot;
}
static const WCHAR crt_point36[]={'.',0},crt_empty36[]={0};
static void MS crt_locales_enter36(void){lock_enter142(&crt_locale_lock36);}
static void MS crt_locales_leave36(void){lock_leave142(&crt_locale_lock36);}
static crt_locale36 *crt_locale_data36(void){
 crt_locales_enter36();
 crt_locale36 *v=&crt_c_locale36;
 if(!v->name[0]){
  v->name[0]='C';v->wname[0]='C';v->multibyte=1;
  for(unsigned i=0;i<128;i++){
   unsigned mask=f_isupper(i)|f_islower(i)|crt_space36(i)|crt_digit1413(i);
   if(f_isxdigit(i))mask|=0x80;
   if(i<32||i==127)mask|=0x20;
   else if(i==' ')mask|=0x40;
   else if(!mask)mask=0x10;
   v->classes[i+1]=(uint16_t)mask;
  }
  v->conventions=(crt_conventions36){
   ".","","","","","","","","","",{127,127,127,127,127,127,127,127},
   crt_point36,crt_empty36,crt_empty36,crt_empty36,crt_empty36,
   crt_empty36,crt_empty36,crt_empty36};
 }
 crt_local_state36 *state=crt_locale_slot36();
 if(state->local)v=&state->data;
 crt_locales_leave36();
 return v;
}
static int MS crt_config_thread36(int mode){
 if(mode<0||mode>2){*f__errno()=22;return -1;}
 crt_locale36 *current=crt_locale_data36();
 crt_locales_enter36();
 crt_local_state36 *slot=crt_locale_slot36();
 int previous=slot->local?1:2;
 if(mode==1&&!slot->local){slot->data=*current;slot->local=1;}
 if(mode==2)slot->local=0;
 crt_locales_leave36();
 return previous;
}
static const char *MS crt_setlocale36(int category,const char *name){
 if((unsigned)category>5){*f__errno()=22;return 0;}
 crt_locale36 *v=crt_locale_data36();
 if(name&&!equal8(name,v->name))return 0;
 return v->name;
}
static const WCHAR *MS crt_wsetlocale36(int category,const WCHAR *name){
 if((unsigned)category>5){*f__errno()=22;return 0;}
 crt_locale36 *v=crt_locale_data36();
 if(name&&(name[0]!=v->wname[0]||name[1]))return 0;
 return v->wname;
}
static const crt_conventions36 *MS crt_localeconv36(void){return &crt_locale_data36()->conventions;}
static const uint16_t *MS crt_pctype36(void){return crt_locale_data36()->classes+1;}
static const WCHAR **MS crt_lc_names36(void){return crt_locale_data36()->names;}
static unsigned MS crt_lc_cp36(void){return crt_locale_data36()->cp;}
static unsigned MS crt_collate_cp36(void){return crt_locale_data36()->collation;}
static int MS crt_mb_max36(void){return (int)crt_locale_data36()->multibyte;}

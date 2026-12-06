/* Legacy MSVCRT classification, allocation callback and fatal error paths. */
static unsigned crt_mbcp1413;
typedef int (MS *crt_new_handler1413)(size_t);
static crt_new_handler1413 crt_new1413;

static int MS f__getmbcp(void)
{
 return (int)__atomic_load_n(&crt_mbcp1413,__ATOMIC_ACQUIRE);
}

static int MS f__setmbcp(int codepage)
{
 switch(codepage){
 case -4:case -3:case -2:case 0:case 437:case 1252:codepage=0;break;
 case 932:case 936:case 949:case 950:case 1361:break;
 default:*f__errno()=22;return -1;
 }
 __atomic_store_n(&crt_mbcp1413,(unsigned)codepage,__ATOMIC_RELEASE);
 return 0;
}

static int MS f__ismbblead(unsigned value)
{
 unsigned byte=(uint8_t)value;
 switch(f__getmbcp()){
 case 932:return (byte>=129&&byte<=159)||(byte>=224&&byte<=252);
 case 936:case 949:case 950:return byte>=129&&byte<=254;
 case 1361:return (byte>=129&&byte<=211)||(byte>=216&&byte<=222)||
                  (byte>=224&&byte<=249);
 default:return 0;
 }
}

static int MS f_iswdigit(uint16_t value)
{
 /* The legacy MSVCRT digit classification profile includes three superscripts.
  * This table records the observed 16-bit character classes, not current NLS. */
 static const uint16_t ranges[]={
  0x0030,0x0660,0x06f0,0x07c0,0x0966,0x09e6,0x0a66,0x0ae6,
  0x0b66,0x0be6,0x0c66,0x0ce6,0x0d66,0x0e50,0x0ed0,0x0f20,
  0x1040,0x1090,0x17e0,0x1810,0x1946,0x19d0,0x1b50,0x1bb0,
  0x1c40,0x1c50,0xa620,0xa8d0,0xa900,0xaa50,0xff10
 };
 if(value==0x00b2||value==0x00b3||value==0x00b9)return 4;
 for(unsigned i=0;i<sizeof(ranges)/sizeof(*ranges);++i)
  if((unsigned)value-ranges[i]<10)return 4;
 return 0;
}

static crt_new_handler1413 MS f__set_new_handler(crt_new_handler1413 handler)
{
 return __atomic_exchange_n(&crt_new1413,handler,__ATOMIC_ACQ_REL);
}

static crt_new_handler1413 MS f__query_new_handler(void)
{
 return __atomic_load_n(&crt_new1413,__ATOMIC_ACQUIRE);
}

static int MS f__callnewh(size_t bytes)
{
 crt_new_handler1413 handler=f__query_new_handler();
 return handler&&handler(bytes)!=0;
}

static NORETURN void MS f__amsg_exit(unsigned error)
{
 static const char *const details[]={
  [2]="floating point support not loaded",
  [8]="not enough space for arguments",
  [9]="not enough space for environment",
  [16]="not enough space for thread data",
  [17]="unexpected multithread lock error",
  [18]="unexpected heap error",
  [19]="unable to open console device",
  [24]="not enough space for the exit table",
  [25]="pure virtual function call",
  [26]="not enough space for stdio initialization",
  [27]="not enough space for lowio initialization",
  [28]="unable to initialize heap",
  [30]="CRT not initialized",
  [31]="CRT initialized more than once",
  [32]="not enough space for locale information",
  [33]="managed code called from native initialization",
  [34]="incorrect CRT loading"
 };
 const char *detail=error<sizeof(details)/sizeof(*details)?details[error]:0;
 char message[128]="\r\nruntime error";
 if(detail){
  char code[]={' ','R','6','0',(char)('0'+error/10),(char)('0'+error%10),0};
  append8(message,code,sizeof(message));
  append8(message,"\r\n- ",sizeof(message));
  append8(message,detail,sizeof(message));
 }
 append8(message,"\r\n",sizeof(message));
 unsigned written;
 if(!f_WriteFile(f_GetStdHandle(-12),message,len8(message),&written,0))print8(message);
 exit8(255);
}

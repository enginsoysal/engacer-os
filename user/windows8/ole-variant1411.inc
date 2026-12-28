/* Integer and Boolean coercions for Win64 Automation VARIANT values. */
typedef struct {uint16_t type,reserved[3];uint64_t value,extra;} variant1411;
_Static_assert(sizeof(variant1411)==24,"Win64 VARIANT ABI");
static void MS f_VariantInit(variant1411 *value){if(value)memset(value,0,sizeof(*value));}

static int variant_integer_width1411(unsigned type){
 switch(type){
 case 16:return -8;
 case 17:return 8;
 case 2:return -16;
 case 18:return 16;
 case 3:case 22:return -32;
 case 19:case 23:return 32;
 case 20:return -64;
 case 21:return 64;
 default:return 0;
 }
}
static int MS f_VariantChangeTypeEx(variant1411 *out,const variant1411 *in,
                                    unsigned locale,uint16_t flags,uint16_t type){
 (void)locale;
 (void)flags;
 if(!out||!in||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),3,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)in,sizeof(*in),1,0,0))return (int)0x80070057u;
 variant1411 source=*in,result={.type=type};
 int width=variant_integer_width1411(source.type),target=variant_integer_width1411(type);
 const int mismatch=(int)0x80020005u,overflow=(int)0x8002000au;
 if(type==8&&source.type==8){
  if(out==in)return 0;
  void *text=(void *)(uintptr_t)source.value;
  if(text){
   void *copy=f_SysAllocStringByteLen(text,f_SysStringByteLen(text));
   if(!copy)return (int)0x8007000eu;
   result.value=(uintptr_t)copy;
  }
 }else if(type!=0&&type!=1){
  if((!width&&source.type!=0&&source.type!=11)||(!target&&type!=11))return mismatch;
  __int128 value=0;
  if(source.type==11)value=(uint16_t)source.value?-1:0;
  else if(width){
   unsigned bits=width<0?(unsigned)-width:(unsigned)width;
   uint64_t mask=UINT64_MAX>>(64-bits),masked=source.value&mask;
   value=masked;
   if(width<0&&(masked>>(bits-1)))value-=(__int128)mask+1;
  }
  if(type==11)result.value=value?UINT16_MAX:0;
  else{
   unsigned bits=target<0?(unsigned)-target:(unsigned)target;
   uint64_t sign_bit=UINT64_C(1)<<(bits-1);
   __int128 minimum=target<0?-(__int128)sign_bit:0;
   __int128 limit=target<0?(__int128)sign_bit:(__int128)(UINT64_MAX>>(64-bits))+1;
   if(target>0&&source.type==11&&value<0)value=limit-1;
   if(value<minimum||value>=limit)return overflow;
   result.value=(uint64_t)value&(UINT64_MAX>>(64-bits));
  }
 }
 if(out->type!=0&&out->type!=1&&out->type!=8&&out->type!=11&&
    !variant_integer_width1411(out->type)){
  if(result.type==8)f_SysFreeString((void *)(uintptr_t)result.value);
  return (int)0x80004001u;
 }
 int status=f_VariantClear(out);
 if(status<0){if(result.type==8)f_SysFreeString((void *)(uintptr_t)result.value);return status;}
 *out=result;
 return 0;
}
static int MS f_VariantChangeType(variant1411 *out,const variant1411 *in,
                                  uint16_t flags,uint16_t type){
 return f_VariantChangeTypeEx(out,in,0,flags,type);
}

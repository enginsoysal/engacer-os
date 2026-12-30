/* C locale double rounding, scaling and base-10 logarithm. */
static double FP36 crt_dir36(double x,unsigned up){
 uint64_t raw=crt_bits36(x),abs=raw&INT64_MAX;
 int exp=(int)(abs>>52)-1023;
 if(exp>=52)return exp==1024&&abs>UINT64_C(0x7ff0000000000000)?
  crt_double36(raw|(UINT64_C(1)<<51)):x;
 if(!abs)return x;
 unsigned increment=up!=(unsigned)(raw>>63);
 uint64_t sign=raw&~(uint64_t)INT64_MAX;
 if(exp<0)return crt_double36(sign|(increment?UINT64_C(0x3ff0000000000000):0));
 uint64_t unit=UINT64_C(1)<<(52-exp),mask=unit-1;
 if(!(raw&mask))return x;
 return crt_double36((raw&~mask)+(increment?unit:0));
}
static double MS FP36 crt_floor36(double x){return crt_dir36(x,0);}
static double MS FP36 crt_ceil36(double x){return crt_dir36(x,1);}
static double FP36 crt_math_issue36(int kind,const char *name,double x,double y,double result,int replaceable){
 math_error36 issue={kind,name,x,y,result};
 uint64_t handler=matherr8;
 int handled=handler&&((int(__attribute__((ms_abi)) *)(math_error36*))handler)(&issue);
 if(!handled&&kind!=4)*f__errno()=kind==1?33:34;
 /* UCRT log10 allows the callback to suppress errno but preserves
  * the domain or pole result. ldexp uses the callback replacement. */
 return replaceable?issue.result:result;
}
static double MS FP36 crt_ldexp36(double x,int n){
 uint64_t raw=crt_bits36(x),abs=raw&INT64_MAX;
 const uint64_t inf=UINT64_C(0x7ff0000000000000);
 if(!abs||abs==inf)return x;
 if(abs>inf){
  if(abs&(UINT64_C(1)<<51))return x;
  return crt_math_issue36(1,"ldexp",x,n,crt_double36(raw|(UINT64_C(1)<<51)),1);
 }
 int e;
 double fraction=crt_frexp36(x,&e);
 int64_t raised=(int64_t)e+n+1022;
 uint64_t sign=raw&~(uint64_t)INT64_MAX;
 if(raised>=2047)return crt_math_issue36(3,"ldexp",x,n,crt_double36(sign|inf),1);
 uint64_t mantissa=crt_bits36(fraction)&UINT64_C(0xfffffffffffff);
 if(raised>0)return crt_double36(sign|((uint64_t)raised<<52)|mantissa);
 mantissa|=UINT64_C(1)<<52;
 uint64_t sub=0;
 if(raised>=-52){
  unsigned shift=(unsigned)(1-raised);
  uint64_t half=UINT64_C(1)<<(shift-1),tail=mantissa&((half<<1)-1);
  sub=mantissa>>shift;
  if(tail>half||(tail==half&&(sub&1)))++sub;
 }
 return crt_math_issue36(4,"ldexp",x,n,crt_double36(sign|sub),1);
}
static double MS FP36 crt_log1036(double x){
 uint64_t raw=crt_bits36(x),abs=raw&INT64_MAX;
 const uint64_t inf=UINT64_C(0x7ff0000000000000);
 if(abs>inf)return crt_double36(raw|(UINT64_C(1)<<51));
 if(!abs)return crt_math_issue36(2,"log10",x,0,crt_double36(UINT64_C(0xfff0000000000000)),0);
 if(raw>>63)return crt_math_issue36(1,"log10",x,0,crt_double36(UINT64_C(0xfff8000000000000)),0);
 if(abs==inf)return x;
 double out;
 __asm__ volatile("fldlg2; fldl %1; fyl2x; fstpl %0":"=m"(out):"m"(x):"memory");
 return out;
}

static float MS FP36 crt_ceilf36(float f){
 uint32_t bits=crt_fbits36(f);
 if(!(bits&0x7f800000u)&&(bits&0x7fffffu))return bits>>31?-0.0f:1.0f;
 return (float)crt_ceil36((double)f);
}
/* Windows UCRT ignores the optional payload. */
static double MS FP36 crt_nan36(const char *tag){(void)tag;return __builtin_nan("");}
static float MS FP36 crt_nanf36(const char *tag){(void)tag;return __builtin_nanf("");}

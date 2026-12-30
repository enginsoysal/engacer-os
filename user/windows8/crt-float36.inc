/* IEEE-754 fields, independent of the current rounding and denormal modes. */
#define FP36 __attribute__((target("sse2")))
static uint64_t FP36 crt_bits36(double d){uint64_t u;memcpy(&u,&d,8);return u;}
static double FP36 crt_double36(uint64_t u){double d;memcpy(&d,&u,8);return d;}
static uint32_t FP36 crt_fbits36(float f){uint32_t u;memcpy(&u,&f,4);return u;}
static short crt_class36(unsigned exponent,unsigned maximum,uint64_t fraction){
 if(!exponent)return fraction?-2:0;
 if(exponent==maximum)return fraction?2:1;
 return -1;
}
static short MS FP36 crt_dclass36(double d){
 uint64_t u=crt_bits36(d);
 return crt_class36((u>>52)&2047,2047,u&UINT64_C(0xfffffffffffff));
}
static short MS FP36 crt_fdclass36(float f){
 uint32_t u=crt_fbits36(f);
 return crt_class36((u>>23)&255,255,u&0x7fffff);
}
static int MS FP36 crt_dsign36(double d){return (int)(crt_bits36(d)>>63);}
static int MS FP36 crt_fdsign36(float f){return (int)(crt_fbits36(f)>>31);}
static double MS FP36 crt_copysign36(double magnitude,double sign){
 return crt_double36((crt_bits36(magnitude)&INT64_MAX)|(crt_bits36(sign)&~(uint64_t)INT64_MAX));
}
static double MS FP36 crt_frexp36(double x,int *exponent){
 uint64_t u=crt_bits36(x),fraction=u&UINT64_C(0xfffffffffffff);
 int e=(int)((u>>52)&2047);
 if(!exponent){*f__errno()=22;return x;}
 if(e==2047){*exponent=-1;return x;}
 if(!e){
  if(!fraction){*exponent=0;return x;}
  e=1;
  while(!(fraction&(UINT64_C(1)<<52))){fraction<<=1;--e;}
  fraction&=UINT64_C(0xfffffffffffff);
 }
 *exponent=e-1022;
 return crt_double36((u&~(uint64_t)INT64_MAX)|(UINT64_C(1022)<<52)|fraction);
}
/* For finite positive magnitudes, split y*log2(x) in the x87 stack
 * before scaling. The fraction passed to F2XM1 is in [-1,1]. */
static double FP36 magnitude_power36(double x,double y){
 double out;
 __asm__ volatile(
  "fldl %2; fldl %1; fyl2x; fld %%st(0); frndint; fxch %%st(1);"
  "fsub %%st(1), %%st(0); f2xm1; fld1; faddp; fscale; fstp %%st(1); fstpl %0"
  :"=m"(out):"m"(x),"m"(y):"memory");
 return out;
}
static double MS FP36 crt_pow36(double x,double y){
 uint64_t a=crt_bits36(x),b=crt_bits36(y),m=a&INT64_MAX,n=b&INT64_MAX;
 const uint64_t one=UINT64_C(0x3ff0000000000000),inf=UINT64_C(0x7ff0000000000000);
 if(!n||a==one)return 1.0;
 if(m>inf||n>inf)return x+y;
 if(n==inf){
  if(m==one)return 1.0;
  return crt_double36(((m>one)^(b>>63))?inf:0);
 }
 int e=(int)(n>>52)-1023;
 unsigned odd=0,integral=e>52;
 if(e>=0&&e<=52){
  uint64_t significand=(n&(UINT64_C(0xfffffffffffff)))|(UINT64_C(1)<<52);
  unsigned shift=52-e;
  integral=!(significand&((UINT64_C(1)<<shift)-1));
  odd=integral&&((significand>>shift)&1);
 }
 uint64_t sign=odd?(a&~(uint64_t)INT64_MAX):0;
 if(!m||m==inf){
  if(!m&&(b>>63))*f__errno()=34;
  return crt_double36(sign|(((m==inf)^(b>>63))?inf:0));
 }
 if((a>>63)&&!integral){*f__errno()=33;return crt_double36(UINT64_C(0xfff8000000000000));}
 if(m==one)return crt_double36(sign|one);
 double v=magnitude_power36(crt_double36(m),y);
 uint64_t out=crt_bits36(v);
 if(out==inf||!out)*f__errno()=34;
 return crt_double36(sign|out);
}
static float MS FP36 crt_powf36(float x,float y){
 int previous=*f__errno();
 double v=crt_pow36(x,y);
 float result=(float)v;
 /* Narrow underflow preserves errno in the Windows float API, even when
  * the intermediate double calculation itself underflowed. */
 if(!result&&x!=0&&crt_fdclass36(x)<0&&crt_fdclass36(y)<0)
  *f__errno()=previous;
 /* The binary32 range check is strict. Rounding to infinity at the
  * exponent boundary itself leaves errno unchanged. */
 else if(crt_dclass36(v)<0&&(v>0x1p128||v< -0x1p128))
  *f__errno()=34;
 return result;
}
/* log |Gamma|. Shift to x>=12 then use the Bernoulli expansion of
 * log Gamma through B14. Negative arguments use the reflection formula
 * with the argument reduced before multiplication by pi. */
static double FP36 natural_log36(double x){
 double out;
 __asm__ volatile("fldln2; fldl %1; fyl2x; fstpl %0":"=m"(out):"m"(x):"memory");
 return out;
}
static double FP36 positive_gamma36(double x){
 if(x==1.0||x==2.0)return 0.0;
 double shift=0.0;
 while(x<12.0){shift+=natural_log36(x);x+=1.0;}
 double inverse=1.0/x,z=inverse*inverse;
 double series=1.0/156.0;
 series=-691.0/360360.0+z*series;
 series=1.0/1188.0+z*series;
 series=-1.0/1680.0+z*series;
 series=1.0/1260.0+z*series;
 series=-1.0/360.0+z*series;
 series=1.0/12.0+z*series;
 return ((x-0.5)*natural_log36(x)-x+0.91893853320467274178)+inverse*series-shift;
}
static double MS FP36 crt_lgamma36(double x){
 const uint64_t inf=UINT64_C(0x7ff0000000000000);
 uint64_t bits=crt_bits36(x),absbits=bits&INT64_MAX;
 if(absbits>inf)return x+x;
 if(absbits==inf)return crt_double36(inf);
 if(!absbits){*f__errno()=34;return crt_double36(inf);}
 double value;
 if(absbits<UINT64_C(0x3c90000000000000))return -natural_log36(crt_double36(absbits));
 if(bits>>63){
  double m=-x;
  double fraction=m>=0x1p52?0.0:m-(double)(uint64_t)m;
  if(!fraction){*f__errno()=34;return crt_double36(inf);}
  if(fraction>0.5)fraction=1.0-fraction;
  double angle=3.14159265358979323846*fraction,sine;
  __asm__ volatile("fldl %1; fsin; fstpl %0":"=m"(sine):"m"(angle):"memory");
  value=1.14472988584940017414-natural_log36(sine)-positive_gamma36(1.0+m);
 }else value=positive_gamma36(x);
 if(crt_dclass36(value)==1)*f__errno()=34;
 return value;
}
static float MS FP36 crt_lgammaf36(float x){
 double v=crt_lgamma36(x);
 float f=(float)v;
 if(crt_fdclass36(f)==1&&crt_dclass36(v)<0)*f__errno()=34;
 return f;
}
#include "crt-parse36.inc"
#include "crt-el36.inc"
#undef FP36

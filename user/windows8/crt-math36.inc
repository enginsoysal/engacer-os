/* Binary64 math shared by the CRT entry points. Keep the x87 stack balanced. */
#define FP36 __attribute__((target("sse2")))
#define INF36 UINT64_C(0x7ff0000000000000)
static double FP36 mag36(double x){return crt_double36(crt_bits36(x)&(UINT64_MAX>>1));}
static double FP36 domain36(void){*f__errno()=33;return crt_double36(UINT64_C(0xfff8000000000000));}
static double MS FP36 math_sqrt36(double x){
 if(x<0)return domain36();
 double y;__asm__("sqrtsd %1,%0":"=x"(y):"x"(x));return y;
}
static float MS FP36 math_sqrtf36(float x){
 if(x<0)return (float)domain36();
 float y;__asm__("sqrtss %1,%0":"=x"(y):"x"(x));return y;
}
static double MS FP36 math_trunc36(double x){
 int exp=(int)((crt_bits36(x)>>52)&2047)-1023;
 if(exp>=52)return x;
 if(exp<0)return crt_copysign36(0,x);
 return crt_double36(crt_bits36(x)&(UINT64_MAX<<(52-exp)));
}
static double MS FP36 math_fmod36(double x,double y){
 if(x!=x||y!=y)return x+y;
 if(!y||crt_bits36(mag36(x))==INF36)return domain36();
 if(mag36(x)<mag36(y))return x;
 double z;
 __asm__ volatile("fldl %2; fldl %1; 1: fprem; fnstsw %%ax; testw $1024, %%ax; jnz 1b; fstpl %0; fstp %%st(0)"
  :"=m"(z):"m"(x),"m"(y):"ax","cc","memory");
 return z;
}
static double MS FP36 math_atan236(double y,double x){
 double a;__asm__ volatile("fldl %1; fldl %2; fpatan; fstpl %0":"=m"(a):"m"(y),"m"(x):"memory");return a;
}
static double MS FP36 math_atan36(double x){return math_atan236(x,1);}
static double MS FP36 math_asin36(double x){
 if(mag36(x)>1)return domain36();
 return math_atan236(x,math_sqrt36((1-x)*(1+x)));
}
static double MS FP36 math_acos36(double x){
 if(mag36(x)>1)return domain36();
 return math_atan236(math_sqrt36((1-x)*(1+x)),x);
}
static double MS FP36 math_log36(double x){
 if(x<0)return domain36();
 if(!x){*f__errno()=34;return -crt_double36(INF36);}
 return natural_log36(x);
}
static double MS FP36 math_log236(double x){
 if(x<=0)return math_log36(x);
 double r;__asm__ volatile("fld1; fldl %1; fyl2x; fstpl %0":"=m"(r):"m"(x):"memory");return r;
}
static double FP36 log_plus36(double x){
 if(x>0.4)return natural_log36(1+x);
 double r;__asm__ volatile("fldln2; fldl %1; fyl2xp1; fstpl %0":"=m"(r):"m"(x):"memory");return r;
}
static double FP36 exp_scaled36(double x,int half){
 if(x!=x)return x;
 if(crt_bits36(mag36(x))==INF36)return x<0?0:x;
 /* UCRT leaves errno unchanged on exponential underflow. */
 if(x< -746)return 0;
 if(x>711){*f__errno()=34;return crt_double36(INF36);}
 /* Reduce before x87 multiplication even with 53-bit precision control. */
 int k=(int)(x*1.4426950408889634+(x<0?-0.5:0.5)),scale=k-half;
 double rem=(x-k*0x1.62e42fee00000p-1)-k*1.9082149292705877e-10,r;
 __asm__ volatile("fildl %2; fldl %1; fldl2e; fmulp; f2xm1; fld1; faddp; fscale; fstp %%st(1); fstpl %0"
  :"=m"(r):"m"(rem),"m"(scale):"memory");
 if(crt_bits36(r)==INF36)*f__errno()=34;
 return r;
}
static double MS FP36 math_exp36(double x){return exp_scaled36(x,0);}
static double MS FP36 math_cosh36(double x){
 double v=exp_scaled36(mag36(x),1);return v+0.25/v;
}
static double MS FP36 math_sinh36(double x){
 double a=mag36(x);
 if(a<0.5){
  double term=x,sum=x;
  for(unsigned n=2;n<=16;n+=2){term*=x*x/(n*(n+1));sum+=term;}
  return sum;
 }
 double v=exp_scaled36(a,1);
 return crt_copysign36(v-0.25/v,x);
}
static double MS FP36 math_tanh36(double x){
 if(mag36(x)>20)return crt_copysign36(1,x);
 return math_sinh36(x)/math_cosh36(x);
}
static double MS FP36 math_asinh36(double x){
 double a=mag36(x);
 double r=a>1e150?natural_log36(a)+0.6931471805599453:log_plus36(a+a*a/(1+math_sqrt36(1+a*a)));
 return crt_copysign36(r,x);
}
static double MS FP36 math_acosh36(double x){
 if(x<1)return domain36();
 if(x>1e150)return natural_log36(x)+0.6931471805599453;
 return log_plus36((x-1)+math_sqrt36((x-1)*(x+1)));
}
static double MS FP36 math_atanh36(double x){
 double a=mag36(x);
 if(a>1)return domain36();
 if(a==1){*f__errno()=34;return crt_copysign36(crt_double36(INF36),x);}
 return crt_copysign36(0.5*log_plus36(2*a/(1-a)),x);
}
/* floor(2^1280 * 2/pi), little endian. Derived with
   pi = 16 atan(1/5) - 4 atan(1/239), 430 decimal digits. */
static double FP36 quadrant36(double x,unsigned *q){
 static const uint64_t limbs[]={
  UINT64_C(0xf0cfbc209af4361d),
  UINT64_C(0x56033046fc7b6bab),
  UINT64_C(0x6bfb5fb11f8d5d08),
  UINT64_C(0x3d0739f78a5292ea),
  UINT64_C(0x7527bac7ebe5f17b),
  UINT64_C(0x4f463f669e5fea2d),
  UINT64_C(0x6d367ecf27cb09b7),
  UINT64_C(0xef2f118b5a0a6d1f),
  UINT64_C(0x1ff897ffde05980f),
  UINT64_C(0x9c845f8bbdf9283b),
  UINT64_C(0x3991d639835339f4),
  UINT64_C(0xe99c7026b45f7e41),
  UINT64_C(0xe88235f52ebb4484),
  UINT64_C(0xfe1deb1cb129a73e),
  UINT64_C(0x06492eea09d1921c),
  UINT64_C(0xb7246e3a424dd2e0),
  UINT64_C(0xfe5163abdebbc561),
  UINT64_C(0xdb6295993c439041),
  UINT64_C(0xfc2757d1f534ddc0),
  UINT64_C(0xa2f9836e4e441529)
 };
 if(x<=0.7853981633974483){*q=0;return x;}
 uint64_t u=crt_bits36(x),m=(u&UINT64_C(0xfffffffffffff))|(UINT64_C(1)<<52);
 unsigned shift=1280+52+1023-(unsigned)(u>>52);
 uint64_t product[21],carry=0;
 for(unsigned i=0;i<20;i++){
  __uint128_t v=(__uint128_t)limbs[i]*m+carry;
  product[i]=(uint64_t)v;carry=v>>64;
 }
 product[20]=carry;
 unsigned round=(unsigned)((product[(shift-1)/64]>>((shift-1)%64))&1);
 *q=round;
 for(unsigned i=0;i<2;i++)*q+=(unsigned)((product[(shift+i)/64]>>((shift+i)%64))&1)<<i;
 /* Complement the fraction in integer precision before converting to double. */
 unsigned top=(shift-1)/64;
 if(round){
  carry=1;
  for(unsigned i=0;i<=top;i++){product[i]=~product[i]+carry;carry=carry&&!product[i];}
 }
 product[top]&=UINT64_MAX>>(63-((shift-1)%64));
 while(top&&!product[top])--top;
 double f=(double)product[top];
 if(top)f+=(double)product[top-1]*0x1p-64;
 double r=f*crt_double36((uint64_t)(1023+64*top-shift)<<52)*1.5707963267948966;
 return round?-r:r;
}
static double FP36 trig36(double x,unsigned fn){
 if(x!=x)return x;
 if(crt_bits36(mag36(x))==INF36)return domain36();
 unsigned q;double r=quadrant36(mag36(x),&q),s,c;
 __asm__ volatile("fldl %2; fsincos; fstpl %0; fstpl %1":"=m"(c),"=m"(s):"m"(r):"memory");
 if(q&1){double old=c;c=-s;s=old;}
 if(q&2){s=-s;c=-c;}
 if(crt_bits36(x)>>63)s=-s;
 return fn==0?s:fn==1?c:s/c;
}
static double MS FP36 math_sin36(double x){return trig36(x,0);}
static double MS FP36 math_cos36(double x){return trig36(x,1);}
static double MS FP36 math_tan36(double x){return trig36(x,2);}
static double MS FP36 math_exp236(double x){
 if(x!=x)return x;
 if(crt_bits36(mag36(x))==INF36)return x<0?0:x;
 if(x<=-1075)return 0;
 if(x>=1024){*f__errno()=34;return crt_double36(INF36);}
 double r;
 __asm__ volatile("fldl %1; fld %%st(0); frndint; fxch %%st(1); fsub %%st(1), %%st(0);"
  "f2xm1; fld1; faddp; fscale; fstp %%st(1); fstpl %0":"=m"(r):"m"(x):"memory");
 return r;
}
static float MS FP36 math_expf36(float x){
 float y=(float)math_exp36(x);
 if(crt_fbits36(y)==0x7f800000&&crt_fbits36(x)!=0x7f800000)*f__errno()=34;
 return y;
}
static float MS FP36 math_floorf36(float x){return (float)crt_floor36(x);}
static double MS FP36 math_log1p36(double x){
 if(x< -1)return domain36();
 if(x== -1)return math_log36(0);
 if(x< -0.25)return natural_log36(1+x);
 return log_plus36(x);
}
static float MS FP36 math_log1pf36(float x){return (float)math_log1p36(x);}
static float MS FP36 math_logf36(float x){return (float)math_log36(x);}
static int32_t MS FP36 math_lrint36(double x){
 if(!(mag36(x)<=2147483649.0)){*f__errno()=33;return 0;}
 int64_t v;
 __asm__("cvtsd2siq %1,%0":"=r"(v):"x"(x));
 if(v<INT32_MIN||v>INT32_MAX){*f__errno()=33;return 0;}
 return (int32_t)v;
}
static double MS FP36 math_round36(double x){
 if(!(mag36(x)<0x1p52))return x;
 double whole=math_trunc36(x);
 if(mag36(x-whole)>=0.5)whole+=crt_copysign36(1,x);
 return whole;
}
static float MS FP36 math_roundf36(float x){return (float)math_round36(x);}
#include "crt-round36.inc"
#undef INF36
#undef FP36

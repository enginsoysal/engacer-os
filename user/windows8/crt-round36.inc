/* Native binary floating point. The integer accumulator keeps the entire
 * product for multiply-add, including cancellation beyond binary64 precision. */
typedef __uint128_t fp_acc36;
static int highest36(fp_acc36 a){
 uint64_t hi=a>>64;
 return hi?127-__builtin_clzll(hi):63-__builtin_clzll((uint64_t)a);
}
/* Split variable shifts explicitly for the freestanding x86-64 ABI. */
static fp_acc36 acc_left36(fp_acc36 a,unsigned n){
 uint64_t hi=a>>64,lo=(uint64_t)a;
 if(!n)return a;
 if(n>=128)return 0;
 if(n>=64)return (fp_acc36)(lo<<(n-64))<<64;
 return ((fp_acc36)((hi<<n)|(lo>>(64-n)))<<64)|(lo<<n);
}
static fp_acc36 acc_right36(fp_acc36 a,unsigned n){
 uint64_t hi=a>>64,lo=(uint64_t)a;
 if(!n)return a;
 if(n>=128)return 0;
 if(n>=64)return hi>>(n-64);
 return ((fp_acc36)(hi>>n)<<64)|(lo>>n)|(hi<<(64-n));
}
static fp_acc36 right_jam36(fp_acc36 a,unsigned n){
 if(!n)return a;
 if(n>=128)return a!=0;
 return acc_right36(a,n)|(acc_left36(a,128-n)!=0);
}
static uint64_t mantissa36(uint64_t a,int *exp){
 *exp=(int)(a>>52);
 if(!*exp){*exp=-1074;return a;}
 *exp-=1075;return (a&(UINT64_C(0xfffffffffffff)))|(UINT64_C(1)<<52);
}
static double FP36 pack_acc36(fp_acc36 a,int e,unsigned negative,unsigned single){
 int precision=single?24:53,max=single?127:1023;
 int bit=highest36(a),power=e+bit;
 if(power<1-max)power=1-max;
 int shift=power-precision+1-e;
 if(shift>128)return crt_double36((uint64_t)negative<<63);
 fp_acc36 r=shift>0?acc_right36(a,shift-1):acc_left36(a,1-shift);
 unsigned half=(unsigned)(r&1);
 uint64_t value=(uint64_t)(r>>1);
 if(half&&shift>0){
  int extra=acc_left36(a,129-shift)!=0;
  if(extra||(value&1))++value;
 }
 if(value==(UINT64_C(1)<<precision)){value>>=1;++power;}
 if(power>max)return crt_double36(((uint64_t)negative<<63)|INF36);
 uint64_t bits=((uint64_t)(power+max-1)<<(precision-1))+value;
 if(single){
  uint32_t b=(uint32_t)bits|(negative<<31);float x;memcpy(&x,&b,4);return x;
 }
 return crt_double36(bits|((uint64_t)negative<<63));
}
static double FP36 fused36(double x,double y,double z,unsigned single){
 uint64_t a=crt_bits36(mag36(x)),b=crt_bits36(mag36(y)),c=crt_bits36(mag36(z));
 unsigned sp=(unsigned)((crt_bits36(x)^crt_bits36(y))>>63),sz=(unsigned)(crt_bits36(z)>>63);
 if(a>=INF36||b>=INF36||!a||!b)return x*y+z;
 if(c>=INF36)return z;
 int ea,eb,ec;
 uint64_t ma=mantissa36(a,&ea),mb=mantissa36(b,&eb),mc=mantissa36(c,&ec);
 fp_acc36 p=(fp_acc36)ma*mb,q=mc;
 int ep=ea+eb;
 int n=126-highest36(p);p=acc_left36(p,n);ep-=n;
 if(!q)return pack_acc36(p,ep,sp,single);
 n=126-highest36(q);q=acc_left36(q,n);ec-=n;
 if(ep<ec){p=right_jam36(p,(unsigned)(ec-ep));ep=ec;}
 else q=right_jam36(q,(unsigned)(ep-ec));
 if(sp==sz)return pack_acc36(p+q,ep,sp,single);
 if(p==q)return 0;
 return p>q?pack_acc36(p-q,ep,sp,single):pack_acc36(q-p,ep,sz,single);
}
static double MS FP36 math_fma36(double x,double y,double z){return fused36(x,y,z,0);}
static float MS FP36 math_fmaf36(float x,float y,float z){return (float)fused36(x,y,z,1);}
static double MS FP36 math_hypot36(double x,double y){
 double a=mag36(x),b=mag36(y);
 if(crt_bits36(a)==INF36||crt_bits36(b)==INF36)return crt_double36(INF36);
 if(a!=a||b!=b)return a+b;
 if(a<b){double t=a;a=b;b=t;}
 if(!b)return a;
 double ratio=b/a,r=a*math_sqrt36(1+ratio*ratio);
 if(crt_bits36(r)==INF36)*f__errno()=34;
 return r;
}
static float FP36 narrow36(double x){
 float y=(float)x;
 if(crt_bits36(mag36(x))<INF36&&(crt_fbits36(y)&0x7fffffffu)==0x7f800000)*f__errno()=34;
 return y;
}
static float MS FP36 math_hypotf36(float x,float y){return narrow36(math_hypot36(x,y));}
static double MS FP36 math_cbrt36(double x){
 double a=mag36(x);
 if(!a||crt_bits36(a)>=INF36)return x;
 int e;double m=crt_frexp36(a,&e);
 int n=e/3,rem=e-3*n;
 m*=crt_double36((uint64_t)(1023+rem)<<52);
 double y=1;
 for(unsigned i=0;i<9;++i)y=(2*y+m/(y*y))/3;
 return crt_copysign36(y*crt_double36((uint64_t)(1023+n)<<52),x);
}
static double MS FP36 math_expm136(double x){
 if(mag36(x)>0.69)return math_exp36(x)-1;
 double r;__asm__ volatile("fldl %1; fldl2e; fmulp; f2xm1; fstpl %0":"=m"(r):"m"(x):"memory");return r;
}
static double MS FP36 math_remainder36(double x,double y){
 if(!y||crt_bits36(mag36(x))==INF36)return domain36();
 if(x!=x||y!=y)return x+y;
 if(crt_bits36(mag36(y))==INF36)return x;
 double r;
 __asm__ volatile("fldl %2; fldl %1; 1: fprem1; fnstsw %%ax; testw $1024, %%ax; jnz 1b; fstpl %0; fstp %%st(0)"
  :"=m"(r):"m"(x),"m"(y):"ax","cc","memory");
 return r;
}
static double MS FP36 math_modf36(double x,double *ip){
 if(!ip)return domain36();
 *ip=math_trunc36(x);
 if(x==*ip)return crt_copysign36(0,x);
 return x-*ip;
}
static float MS FP36 math_modff36(float x,float *ip){
 if(!ip)return (float)domain36();
 double i,f=math_modf36(x,&i);*ip=(float)i;return (float)f;
}
static double MS FP36 math_rint36(double x){
 if(!(mag36(x)<0x1p52))return x;
 int64_t i;__asm__ volatile("cvtsd2siq %1,%0":"=r"(i):"x"(x));
 return crt_copysign36((double)i,x);
}
static double MS FP36 math_nearbyint36(double x){
 unsigned save;__asm__ volatile("stmxcsr %0":"=m"(save)::"memory");
 double r=math_rint36(x);
 __asm__ volatile("ldmxcsr %0"::"m"(save):"memory");return r;
}
static int32_t MS FP36 math_lrintf36(float x){
 if(!(mag36(x)<=0x1p31)){*f__errno()=33;return 0;}
 int32_t r;__asm__ volatile("cvtss2si %1,%0":"=r"(r):"x"(x));return r;
}
static int32_t MS FP36 math_lround36(double x){
 double r=math_round36(x);
 if(!(r>=INT32_MIN&&r<=INT32_MAX)){*f__errno()=33;return 0;}
 return (int32_t)r;
}
static int32_t MS FP36 math_lroundf36(float x){
 if(x==0x1p31f)return INT32_MIN;
 return math_lround36(x);
}
static int64_t MS FP36 math_llround36(double x){
 if(!(mag36(x)<=0x1p63)){*f__errno()=33;return 0;}
 if(x==0x1p63)return INT64_MIN;
 return (int64_t)math_round36(x);
}
static double MS FP36 math_nexttoward36(double x,double y){
 if(x!=x||y!=y)return x+y;
 if(x==y)return y;
 uint64_t u=crt_bits36(x);
 if(!x)u=(crt_bits36(y)&(UINT64_C(1)<<63))|1;
 else if((x<y)==(x>0))++u;else --u;
 uint64_t m=u&INT64_MAX;
 if(m<UINT64_C(0x10000000000000)||m==INF36)*f__errno()=34;
 return crt_double36(u);
}
static float MS FP36 math_nextafterf36(float x,float y){
 if(x!=x||y!=y)return x+y;
 if(x==y)return y;
 uint32_t u=crt_fbits36(x);
 if(!x)u=(crt_fbits36(y)&0x80000000u)|1;
 else if((x<y)==(x>0))++u;else --u;
 uint32_t m=u&0x7fffffffu;
 if(m<0x800000u||m==0x7f800000u)*f__errno()=34;
 float v;memcpy(&v,&u,4);return v;
}
static double MS FP36 math_scalbn36(double x,int n){
 if(!x||crt_bits36(mag36(x))>=INF36)return x;
 double r;__asm__ volatile("fildl %2; fldl %1; fscale; fstp %%st(1); fstpl %0":"=m"(r):"m"(x),"m"(n):"memory");
 if(!r||crt_bits36(mag36(r))==INF36)*f__errno()=34;
 return r;
}
static float MS FP36 math_scalbnf36(float x,int n){
 float r=narrow36(math_scalbn36(x,n));
 if(!r&&x)*f__errno()=34;
 return r;
}
static float MS FP36 math_log10f36(float x){return (float)crt_log1036(x);}
static float MS FP36 math_atan2f36(float x,float y){return (float)math_atan236(x,y);}
static float MS FP36 math_fmodf36(float x,float y){return (float)math_fmod36(x,y);}
static float MS FP36 math_acosf36(float x){return narrow36(math_acos36(x));}
static float MS FP36 math_acoshf36(float x){return narrow36(math_acosh36(x));}
static float MS FP36 math_asinf36(float x){return narrow36(math_asin36(x));}
static float MS FP36 math_asinhf36(float x){return narrow36(math_asinh36(x));}
static float MS FP36 math_atanf36(float x){return narrow36(math_atan36(x));}
static float MS FP36 math_atanhf36(float x){return narrow36(math_atanh36(x));}
static float MS FP36 math_cbrtf36(float x){return narrow36(math_cbrt36(x));}
static float MS FP36 math_cosf36(float x){return narrow36(math_cos36(x));}
static float MS FP36 math_coshf36(float x){return narrow36(math_cosh36(x));}
static float MS FP36 math_exp2f36(float x){return narrow36(math_exp236(x));}
static float MS FP36 math_log2f36(float x){return narrow36(math_log236(x));}
static float MS FP36 math_nearbyintf36(float x){return narrow36(math_nearbyint36(x));}
static float MS FP36 math_sinf36(float x){return narrow36(math_sin36(x));}
static float MS FP36 math_sinhf36(float x){return narrow36(math_sinh36(x));}
static float MS FP36 math_tanf36(float x){return narrow36(math_tan36(x));}
static float MS FP36 math_tanhf36(float x){return narrow36(math_tanh36(x));}
static float MS FP36 math_truncf36(float x){return narrow36(math_trunc36(x));}

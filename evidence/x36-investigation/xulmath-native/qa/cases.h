static struct {H a,b,c; int p;} cases[]={
{0x0ULL,0x4000000000000000ULL,0xbff0000000000000ULL,0},
{0x8000000000000000ULL,0xc008000000000000ULL,0x4000000000000000ULL,1},
{0x3ff0000000000000ULL,0x0ULL,0x8000000000000000ULL,-1},
{0xbff0000000000000ULL,0x8000000000000000ULL,0x0ULL,100},
{0x4000000000000000ULL,0x3fe0000000000000ULL,0xbfd0000000000000ULL,-100},
{0xc000000000000000ULL,0x3ff0000000000000ULL,0x3ff0000000000000ULL,130},
{0x3fe0000000000000ULL,0x3ff8000000000000ULL,0x483d6329f1c35ca5ULL,-130},
{0xbfe0000000000000ULL,0xbff8000000000000ULL,0xc008000000000000ULL,1024},
{0x3fefffffffffffffULL,0x7ff0000000000000ULL,0xbff0000000000000ULL,-1024},
{0x3ff0000000000001ULL,0xfff0000000000000ULL,0x4000000000000000ULL,63},
{0xbfefffffffffffffULL,0x7ff8000000000000ULL,0x8000000000000000ULL,-128},
{0xbff0000000000001ULL,0x36a0000000000000ULL,0x0ULL,10000},
{0x3ff921fb54442d18ULL,0x4000000000000000ULL,0xbfd0000000000000ULL,-10000},
{0xbff921fb54442d18ULL,0xc008000000000000ULL,0x3ff0000000000000ULL,1023},
{0x400921fb54442d18ULL,0x0ULL,0x483d6329f1c35ca5ULL,-1074},
{0x4415af1d78b58c40ULL,0x8000000000000000ULL,0xc008000000000000ULL,-149},
{0xc415af1d78b58c40ULL,0x3fe0000000000000ULL,0xbff0000000000000ULL,0},
{0x54b249ad2594c37dULL,0x3ff0000000000000ULL,0x4000000000000000ULL,1},
{0xf7fe494034e79e5cULL,0x3ff8000000000000ULL,0x8000000000000000ULL,-1},
{0x7fefffffffffffffULL,0x4000000000000000ULL,0xffefffffffffffffULL,100},
{0xffefffffffffffffULL,0x7ff0000000000000ULL,0xbfd0000000000000ULL,-100},
{0x10000000000000ULL,0xfff0000000000000ULL,0x3ff0000000000000ULL,130},
{0x1ULL,0x7ff8000000000000ULL,0x483d6329f1c35ca5ULL,-130},
{0x8000000000000001ULL,0x36a0000000000000ULL,0xc008000000000000ULL,1024},
{0x36a0000000000000ULL,0x4000000000000000ULL,0xbff0000000000000ULL,-1024},
{0xb6a0000000000000ULL,0xc008000000000000ULL,0x4000000000000000ULL,63},
{0x4086280000000000ULL,0x0ULL,0x8000000000000000ULL,-128},
{0x4086300000000000ULL,0x8000000000000000ULL,0x0ULL,10000},
{0x408ff80000000000ULL,0x3fe0000000000000ULL,0xbfd0000000000000ULL,-10000},
{0x4090000000000000ULL,0x3ff0000000000000ULL,0x3ff0000000000000ULL,1023},
{0xc090c80000000000ULL,0x3ff8000000000000ULL,0x483d6329f1c35ca5ULL,-1074},
{0xc090cc0000000000ULL,0xbff8000000000000ULL,0xc008000000000000ULL,-149},
{0x7ff0000000000000ULL,0x7ff0000000000000ULL,0xbff0000000000000ULL,0},
{0xfff0000000000000ULL,0xfff0000000000000ULL,0x4000000000000000ULL,1},
{0x7ff8000000000000ULL,0x7ff8000000000000ULL,0x8000000000000000ULL,-1},
{0x3fc0000000000000ULL,0x36a0000000000000ULL,0x0ULL,100},
{0x3fc999999999999aULL,0x4000000000000000ULL,0xbfd0000000000000ULL,-100},
{0x3df0000000000000ULL,0xc008000000000000ULL,0x3ff0000000000000ULL,130},
{0x400921fb54442d17ULL,0x0ULL,0x483d6329f1c35ca5ULL,-130},
{0x1956e1fc2f8f359ULL,0x8000000000000000ULL,0xc008000000000000ULL,1024},
{0x3fdfffffffffffffULL,0x3fe0000000000000ULL,0xbff0000000000000ULL,-1024},
{0xbfdfffffffffffffULL,0x3ff0000000000000ULL,0x4000000000000000ULL,63},
{0x3ff8000000000000ULL,0x3ff8000000000000ULL,0x8000000000000000ULL,-128},
{0xbff8000000000000ULL,0xbff8000000000000ULL,0x0ULL,10000},
{0x4004000000000000ULL,0x7ff0000000000000ULL,0xbfd0000000000000ULL,-10000},
{0xc004000000000000ULL,0xfff0000000000000ULL,0x3ff0000000000000ULL,1023},
{0x400c000000000000ULL,0x7ff8000000000000ULL,0x483d6329f1c35ca5ULL,-1074},
{0xc00c000000000000ULL,0x36a0000000000000ULL,0xc008000000000000ULL,-149},
{0x41dfffffffc00000ULL,0x4000000000000000ULL,0xbff0000000000000ULL,0},
{0xc1e0000000000000ULL,0xc008000000000000ULL,0x4000000000000000ULL,1},
{0x41e0000000000000ULL,0x0ULL,0x8000000000000000ULL,-1},
{0xc1e0000000200000ULL,0x8000000000000000ULL,0x0ULL,100},
{0x41dfffffffe00000ULL,0x3fe0000000000000ULL,0xbfd0000000000000ULL,-100},
{0xc1e0000000100000ULL,0x3ff0000000000000ULL,0x3ff0000000000000ULL,130},
{0x4056000000000000ULL,0x3ff8000000000000ULL,0x483d6329f1c35ca5ULL,-130},
{0x4056400000000000ULL,0xbff8000000000000ULL,0xc008000000000000ULL,1024},
{0xc059000000000000ULL,0x7ff0000000000000ULL,0xbff0000000000000ULL,-1024},
{0xc05a000000000000ULL,0xfff0000000000000ULL,0x4000000000000000ULL,63},
{0x3810000000000000ULL,0x7ff8000000000000ULL,0x8000000000000000ULL,-128},
{0x3e70000000000000ULL,0x36a0000000000000ULL,0x0ULL,10000},
{0xbe70000000000000ULL,0x4000000000000000ULL,0xbfd0000000000000ULL,-10000},
{0x3fe0000020000000ULL,0xc008000000000000ULL,0x3ff0000000000000ULL,1023},
{0xbfdfffffe0000000ULL,0x0ULL,0x483d6329f1c35ca5ULL,-1074},
{0xbfefffffe0000000ULL,0x8000000000000000ULL,0xc008000000000000ULL,-149},
{0x43e0000000000000ULL,0x3fe0000000000000ULL,0xbff0000000000000ULL,0},
{0x43d0000000000000ULL,0x3ff0000000000000ULL,0x4000000000000000ULL,1},
{0xc3e0000000000000ULL,0x3ff8000000000000ULL,0x8000000000000000ULL,-1},
{0x47efffffe0000000ULL,0xbff8000000000000ULL,0x0ULL,100},
{0xc7efffffe0000000ULL,0x3ff028f5c28f5c29ULL,0xbfd0000000000000ULL,-100},
{0x3690000000000000ULL,0xbfe0000000000000ULL,0x3ff0000000000000ULL,130},
{0xb690000000000000ULL,0x7ff8000000000000ULL,0x483d6329f1c35ca5ULL,-130},
{0x3ff0000002000000ULL,0x3feffffffc000000ULL,0xbff0000000000000ULL,1024},
{0x3ff0008000000000ULL,0x3fefff0000000000ULL,0xbff0000000000000ULL,-1024},
{0x3ff0000020000000ULL,0xc008000000000000ULL,0x4000000000000000ULL,63},
{0x39b4484bfeebc2a0ULL,0x0ULL,0x8000000000000000ULL,-128},
{0xb870000000000000ULL,0x8000000000000000ULL,0x0ULL,10000},
{0x3fd6d5605a90a134ULL,0x3fe0000000000000ULL,0xbfd0000000000000ULL,-10000},
{0x3fd3a7420d510accULL,0x3ff0000000000000ULL,0x3ff0000000000000ULL,1023},
{0x3fc2fa924d7cd320ULL,0x3ff8000000000000ULL,0x483d6329f1c35ca5ULL,-1074},
{0x3f740b34fad9e400ULL,0xbff8000000000000ULL,0xc008000000000000ULL,-149},
};
API double _hypot(double,double);
API float _hypotf(float,float);
API float acosf(float);
API float acoshf(float);
API float asinf(float);
API float asinhf(float);
API float atan2f(float,float);
API float atanf(float);
API float atanhf(float);
API double cbrt(double);
API float cbrtf(float);
API float cosf(float);
API float coshf(float);
API float exp2f(float);
API double expm1(double);
API double fma(double,double,double);
API float fmaf(float,float,float);
API float fmodf(float,float);
API double hypot(double,double);
API long long llround(double);
API float log10f(float);
API float log2f(float);
API long lrintf(float);
API long lround(double);
API long lroundf(float);
API double modf(double,double*);
API float modff(float,float*);
API double nearbyint(double);
API float nearbyintf(float);
API float nextafterf(float,float);
API double nexttoward(double,double);
API double remainder(double,double);
API double rint(double);
API double scalbn(double,int);
API float scalbnf(float,int);
API float sinf(float);
API float sinhf(float);
API float tanf(float);
API float tanhf(float);
API float truncf(float);
#define RUN_CASES() out.u=0;*ep=0;value.u=0;value.d=_hypot(a,b);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.f=_hypotf(a,b);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.f=acosf(a);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.f=acoshf(a);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.f=asinf(a);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.f=asinhf(a);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.f=atan2f(a,b);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.f=atanf(a);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.f=atanhf(a);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.d=cbrt(a);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.f=cbrtf(a);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.f=cosf(a);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.f=coshf(a);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.f=exp2f(a);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.d=expm1(a);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.d=fma(a,b,c);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.f=fmaf(a,b,c);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.f=fmodf(a,b);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.d=hypot(a,b);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;row[n++]=(H)llround(a);row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.f=log10f(a);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.f=log2f(a);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;row[n++]=(U)lrintf(a);row[n++]=*ep; out.u=0;*ep=0;row[n++]=(U)lround(a);row[n++]=*ep; out.u=0;*ep=0;row[n++]=(U)lroundf(a);row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.d=modf(a,&out.d);row[n++]=value.u;row[n++]=*ep;row[n++]=out.u; out.u=0;*ep=0;value.u=0;value.f=modff(a,&out.f);row[n++]=value.u;row[n++]=*ep;row[n++]=out.u; out.u=0;*ep=0;value.u=0;value.d=nearbyint(a);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.f=nearbyintf(a);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.f=nextafterf(a,b);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.d=nexttoward(a,b);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.d=remainder(a,b);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.d=rint(a);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.d=scalbn(a,cases[i].p);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.f=scalbnf(a,cases[i].p);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.f=sinf(a);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.f=sinhf(a);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.f=tanf(a);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.f=tanhf(a);row[n++]=value.u;row[n++]=*ep; out.u=0;*ep=0;value.u=0;value.f=truncf(a);row[n++]=value.u;row[n++]=*ep;

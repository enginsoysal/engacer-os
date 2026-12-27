/* Synthetic i386 cdecl import consumer, no C runtime linked. */
typedef unsigned U;
typedef unsigned char B;
typedef unsigned short W;
#define API __declspec(dllimport) __cdecl
API B *malloc(U);
API B *calloc(U,U);
API B *realloc(B*,U);
API void free(B*);
API B *memcpy(B*,const B*,U);
API B *memmove(B*,const B*,U);
API B *memset(B*,int,U);
API int memcmp(const B*,const B*,U);
API U strlen(const char*);
API U wcslen(const W*);
API int strcmp(const char*,const char*);
API int wcscmp(const W*,const W*);
API char *strstr(const char*,const char*);
API W *wcsstr(const W*,const W*);
API char *strncpy(char*,const char*,U);
API W *wcsncpy(W*,const W*,U);
API void abort(void);
API void _exit(int);
API int _purecall(void);
API int stricmp(const char*,const char*);
static volatile U stamp;
U entry(void){
 stamp=SEED;
#if MODE==1
 B *p=calloc(8,4),*q=malloc(32);
 if(!p||!q||p==q||p[0]||p[31])return 201;
 if(memset(p,0x1af,32)!=p||p[0]!=175||p[31]!=175)return 202;
 for(U i=0;i<32;++i)p[i]=(B)(SEED+i);
 if(memcpy(q,p,32)!=q||memcmp(p,q,32))return 203;
 if(memmove(q+3,q,27)!=q+3)return 204;
 for(U i=0;i<27;++i)if(q[3+i]!=p[i])return 205;
 if(memmove(q,q+3,27)!=q||memcmp(q,p,27))return 206;
 if(q[31]!=p[31]||q[30]!=p[30])return 207;
 q[31]=255;p[31]=1;
 if(memcmp(q+31,p+31,1)<=0||memcmp(p+31,q+31,1)>=0)return 208;
 B *r=realloc(q,140);
 if(!r||memcmp(r,p,27)||r[31]!=255)return 209;
 r=realloc(r,8);if(!r||memcmp(r,p,8))return 210;
 U result=stamp+r[7];
 free(p);free(r);free((B*)0);
 return result;
#elif MODE==2
 const char *s="one two one";
 const W *t=L"one \u20ac one";
 char a[11];W b[11];
 for(U i=0;i<11;++i){a[i]='?';b[i]=0x1234;}
 if(strlen(s)!=11||wcslen(t)!=9)return 211;
 if(strcmp(s,"one two one")||strcmp("ab","abc")>=0||strcmp("\xff","Z")<=0)return 212;
 if(wcscmp(t,L"one \u20ac one")||wcscmp(L"ab",L"abc")>=0||wcscmp(L"\u20ac",L"Z")<=0)return 213;
 if(strstr(s,"two")!=s+4||strstr(s,"")!=s||strstr(s,"xyz"))return 214;
 if(wcsstr(t,L"\u20ac")!=t+4||wcsstr(t,L"")!=t||wcsstr(t,L"No"))return 215;
 if(strncpy(a+1,"xy",9)!=a+1||a[1]!='x'||a[2]!='y'||a[0]!='?'||a[10]!='?')return 216;
 if(wcsncpy(b+1,L"\u20acZ",9)!=b+1||b[1]!=0x20ac||b[2]!='Z'||b[0]!=0x1234||b[10]!=0x1234)return 217;
 for(U i=3;i<10;++i)if(a[i]||b[i])return 218;
 if(strncpy(a,"abcd",2)!=a||a[0]!='a'||a[1]!='b'||a[2]!='y')return 219;
 if(wcsncpy(b,L"abcd",2)!=b||b[0]!='a'||b[1]!='b'||b[2]!='Z')return 220;
 return stamp+strlen(s)*11+wcslen(t);
#elif MODE==3
 B *p=malloc(9);memcpy(p+1,p,7);return 221;
#elif MODE==4
 B *p=malloc(4);free(p);free(p);return 222;
#elif MODE==5
 if(calloc(0x80000001u,2))return 223;
 B *r=realloc(0,6);if(!r)return 224;r[5]=12;
 return realloc(r,0)?225:stamp;
#elif MODE==6
 _exit(SEED);return 226;
#elif MODE==7
 abort();return 227;
#elif MODE==8
 _purecall();return 228;
#elif MODE==9
 return stricmp("aa","bb");
#elif MODE==10
 B *p=malloc(23);p[0]=51;p[22]=84;
 if(realloc(p,55))return 229;
 U rc=stamp+p[0]+p[22];free(p);return rc;
#elif MODE==11
 B *p=malloc(40);p[0]='A';p[1]=0;
 char *q=(char*)p+2;
 if(strncpy(q,(char*)p,12)!=q||q[0]!='A'||q[1]||q[11])return 230;
 free(p);return stamp;
#elif MODE==12
 B *p=malloc(2);p[0]='a';p[1]='B';
 return strlen((char*)p);
#elif MODE==13
 B *p=malloc(24);W *s=(W*)p;s[0]=0x20ac;s[1]=0;
 W *q=s+2;
 if(wcsncpy(q,s,8)!=q||q[0]!=0x20ac||q[1]||q[7])return 231;
 free(p);return stamp;
#elif MODE==14
 B *p=malloc(4);return (U)realloc(p+1,8);
#elif MODE==15
 B *p=calloc(1,24);p[0]='A';p[1]='B';p[2]=0;
 strncpy((char*)p+2,(char*)p,12);return 232;
#elif MODE==16
 W *p=(W*)calloc(1,24);p[0]=0x20ac;p[1]='B';p[2]=0;
 wcsncpy(p+2,p,8);return 233;
#elif MODE==17
 B *p=calloc(1,24);p[7]='B';p[8]=0;
 strncpy((char*)p,(char*)p+7,8);return 234;
#elif MODE==18
 W *p=(W*)calloc(1,24);p[7]='B';p[8]=0;
 wcsncpy(p,p+7,8);return 235;
#elif MODE==19
 B *p=calloc(1,24);p[8]='B';p[9]=0;
 if(strncpy((char*)p,(char*)p+8,8)!=(char*)p||p[0]!='B'||p[7]||p[8]!='B')return 236;
 free(p);return stamp;
#endif
}

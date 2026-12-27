/* i386 cdecl leaves stack arguments for the caller. Never pass a guest
 * pointer to the 64-bit CRT and never return a host pointer. */
static unsigned crt_id36(const char *name){
 static const char *const names[]={"memcpy","memmove","memset","memcmp",
  "malloc","calloc","realloc","free","strlen","wcslen","strcmp","wcscmp",
  "strstr","wcsstr","strncpy","wcsncpy","_exit","abort","?terminate@@YAXXZ","_purecall"};
 for(unsigned i=0;i<sizeof(names)/sizeof(*names);i++)if(equal8(name,names[i]))return i+1;
 return 0;
}
static unsigned crt_len36(interp36 *p,unsigned ptr,unsigned width,unsigned max,unsigned *out){
 if(!ptr)return 998;
 for(unsigned i=0;i<max;i++){
  if(i>(UINT32_MAX-ptr)/width)return 998;
  void *q=span36(p,ptr+i*width,width,0);
  if(!q)return 998;
  if(width==1?!*(uint8_t*)q:!win_pe32_u161410(q)){*out=i;return 0;}
 }
 *out=max;return 0;
}
static unsigned crt36(interp36 *p,unsigned op){
 enum {CRT_OWNER36=4};
 unsigned a,b=0,n=0,res=0;
 if(!op)return 50;
 if(op>=18&&op<=20){
  print8("Abnormal CRT termination\n");terminate36(p,3);return 0;
 }
 if(load_word36(p,1,&a))return 998;
 if((op<=4||op==6||op==7||(op>=11&&op<=16))&&load_word36(p,2,&b))return 998;
 if((op<=4||op==15||op==16)&&load_word36(p,3,&n))return 998;
 if(op<=4){
  if(!n)return return36(p,0,op==4?0:a);
  uint8_t *dst=span36(p,a,n,op!=4),*src=op==3?0:span36(p,b,n,0);
  if(!dst||(!src&&op!=3))return 998;
  if(op==4)return return36(p,0,(unsigned)memcmp(dst,src,n));
  if(op==3)memset(dst,(int)b,n);
  else if(op==2&&a>b&&a-b<n){for(unsigned i=n;i;i--)dst[i-1]=src[i-1];}
  else if(op==2){for(unsigned i=0;i<n;i++)dst[i]=src[i];}
  else{
   if(a!=b&&(a>b?a-b:b-a)<n)return 87;
   if(a!=b)memcpy(dst,src,n);
  }
  res=a;
 }else if(op==5)res=allocate36(p,a,CRT_OWNER36);
 else if(op==6)res=a&&b>UINT32_MAX/a?0:allocate36(p,a*b,CRT_OWNER36);
 else if(op==7){
  unsigned old=capacity36(p,a,CRT_OWNER36);
  if(a&&!old)return 87;
  if(!a||b)res=allocate36(p,b,CRT_OWNER36);
  if(res&&a){
   unsigned take=b<old?b:old;
   memcpy(span36(p,res,take,1),span36(p,a,take,0),take);
  }
  if(a&&(res||!b))release36(p,a,CRT_OWNER36);
 }else if(op==8){
  if(a&&!release36(p,a,CRT_OWNER36))return 87;
 }else if(op<=16){
  unsigned width=op%2?1:2,x=0,y=0;
  if(op>=15){
   if(!n)return return36(p,0,a);
   if(n>UINT32_MAX/width||crt_len36(p,b,width,n,&y))return 998;
   uint8_t *dst=span36(p,a,n*width,1);
   void *src=span36(p,b,y*width,0);
   if(!dst||(y&&!src))return 998;
   unsigned read_units=y<n?y+1:n;
   if(a>b?a-b<read_units*width:b-a<n*width)return 87;
   if(y)memcpy(dst,src,y*width);
   if(n>y)memset(dst+y*width,0,(n-y)*width);
   res=a;
  }else{
   if(crt_len36(p,a,width,UINT32_MAX,&x))return 998;
   if(op<=10)return return36(p,0,x);
   if(crt_len36(p,b,width,UINT32_MAX,&y))return 998;
   uint8_t *left=span36(p,a,(x+1)*width,0),*right=span36(p,b,(y+1)*width,0);
   if(!left||!right)return 998;
   if(op<=12){
    for(unsigned i=0;i<=x&&i<=y;i++){
     unsigned l=width==2?win_pe32_u161410(left+2*i):left[i];
     unsigned r=width==2?win_pe32_u161410(right+2*i):right[i];
     if(l!=r){res=l-r;break;}
    }
   }else if(y<=x){
    for(unsigned i=0;i<=x-y;i++)if(!memcmp(left+i*width,right,y*width)){res=a+i*width;break;}
   }
  }
 }else if(op==17){terminate36(p,a);return 0;}
 else return 50;
 return return36(p,0,res);
}

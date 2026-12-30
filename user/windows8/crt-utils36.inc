/* Narrow UCRT character categories in the default C locale. */
static int MS crt_alpha36(int c){
 int mask=f_isalpha(c);
 return mask?mask|0x100:0;
}
static int MS crt_alnum36(int c){return crt_alpha36(c)|crt_digit1413(c);}
static int MS crt_upper36(int c){return f_islower(c)?c-32:c;}
static char *MS crt_strncat36(char *dest,const char *src,size_t n){
 char *p=dest;while(*p)++p;
 while(n&&*src){*p++=*src++;--n;}
 *p=0;return dest;
}
static size_t crt_span36(const char *p,const char *set,int member){
 uint8_t table[256]={0};
 while(*set)table[(uint8_t)*set++]=1;
 size_t n=0;while(p[n]&&table[(uint8_t)p[n]]==member)++n;
 return n;
}
static size_t MS crt_strspn36(const char *p,const char *set){return crt_span36(p,set,1);}
static char *MS crt_strpbrk36(const char *p,const char *set){
 p+=crt_span36(p,set,0);
 return *p?(char*)p:0;
}
static void *MS crt_bsearch36(const void *key,const void *base,size_t count,size_t width,crt_sort_compare8 compare){
 if(!compare||!width||(!base&&count)||count>SIZE_MAX/width){*f__errno()=22;return 0;}
 const uint8_t *p=base;
 while(count){
  size_t mid=(count-1)/2;
  const uint8_t *elem=p+mid*width;
  int r=compare(key,elem);
  if(!r)return (void*)elem;
  if(r<0)count=mid;
  else{p=elem+width;count-=mid+1;}
 }
 return 0;
}

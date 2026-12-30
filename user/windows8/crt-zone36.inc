/* Windows CRT TZ: three-letter names, seconds west of UTC, US DST rules. */
typedef struct {int west;char names[2][4];} zone36;
static zone36 zone_state36={0,{"UTC",""}};
static lock142 zone_lock36;
static int *MS zone_offset36(void){return &zone_state36.west;}
static char **MS zone_names36(void){
 static char *names[]={zone_state36.names[0],zone_state36.names[1]};
 return names;
}
static zone36 zone_read36(void){
 lock_enter142(&zone_lock36);
 zone36 z=zone_state36;
 lock_leave142(&zone_lock36);
 return z;
}
static int zone_number36(const char **s){
 int n=0;
 if(**s<'0'||**s>'9')return -1;
 while(**s>='0'&&**s<='9'){
  if(n>99)return -1;
  n=10*n+*(*s)++-'0';
 }
 return n;
}
static void MS zone_set36(void){
 zone36 z={0,{"UTC",""}};
 const char *s=crt_getenv36("TZ");
 if(s&&*s){
  if(len8(s)<4)return;
  memcpy(z.names[0],s,3);s+=3;
  int sign=*s=='-'?-1:1;
  if(*s=='+'||*s=='-')++s;
  int h=zone_number36(&s),m=0,sec=0;
  if(*s==':'){++s;m=zone_number36(&s);}
  if(*s==':'){++s;sec=zone_number36(&s);}
  if(h<0||h>24||m<0||m>59||sec<0||sec>59)return;
  z.west=sign*(3600*h+60*m+sec);
  if(*s){
   if(len8(s)!=3)return;
   memcpy(z.names[1],s,3);
  }
 }
 lock_enter142(&zone_lock36);
 zone_state36=z;
 lock_leave142(&zone_lock36);
}

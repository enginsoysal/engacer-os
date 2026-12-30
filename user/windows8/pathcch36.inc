/* Pure Windows path syntax. Does not access the current directory or V6. */
static int path_drive36(const WCHAR *p){
 return (p[0]|32)>='a'&&(p[0]|32)<='z'&&p[1]==':';
}
static unsigned MS path_canon36(WCHAR *out,size_t cap,const WCHAR *input){
 if(!out||!cap)return 0x80070057u;
 if(!input||cap>32768){out[0]=0;return 0x80070057u;}
 size_t len=0;
 while(len<32768&&input[len])++len;
 if(len==32768){out[0]=0;return 0x800700ceu;}
 WCHAR *buf=alloc8((len+4)*sizeof(WCHAR));
 if(!buf){out[0]=0;return 0x8007000eu;}
 const WCHAR *s=input;
 unsigned hr=0;
 size_t n=0;
 if(len>=4&&s[0]=='\\'&&s[1]=='\\'&&s[2]=='?'&&s[3]=='\\'){
  if(len>=8&&(s[4]|32)=='u'&&(s[5]|32)=='n'&&(s[6]|32)=='c'&&s[7]=='\\'){
   buf[n++]='\\';s+=7;
  }else if(len>=6&&path_drive36(s+4))s+=4;
 }
 if(path_drive36(s)&&s[2]=='\\'){buf[n++]=*s++;buf[n++]=*s++;}
 if(*s=='\\'){
  buf[n++]=*s++;
  if(*s=='\\'&&n==1)buf[n++]=*s++;
 }
 size_t root=n,peak=n;
 buf[n]=0;
 while(*s){
  const WCHAR *part=s;
  while(*s&&*s!='\\')++s;
  size_t count=(size_t)(s-part);
  if(count>256){hr=0x800700ceu;break;}
  if((count==1||count==2)&&part[0]=='.'&&(count==1||part[1]=='.')){
   if(count==2&&n>root){
    --n;
    while(n>root&&buf[n-1]!='\\')--n;
    if(!n&&*s)buf[n++]='\\';
    if(!*s&&n>root)--n;
    else if(!*s&&n==2&&root==2)--n;
   }else if(!*s&&n>root)--n;
   buf[n]=0;
   if(*s)++s;
   continue;
  }
  memcpy(buf+n,part,count*sizeof(WCHAR));n+=count;
  if(*s)buf[n++]=*s++;
  buf[n]=0;
  if(n>peak)peak=n;
  if(n>=cap){hr=0x8007007au;break;}
 }
 while(n&&buf[n-1]=='.'&&(n<2||buf[n-2]!='*'))buf[--n]=0;
 if(!n||(n==2&&cap>3&&path_drive36(buf)))buf[n++]='\\';
 buf[n]=0;
 if(n>peak)peak=n;
 if(!hr||hr==0x8007007au){
  size_t copied=peak<cap?peak:cap-1;
  memcpy(out,buf,copied*sizeof(WCHAR));out[copied]=0;
  if(n>=cap)hr=0x8007007au;
 }
 if(hr)*out=0;
 free8(buf);return hr;
}

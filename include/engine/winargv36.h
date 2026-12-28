#ifndef ENGINE_WINARGV36_H
#define ENGINE_WINARGV36_H
/* Parse the process's validated UTF-8 start command. Output cannot exceed
 * input length plus one: separators pay for the embedded NULs. */
static inline unsigned split_argv36(const char *s,char *out,unsigned short *offset){
 unsigned n=0,used=0;
 while(*s){
  while(*s==' '||*s=='\t')++s;
  if(!*s)break;
  offset[n]=(unsigned short)used;
  unsigned quoted=0;
  while(*s&&(quoted||(*s!=' '&&*s!='\t'))){
   if(n&&*s=='\\'){
    unsigned count=0;
    while(*s=='\\'){++count;++s;}
    if(*s=='"'){
     for(unsigned i=0;i<count/2;++i)out[used++]='\\';
     if(count&1){out[used++]=*s++;continue;}
    }else{
     while(count--)out[used++]='\\';
     continue;
    }
   }
   if(*s=='"'){
    ++s;
    if(n&&quoted&&*s=='"'){out[used++]=*s++;continue;}
    quoted=!quoted;
   }else out[used++]=*s++;
  }
  out[used++]=0;++n;
 }
 return n;
}
#endif

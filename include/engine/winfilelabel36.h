#ifndef ENGINE_WINFILELABEL36_H
#define ENGINE_WINFILELABEL36_H
/* Shared filesystem labels. Type names are generic because Engacer has
 * no Windows file association catalog. */
static unsigned shell_label36(const uint16_t*path,unsigned folder,unsigned flags,
                              uint16_t*name,uint16_t*type){
 unsigned n=0,base=0;
 while(n<1024&&path[n]){
  if(path[n]=='/'||path[n]=='\\')base=n+1;
  ++n;
 }
 if(!n)return 87;
 if(n==1024)return 206;
 if(flags&0x200){
  while(n>3&&(path[n-1]=='/'||path[n-1]=='\\'))--n;
  if(base>n){
   base=n;
   while(base&&path[base-1]!='/'&&path[base-1]!='\\')--base;
  }
  if(n==3&&path[1]==':')base=0;
  if(n-base>=260)return 206;
  for(unsigned i=base;i<n;++i)name[i-base]=path[i];
  name[n-base]=0;
 }
 if(flags&0x400){
  const uint16_t*label=folder?u"File folder":u"File";
  unsigned i=0;
  do{type[i]=label[i];}while(label[i++]);
 }
 return 0;
}
#endif

/* Portable shape of the legacy MAX_PATH temporary name. */
static unsigned temp_format36(const uint16_t *folder,unsigned length,const uint16_t *prefix,
                              unsigned number,uint16_t *out,unsigned *written){
 static const uint16_t hex[]=u"0123456789ABCDEF";
 if(length>251)return 206;
 unsigned n=0;
 while(n<length){out[n]=folder[n];n++;}
 if(n&&out[n-1]!='\\')out[n++]='\\';
 for(unsigned i=0;i<3&&*prefix;i++){
  unsigned first=*prefix++;
  if(n>=251)return 206;
  out[n++]=first;
  if(first>=0xd800&&first<=0xdbff){
   if(*prefix<0xdc00||*prefix>0xdfff)return 1113;
   if(n>=251)return 206;
   out[n++]=*prefix++;
  }else if(first>=0xdc00&&first<=0xdfff)return 1113;
 }
 if(n>251)return 206;
 for(unsigned i=0;i<4;i++)out[n++]=hex[(number>>(12-i*4))&15];
 out[n++]='.';out[n++]='T';out[n++]='M';out[n++]='P';out[n]=0;
 *written=n;
 return 0;
}

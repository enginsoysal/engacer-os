/* Compare UTF-16 code units, including embedded NULs when counted.
 * No locale, multi-character expansions or surrogate pair folding.
 * Reversible Unicode 5.1 simple casing is separate from path folding. */
#include "ordinal-map36.inc"
static unsigned ordinal_upper36(unsigned unit){
 if(unit<128)return unit>='a'&&unit<='z'?unit-32:unit;
 unsigned lo=0,hi=sizeof(ordinal_map36)/sizeof(*ordinal_map36);
 while(lo<hi){
  unsigned mid=lo+(hi-lo)/2;
  if(unit<ordinal_map36[mid][0])hi=mid;
  else if(unit>ordinal_map36[mid][0])lo=mid+1;
  else return ordinal_map36[mid][1];
 }
 return unit;
}
static int MS f_CompareStringOrdinal(const WCHAR *a,int na,const WCHAR *b,int nb,int insensitive){
 if(!a||!b||na< -1||nb< -1){last8(87);return 0;}
 for(;;){
  int end_a=na==0||(na<0&&!*a);
  int end_b=nb==0||(nb<0&&!*b);
  if(end_a||end_b)return end_a?(end_b?2:1):3;
  unsigned x=*a++,y=*b++;
  if(insensitive){x=ordinal_upper36(x);y=ordinal_upper36(y);}
  if(x!=y)return x<y?1:3;
  if(na>0)--na;
  if(nb>0)--nb;
 }
}

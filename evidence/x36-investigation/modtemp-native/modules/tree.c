__declspec(dllimport) unsigned __cdecl Leaf(unsigned,unsigned);
static volatile unsigned k=0x7110aed3u;static volatile unsigned *volatile ptr=&k;
__declspec(dllexport) unsigned __cdecl Tree(unsigned a,unsigned b){return Leaf(a^*ptr,b)+b;}

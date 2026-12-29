static volatile unsigned k=0x4ab19cf3u;static volatile unsigned *volatile ptr=&k;
__declspec(dllexport) unsigned __cdecl Leaf(unsigned a,unsigned b){return ((a+*ptr) ^ (b*73u));}

static volatile unsigned marker=SEED;
static volatile unsigned *volatile ptr=&marker;
__declspec(dllexport) unsigned marker36(unsigned v){return *ptr ^ v;}

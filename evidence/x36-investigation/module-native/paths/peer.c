static volatile unsigned marker=0x638d2501;
static volatile unsigned *volatile ptr=&marker;
__declspec(dllexport) unsigned marker36(void){return *ptr;}

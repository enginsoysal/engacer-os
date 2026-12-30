static volatile unsigned char bytes[]={
#include "seed.h"
};
static volatile unsigned char *volatile address=bytes; __declspec(dllexport) unsigned tag(unsigned a){return (a^0xd7864267u)+address[a%128];}
__declspec(dllexport) unsigned marker243(unsigned a){return (a+address[19])*73;}

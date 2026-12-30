static volatile unsigned char bytes[]={
#include "seed.h"
};
__declspec(dllexport) unsigned tag(unsigned a){return (a^0xd7864267u)+bytes[a%128];}
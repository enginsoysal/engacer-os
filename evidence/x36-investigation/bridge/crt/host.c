/* Include interpreter to observe the guest ESP at the call/return boundary. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "interpret36.c"
#include "providers145.inc"
#define case8 _stricmp
#define equal8(a,b) (!strcmp((a),(b)))
static unsigned live,fail,mode,calls,printed,retcount,wrong_stack;
void *calloc8(size_t n,size_t size){
 if(fail){fail=0;return NULL;}
 void*p=calloc(n,size);if(p)live++;return p;
}
void free8(void*p){if(p){if(!live)abort();live--;free(p);}}
void exit8(unsigned code){abort();}
static void print8(const char*s){if(strstr(s,"Abnormal CRT termination"))printed++;}
/* DISPATCH */
static unsigned dispatch(interp36 *p,const char*lib,const char*sym){
 unsigned esp=p->cpu.x86.R_ESP;
 if(mode==10&&equal8(sym,"realloc"))fail=1;
 calls++;
 unsigned rc=call36(p,lib,sym);
 if(!rc&&!p->finished){
   if(p->cpu.x86.R_ESP!=esp+4)wrong_stack++;
   retcount++;
 }
 return rc;
}
static unsigned reader(void*f,unsigned off,void*out,unsigned size){
 return fseek(f,off,SEEK_SET)||fread(out,1,size,f)!=size;
}
int main(int argc,char **argv){
 if(argc!=3)return 1;
 FILE*f=fopen(argv[1],"rb");if(!f)return 2;
 mode=atoi(argv[2]);fseek(f,0,SEEK_END);unsigned size=(unsigned)ftell(f);
 result36 r={0};
 unsigned rc=interpret36(reader,f,size,dispatch,&r);
 fclose(f);
 printf("%u %u %u %u %u %u %u %u %s\n",rc,r.exit_code,live,printed,calls,retcount,wrong_stack,(unsigned)r.steps,r.symbol);
 return 0;
}

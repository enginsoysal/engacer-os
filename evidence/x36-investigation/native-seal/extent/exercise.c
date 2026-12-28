/* Host-only functional observatory. Simulated objects, no guest execution. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <engine/winpe32_1410.h>
#define NX (UINT64_C(1)<<63)
#include "constants.h"
typedef struct {uint64_t rip,error;} trap_frame;
typedef struct {uint32_t compat_x86,compat_image36,compat_size36,seal_mask36;struct {uint32_t start,end;} compat_data36[32];uint16_t *compat_regions22;} private_space142;
static private_space142 state,*spaces142[1]={&state};
static unsigned active_space142,error,flushed;
static struct {unsigned process_id;} input8={1};
static uint64_t page[3],root;
static uint32_t previous;
static uint16_t regions[PE32_BLOCKS22]={2};
static uint64_t *pte8(uint64_t a,unsigned create){
 uint64_t v=a&~UINT64_C(4095);
 return v>=root&&v-root<sizeof(page)/8*4096?&page[(v-root)/4096]:NULL;
}
static void flush(uint64_t a){flushed++;}
#define serial_text(s) ((void)0)
#define serial_hex(n) ((void)0)
static uint32_t pe32_error1410(unsigned e,uint32_t r){error=e;return r;}
static unsigned user_access142(unsigned a,unsigned n,int mode){return a==0x10000&&n==4&&mode==2;}
static unsigned user8(unsigned a,const void *p,unsigned n,unsigned wr){if(a!=0x10000||n!=4||!wr)return 1;memcpy(&previous,p,4);return 0;}
#include "seal.inc"
#include "protect.inc"
static void load(win_pe32_image1410 image,uint32_t base,unsigned reviewed){
 #include "extent.inc"
}
int main(void){
 unsigned n,reviewed,base,x86,ip,address,kind,mode,width,pte;
 win_pe32_image1410 image={0};
 while(scanf("%u%u%u%u%u%u%u%u%u%u%u%u",&n,&reviewed,&base,&image.bytes,&x86,&ip,&address,&kind,&mode,&width,&pte,&image.sections)==12){
   for(unsigned i=0;i<image.sections;i++){
    win_pe32_section1410 *s=image.section+i;
    if(scanf("%u%u%u",&s->rva,&s->size,&s->flags)!=3)return 2;
   }
   memset(&state,0,sizeof(state));state.compat_image36=base;state.compat_size36=image.bytes;state.compat_x86=x86;state.compat_regions22=regions;
   error=flushed=0;previous=0xdeadbeef;
   load(image,base,reviewed);
   root=(address&~4095u)-4096;
   page[0]=0x1007|NX;page[2]=0x3007|NX;page[1]=0x2000|(pte&7)|(pte&8?NX:0);
   trap_frame frame={ip,kind};
   unsigned first=pe32_seal36(&frame,address);
   uint64_t sealed=page[1];
   unsigned second=pe32_seal36(&frame,address);
   uint32_t args[]={address,width,mode,0x10000};
   unsigned changed=pe32_protect36(args);
   printf("%u %u %u %llu %u %u %u %u %llu %llu %llu %u\n",n,state.seal_mask36,first,(unsigned long long)sealed,second,changed,error,previous,(unsigned long long)page[0],(unsigned long long)page[1],(unsigned long long)page[2],flushed);
 }
 return 0;
}


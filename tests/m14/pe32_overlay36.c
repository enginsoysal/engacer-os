/* Host regression. Compile with clang -Iinclude tests/m14/pe32_overlay36.c */
#include <stdio.h>
#include <engine/winpe32_1410.h>
static unsigned char b[1024];
static unsigned reads;
static unsigned read_header(void *ctx,unsigned off,void *out,unsigned n){
 (void)ctx;
 if(off>sizeof b||n>sizeof b-off)return 1;
 memcpy(out,b+off,n);reads+=n;return 0;
}
static void set32(unsigned off,uint32_t v){memcpy(b+off,&v,sizeof v);}
static unsigned expect(const char *label,unsigned length,unsigned wanted){
 win_pe32_image1410 im;
 reads=0;
 unsigned got=win_pe32_parse1410(read_header,0,length,&im);
 printf("%s accepted=%u header_bytes=%u\n",label,got,reads);
 return got!=wanted||(got&&(im.bytes!=8192||im.section[0].bytes!=512||reads>512));
}
int main(void){
 unsigned opt=88,sec=opt+224;
 memcpy(b,"MZ",2);set32(60,64);memcpy(b+64,"PE",2);
 set32(68,0x1014c);set32(84,0x200e0);
 set32(opt,0x10b);set32(opt+16,4096);set32(opt+28,0x400000);
 set32(opt+32,4096);set32(opt+36,512);set32(opt+56,8192);
 set32(opt+60,512);set32(opt+68,3);set32(opt+92,16);
 set32(sec+8,512);set32(sec+12,4096);set32(sec+16,512);
 set32(sec+20,512);set32(sec+36,0x60000020);
 unsigned failed=expect("ordinary",1024,1)+expect("truncated",1023,0);
 unsigned length=100u*1024*1024;
 set32(opt+128,length-256);set32(opt+132,256);
 failed+=expect("large overlay",length,1);
 failed+=expect("truncated certificate",length-1,0);
 set32(opt+128,0xfffffff0);
 failed+=expect("overflow",UINT32_MAX,0);
 set32(opt+128,length-256);set32(opt+56,0x2001000);
 failed+=expect("oversized image",length,0);
 set32(opt+56,8192);set32(sec+36,0xe0000020);
 failed+=expect("writable executable",length,0);
 return failed!=0;
}

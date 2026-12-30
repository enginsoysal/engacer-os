/* AMD64 native system library. No imported C runtime. */
#include <stddef.h>
#include <stdint.h>

void *memset(void *dst,int value,size_t count){
 unsigned char *p=dst;
 for(size_t i=0;i<count;++i)p[i]=(unsigned char)value;
 return dst;
}
void *memcpy(void *dst,const void *src,size_t count){
 unsigned char *p=dst;
 const unsigned char *q=src;
 for(size_t i=0;i<count;++i)p[i]=q[i];
 return dst;
}
void *memmove(void *dst,const void *src,size_t count){
 unsigned char *p=dst;
 const unsigned char *q=src;
 if((uintptr_t)p-(uintptr_t)q>=count)return memcpy(dst,src,count);
 while(count){--count;p[count]=q[count];}
 return dst;
}
size_t RtlCompareMemory(const void *left,const void *right,size_t count){
 const unsigned char *p=left,*q=right;
 size_t i=0;
 while(i<count&&p[i]==q[i])++i;
 return i;
}
int memcmp(const void *left,const void *right,size_t count){
 const unsigned char *p=left,*q=right;
 size_t i=RtlCompareMemory(left,right,count);
 return i==count?0:(int)p[i]-q[i];
}

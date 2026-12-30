#include <engine/sha256.h>
#include "appx-archive1412.h"
#include "appx-manifest36.inc"

static void package_publisher36(const char *publisher,char id[14]){
 // Manifest publisher text is printable ASCII in the supported x64 subset.
 // Hash the UTF-16LE text without the terminator. Encode the first 64 bits.
 static const char digits[]="0123456789abcdefghjkmnpqrstvwxyz";
 WCHAR wide[256];unsigned n=0;
 while(publisher[n]){wide[n]=(unsigned char)publisher[n];++n;}
 uint8_t digest[32];engine_sha256(wide,n*2,digest);
 uint64_t bits=0;
 for(unsigned i=0;i<8;i++)bits=(bits<<8)|digest[i];
 for(unsigned i=0;i<13;i++){id[i]=digits[bits>>59];bits<<=5;}
 id[13]=0;
}
static unsigned package_name36(unsigned *size,WCHAR *out,unsigned application){
 if(!size||sys8(W8_SYS_ACCESS,(uintptr_t)size,4,3,0,0))return 87;
 uint8_t expected[32],digest[32];
 int64_t bytes=(int64_t)sys8(W8_SYS_INFO,W8_INFO_APPX36,(uintptr_t)expected,0,0,0);
 if(bytes<0)return (unsigned)-bytes;
 if(!bytes)return application?15703:15700;
 char manifest[256];copy8(manifest,job8->product_root,sizeof(manifest));
 append8(manifest,"/Package/AppxManifest.xml",sizeof(manifest));
 void *xml=0;
 unsigned got=load8(manifest,&xml,1024*1024);
 if(!xml||got!=(unsigned)bytes){if(xml)free8(xml);return 13;}
 engine_sha256(xml,got,digest);
 appx_identity1412 identity={0};
 char exe[208]={0},id[65]={0};
 int ok=!memcmp(digest,expected,32)&&read_desktop_manifest36(xml,got,&identity,exe,0,id);
 free8(xml);
 if(!ok)return 13;
 if(application&&!id[0])return 15703;
 char text[160],publisher[14];
 package_publisher36(identity.publisher,publisher);
 copy8(text,identity.name,sizeof(text));append8(text,"_",sizeof(text));
 if(!application){
  for(unsigned i=0;i<4;i++){
   unsigned part=identity.version[i];char decimal[6]={0};unsigned pos=5;
   do{decimal[--pos]=(char)('0'+part%10);part/=10;}while(part);
   if(i)append8(text,".",sizeof(text));
   append8(text,decimal+pos,sizeof(text));
  }
  append8(text,"_x64__",sizeof(text));
 }
 append8(text,publisher,sizeof(text));
 if(application){append8(text,"!",sizeof(text));append8(text,id,sizeof(text));}
 unsigned n=len8(text)+1,capacity=*size;
 if(!out&&capacity)return 87;
 if(capacity<n){*size=n;return 122;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)out,n*2,2,0,0))return 998;
 for(unsigned i=0;i<n;i++)out[i]=(WCHAR)text[i];
 *size=n;return 0;
}
static unsigned MS f_GetCurrentPackageFullName(unsigned *size,WCHAR *out){
 unsigned saved=f_GetLastError(),status=package_name36(size,out,0);
 last8(saved);return status;
}
static unsigned MS f_GetCurrentApplicationUserModelId(unsigned *size,WCHAR *out){
 unsigned saved=f_GetLastError(),status=package_name36(size,out,1);
 last8(saved);return status;
}

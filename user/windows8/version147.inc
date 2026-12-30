/* Version queries read resources as data; they never load or execute a DLL. */
#include "version147.h"
#if defined(__i386__)
#define VER_CALL36 WINAPI
#define version_error36(e) bridge.error(e)
#define version_close36(f) (!bridge.closefile(f))
#define version_alloc36(n) bridge.local_alloc(0,n)
#define version_free36(p) bridge.local_free(p)
#define version_bad36(p,n,a) (!bridge.buffer(p,n,a))
static void version_copy36(uint8_t *d,const uint8_t *s,unsigned n){
 for(unsigned i=0;i<n;++i)d[i]=s[i];
}
static int version_read147(void *context,uint64_t offset,void *out,unsigned n){
 unsigned f=*(unsigned*)context,high=(unsigned)(offset>>32),got=0;
 unsigned low=bridge.seek(f,(unsigned)offset,&high,0);
 if(low!=(unsigned)offset||high!=(unsigned)(offset>>32)||
    (low==UINT32_MAX&&bridge.last()))return 1;
 return !bridge.readfile(f,out,n,&got,0)||got!=n;
}
static unsigned version_blob147(const uint16_t *name,uint8_t **data,unsigned *bytes){
 if(!name){bridge.error(87);return 0;}
 unsigned file=bridge.createfile(name,0x80000000u,7,0,3,0,0);
 if(file==UINT32_MAX)return 0;
 unsigned high=0,low=bridge.filesize(file,&high);
 if(low==UINT32_MAX&&bridge.last()){
  unsigned e=bridge.last();bridge.closefile(file);bridge.error(e);return 0;
 }
 uint64_t file_bytes=((uint64_t)high<<32)|low;
#else
#define VER_CALL36 MS
#define version_error36(e) last8(e)
#define version_close36(f) close8(f)
#define version_alloc36(n) alloc8(n)
#define version_free36(p) free8(p)
#define version_bad36(p,n,a) sys8(W8_SYS_ACCESS,p,n,a,0,0)
#define version_copy36 memcpy
static int version_read147(void*context,uint64_t offset,void*out,unsigned n){int file=*(int*)context;return seek8(file,(int64_t)offset,0)!=(int64_t)offset||read8(file,out,n)!=(int)n;}
static unsigned version_blob147(const WCHAR*name,uint8_t**data,unsigned*bytes){
 char path[256];if(!name){last8(87);return 0;}if(!nativepath8(name,path))return 0;w8_file_info info;int missing=stat8(path,&info);
 if(missing){unsigned separator=0,n=0;for(;n<512&&name[n];++n)separator|=name[n]=='/'||name[n]=='\\'||name[n]==':';if(!separator&&n<512){char leaf[256];if(f_WideCharToMultiByte(65001,0,name,-1,leaf,sizeof(leaf),0,0)){uint64_t module=pe8_module(leaf);const char*loaded=module?pe8_path(module):0;if(loaded){copy8(path,loaded,sizeof(path));missing=stat8(path,&info);}}}}
 if(missing){last8(2);return 0;}if(info.kind!=1){last8(193);return 0;}int file=open8(path,0);if(file<0){last8(5);return 0;}uint64_t file_bytes=info.size;
#endif
 ver_file147 input;ver_resource147 resource;unsigned error=ver_open147(&input,version_read147,&file,file_bytes,&resource);uint8_t*blob=0;
 if(!error){blob=version_alloc36(resource.bytes);if(!blob)error=8;else if(version_read147(&file,resource.offset,blob,resource.bytes))error=30;else{ver_node147 root;if(!ver_root147(blob,resource.bytes,&root))error=13;}}
 if(version_close36(file)&&!error)error=30;if(error){if(blob)version_free36(blob);version_error36(error);return 0;}*data=blob;*bytes=resource.bytes;return 1;
}
static unsigned VER_CALL36 f_GetFileVersionInfoSizeW(const uint16_t*name,unsigned*handle){
 if(handle){if(version_bad36((uintptr_t)handle,4,2)){version_error36(87);return 0;}*handle=0;}uint8_t*data=0;unsigned bytes=0;if(!version_blob147(name,&data,&bytes))return 0;version_free36(data);return bytes;
}
static int VER_CALL36 f_GetFileVersionInfoW(const uint16_t*name,unsigned handle,unsigned capacity,void*out){
 (void)handle;
 if(!capacity||!out||version_bad36((uintptr_t)out,capacity,2)){version_error36(87);return 0;}
 uint8_t*data=0;unsigned bytes=0;
 if(!version_blob147(name,&data,&bytes))return 0;
 /* Never advertise a prefix shorter than the root value as version data.
  * The validated node includes the UTF-16 key and DWORD alignment. */
 ver_node147 root;
 if(!ver_root147(data,bytes,&root)){version_free36(data);version_error36(13);return 0;}
 if(capacity<root.value+root.value_bytes){version_free36(data);version_error36(122);return 0;}
 unsigned copy=bytes<capacity?bytes:capacity;
 version_copy36(out,data,copy);version_free36(data);return 1;
}
static int VER_CALL36 f_VerQueryValueW(const void*block,const uint16_t*path,void**out,unsigned*length){
 if(!block||!path||!out||!length||version_bad36((uintptr_t)out,sizeof(*out),2)||version_bad36((uintptr_t)length,4,2)){version_error36(87);return 0;}*out=0;*length=0;
 if(version_bad36((uintptr_t)block,6,1)){version_error36(87);return 0;}unsigned bytes=ver_u16_147(block);if(bytes<8||version_bad36((uintptr_t)block,bytes,1)){version_error36(13);return 0;}
 uint16_t checked[16*129+2];unsigned n=0;for(;n<sizeof(checked)/sizeof(checked[0]);++n){if(version_bad36((uintptr_t)(path+n),2,1)){version_error36(87);return 0;}checked[n]=path[n];if(!checked[n])break;}if(n==sizeof(checked)/sizeof(checked[0])){version_error36(87);return 0;}
 unsigned offset=0,count=0,error=ver_query147(block,bytes,checked,&offset,&count);if(error){version_error36(error);return 0;}*out=(uint8_t*)(uintptr_t)block+offset;*length=count;return 1;
}

#undef VER_CALL36
#undef version_error36
#undef version_close36
#undef version_alloc36
#undef version_free36
#undef version_bad36
#undef version_copy36
